#include "snapjobs.h"
#include "snapstore.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

// Single quotes read better here. (moc cannot read raw strings that contain much JSON.)
static QByteArray json(const char *text)
{
    return QByteArray(text).replace('\'', '"');
}

// Answers each request with the next prepared answer, and hangs up when there are none left.
class FakeSnapd : public QLocalServer
{
public:
    struct Answer { QByteArray request; int status; QByteArray body; };
    QList<Answer> answers;
    QStringList requests; // request line and body
    QByteArrayList heads;

    FakeSnapd()
    {
        connect(this, &QLocalServer::newConnection, this, [this] {
            auto *socket = nextPendingConnection();
            connect(socket, &QLocalSocket::readyRead, this, [this, socket] { read(socket); });
        });
    }

private:
    void read(QLocalSocket *socket)
    {
        auto data = socket->property("data").toByteArray() + socket->readAll();
        socket->setProperty("data", data);
        const auto end = data.indexOf("\r\n\r\n");
        if (end < 0)
            return;
        const auto head = data.first(end);
        const auto body = data.sliced(end + 4);
        const auto at = head.toLower().indexOf("content-length:");
        const int length = at < 0 ? 0 : head.sliced(at + 15).split('\r').first().trimmed().toInt();
        if (body.size() < length)
            return;
        socket->setProperty("data", QByteArray());
        const auto words = head.split('\r').first().split(' ');
        const auto request = words.value(0) + ' ' + words.value(1);
        requests.append(QString::fromUtf8(request + (body.isEmpty() ? "" : " " + body)));
        heads.append(head);
        if (answers.isEmpty()) {
            socket->abort(); // as if it had stopped
            return;
        }
        auto answer = answers.takeFirst();
        if (answer.request != request)
            answer = {{}, 500, json("{'type':'error','result':{'message':'unexpected request','kind':'test'}}")};
        socket->write("HTTP/1.1 " + QByteArray::number(answer.status) + " X\r\nContent-Type: application/json\r\nContent-Length: "
                      + QByteArray::number(answer.body.size()) + "\r\n\r\n" + answer.body);
    }
};

class TestSnaps : public QObject
{
    Q_OBJECT

    QTemporaryDir m_dir;
    std::unique_ptr<FakeSnapd> m_server;
    std::unique_ptr<Snapd> m_snapd;
    std::unique_ptr<SnapJobs> m_jobs;
    QList<Progress> m_progress;

    static QByteArray change(const char *status, const QByteArray &tasks, bool ready = false)
    {
        return json("{'type':'sync','result':{'status':'STATUS','ready':READY,'err':'it broke','tasks':[TASKS]}}")
            .replace("STATUS", status).replace("READY", ready ? "true" : "false").replace("TASKS", tasks);
    }

private Q_SLOTS:
    void init()
    {
        m_jobs.reset();
        m_snapd.reset();
        m_server = std::make_unique<FakeSnapd>();
        const auto path = m_dir.filePath(u"snapd.socket"_s);
        QLocalServer::removeServer(path);
        QVERIFY(m_server->listen(path));
        m_snapd = std::make_unique<Snapd>(nullptr, path);
        m_jobs = std::make_unique<SnapJobs>(m_snapd.get());
        m_jobs->setPollInterval(1);
        m_progress.clear();
        connect(m_jobs.get(), &PackageJobs::progress, this, [this](const Progress &p) { m_progress.append(p); });
    }

    void findsSnaps()
    {
        m_server->answers = {{"GET /v2/find?q=a%26b%20c", 200, json("{'type':'sync','result':["
                 "{'name':'spotify','title':'spotify','type':'app','confinement':'strict','summary':'Music','license':'unset',"
                 "'icon':'https://example.org/i.png','description':'One <b>\\nTwo\\n\\nThree','categories':[{'name':'music-and-audio'}],"
                 "'publisher':{'display-name':'Spotify','validation':'verified'}},"
                 "{'name':'code','title':'Code','type':'app','confinement':'classic','icon':'http://example.org/i.png',"
                 "'publisher':{'display-name':'X','validation':'unproven'}},"
                 "{'name':'core','type':'os'}]}")}};
        SnapStore store(m_snapd.get());
        QSignalSpy found(&store, &SnapSource::found);
        store.search(u"a&b c"_s);
        QVERIFY(found.wait());
        QCOMPARE(found[0][0].toString(), u"a&b c"_s);
        const auto apps = found[0][1].value<QList<App>>();
        QCOMPARE(apps.size(), 2);
        QCOMPARE(apps[0].id, u"snap:spotify"_s);
        QCOMPARE(apps[0].name, u"Spotify"_s);
        QCOMPARE(apps[0].category, u"media"_s);
        QCOMPARE(apps[0].icon, u"https://example.org/i.png"_s);
        QCOMPARE(apps[0].details.description, u"<p>One &lt;b&gt;<br>Two</p><p>Three</p>"_s);
        QCOMPARE(apps[0].details.license, QString());
        QVERIFY(apps[0].verified && !apps[0].classic && !apps[0].installed);
        QVERIFY(!apps[1].verified && apps[1].classic);
        QCOMPARE(apps[1].icon, QString()); // only over a secure connection
    }

    void answersWithoutConnection()
    {
        m_server->close();
        SnapStore store(m_snapd.get());
        QSignalSpy found(&store, &SnapSource::found);
        store.search(u"x"_s);
        QVERIFY(found.wait());
        QVERIFY(found[0][1].value<QList<App>>().isEmpty());
    }

    void listsInstalled()
    {
        const auto path = m_dir.filePath(u"firefox_firefox.desktop"_s);
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("[Desktop Entry]\nName=Firefox\nName[de]=X\nIcon=/snap/f.png\nCategories=GNOME;Network;\n[Desktop Action a]\nName=New\n");
        file.close();
        m_server->answers = {{"GET /v2/snaps", 200, json("{'type':'sync','result':["
                 "{'name':'firefox','type':'app','apps':[{'name':'geckodriver'},{'name':'firefox','desktop-file':'LAUNCHER'}]},"
                 "{'name':'hello','type':'app','apps':[{'name':'hello'}]},"
                 "{'name':'mesa','type':'app','apps':[{'name':'monitor','daemon':'simple'}]},"
                 "{'name':'gnome','type':'app'},"
                 "{'name':'core24','type':'base'}]}")}};
        m_server->answers[0].body.replace("LAUNCHER", path.toUtf8());
        SnapStore store(m_snapd.get());
        QSignalSpy installed(&store, &SnapSource::installed);
        store.refresh();
        QVERIFY(installed.wait());
        const auto apps = installed[0][0].value<QList<App>>();
        QCOMPARE(apps.size(), 2); // not what only serves other snaps
        QCOMPARE(apps[0].name, u"Firefox"_s);
        QCOMPARE(apps[0].icon, u"/snap/f.png"_s);
        QCOMPARE(apps[0].category, u"internet"_s);
        QCOMPARE(apps[0].launcher, u"firefox_firefox.desktop"_s);
        QVERIFY(apps[0].installed);
        QCOMPARE(apps[1].name, u"Hello"_s);
    }

    void installs()
    {
        m_server->answers = {
            {"POST /v2/snaps/code", 202, json("{'type':'async','change':'7','result':null}")},
            {"GET /v2/changes/7", 200, change("Doing", json("{'kind':'prerequisites','status':'Done'},"
                 "{'kind':'download-snap','status':'Doing','progress':{'done':30,'total':120}}"))},
            {"GET /v2/changes/7", 200, change("Doing", json("{'kind':'download-snap','status':'Done','progress':{'done':1,'total':1}},"
                 "{'kind':'mount-snap','status':'Doing'}"))},
            {"GET /v2/changes/7", 200, change("Done", "", true)}};
        QSignalSpy finished(m_jobs.get(), &PackageJobs::finished);
        m_jobs->run(PackageJobs::Install, {u"code/classic"_s});
        QVERIFY(finished.wait());
        QCOMPARE(m_server->requests.first(), u"POST /v2/snaps/code {\"action\":\"install\",\"classic\":true}"_s);
        QVERIFY(m_server->heads.first().toLower().contains("x-allow-interaction: true")); // the password dialog
        QCOMPARE(m_progress.size(), 3);
        QCOMPARE(m_progress[0].step, Progress::WaitingForPassword);
        QCOMPARE(m_progress[1].step, Progress::Downloading);
        QCOMPARE(m_progress[1].percent, 25);
        QVERIFY(m_progress[1].canCancel);
        QCOMPARE(m_progress[2].step, Progress::Installing);
        QCOMPARE(m_progress[2].percent, 50);
        QVERIFY(!m_progress[2].canCancel);
    }

    void removes()
    {
        m_server->answers = {{"POST /v2/snaps/hello", 202, json("{'type':'async','change':'8'}")},
                             {"GET /v2/changes/8", 200, change("Error", "", true)}};
        QSignalSpy failed(m_jobs.get(), &PackageJobs::failed);
        m_jobs->run(PackageJobs::Remove, {u"hello"_s});
        QVERIFY(failed.wait());
        QCOMPARE(failed[0][0].toString(), u"it broke"_s);
        QCOMPARE(m_server->requests.first(), u"POST /v2/snaps/hello {\"action\":\"remove\"}"_s);
    }

    void closingThePasswordDialogCancels()
    {
        m_server->answers = {{"POST /v2/snaps/hello", 403, json("{'type':'error','result':{'message':'cancelled','kind':'auth-cancelled'}}")}};
        QSignalSpy cancelled(m_jobs.get(), &PackageJobs::cancelled);
        QSignalSpy failed(m_jobs.get(), &PackageJobs::failed);
        m_jobs->run(PackageJobs::Install, {u"hello"_s});
        QVERIFY(cancelled.wait());
        QCOMPARE(failed.size(), 0);
    }

    void showsWhySnapdRefuses()
    {
        m_server->answers = {{"POST /v2/snaps/hello", 409, json("{'type':'error','result':{'message':'has changes in progress','kind':'snap-change-conflict'}}")}};
        QSignalSpy failed(m_jobs.get(), &PackageJobs::failed);
        m_jobs->run(PackageJobs::Install, {u"hello"_s});
        QVERIFY(failed.wait());
        QCOMPARE(failed[0][0].toString(), u"has changes in progress"_s);
    }

    void cancelsWhileDownloading()
    {
        const auto downloading = change("Doing", json("{'kind':'download-snap','status':'Doing','progress':{'done':1,'total':9}}"));
        m_jobs->setPollInterval(100);
        m_server->answers = {{"POST /v2/snaps/hello", 202, json("{'type':'async','change':'9'}")},
                             {"GET /v2/changes/9", 200, downloading},
                             {"POST /v2/changes/9", 200, json("{'type':'sync','result':{}}")},
                             {"GET /v2/changes/9", 200, change("Undone", "", true)}};
        QSignalSpy cancelled(m_jobs.get(), &PackageJobs::cancelled);
        m_jobs->run(PackageJobs::Install, {u"hello"_s});
        QTRY_VERIFY(!m_progress.isEmpty() && m_progress.last().canCancel);
        m_jobs->cancel();
        QVERIFY(cancelled.wait());
        QCOMPARE(m_server->requests.at(2), u"POST /v2/changes/9 {\"action\":\"abort\"}"_s);
    }

    void waitsWhileSnapdRestarts()
    {
        m_jobs->setPollInterval(20);
        m_server->answers = {{"POST /v2/snaps/hello", 202, json("{'type':'async','change':'9'}")},
                             {"GET /v2/changes/9", 200, change("Doing", "")}};
        QSignalSpy finished(m_jobs.get(), &PackageJobs::finished);
        QSignalSpy failed(m_jobs.get(), &PackageJobs::failed);
        m_jobs->run(PackageJobs::Install, {u"hello"_s});
        QTRY_COMPARE(m_progress.size(), 2);
        const auto path = m_server->fullServerName();
        m_server = std::make_unique<FakeSnapd>(); // the old one is gone
        QTest::qWait(100);
        QCOMPARE(failed.size(), 0);
        m_server->answers = {{"GET /v2/changes/9", 200, change("Done", "", true)}};
        QLocalServer::removeServer(path);
        QVERIFY(m_server->listen(path));
        QVERIFY(finished.wait());
    }
};

QTEST_GUILESS_MAIN(TestSnaps)
#include "tst_snaps.moc"
