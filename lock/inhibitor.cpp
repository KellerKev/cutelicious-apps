// Keeps the screen from locking by itself while a video player or call asks for it, through
// org.freedesktop.ScreenSaver. Locking by hand and before sleep still works.

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusContext>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QHash>
#include <QProcess>

using namespace Qt::StringLiterals;

class Inhibitor : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.ScreenSaver")

public:
    explicit Inhibitor(const QString &seconds)
        : m_seconds(seconds)
    {
        m_watcher.setConnection(QDBusConnection::sessionBus());
        m_watcher.setWatchMode(QDBusServiceWatcher::WatchForUnregistration);
        // A program that crashed no longer needs the screen.
        connect(&m_watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this](const QString &client) {
            m_watcher.removeWatchedService(client);
            if (m_clients.removeIf([&](const auto &entry) { return entry.value() == client; }))
                apply();
        });
    }

public Q_SLOTS:
    uint Inhibit(const QString &, const QString &)
    {
        m_clients.insert(++m_last, message().service());
        m_watcher.addWatchedService(message().service());
        apply();
        return m_last;
    }
    void UnInhibit(uint cookie)
    {
        if (m_clients.value(cookie) == message().service() && m_clients.remove(cookie))
            apply();
    }
    bool GetActive() { return QProcess::execute(u"pidof"_s, {u"-q"_s, u"xsecurelock"_s}) == 0; }
    void SimulateUserActivity() { QProcess::startDetached(u"xset"_s, {u"s"_s, u"reset"_s}); }
    void Lock() { QProcess::startDetached(QCoreApplication::applicationDirPath() + u"/cutelicious-lock"_s, {}); }

private:
    void apply()
    {
        const auto seconds = m_clients.isEmpty() ? m_seconds : u"0"_s;
        QProcess::execute(u"xset"_s, {u"s"_s, seconds, seconds});
    }

    QString m_seconds;
    QHash<uint, QString> m_clients; // cookie, name on the bus
    uint m_last = 0;
    QDBusServiceWatcher m_watcher;
};

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    Inhibitor inhibitor(app.arguments().value(1, u"600"_s));
    auto bus = QDBusConnection::sessionBus();
    for (const auto &path : {u"/org/freedesktop/ScreenSaver"_s, u"/ScreenSaver"_s})
        bus.registerObject(path, &inhibitor, QDBusConnection::ExportAllSlots);
    if (!bus.registerService(u"org.freedesktop.ScreenSaver"_s)) {
        qWarning("Another program already keeps the screen awake for others.");
        return 1;
    }
    return app.exec();
}

#include "inhibitor.moc"
