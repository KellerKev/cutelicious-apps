#include "colorscheme.h"
#include "demosource.h"
#include "packagekitsource.h"
#include "updatemodel.h"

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
    app.setApplicationName(u"cutelicious-updater"_s);
    app.setApplicationVersion(u"" APP_VERSION ""_s);
    app.setDesktopFileName(u"cutelicious-updater"_s);
    app.setWindowIcon(QIcon::fromTheme(u"system-software-update"_s));

    // LXQt hands its font only to widget apps, so ask for it.
    app.setFont(QFontDatabase::systemFont(QFontDatabase::GeneralFont));

    QTranslator translator;
    if (translator.load(QLocale(), u"cutelicious-updater"_s, u"_"_s, u":/i18n"_s))
        app.installTranslator(&translator);

    QCommandLineParser parser;
    parser.addHelpOption();
    parser.addVersionOption();
    const QCommandLineOption demo(u"demo"_s, u"Show made-up data: updates, none, error, busy, "
                                             "confirm, installing, installed or installerror."_s, u"scenario"_s);
    const QCommandLineOption light(u"light"_s, u"Use light mode."_s);
    const QCommandLineOption dark(u"dark"_s, u"Use dark mode."_s);
    const QCommandLineOption grab(u"grab"_s, u"Save a picture of the window and quit."_s, u"file"_s);
    parser.addOptions({demo, light, dark, grab});
    parser.process(app);

    if (parser.isSet(dark))
        ColorScheme::setInitialMode(ColorScheme::Dark);
    else if (parser.isSet(light))
        ColorScheme::setInitialMode(ColorScheme::Light);

    std::unique_ptr<UpdateSource> source;
    if (parser.isSet(demo))
        source = std::make_unique<DemoSource>(parser.value(demo));
    else
        source = std::make_unique<PackageKitSource>();
    UpdateModel model(source.get());

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{u"updates"_s, QVariant::fromValue(&model)}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Cutelicious.Updater", "Main");
    if (DemoSource::startsInstalling(parser.value(demo)))
        QObject::connect(&model, &QAbstractItemModel::modelReset, &model, &UpdateModel::install, Qt::QueuedConnection);
    model.check(false);

    if (parser.isSet(grab)) {
        const auto save = [&] {
            auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().value(0));
            const bool saved = window && window->grabWindow().save(parser.value(grab));
            QCoreApplication::exit(saved ? 0 : 1);
        };
        // Real data takes a while; the extra time is for the download sizes.
        if (parser.isSet(demo))
            QTimer::singleShot(1500, &app, save);
        else
            QObject::connect(&model, &UpdateModel::changed, &app,
                             [&app, save] { QTimer::singleShot(2000, &app, save); }, Qt::SingleShotConnection);
        QTimer::singleShot(60'000, &app, [] { QCoreApplication::exit(1); });
    }
    return app.exec();
}
