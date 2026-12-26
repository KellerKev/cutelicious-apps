#pragma once

#include "packagekitjobs.h"
#include "updatesource.h"

// Reads and installs updates through the PackageKit service.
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

    PackageKitJobs m_jobs;
};
