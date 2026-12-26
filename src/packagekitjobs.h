#pragma once

#include "packagejobs.h"

#include <PackageKit/Transaction>

#include <QPointer>

#include <functional>

// The PackageKit service does everything that needs root and asks for a password where
// the system wants one. This app never runs as root.
class PackageKitJobs : public PackageJobs
{
    Q_OBJECT

public:
    explicit PackageKitJobs(QObject *parent = nullptr);
    void prepare(Action action, const QStringList &packages) override;
    void run(Action action, const QStringList &packages) override;
    void cancel() override;

private:
    void withIds(Action action, const QStringList &packages, std::function<void(const QStringList &)> next);
    void simulate(Action action, const QStringList &ids);
    void change(Action action, const QStringList &ids);
    PackageKit::Transaction *start(Action action, const QStringList &ids,
                                   QFlags<PackageKit::Transaction::TransactionFlag> flags);
    void finishWith(PackageKit::Transaction *transaction, std::function<void()> success);

    QPointer<PackageKit::Transaction> m_transaction; // the one cancel() stops
};
