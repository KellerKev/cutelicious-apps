#pragma once

#include "catalog.h"
#include "packagejobs.h"

#include <QTimer>

class DemoCatalog : public Catalog
{
public:
    QList<App> load() override;
    AppDetails details(const QString &id) override;
    QSet<QString> installedPackages() override { return {QStringLiteral("notes"), QStringLiteral("radio")}; }
};

// Only pretends. Stands still at "installing" if asked to, for pictures.
class DemoJobs : public PackageJobs
{
    Q_OBJECT

public:
    explicit DemoJobs(bool standStill, QObject *parent = nullptr);
    void prepare(Action action, const QStringList &packages) override;
    void run(Action action, const QStringList &packages) override;
    void cancel() override;

private:
    bool m_standStill;
    int m_percent = 0;
    QTimer m_timer;
};
