#include "snapjobs.h"

#include <QJsonArray>
#include <QUrl>

using namespace Qt::StringLiterals;

SnapJobs::SnapJobs(Snapd *snapd, QObject *parent)
    : PackageJobs(parent)
    , m_snapd(snapd)
{
    m_timer.setSingleShot(true);
    m_timer.setInterval(500);
    connect(&m_timer, &QTimer::timeout, this, &SnapJobs::poll);
}

void SnapJobs::prepare(Action action, const QStringList &packages)
{
    // Snaps bring what they need, so nothing else ever has to go.
    Q_EMIT prepared(action == Remove ? packages : QStringList());
}

void SnapJobs::run(Action action, const QStringList &packages)
{
    m_change.clear();
    m_missed = 0;
    m_cancelled = false;

    auto name = packages.value(0);
    QJsonObject body{{u"action"_s, action == Remove ? u"remove"_s : u"install"_s}};
    if (name.endsWith(classicSuffix)) {
        name.chop(classicSuffix.size());
        if (action != Remove)
            body.insert(u"classic"_s, true);
    }
    Q_EMIT progress({Progress::WaitingForPassword, -1, {}, false});
    const auto path = u"/v2/snaps/"_s + QString::fromLatin1(QUrl::toPercentEncoding(name));
    m_snapd->post(path, body, [this](const Snapd::Reply &reply) {
        if (reply.ok) {
            m_change = reply.change;
            poll();
        } else if (reply.errorKind == "auth-cancelled"_L1) { // password dialog closed
            Q_EMIT cancelled();
        } else {
            Q_EMIT failed(reply.error);
        }
    });
}

void SnapJobs::poll()
{
    m_snapd->get(u"/v2/changes/"_s + m_change, [this](const Snapd::Reply &reply) {
        if (reply.ok) {
            m_missed = 0;
            read(reply.result.toObject());
        } else if (reply.errorKind.isEmpty() && ++m_missed < 60) {
            m_timer.start(); // snapd restarts when it updates itself
        } else {
            Q_EMIT failed(reply.error);
        }
    });
}

void SnapJobs::read(const QJsonObject &change)
{
    if (change["ready"_L1].toBool()) {
        if (change["status"_L1].toString() == "Done"_L1)
            Q_EMIT finished(false);
        else if (m_cancelled)
            Q_EMIT cancelled();
        else
            Q_EMIT failed(change["err"_L1].toString(change["summary"_L1].toString()));
        return;
    }

    // Downloads count bytes. The other tasks are quick, so counting them will do.
    bool downloading = false;
    double done = 0, total = 0;
    int ended = 0;
    const auto tasks = change["tasks"_L1].toArray();
    for (const auto &task : tasks) {
        const auto status = task["status"_L1].toString();
        ended += status == "Done"_L1;
        if (task["kind"_L1].toString() != "download-snap"_L1)
            continue;
        downloading |= status == "Doing"_L1;
        const auto progress = task["progress"_L1].toObject();
        if (status != "Do"_L1 && progress["total"_L1].toDouble() > 1) {
            done += progress["done"_L1].toDouble();
            total += progress["total"_L1].toDouble();
        }
    }
    if (m_cancelled)
        Q_EMIT progress({Progress::Starting, -1, {}, false});
    else if (downloading)
        Q_EMIT progress({Progress::Downloading, total > 0 ? int(100 * done / total) : -1, {}, true});
    else
        Q_EMIT progress({Progress::Installing, tasks.isEmpty() ? -1 : int(100 * ended / tasks.size()), {}, false});
    m_timer.start();
}

void SnapJobs::cancel()
{
    if (m_change.isEmpty() || m_cancelled)
        return;
    m_snapd->post(u"/v2/changes/"_s + m_change, {{u"action"_s, u"abort"_s}}, [this](const Snapd::Reply &reply) {
        m_cancelled = reply.ok; // otherwise it simply goes on
    });
}
