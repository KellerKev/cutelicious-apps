#pragma once

#include "catalog.h"
#include "packagejobs.h"
#include "snapsource.h"

#include <QAbstractListModel>
#include <QTimer>
#include <QVariantMap>

#include <memory>

// The list of apps, the open app, and the one job that can run.
class AppModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    Q_PROPERTY(int total READ total NOTIFY readyChanged)
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY filterChanged)
    Q_PROPERTY(QString category READ category WRITE setCategory NOTIFY filterChanged)
    Q_PROPERTY(int count READ rowCount NOTIFY filterChanged)
    Q_PROPERTY(bool searching READ searching NOTIFY filterChanged)
    Q_PROPERTY(QVariantMap app READ app NOTIFY appChanged)
    Q_PROPERTY(QString job READ job NOTIFY jobChanged)
    Q_PROPERTY(QString jobAction READ jobAction NOTIFY jobChanged)
    Q_PROPERTY(QString jobName READ jobName NOTIFY jobChanged)
    Q_PROPERTY(QStringList removals READ removals NOTIFY jobChanged)
    Q_PROPERTY(bool fullAccess READ fullAccess NOTIFY jobChanged)
    Q_PROPERTY(QString error READ error NOTIFY jobChanged)
    Q_PROPERTY(bool restartNeeded READ restartNeeded NOTIFY jobChanged)
    Q_PROPERTY(QString step READ step NOTIFY progressChanged)
    Q_PROPERTY(int percent READ percent NOTIFY progressChanged)
    Q_PROPERTY(bool canCancel READ canCancel NOTIFY progressChanged)

public:
    enum Role { IdRole = Qt::UserRole + 1, NameRole, SummaryRole, IconRole, InstalledRole, SnapRole };

    AppModel(std::shared_ptr<Catalog> catalog, PackageJobs *jobs, QObject *parent = nullptr);
    void addSnaps(SnapSource *source, PackageJobs *jobs); // before load()
    ~AppModel() override;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool ready() const { return m_ready; }
    int total() const { return int(m_apps.size()); }
    QString query() const { return m_query; }
    void setQuery(const QString &query);
    QString category() const { return m_category; } // "" for all, "installed", or see categoryOf()
    void setCategory(const QString &category);

    bool searching() const { return m_searching; } // the snap store has not answered yet

    // Empty when none is open, otherwise name, summary, icon, package, installed, canOpen, snap,
    // classic, verified, description, homepage, license and developer.
    QVariantMap app() const { return m_app; }

    QString job() const { return m_job; } // "", "preparing", "confirm", "working", "done" or "failed"
    QString jobAction() const { return m_action == PackageJobs::Remove ? QStringLiteral("remove") : QStringLiteral("install"); }
    QString jobName() const { return m_jobApp.name; }
    QStringList removals() const { return m_removals; }
    bool fullAccess() const { return m_action == PackageJobs::Install && m_jobApp.classic; }
    QString error() const { return m_error; }
    bool restartNeeded() const { return m_restartNeeded; }
    QString step() const { return stepName(m_progress.step); }
    int percent() const { return m_progress.percent; }
    bool canCancel() const { return m_progress.canCancel; }

    Q_INVOKABLE void load();
    Q_INVOKABLE void show(const QString &id);
    Q_INVOKABLE void close();
    Q_INVOKABLE void install(); // the open app
    Q_INVOKABLE void remove();  // the open app, asks first
    Q_INVOKABLE void confirm();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void dismiss(); // the message about a finished job
    Q_INVOKABLE bool launch();  // the open app

Q_SIGNALS:
    void readyChanged();
    void filterChanged();
    void appChanged();
    void jobChanged();
    void progressChanged();

private:
    void connectJobs(PackageJobs *jobs);
    void mergeSnaps();
    PackageJobs *jobs() const { return m_jobApp.snap ? m_snapJobs : m_jobs; }
    QStringList jobPackages() const;
    void filter();
    void readInstalled();
    void refreshApp();
    void begin(PackageJobs::Action action);
    void work();
    void setJob(const QString &job);
    void setProgress(const Progress &progress);
    QString launcherPath() const;

    std::shared_ptr<Catalog> m_catalog;
    PackageJobs *m_jobs;
    SnapSource *m_snaps = nullptr;
    PackageJobs *m_snapJobs = nullptr;
    QList<App> m_installedSnaps;
    QList<App> m_foundSnaps; // by the last search
    QTimer m_searchTimer;    // waits until the user stops typing
    bool m_searching = false;
    QList<App> m_apps;  // sorted by name
    QList<int> m_shown; // rows into m_apps
    bool m_ready = false;
    bool m_loading = false;
    QString m_query;
    QString m_category;
    int m_open = -1; // row in m_apps
    QVariantMap m_app;

    QString m_job;
    PackageJobs::Action m_action = PackageJobs::Install;
    App m_jobApp;
    QStringList m_removals;
    QString m_error;
    bool m_restartNeeded = false;
    Progress m_progress;
};
