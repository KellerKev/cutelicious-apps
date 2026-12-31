#include "appmodel.h"
#include "appstreamcatalog.h"
#include "colorscheme.h"
#include "demo.h"
#include "packagekitjobs.h"
#include "snapjobs.h"
#include "snapstore.h"

#include <QCommandLineParser>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QTranslator>

using namespace Qt::StringLiterals;

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"cutelicious-software"_s);
    app.setApplicationVersion(u"" APP_VERSION ""_s);
    app.setDesktopFileName(u"cutelicious-software"_s);
    app.setWindowIcon(QIcon::fromTheme(u"system-software-install"_s));

    // LXQt hands its font only to widget apps, so ask for it.
    app.setFont(QFontDatabase::systemFont(QFontDatabase::GeneralFont));

    QTranslator translator;
    if (translator.load(QLocale(), u"cutelicious-software"_s, u"_"_s, u":/i18n"_s))
        app.installTranslator(&translator);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption demo(u"demo"_s, u"Show made-up apps: list, app, confirm, snap, classic or installing."_s, u"scenario"_s);
    const QCommandLineOption search(u"search"_s, u"Start with a search."_s, u"words"_s);
    const QCommandLineOption light(u"light"_s, u"Use light mode."_s);
    const QCommandLineOption dark(u"dark"_s, u"Use dark mode."_s);
    const QCommandLineOption grab(u"grab"_s, u"Save a picture of the window and quit."_s, u"file"_s);
    parser.addOptions({demo, search, light, dark, grab});
    parser.process(app);

    if (parser.isSet(dark))
        ColorScheme::setInitialMode(ColorScheme::Dark);
    else if (parser.isSet(light))
        ColorScheme::setInitialMode(ColorScheme::Light);

    const auto scenario = parser.value(demo);
    std::shared_ptr<Catalog> catalog;
    std::unique_ptr<PackageJobs> jobs, snapJobs;
    std::unique_ptr<SnapSource> snaps;
    Snapd snapd;
    if (parser.isSet(demo)) {
        catalog = std::make_shared<DemoCatalog>();
        jobs = std::make_unique<DemoJobs>(scenario == "installing"_L1);
        snaps = std::make_unique<DemoSnaps>();
        snapJobs = std::make_unique<DemoJobs>(false);
    } else {
        catalog = std::make_shared<AppStreamCatalog>();
        jobs = std::make_unique<PackageKitJobs>();
        snaps = std::make_unique<SnapStore>(&snapd);
        snapJobs = std::make_unique<SnapJobs>(&snapd);
    }
    AppModel model(catalog, jobs.get());
    model.addSnaps(snaps.get(), snapJobs.get());
    model.setQuery(parser.value(search));

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{u"apps"_s, QVariant::fromValue(&model)}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Cutelicious.Software", "Main");

    QObject::connect(&model, &AppModel::readyChanged, &app, [&] {
        if (scenario == "app"_L1 || scenario == "confirm"_L1)
            model.show(u"radio"_s);
        else if (scenario == "installing"_L1)
            model.show(u"painter"_s);
        else if (scenario == "snap"_L1 || scenario == "classic"_L1)
            model.show(u"snap:editor"_s);
        if (scenario == "confirm"_L1)
            model.remove();
        else if (scenario == "installing"_L1 || scenario == "classic"_L1)
            model.install();
        if (parser.isSet(grab)) {
            QTimer::singleShot(parser.isSet(search) ? 5000 : 1500, &app, [&] {
                auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
                const bool saved = window && window->grabWindow().save(parser.value(grab));
                QCoreApplication::exit(saved ? 0 : 1);
            });
        }
    }, Qt::QueuedConnection);
    model.load();
    return app.exec();
}
