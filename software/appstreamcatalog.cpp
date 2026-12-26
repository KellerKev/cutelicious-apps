#include "appstreamcatalog.h"

#include <AppStreamQt/component-box.h>
#include <AppStreamQt/developer.h>
#include <AppStreamQt/icon.h>
#include <AppStreamQt/launchable.h>
#include <AppStreamQt/pool.h>

#include <QProcess>
#include <QUrl>

#include <malloc.h>

using namespace Qt::StringLiterals;

QString categoryOf(const QStringList &freedesktop)
{
    // The order decides for apps that are in several.
    static const QList<QPair<QString, QStringList>> groups{
        {u"games"_s, {u"Game"_s}},
        {u"development"_s, {u"Development"_s}},
        {u"education"_s, {u"Education"_s, u"Science"_s}},
        {u"graphics"_s, {u"Graphics"_s}},
        {u"media"_s, {u"AudioVideo"_s, u"Audio"_s, u"Video"_s}},
        {u"internet"_s, {u"Network"_s}},
        {u"office"_s, {u"Office"_s}},
        {u"system"_s, {u"System"_s, u"Settings"_s}},
    };
    for (const auto &[name, members] : groups) {
        for (const auto &member : members) {
            if (freedesktop.contains(member))
                return name;
        }
    }
    return u"utilities"_s;
}

AppStreamCatalog::AppStreamCatalog() = default;
AppStreamCatalog::~AppStreamCatalog() = default;

QList<App> AppStreamCatalog::load()
{
    m_pool = std::make_unique<AppStream::Pool>();
    m_pool->setFlags(AppStream::Pool::FlagLoadOsCatalog);
    if (!m_pool->load())
        return {};

    QList<App> apps;
    {
        const auto components = m_pool->componentsByKind(AppStream::Component::KindDesktopApp);
        apps.reserve(components.size());
        for (const auto &component : components) {
            const auto packages = component.packageNames();
            if (packages.isEmpty())
                continue;
            App app;
            app.id = component.id();
            app.name = component.name();
            app.summary = component.summary();
            app.package = packages.first();
            app.icon = component.icon(QSize(64, 64)).url().toLocalFile();
            const auto launchers = component.launchable(AppStream::Launchable::KindDesktopId).entries();
            app.launcher = !launchers.isEmpty() ? launchers.first()
                         : app.id.endsWith(".desktop"_L1) ? app.id : app.id + u".desktop"_s;
            app.category = categoryOf(component.categories());
            app.searchText = QStringList{app.name, app.package, app.summary, component.searchTokens().join(u' ')}
                                 .join(u'\n').toLower();
            apps.append(std::move(app));
        }
    }
    malloc_trim(0); // the components were large, and only our few texts stay
    return apps;
}

AppDetails AppStreamCatalog::details(const QString &id)
{
    if (!m_pool)
        return {};
    const auto component = m_pool->componentsById(id).indexSafe(0);
    if (!component)
        return {};
    return {component->description(), component->url(AppStream::Component::UrlKindHomepage).toString(),
            component->projectLicense(), component->developer().name()};
}

QSet<QString> AppStreamCatalog::installedPackages()
{
    // Much quicker than asking PackageKit for all packages.
    QProcess dpkg;
    dpkg.start(u"dpkg-query"_s, {u"--show"_s, u"--showformat=${db:Status-Status} ${Package}\\n"_s});
    dpkg.waitForFinished(10'000);
    QSet<QString> packages;
    const auto lines = QString::fromUtf8(dpkg.readAllStandardOutput()).split(u'\n');
    for (const auto &line : lines) {
        if (line.startsWith("installed "_L1))
            packages.insert(line.sliced(10));
    }
    return packages;
}
