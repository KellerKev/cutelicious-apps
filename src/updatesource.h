#pragma once

#include <QHash>
#include <QList>
#include <QObject>
#include <QString>

struct Update
{
    enum Kind { Security, Other, HeldBack }; // also the order in the list

    QString id;
    QString name;
    QString version;
    QString summary;
    Kind kind = Other;
    qint64 size = 0; // bytes, 0 while unknown
};

struct Progress
{
    enum Step { Starting, WaitingForPassword, WaitingForOthers, Downloading, Installing };

    Step step = Starting;
    int percent = -1; // of this step, -1 while unknown
    QString package;  // being worked on, may be empty
    bool canCancel = false;
};

// Where updates come from: PackageKit, or made-up data for demos and tests.
class UpdateSource : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // Answers with exactly one found() or failed(); sizes() may follow found().
    // With refresh, the package lists are downloaded again first.
    virtual void check(bool refresh) = 0;

    // Tries the installation without changing anything.
    // Answers with exactly one prepared(), cancelled() or installFailed().
    virtual void prepare(const QStringList &ids) = 0;

    // Answers with exactly one installed(), cancelled() or installFailed(), after any progress().
    virtual void install(const QStringList &ids) = 0;

    // Asks to stop prepare() or install(). Ignored once packages are being installed.
    virtual void cancel() = 0;

Q_SIGNALS:
    void found(const QList<Update> &updates);
    void sizes(const QHash<QString, qint64> &bytesById);
    void failed(const QString &details);

    void prepared(const QStringList &removals); // names of software that would be removed
    void progress(const Progress &progress);
    void installed(bool restartNeeded);
    void cancelled(); // nothing was installed
    void installFailed(const QString &details);
};
