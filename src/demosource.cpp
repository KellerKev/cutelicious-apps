#include "demosource.h"

using namespace Qt::StringLiterals;

DemoSource::DemoSource(const QString &scenario, QObject *parent)
    : UpdateSource(parent)
    , m_scenario(scenario)
{
    m_timer.setInterval(60);
    connect(&m_timer, &QTimer::timeout, this, &DemoSource::step);
}

bool DemoSource::startsInstalling(const QString &scenario)
{
    return QStringList{u"confirm"_s, u"installing"_s, u"installed"_s, u"installerror"_s}.contains(scenario);
}

void DemoSource::check(bool refresh)
{
    if (m_scenario == "busy"_L1)
        return;
    QTimer::singleShot(refresh ? 1500 : 0, this, [this] {
        if (m_scenario == "error"_L1) {
            Q_EMIT failed(u"Could not resolve 'archive.ubuntu.com'"_s);
            return;
        }
        if (m_scenario == "none"_L1) {
            Q_EMIT found({});
            return;
        }
        Q_EMIT found({
            {u"1"_s, u"pcmanfm-qt"_s, u"2.3.1-1"_s, u"File manager for LXQt"_s, Update::Other, 0},
            {u"2"_s, u"openssl"_s, u"3.5.5-1ubuntu3"_s, u"Secure Sockets Layer toolkit"_s, Update::Security, 0},
            {u"3"_s, u"picom"_s, u"12.5-3"_s, u"Lightweight compositor for X11"_s, Update::Other, 0},
            {u"4"_s, u"libcurl4t64"_s, u"8.18.0-1ubuntu2"_s, u"Easy-to-use client-side URL transfer library"_s, Update::Security, 0},
            {u"5"_s, u"fonts-inter"_s, u"4.1+ds-2"_s, u"Typeface designed for user interfaces, with a tall x-height and a long description that has to be shortened"_s, Update::Other, 0},
            {u"6"_s, u"linux-generic"_s, u"7.0.0-58.58"_s, u"Complete generic Linux kernel and headers"_s, Update::HeldBack, 0},
        });
        Q_EMIT sizes({{u"1"_s, 912'000}, {u"2"_s, 1'240'000}, {u"3"_s, 368'000},
                      {u"4"_s, 401'000}, {u"5"_s, 5'830'000}, {u"6"_s, 1'700}});
    });
}

void DemoSource::prepare(const QStringList &)
{
    Q_EMIT prepared(m_scenario == "confirm"_L1 ? QStringList{u"old-editor"_s, u"old-editor-data"_s} : QStringList());
}

void DemoSource::install(const QStringList &)
{
    if (m_scenario == "installed"_L1) {
        Q_EMIT installed(true);
    } else if (m_scenario == "installerror"_L1) {
        Q_EMIT installFailed(u"Could not get lock /var/lib/dpkg/lock-frontend"_s);
    } else if (m_scenario == "installing"_L1) { // stands still, for pictures
        Q_EMIT progress({Progress::Downloading, 45, u"openssl"_s, true});
    } else {
        m_progress = {Progress::Downloading, 0, u"openssl"_s, true};
        m_timer.start();
    }
}

void DemoSource::step()
{
    if (++m_progress.percent > 100) {
        if (m_progress.step == Progress::Installing) {
            m_timer.stop();
            Q_EMIT installed(false);
            return;
        }
        m_progress = {Progress::Installing, 0, u"picom"_s, false};
    }
    Q_EMIT progress(m_progress);
}

void DemoSource::cancel()
{
    if (m_progress.step == Progress::Installing)
        return;
    m_timer.stop();
    Q_EMIT cancelled();
}
