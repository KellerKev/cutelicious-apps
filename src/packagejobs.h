#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

struct Progress
{
    enum Step { Starting, WaitingForPassword, WaitingForOthers, Downloading, Installing };

    Step step = Starting;
    int percent = -1; // of this step, -1 while unknown
    QString package;  // being worked on, may be empty
    bool canCancel = false;
};

// "starting", "password", "others", "downloading" or "installing", for QML
inline QString stepName(Progress::Step step)
{
    switch (step) {
    case Progress::Starting:
        return QStringLiteral("starting");
    case Progress::WaitingForPassword:
        return QStringLiteral("password");
    case Progress::WaitingForOthers:
        return QStringLiteral("others");
    case Progress::Downloading:
        return QStringLiteral("downloading");
    case Progress::Installing:
        return QStringLiteral("installing");
    }
    return {};
}

// Changes packages: through PackageKit, or only pretending for demos and tests.
// One job at a time.
class PackageJobs : public QObject
{
    Q_OBJECT

public:
    enum Action { Update, Install, Remove };

    using QObject::QObject;

    // Packages are PackageKit ids for Update, and plain names for Install and Remove.
    // Snaps that the user allowed to do without a sandbox end with this:
    static constexpr QLatin1StringView classicSuffix{"/classic"};

    // Tries the job without changing anything.
    // Answers with exactly one prepared(), cancelled() or failed().
    virtual void prepare(Action action, const QStringList &packages) = 0;

    // Answers with exactly one finished(), cancelled() or failed(), after any progress().
    virtual void run(Action action, const QStringList &packages) = 0;

    // Asks to stop. Ignored once packages are being changed.
    virtual void cancel() = 0;

Q_SIGNALS:
    void prepared(const QStringList &removals); // names of everything that would be removed
    void progress(const Progress &progress);
    void finished(bool restartNeeded);
    void cancelled(); // nothing was changed
    void failed(const QString &details);
};
