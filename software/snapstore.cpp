#include "snapstore.h"

#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QJsonArray>
#include <QUrl>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace {
// The main section of a desktop file, without the translations.
QHash<QString, QString> readLauncher(const QString &path)
{
    QHash<QString, QString> values;
    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly))
        return values;
    bool main = false;
    while (!file.atEnd()) {
        const auto line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.startsWith(u'[')) {
            if (main)
                break;
            main = line == "[Desktop Entry]"_L1;
        } else if (const auto at = line.indexOf(u'='); main && at > 0) {
            values.insert(line.first(at).trimmed(), line.sliced(at + 1).trimmed());
        }
    }
    return values;
}

// Snap descriptions are plain text.
QString toHtml(const QString &text)
{
    QString html;
    const auto paragraphs = text.split(u"\n\n"_s, Qt::SkipEmptyParts);
    for (const auto &paragraph : paragraphs)
        html += u"<p>"_s + paragraph.trimmed().toHtmlEscaped().replace(u'\n', u"<br>"_s) + u"</p>"_s;
    return html;
}

QString categoryOfSnap(const QJsonArray &categories)
{
    static const QHash<QString, QString> groups{
        {u"games"_s, u"games"_s}, {u"development"_s, u"development"_s}, {u"devices-and-iot"_s, u"development"_s},
        {u"education"_s, u"education"_s}, {u"science"_s, u"education"_s}, {u"books-and-reference"_s, u"education"_s},
        {u"art-and-design"_s, u"graphics"_s}, {u"photo-and-video"_s, u"media"_s},
        {u"music-and-audio"_s, u"media"_s}, {u"entertainment"_s, u"media"_s},
        {u"social"_s, u"internet"_s}, {u"news-and-weather"_s, u"internet"_s},
        {u"productivity"_s, u"office"_s}, {u"finance"_s, u"office"_s},
        {u"server-and-cloud"_s, u"system"_s}, {u"security"_s, u"system"_s},
    };
    for (const auto &category : categories) {
        if (const auto group = groups.value(category["name"_L1].toString()); !group.isEmpty())
            return group;
    }
    return u"utilities"_s;
}

App toApp(const QJsonObject &snap)
{
    App app;
    app.snap = true;
    app.package = snap["name"_L1].toString();
    app.id = u"snap:"_s + app.package;
    app.name = snap["title"_L1].toString(app.package);
    if (app.name == app.package && !app.name.isEmpty())
        app.name[0] = app.name[0].toUpper(); // no real title was given
    app.summary = snap["summary"_L1].toString();
    if (const auto icon = snap["icon"_L1].toString(); icon.startsWith("https://"_L1))
        app.icon = icon;
    app.category = categoryOfSnap(snap["categories"_L1].toArray());
    app.classic = snap["confinement"_L1].toString() == "classic"_L1;

    const auto publisher = snap["publisher"_L1].toObject();
    const auto license = snap["license"_L1].toString();
    const auto description = snap["description"_L1].toString();
    app.details = {toHtml(description), snap["website"_L1].toString(),
                   license == "unset"_L1 ? QString() : license, publisher["display-name"_L1].toString()};
    const auto validation = publisher["validation"_L1].toString();
    app.verified = validation == "verified"_L1 || validation == "starred"_L1;
    app.searchText = QStringList{app.name, app.package, app.summary, app.details.developer, description}
                         .join(u'\n').toLower();
    return app;
}

// Leaves out snaps that only serve others, such as shared libraries.
bool isForPeople(const QJsonObject &snap)
{
    const auto programs = snap["apps"_L1].toArray();
    return snap["type"_L1].toString() == "app"_L1
        && std::ranges::any_of(programs, [](const QJsonValue &program) {
               return !program["daemon"_L1].isString() || program["desktop-file"_L1].isString();
           });
}

void addLauncher(App &app, const QJsonArray &programs)
{
    QString path;
    for (const auto &program : programs) {
        const auto file = program["desktop-file"_L1].toString();
        if (file.isEmpty())
            continue;
        if (path.isEmpty())
            path = file;
        if (program["name"_L1].toString() == app.package) {
            path = file;
            break;
        }
    }
    const auto launcher = readLauncher(path);
    if (launcher.isEmpty())
        return;
    app.launcher = QFileInfo(path).fileName();
    app.name = launcher.value(u"Name"_s, app.name);
    app.searchText += u'\n' + app.name.toLower();
    app.category = categoryOf(launcher.value(u"Categories"_s).split(u';', Qt::SkipEmptyParts));
    if (const auto icon = launcher.value(u"Icon"_s); icon.startsWith(u'/'))
        app.icon = icon;
}
}

SnapStore::SnapStore(Snapd *snapd, QObject *parent)
    : SnapSource(parent)
    , m_snapd(snapd)
{
}

void SnapStore::refresh()
{
    m_snapd->get(u"/v2/snaps"_s, [this](const Snapd::Reply &reply) {
        if (!reply.ok)
            return; // keep what we know
        QList<App> apps;
        const auto snaps = reply.result.toArray();
        for (const auto &value : snaps) {
            const auto snap = value.toObject();
            if (!isForPeople(snap))
                continue;
            auto app = toApp(snap);
            app.installed = true;
            addLauncher(app, snap["apps"_L1].toArray());
            apps.append(std::move(app));
        }
        Q_EMIT installed(apps);
    });
}

void SnapStore::search(const QString &query)
{
    const auto path = u"/v2/find?q="_s + QString::fromLatin1(QUrl::toPercentEncoding(query));
    m_snapd->get(path, [this, query](const Snapd::Reply &reply) {
        QList<App> apps; // stays empty without a connection
        const auto snaps = reply.ok ? reply.result.toArray() : QJsonArray();
        for (const auto &snap : snaps) {
            if (snap["type"_L1].toString() == "app"_L1)
                apps.append(toApp(snap.toObject()));
        }
        Q_EMIT found(query, apps);
    });
}
