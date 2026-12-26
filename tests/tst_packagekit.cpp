#include "packagekitsource.h"

#include <QProcess>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class TestPackageKit : public QObject
{
    Q_OBJECT

    QProcess m_fake;
    static QStringList ids(const QString &name) { return {name + u";1;amd64;test"_s}; }

private Q_SLOTS:
    void initTestCase()
    {
        // Without a private bus this would reach the real PackageKit.
        const auto bus = qgetenv("DBUS_SESSION_BUS_ADDRESS");
        QVERIFY2(!bus.isEmpty() && !bus.contains("/run/user/"), "start this with dbus-run-session");
        qputenv("DBUS_SYSTEM_BUS_ADDRESS", bus);
        m_fake.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        m_fake.start(QStringLiteral(PYTHON), {QStringLiteral(FAKE)});
        QVERIFY(m_fake.waitForReadyRead(10'000));
        QCOMPARE(m_fake.readLine().trimmed(), "ready");
    }

    void cleanupTestCase()
    {
        m_fake.kill();
        m_fake.waitForFinished();
    }

    void prepareReportsRemovals()
    {
        PackageKitSource source;
        QSignalSpy prepared(&source, &UpdateSource::prepared);
        source.prepare(ids(u"good"_s));
        QTRY_COMPARE(prepared.count(), 1);
        QCOMPARE(prepared.takeFirst().at(0).toStringList(), QStringList());
        source.prepare(ids(u"removal"_s));
        QTRY_COMPARE(prepared.count(), 1);
        QCOMPARE(prepared.takeFirst().at(0).toStringList(), (QStringList{u"ant"_s, u"zebra"_s}));
    }

    void installReportsEachStep()
    {
        PackageKitSource source;
        QList<Progress> seen;
        connect(&source, &UpdateSource::progress, this, [&seen](const Progress &p) { seen.append(p); });
        QSignalSpy installed(&source, &UpdateSource::installed);
        source.install(ids(u"good"_s));
        QTRY_COMPARE(installed.count(), 1);
        QCOMPARE(installed.at(0).at(0).toBool(), false);

        bool downloading = false;
        bool installing = false;
        for (const auto &p : std::as_const(seen)) {
            QVERIFY(p.percent != 100); // that was the cache being loaded
            if (p.step == Progress::Starting)
                QCOMPARE(p.percent, -1);
            downloading |= p.step == Progress::Downloading && p.percent == 30 && p.canCancel;
            installing |= p.step == Progress::Installing && p.percent == 60 && !p.canCancel && p.package == u"good"_s;
        }
        QVERIFY(downloading);
        QVERIFY(installing);
    }

    void installReportsRestart()
    {
        PackageKitSource source;
        QSignalSpy installed(&source, &UpdateSource::installed);
        source.install(ids(u"good"_s) + ids(u"kernel"_s));
        QTRY_COMPARE(installed.count(), 1);
        QCOMPARE(installed.at(0).at(0).toBool(), true);
    }

    void closedPasswordDialogIsNoError()
    {
        PackageKitSource source;
        QSignalSpy cancelled(&source, &UpdateSource::cancelled);
        QSignalSpy failed(&source, &UpdateSource::installFailed);
        source.install(ids(u"denied"_s));
        QTRY_COMPARE(cancelled.count(), 1);
        QCOMPARE(failed.count(), 0);
    }

    void cancelStopsTheDownload()
    {
        PackageKitSource source;
        QSignalSpy cancelled(&source, &UpdateSource::cancelled);
        bool ready = false;
        connect(&source, &UpdateSource::progress, this, [&ready](const Progress &p) { ready |= p.percent == 30; });
        source.install(ids(u"slow"_s));
        QTRY_VERIFY(ready);
        source.cancel();
        QTRY_COMPARE(cancelled.count(), 1);
    }

    void installsByName()
    {
        PackageKitJobs jobs;
        QSignalSpy prepared(&jobs, &PackageJobs::prepared);
        QSignalSpy finished(&jobs, &PackageJobs::finished);
        QSignalSpy failed(&jobs, &PackageJobs::failed);
        jobs.prepare(PackageJobs::Install, {u"good"_s});
        QTRY_COMPARE(prepared.count(), 1);
        QCOMPARE(prepared.at(0).at(0).toStringList(), QStringList());
        jobs.run(PackageJobs::Install, {u"good"_s});
        QTRY_COMPARE(finished.count(), 1);
        jobs.prepare(PackageJobs::Install, {u"missing"_s});
        QTRY_COMPARE(failed.count(), 1);
        QVERIFY(failed.at(0).at(0).toString().contains(u"missing"_s));
    }

    void removeListsWhatDependsOnIt()
    {
        PackageKitJobs jobs;
        QSignalSpy prepared(&jobs, &PackageJobs::prepared);
        QSignalSpy finished(&jobs, &PackageJobs::finished);
        jobs.prepare(PackageJobs::Remove, {u"good"_s});
        QTRY_COMPARE(prepared.count(), 1);
        QCOMPARE(prepared.at(0).at(0).toStringList(), (QStringList{u"depends-on-it"_s, u"good"_s}));
        jobs.run(PackageJobs::Remove, {u"good"_s});
        QTRY_COMPARE(finished.count(), 1);
    }

    void failureKeepsTheReason()
    {
        PackageKitSource source;
        QSignalSpy failed(&source, &UpdateSource::installFailed);
        source.install(ids(u"broken"_s));
        QTRY_COMPARE(failed.count(), 1);
        QCOMPARE(failed.at(0).at(0).toString(), u"dpkg said no"_s);
    }
};

QTEST_GUILESS_MAIN(TestPackageKit)
#include "tst_packagekit.moc"
