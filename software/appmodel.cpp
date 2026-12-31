#include "appmodel.h"

#include <QCollator>
#include <QFile>
#include <QPointer>
#include <QProcess>
#include <QStandardPaths>
#include <QThreadPool>
#include <QUrl>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {
QString iconAddress(const App &app)
{
    return app.icon.startsWith(u'/') ? QUrl::fromLocalFile(app.icon).toString() : app.icon;
}

bool byName(const QCollator &collator, const App &a, const App &b)
{
    return collator.compare(a.name, b.name) < 0;
}

QCollator collator()
{
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    return collator;
}
}

AppModel::AppModel(std::shared_ptr<Catalog> catalog, PackageJobs *jobs, QObject *parent)
    : QAbstractListModel(parent)
    , m_catalog(std::move(catalog))
    , m_jobs(jobs)
{
    connectJobs(jobs);
    m_searchTimer.setSingleShot(true);
    m_searchTimer.setInterval(400);
    connect(&m_searchTimer, &QTimer::timeout, this, [this] { m_snaps->search(m_query.simplified()); });
}

void AppModel::connectJobs(PackageJobs *jobs)
{
    connect(jobs, &PackageJobs::prepared, this, [this](const QStringList &removals) {
        m_removals = removals;
        // Removing always asks. Installing only if something else has to go,
        // or if the app would run without the usual sandbox of snaps.
        if (m_action == PackageJobs::Remove || !removals.isEmpty() || fullAccess())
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

void AppModel::addSnaps(SnapSource *source, PackageJobs *jobs)
{
    m_snaps = source;
    m_snapJobs = jobs;
    connectJobs(jobs);
    connect(source, &SnapSource::installed, this, [this](const QList<App> &snaps) {
        if (std::ranges::equal(snaps, m_installedSnaps, {}, &App::id, &App::id))
            return; // nothing new, so leave the list where the user scrolled it
        m_installedSnaps = snaps;
        mergeSnaps();
    });
    connect(source, &SnapSource::found, this, [this](const QString &query, const QList<App> &snaps) {
        if (query != m_query.simplified())
            return; // typed on since
        m_searching = false;
        m_foundSnaps = snaps;
        mergeSnaps();
    });
}

// Puts the snaps we know of between the other apps.
void AppModel::mergeSnaps()
{
    if (!m_ready)
        return; // load() calls this
    const auto open = m_open >= 0 ? m_apps.at(m_open) : App();
    auto snaps = m_installedSnaps;
    const auto add = [&](App app) {
        if (std::ranges::find(snaps, app.id, &App::id) != snaps.end())
            return;
        app.installed = false;
        snaps.append(std::move(app));
    };
    for (const auto &app : std::as_const(m_foundSnaps))
        add(app);
    if (open.snap)
        add(open); // stays open, whatever is searched or removed

    const auto order = collator();
    const auto less = [&](const App &a, const App &b) { return byName(order, a, b); };
    std::ranges::stable_sort(snaps, less);
    beginResetModel();
    m_shown.clear();
    m_apps.removeIf([](const App &app) { return app.snap; });
    const auto others = m_apps.size();
    m_apps.append(snaps);
    std::ranges::inplace_merge(m_apps, m_apps.begin() + others, less);
    endResetModel();
    if (m_open >= 0)
        m_open = int(std::ranges::find(m_apps, open.id, &App::id) - m_apps.begin());
    filter();
    refreshApp();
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
        return iconAddress(app);
    case InstalledRole:
        return app.installed;
    case SnapRole:
        return app.snap;
    }
    return {};
}

QHash<int, QByteArray> AppModel::roleNames() const
{
    return {{IdRole, "appId"}, {NameRole, "name"}, {SummaryRole, "summary"},
            {IconRole, "iconSource"}, {InstalledRole, "installed"}, {SnapRole, "snap"}};
}

void AppModel::load()
{
    if (m_loading)
        return;
    m_loading = true;
    if (m_snaps)
        m_snaps->refresh();
    QPointer<AppModel> self(this);
    QThreadPool::globalInstance()->start([self, this, catalog = m_catalog] {
        auto apps = catalog->load();
        const auto installed = catalog->installedPackages();
        const auto order = collator();
        std::ranges::sort(apps, [&](const App &a, const App &b) { return byName(order, a, b); });
        for (auto &app : apps)
            app.installed = installed.contains(app.package);
        // The destructor waits for this thread, so "this" is still there.
        QMetaObject::invokeMethod(this, [self, apps = std::move(apps)] {
            self->m_apps = apps;
            self->m_ready = true;
            self->mergeSnaps();
            Q_EMIT self->readyChanged();
        }, Qt::QueuedConnection);
    });
}

void AppModel::setQuery(const QString &query)
{
    if (m_query == query)
        return;
    m_query = query;
    m_searching = m_snaps && query.simplified().size() > 1;
    if (m_searching)
        m_searchTimer.start();
    else
        m_searchTimer.stop();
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
        // Best first: it is the name, starts it, is in it, or only in the rest.
        const auto at = phrase.isEmpty() ? 0 : app.name.indexOf(phrase, 0, Qt::CaseInsensitive);
        const bool same = app.package == phrase || (at == 0 && app.name.size() == phrase.size());
        found.append({same ? 0 : at == 0 ? 1 : at > 0 ? 2 : 3, row});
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
    for (auto &app : m_apps) {
        if (!app.snap)
            app.installed = installed.contains(app.package);
    }
    if (m_snaps)
        m_snaps->refresh(); // answers later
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
        const auto details = app.snap ? app.details : m_catalog->details(app.id);
        const QUrl homepage(details.homepage);
        const bool web = homepage.scheme() == "https"_L1 || homepage.scheme() == "http"_L1;
        m_app = {{u"id"_s, app.id}, {u"name"_s, app.name}, {u"summary"_s, app.summary},
                 {u"icon"_s, iconAddress(app)}, {u"snap"_s, app.snap},
                 {u"classic"_s, app.classic}, {u"verified"_s, app.verified},
                 {u"package"_s, app.package}, {u"installed"_s, app.installed},
                 {u"canOpen"_s, app.installed && !launcherPath().isEmpty()},
                 {u"description"_s, details.description}, {u"homepage"_s, web ? details.homepage : QString()},
                 {u"license"_s, details.license}, {u"developer"_s, details.developer}};
    }
    Q_EMIT appChanged();
}

QString AppModel::launcherPath() const
{
    const auto &app = m_apps.at(m_open);
    if (app.launcher.isEmpty())
        return {};
    // Desktops that do not know snaps leave their folder out of the search path.
    const auto snap = u"/var/lib/snapd/desktop/applications/"_s + app.launcher;
    if (app.snap && QFile::exists(snap))
        return snap;
    return QStandardPaths::locate(QStandardPaths::ApplicationsLocation, app.launcher);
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
    jobs()->prepare(action, jobPackages());
}

QStringList AppModel::jobPackages() const
{
    return {fullAccess() ? m_jobApp.package + PackageJobs::classicSuffix : m_jobApp.package};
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
    jobs()->run(m_action, jobPackages());
}

void AppModel::cancel()
{
    if (m_job == "confirm"_L1)
        setJob({});
    else if (m_job == "preparing"_L1 || m_job == "working"_L1)
        jobs()->cancel();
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
