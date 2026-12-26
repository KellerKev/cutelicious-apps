#pragma once

#include "updatesource.h"

#include <QPointer>

#include <functional>

namespace PackageKit {
class Transaction;
}

// Reads and installs updates through the PackageKit service, which does everything that
// needs root and asks for a password where the system wants one. This app never runs as root.
class PackageKitSource : public UpdateSource
{
    Q_OBJECT

public:
    explicit PackageKitSource(QObject *parent = nullptr);
    void check(bool refresh) override;
    void prepare(const QStringList &ids) override;
    void install(const QStringList &ids) override;
    void cancel() override;

private:
    void list();
    void readSizes(const QList<Update> &updates);
    void finishWith(PackageKit::Transaction *transaction, std::function<void()> success);

    QPointer<PackageKit::Transaction> m_transaction; // the one cancel() stops
};
