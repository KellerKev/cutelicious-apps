#include "packagekitjobs.h"

#include <PackageKit/Daemon>
#include <PackageKit/Transaction>

#include <QLocale>

#include <memory>

using PackageKit::Daemon;
using PackageKit::Transaction;
using namespace Qt::StringLiterals;

namespace {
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

PackageKitJobs::PackageKitJobs(QObject *parent)
    : PackageJobs(parent)
{
    // Interactive lets the desktop show its password dialog when one is needed.
    Daemon::setHints(QStringList{u"interactive=true"_s, u"locale=%1.UTF-8"_s.arg(QLocale::system().name())});
}

void PackageKitJobs::prepare(Action action, const QStringList &packages)
{
    withIds(action, packages, [this, action](const QStringList &ids) { simulate(action, ids); });
}

void PackageKitJobs::run(Action action, const QStringList &packages)
{
    withIds(action, packages, [this, action](const QStringList &ids) { change(action, ids); });
}

void PackageKitJobs::withIds(Action action, const QStringList &packages,
                             std::function<void(const QStringList &)> next)
{
    if (action == Update) {
        next(packages);
        return;
    }
    // Asked for again each time: the ids contain the version, which may have changed.
    auto ids = std::make_shared<QStringList>();
    auto *transaction = Daemon::resolve(
        packages, action == Install ? Transaction::FilterNotInstalled | Transaction::FilterArch | Transaction::FilterNewest
                                    : Transaction::Filters(Transaction::FilterInstalled));
    connect(transaction, &Transaction::package, this,
            [ids](Transaction::Info, const QString &id, const QString &) { ids->append(id); });
    finishWith(transaction, [this, ids, packages, next = std::move(next)] {
        if (ids->isEmpty())
            Q_EMIT failed(u"Package not found: %1"_s.arg(packages.join(u", "_s)));
        else
            next(*ids);
    });
}

Transaction *PackageKitJobs::start(Action action, const QStringList &ids, QFlags<Transaction::TransactionFlag> flags)
{
    switch (action) {
    case Install:
        return Daemon::installPackages(ids, flags);
    case Remove:
        // With what depends on it: simulate() lists that, so the app can ask first.
        return Daemon::removePackages(ids, true, false, flags);
    case Update:
        break;
    }
    return Daemon::updatePackages(ids, flags);
}

void PackageKitJobs::simulate(Action action, const QStringList &ids)
{
    auto removals = std::make_shared<QStringList>();
    auto *transaction = start(action, ids, Transaction::TransactionFlagOnlyTrusted | Transaction::TransactionFlagSimulate);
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

void PackageKitJobs::change(Action action, const QStringList &ids)
{
    auto now = std::make_shared<Progress>();
    auto stale = std::make_shared<uint>(101); // the last step's percentage, which can arrive late
    auto restart = std::make_shared<bool>(false);
    auto *transaction = start(action, ids, Transaction::TransactionFlagOnlyTrusted);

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
    finishWith(transaction, [this, restart] { Q_EMIT finished(*restart); });
}

void PackageKitJobs::cancel()
{
    if (m_transaction && m_transaction->allowCancel())
        m_transaction->cancel();
}

void PackageKitJobs::finishWith(Transaction *transaction, std::function<void()> success)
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
                    Q_EMIT failed(error->details);
            });
}
