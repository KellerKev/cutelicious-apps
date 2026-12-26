#include "appmodel.h"

#include <QCollator>
#include <QPointer>
#include <QProcess>
#include <QStandardPaths>
#include <QThreadPool>
#include <QUrl>

#include <algorithm>

using namespace Qt::StringLiterals;

AppModel::AppModel(std::shared_ptr<Catalog> catalog, PackageJobs *jobs, QObject *parent)
    : QAbstractListModel(parent)
    , m_catalog(std::move(catalog))
    , m_jobs(jobs)
{
    connect(jobs, &PackageJobs::prepared, this, [this](const QStringList &removals) {
        m_removals = removals;
        // Removing always asks. Installing only if something else has to go.
        if (m_action == PackageJobs::Remove || !removals.isEmpty())
            setJob(u"confirm"_s);
        else
            work();
    });
    connect(jobs, &PackageJobs::progress, this, &AppModel::setProgress);
    connect(jobs, &PackageJobs::finished, this, [this](bool restartNeeded) {
        m_restartNeeded = restartNeeded;
        readInstalled();
        setJob(u"done"_s);
    });
    connect(jobs, &PackageJobs::cancelled, this, [this] { setJob({}); });
    connect(jobs, &PackageJobs::failed, this, [this](const QString &details) {
        m_error = details;
        readInstalled(); // it may have got halfway
        setJob(u"failed"_s);
    });
}

AppModel::~AppModel()
{
    QThreadPool::globalInstance()->waitForDone();
}

int AppModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : int(m_shown.size());
}

QVariant AppModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid))
        return {};
    const auto &app = m_apps.at(m_shown.at(index.row()));
    switch (role) {
    case IdRole:
        return app.id;
    case NameRole:
        return app.name;
    case SummaryRole:
        return app.summary;
    case IconRole:
        return app.icon.isEmpty() ? QString() : QUrl::fromLocalFile(app.icon).toString();
    case InstalledRole:
        return app.installed;
    }
    return {};
}

QHash<int, QByteArray> AppModel::roleNames() const
{
    return {{IdRole, "appId"}, {NameRole, "name"}, {SummaryRole, "summary"},
            {IconRole, "iconSource"}, {InstalledRole, "installed"}};
}

void AppModel::load()
{
    if (m_loading)
        return;
    m_loading = true;
    QPointer<AppModel> self(this);
    QThreadPool::globalInstance()->start([self, this, catalog = m_catalog] {
        auto apps = catalog->load();
        const auto installed = catalog->installedPackages();
        QCollator collator;
        collator.setCaseSensitivity(Qt::CaseInsensitive);
        std::ranges::sort(apps, [&](const App &a, const App &b) { return collator.compare(a.name, b.name) < 0; });
        for (auto &app : apps)
            app.installed = installed.contains(app.package);
        // The destructor waits for this thread, so "this" is still there.
        QMetaObject::invokeMethod(this, [self, apps = std::move(apps)] {
            self->m_apps = apps;
            self->m_ready = true;
            Q_EMIT self->readyChanged();
            self->filter();
        }, Qt::QueuedConnection);
    });
}

void AppModel::setQuery(const QString &query)
{
    if (m_query == query)
        return;
    m_query = query;
    filter();
}

void AppModel::setCategory(const QString &category)
{
    if (m_category == category)
        return;
    m_category = category;
    filter();
}

void AppModel::filter()
{
    const auto words = m_query.toLower().split(u' ', Qt::SkipEmptyParts);
    const auto phrase = words.join(u' ');
    QList<std::pair<int, int>> found; // rank, row
    for (int row = 0; row < m_apps.size(); ++row) {
        const auto &app = m_apps.at(row);
        if (m_category == "installed"_L1 ? !app.installed : !m_category.isEmpty() && app.category != m_category)
            continue;
        if (!std::ranges::all_of(words, [&](const QString &word) { return app.searchText.contains(word); }))
            continue;
        // Best first: the name starts with it, contains it, or only the rest does.
        const auto at = phrase.isEmpty() ? 0 : app.name.indexOf(phrase, 0, Qt::CaseInsensitive);
        found.append({at == 0 || app.package == phrase ? 0 : at > 0 ? 1 : 2, row});
    }
    std::ranges::stable_sort(found, {}, &std::pair<int, int>::first);
    beginResetModel();
    m_shown.clear();
    for (const auto &[rank, row] : std::as_const(found))
        m_shown.append(row);
    endResetModel();
    Q_EMIT filterChanged();
}

void AppModel::readInstalled()
{
    const auto installed = m_catalog->installedPackages();
    for (auto &app : m_apps)
        app.installed = installed.contains(app.package);
    if (m_category == "installed"_L1)
        filter();
    else if (!m_shown.isEmpty())
        Q_EMIT dataChanged(index(0), index(int(m_shown.size()) - 1), {InstalledRole});
    refreshApp();
}

void AppModel::show(const QString &id)
{
    const auto it = std::ranges::find(m_apps, id, &App::id);
    if (it == m_apps.end())
        return;
    m_open = int(it - m_apps.begin());
    refreshApp();
}

void AppModel::close()
{
    m_open = -1;
    refreshApp();
}

void AppModel::refreshApp()
{
    m_app.clear();
    if (m_open >= 0) {
        const auto &app = m_apps.at(m_open);
        const auto details = m_catalog->details(app.id);
        const QUrl homepage(details.homepage);
        const bool web = homepage.scheme() == "https"_L1 || homepage.scheme() == "http"_L1;
        m_app = {{u"id"_s, app.id}, {u"name"_s, app.name}, {u"summary"_s, app.summary},
                 {u"icon"_s, app.icon.isEmpty() ? QString() : QUrl::fromLocalFile(app.icon).toString()},
                 {u"package"_s, app.package}, {u"installed"_s, app.installed},
                 {u"canOpen"_s, app.installed && !launcherPath().isEmpty()},
                 {u"description"_s, details.description}, {u"homepage"_s, web ? details.homepage : QString()},
                 {u"license"_s, details.license}, {u"developer"_s, details.developer}};
    }
    Q_EMIT appChanged();
}

QString AppModel::launcherPath() const
{
    return QStandardPaths::locate(QStandardPaths::ApplicationsLocation, m_apps.at(m_open).launcher);
}

bool AppModel::launch()
{
    if (m_open < 0)
        return false;
    const auto path = launcherPath();
    return !path.isEmpty() && QProcess::startDetached(u"gio"_s, {u"launch"_s, path});
}

void AppModel::install()
{
    begin(PackageJobs::Install);
}

void AppModel::remove()
{
    begin(PackageJobs::Remove);
}

void AppModel::begin(PackageJobs::Action action)
{
    const bool busy = !m_job.isEmpty() && m_job != "done"_L1 && m_job != "failed"_L1;
    if (busy || m_open < 0 || m_apps.at(m_open).installed != (action == PackageJobs::Remove))
        return;
    m_action = action;
    m_jobApp = m_apps.at(m_open);
    m_removals.clear();
    m_error.clear();
    m_restartNeeded = false;
    setProgress({});
    setJob(u"preparing"_s);
    m_jobs->prepare(action, {m_jobApp.package});
}

void AppModel::confirm()
{
    if (m_job == "confirm"_L1)
        work();
}

void AppModel::work()
{
    setProgress({});
    setJob(u"working"_s);
    m_jobs->run(m_action, {m_jobApp.package});
}

void AppModel::cancel()
{
    if (m_job == "confirm"_L1)
        setJob({});
    else if (m_job == "preparing"_L1 || m_job == "working"_L1)
        m_jobs->cancel();
}

void AppModel::dismiss()
{
    if (m_job == "done"_L1 || m_job == "failed"_L1)
        setJob({});
}

void AppModel::setJob(const QString &job)
{
    m_job = job;
    Q_EMIT jobChanged();
}

void AppModel::setProgress(const Progress &progress)
{
    m_progress = progress;
    Q_EMIT progressChanged();
}
