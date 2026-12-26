#pragma once

#include <QList>
#include <QSet>
#include <QString>
#include <QStringList>

struct App
{
    QString id;
    QString name;
    QString summary;
    QString package;
    QString icon;       // file, may be empty
    QString launcher;   // desktop file name
    QString category;   // see categoryOf()
    QString searchText; // lower case
    bool installed = false;
};

struct AppDetails
{
    QString description; // simple HTML
    QString homepage;
    QString license;
    QString developer;
};

// Which apps exist: from AppStream, or made up for demos and tests.
class Catalog
{
public:
    virtual ~Catalog() = default;
    virtual QList<App> load() = 0; // called on another thread, before anything else
    virtual AppDetails details(const QString &id) = 0;
    virtual QSet<QString> installedPackages() = 0;
};

// The first matching group of our sidebar for freedesktop.org categories.
QString categoryOf(const QStringList &freedesktop);
