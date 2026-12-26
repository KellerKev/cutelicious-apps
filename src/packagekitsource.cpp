#include "packagekitsource.h"

#include <PackageKit/Daemon>
#include <PackageKit/Details>
#include <PackageKit/Transaction>

#include <memory>

using PackageKit::Daemon;
using PackageKit::Transaction;

namespace {
Update::Kind kindOf(Transaction::Info info)
{
    switch (info) {
    case Transaction::InfoSecurity:
    case Transaction::InfoCritical:
        return Update::Security;
    case Transaction::InfoBlocked:
        return Update::HeldBack;
    default:
        return Update::Other;
    }
}
}

PackageKitSource::PackageKitSource(QObject *parent)
    : UpdateSource(parent)
{
    connect(&m_jobs, &PackageJobs::prepared, this, &UpdateSource::prepared);
    connect(&m_jobs, &PackageJobs::progress, this, &UpdateSource::progress);
    connect(&m_jobs, &PackageJobs::finished, this, &UpdateSource::installed);
    connect(&m_jobs, &PackageJobs::cancelled, this, &UpdateSource::cancelled);
    connect(&m_jobs, &PackageJobs::failed, this, &UpdateSource::installFailed);
}

void PackageKitSource::check(bool refresh)
{
    if (!refresh) {
        list();
        return;
    }
    auto error = std::make_shared<QString>();
    auto *transaction = Daemon::refreshCache(false);
    connect(transaction, &Transaction::errorCode, this,
            [error](Transaction::Error, const QString &details) { *error = details; });
    connect(transaction, &Transaction::finished, this, [this, error](Transaction::Exit status, uint) {
        if (status == Transaction::ExitSuccess)
            list();
        else
            Q_EMIT failed(*error);
    });
}

void PackageKitSource::list()
{
    auto error = std::make_shared<QString>();
    auto updates = std::make_shared<QList<Update>>();
    auto *transaction = Daemon::getUpdates();
    connect(transaction, &Transaction::package, this,
            [updates](Transaction::Info info, const QString &id, const QString &summary) {
                updates->append({id, Transaction::packageName(id), Transaction::packageVersion(id),
                                 summary, kindOf(info), 0});
            });
    connect(transaction, &Transaction::errorCode, this,
            [error](Transaction::Error, const QString &details) { *error = details; });
    connect(transaction, &Transaction::finished, this,
            [this, error, updates](Transaction::Exit status, uint) {
                if (status != Transaction::ExitSuccess) {
                    Q_EMIT failed(*error);
                    return;
                }
                Q_EMIT found(*updates);
                if (!updates->isEmpty())
                    readSizes(*updates);
            });
}

void PackageKitSource::readSizes(const QList<Update> &updates)
{
    QStringList ids;
    for (const auto &update : updates)
        ids.append(update.id);

    // Sizes are a nicety: if this fails, the list simply shows none.
    auto bytes = std::make_shared<QHash<QString, qint64>>();
    auto *transaction = Daemon::getDetails(ids);
    connect(transaction, &Transaction::details, this, [bytes](const PackageKit::Details &details) {
        bytes->insert(details.packageId(), qint64(details.size()));
    });
    connect(transaction, &Transaction::finished, this, [this, bytes] { Q_EMIT sizes(*bytes); });
}

void PackageKitSource::prepare(const QStringList &ids)
{
    m_jobs.prepare(PackageJobs::Update, ids);
}

void PackageKitSource::install(const QStringList &ids)
{
    m_jobs.run(PackageJobs::Update, ids);
}

void PackageKitSource::cancel()
{
    m_jobs.cancel();
}
