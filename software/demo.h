#pragma once

#include "catalog.h"
#include "packagejobs.h"
#include "snapsource.h"

#include <QTimer>

class DemoCatalog : public Catalog
{
public:
    QList<App> load() override;
    AppDetails details(const QString &id) override;
    QSet<QString> installedPackages() override { return {QStringLiteral("notes"), QStringLiteral("radio")}; }
};

class DemoSnaps : public SnapSource
{
    Q_OBJECT

public:
    using SnapSource::SnapSource;
    void refresh() override;
    void search(const QString &query) override { Q_EMIT found(query, {}); }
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
