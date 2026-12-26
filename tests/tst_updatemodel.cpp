#include "demosource.h"
#include "updatemodel.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class FakeSource : public UpdateSource
{
public:
    int checks = 0;
    bool refreshed = false;
    void check(bool refresh) override { ++checks; refreshed = refresh; }

    int cancels = 0;
    QStringList preparedIds;
    QStringList installedIds;
    void prepare(const QStringList &ids) override { preparedIds = ids; }
    void install(const QStringList &ids) override { installedIds = ids; }
    void cancel() override { ++cancels; }
};

class TestUpdateModel : public QObject
{
    Q_OBJECT

    static QString at(const UpdateModel &model, int row, UpdateModel::Role role)
    {
        return model.data(model.index(row), role).toString();
    }

    static void offer(FakeSource &source)
    {
        Q_EMIT source.found({{u"1"_s, u"a"_s, {}, {}, Update::Other, 0},
                             {u"2"_s, u"b"_s, {}, {}, Update::Security, 0},
                             {u"3"_s, u"c"_s, {}, {}, Update::HeldBack, 0}});
    }

private Q_SLOTS:
    void initTestCase() { QLocale::setDefault(QLocale::c()); }

    void sortsSecurityFirstAndHeldBackLast()
    {
        FakeSource source;
        UpdateModel model(&source);
        QAbstractItemModelTester tester(&model);
        Q_EMIT source.found({{u"1"_s, u"zlib"_s, u"1"_s, {}, Update::Other, 0},
                             {u"2"_s, u"kernel"_s, u"1"_s, {}, Update::HeldBack, 0},
                             {u"3"_s, u"openssl"_s, u"1"_s, {}, Update::Security, 0},
                             {u"4"_s, u"bash"_s, u"1"_s, {}, Update::Other, 0}});
        QCOMPARE(model.state(), u"available"_s);
        QCOMPARE(at(model, 0, UpdateModel::NameRole), u"openssl"_s);
        QCOMPARE(at(model, 1, UpdateModel::NameRole), u"bash"_s);
        QCOMPARE(at(model, 2, UpdateModel::NameRole), u"zlib"_s);
        QCOMPARE(at(model, 3, UpdateModel::KindRole), u"heldback"_s);
        QCOMPARE(model.available(), 3);
        QCOMPARE(model.security(), 1);
    }

    void addsUpSizesWithoutHeldBackOnes()
    {
        FakeSource source;
        UpdateModel model(&source);
        Q_EMIT source.found({{u"1"_s, u"a"_s, {}, {}, Update::Other, 0},
                             {u"2"_s, u"b"_s, {}, {}, Update::HeldBack, 0}});
        QCOMPARE(model.downloadSize(), QString());
        QCOMPARE(at(model, 0, UpdateModel::SizeRole), QString());
        Q_EMIT source.sizes({{u"1"_s, 1'500'000}, {u"2"_s, 9'000'000}, {u"gone"_s, 5}});
        QCOMPARE(model.downloadSize(), u"1.5 MB"_s);
    }

    void failureClearsTheListAndCanBeRetried()
    {
        FakeSource source;
        UpdateModel model(&source);
        Q_EMIT source.found({{u"1"_s, u"a"_s, {}, {}, Update::Other, 0}});
        model.check(true);
        QCOMPARE(model.state(), u"checking"_s);
        QVERIFY(source.refreshed);
        model.check(true); // ignored while busy
        QCOMPARE(source.checks, 1);
        Q_EMIT source.failed(u"no network"_s);
        QCOMPARE(model.state(), u"failed"_s);
        QCOMPARE(model.error(), u"no network"_s);
        QCOMPARE(model.rowCount(), 0);
        model.check(true);
        QCOMPARE(source.checks, 2);
        QCOMPARE(model.error(), QString());
        Q_EMIT source.found({});
        QCOMPARE(model.state(), u"current"_s);
    }

    void installsAllButHeldBackOnes()
    {
        FakeSource source;
        UpdateModel model(&source);
        model.install(); // nothing to install yet
        QVERIFY(source.preparedIds.isEmpty());
        offer(source);
        model.install();
        QCOMPARE(model.state(), u"preparing"_s);
        QCOMPARE(source.preparedIds, (QStringList{u"2"_s, u"1"_s}));
        QVERIFY(source.installedIds.isEmpty());

        Q_EMIT source.prepared({});
        QCOMPARE(model.state(), u"installing"_s);
        QCOMPARE(source.installedIds, source.preparedIds);
        QCOMPARE(model.percent(), -1);
        Q_EMIT source.progress({Progress::Downloading, 40, u"b"_s, true});
        QCOMPARE(model.step(), u"downloading"_s);
        QCOMPARE(model.percent(), 40);
        QVERIFY(model.canCancel());
        model.check(true); // ignored while installing
        QCOMPARE(source.checks, 0);

        Q_EMIT source.installed(true);
        QCOMPARE(model.state(), u"installed"_s);
        QCOMPARE(model.installed(), 2);
        QVERIFY(model.restartNeeded());
    }

    void asksBeforeRemovingSoftware()
    {
        FakeSource source;
        UpdateModel model(&source);
        offer(source);
        model.install();
        Q_EMIT source.prepared({u"old"_s});
        QCOMPARE(model.state(), u"confirm"_s);
        QCOMPARE(model.removals(), QStringList{u"old"_s});
        QVERIFY(source.installedIds.isEmpty());
        model.cancel();
        QCOMPARE(model.state(), u"available"_s);
        model.confirm(); // too late
        QVERIFY(source.installedIds.isEmpty());

        model.install();
        Q_EMIT source.prepared({u"old"_s});
        model.confirm();
        QCOMPARE(model.state(), u"installing"_s);
        QCOMPARE(source.installedIds.size(), 2);
    }

    void cancelKeepsTheListAndFailureShowsWhy()
    {
        FakeSource source;
        UpdateModel model(&source);
        offer(source);
        model.install();
        Q_EMIT source.prepared({});
        model.cancel();
        QCOMPARE(source.cancels, 1);
        QCOMPARE(model.state(), u"installing"_s); // until the source agrees
        Q_EMIT source.cancelled();
        QCOMPARE(model.state(), u"available"_s);
        QCOMPARE(model.rowCount(), 3);

        model.install();
        Q_EMIT source.installFailed(u"disk full"_s);
        QCOMPARE(model.state(), u"installfailed"_s);
        QCOMPARE(model.error(), u"disk full"_s);
        QCOMPARE(model.rowCount(), 0);
        model.check(true);
        QCOMPARE(source.checks, 1);
    }

    void demoDeliversUpdates()
    {
        DemoSource source(u"updates"_s);
        UpdateModel model(&source);
        model.check(false);
        QTRY_COMPARE(model.available(), 5);
        QVERIFY(!model.downloadSize().isEmpty());
    }
};

QTEST_GUILESS_MAIN(TestUpdateModel)
#include "tst_updatemodel.moc"
