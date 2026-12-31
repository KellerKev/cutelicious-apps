#include "demo.h"

using namespace Qt::StringLiterals;

QList<App> DemoCatalog::load()
{
    const auto app = [](const QString &name, const QString &summary, const QString &category) {
        const auto package = name.toLower();
        return App{package, name, summary, package, {}, package + u".desktop"_s, category,
                   (name + u'\n' + package + u'\n' + summary).toLower(), false};
    };
    return {app(u"Notes"_s, u"Write things down"_s, u"office"_s),
            app(u"Painter"_s, u"Draw and edit pictures"_s, u"graphics"_s),
            app(u"Radio"_s, u"Listen to stations from all over the world, with a long summary that has to be shortened"_s, u"media"_s),
            app(u"Chess"_s, u"Play against the computer"_s, u"games"_s),
            app(u"Browser"_s, u"Look at web pages and pictures"_s, u"internet"_s)};
}

AppDetails DemoCatalog::details(const QString &)
{
    return {u"<p>A small app that does one thing well.</p><ul><li>Starts quickly</li><li>Works offline</li></ul>"_s,
            u"https://example.org"_s, u"Apache-2.0"_s, u"Example Project"_s};
}

void DemoSnaps::refresh()
{
    App camera{u"snap:camera"_s, u"Camera"_s, u"Take pictures and videos"_s, u"camera"_s, {}, {}, u"media"_s,
               u"camera take pictures and videos"_s, true};
    camera.snap = true;
    auto editor = camera;
    editor.id = u"snap:editor"_s;
    editor.name = u"Editor"_s;
    editor.package = u"editor"_s;
    editor.summary = u"Write programs"_s;
    editor.category = u"development"_s;
    editor.searchText = u"editor write programs"_s;
    editor.installed = false;
    editor.classic = true;
    editor.details = {u"<p>Needs to see all files.</p>"_s, u"https://example.org"_s, u"Apache-2.0"_s, u"Example Project"_s};
    Q_EMIT installed({camera, editor});
}

DemoJobs::DemoJobs(bool standStill, QObject *parent)
    : PackageJobs(parent)
    , m_standStill(standStill)
{
    m_timer.setInterval(40);
    connect(&m_timer, &QTimer::timeout, this, [this] {
        if (m_percent > 100) {
            m_timer.stop();
            Q_EMIT finished(false);
        } else {
            Q_EMIT progress({Progress::Installing, m_percent++, {}, false});
        }
    });
}

void DemoJobs::prepare(Action action, const QStringList &packages)
{
    Q_EMIT prepared(action == Remove ? packages + QStringList{packages.first() + u"-data"_s} : QStringList());
}

void DemoJobs::run(Action, const QStringList &packages)
{
    m_percent = 0;
    if (m_standStill)
        Q_EMIT progress({Progress::Downloading, 45, packages.first(), true});
    else
        m_timer.start();
}

void DemoJobs::cancel()
{
    if (!m_timer.isActive())
        Q_EMIT cancelled();
}
