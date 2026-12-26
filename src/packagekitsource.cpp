#include "packagekitsource.h"

#include <PackageKit/Daemon>
#include <PackageKit/Details>
#include <PackageKit/Transaction>

#include <QLocale>

#include <memory>

using PackageKit::Daemon;
using PackageKit::Transaction;
using namespace Qt::StringLiterals;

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

// Statuses that say nothing new, such as "running", keep the step as it is.
Progress::Step stepOf(Transaction::Status status, Progress::Step current)
{
    switch (status) {
    case Transaction::StatusWaitingForAuth:
        return Progress::WaitingForPassword;
    case Transaction::StatusWaitingForLock:
        return Progress::WaitingForOthers;
    case Transaction::StatusDownload:
        return Progress::Downloading;
    case Transaction::StatusInstall:
    case Transaction::StatusUpdate:
    case Transaction::StatusRemove:
    case Transaction::StatusCommit:
    case Transaction::StatusCleanup:
        return Progress::Installing;
    default:
        return current == Progress::Downloading || current == Progress::Installing ? current : Progress::Starting;
    }
}
}

PackageKitSource::PackageKitSource(QObject *parent)
    : UpdateSource(parent)
{
    // Interactive lets the desktop show its password dialog when one is needed.
    Daemon::setHints(QStringList{u"interactive=true"_s, u"locale=%1.UTF-8"_s.arg(QLocale::system().name())});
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
    auto removals = std::make_shared<QStringList>();
    auto *transaction = Daemon::updatePackages(
        ids, Transaction::TransactionFlagOnlyTrusted | Transaction::TransactionFlagSimulate);
    connect(transaction, &Transaction::package, this,
            [removals](Transaction::Info info, const QString &id, const QString &) {
                if (info == Transaction::InfoRemoving || info == Transaction::InfoRemove
                    || info == Transaction::InfoObsoleting || info == Transaction::InfoObsolete)
                    removals->append(Transaction::packageName(id));
            });
    finishWith(transaction, [this, removals] {
        removals->removeDuplicates();
        removals->sort();
        Q_EMIT prepared(*removals);
    });
}

void PackageKitSource::install(const QStringList &ids)
{
    auto now = std::make_shared<Progress>();
    auto stale = std::make_shared<uint>(101); // the last step's percentage, which can arrive late
    auto restart = std::make_shared<bool>(false);
    auto *transaction = Daemon::updatePackages(ids, Transaction::TransactionFlagOnlyTrusted);

    connect(transaction, &Transaction::statusChanged, this, [this, transaction, now, stale] {
        const auto step = stepOf(transaction->status(), now->step);
        if (step == now->step)
            return;
        *stale = transaction->percentage();
        *now = {step, -1, {}, now->canCancel}; // each step counts from 0 again
        Q_EMIT progress(*now);
    });
    connect(transaction, &Transaction::percentageChanged, this, [this, transaction, now, stale] {
        // While starting, PackageKit counts something else. 101 means unknown.
        if (now->step != Progress::Downloading && now->step != Progress::Installing)
            return;
        const uint percent = transaction->percentage();
        if (percent == *stale)
            return;
        *stale = 101;
        now->percent = percent <= 100 ? int(percent) : -1;
        Q_EMIT progress(*now);
    });
    connect(transaction, &Transaction::allowCancelChanged, this, [this, transaction, now] {
        now->canCancel = transaction->allowCancel();
        Q_EMIT progress(*now);
    });
    connect(transaction, &Transaction::package, this,
            [this, now](Transaction::Info, const QString &id, const QString &) {
                now->package = Transaction::packageName(id);
                Q_EMIT progress(*now);
            });
    connect(transaction, &Transaction::requireRestart, this, [restart] { *restart = true; });
    finishWith(transaction, [this, restart] { Q_EMIT installed(*restart); });
}

void PackageKitSource::cancel()
{
    if (m_transaction && m_transaction->allowCancel())
        m_transaction->cancel();
}

void PackageKitSource::finishWith(Transaction *transaction, std::function<void()> success)
{
    struct Error { Transaction::Error code = Transaction::ErrorUnknown; QString details; };
    auto error = std::make_shared<Error>();
    m_transaction = transaction;
    connect(transaction, &Transaction::errorCode, this,
            [error](Transaction::Error code, const QString &details) { *error = {code, details}; });
    connect(transaction, &Transaction::finished, this,
            [this, error, success = std::move(success)](Transaction::Exit status, uint) {
                m_transaction = nullptr;
                if (status == Transaction::ExitSuccess)
                    success();
                else if (status == Transaction::ExitCancelled
                         || error->code == Transaction::ErrorTransactionCancelled
                         || error->code == Transaction::ErrorNotAuthorized) // password dialog closed
                    Q_EMIT cancelled();
                else
                    Q_EMIT installFailed(error->details);
            });
}
