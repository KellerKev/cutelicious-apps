#include "appmodel.h"
#include "demo.h"

#include <QAbstractItemModelTester>
#include <QTest>

using namespace Qt::StringLiterals;

class FakeCatalog : public DemoCatalog
{
public:
    QSet<QString> packages{u"notes"_s, u"radio"_s};
    QSet<QString> installedPackages() override { return packages; }
};

class FakeJobs : public PackageJobs
{
public:
    QStringList calls;
    void prepare(Action action, const QStringList &p) override { calls.append(u"prepare %1 %2"_s.arg(action).arg(p.join(u' '))); }
    void run(Action action, const QStringList &p) override { calls.append(u"run %1 %2"_s.arg(action).arg(p.join(u' '))); }
    void cancel() override { calls.append(u"cancel"_s); }
};

class FakeSnaps : public SnapSource
{
public:
    QStringList searches;
    int refreshes = 0;
    void refresh() override { ++refreshes; }
    void search(const QString &query) override { searches.append(query); }
    static App snap(const QString &name, bool installed = false, bool classic = false)
    {
        App app;
        app.snap = true;
        app.id = u"snap:"_s + name.toLower();
        app.name = name;
        app.package = name.toLower();
        app.searchText = app.package;
        app.installed = installed;
        app.classic = classic;
        return app;
    }
};

class TestAppModel : public QObject
{
    Q_OBJECT

    std::shared_ptr<FakeCatalog> m_catalog;
    std::unique_ptr<FakeJobs> m_jobs;
    std::unique_ptr<FakeJobs> m_snapJobs;
    std::unique_ptr<FakeSnaps> m_snaps;
    std::unique_ptr<AppModel> m_model;

    void addSnaps() // to a new model
    {
        m_snaps = std::make_unique<FakeSnaps>();
        m_snapJobs = std::make_unique<FakeJobs>();
        m_model = std::make_unique<AppModel>(m_catalog, m_jobs.get());
        m_model->addSnaps(m_snaps.get(), m_snapJobs.get());
        m_model->load();
        QTRY_VERIFY(m_model->ready());
        QCOMPARE(m_snaps->refreshes, 1);
    }

    QStringList names() const
    {
        QStringList names;
        for (int row = 0; row < m_model->rowCount(); ++row)
            names.append(m_model->data(m_model->index(row), AppModel::NameRole).toString());
        return names;
    }

private Q_SLOTS:
    void init()
    {
        m_model.reset();
        m_catalog = std::make_shared<FakeCatalog>();
        m_jobs = std::make_unique<FakeJobs>();
        m_model = std::make_unique<AppModel>(m_catalog, m_jobs.get());
        m_model->load();
        QTRY_VERIFY(m_model->ready());
    }

    void searchesAndGroups()
    {
        QAbstractItemModelTester tester(m_model.get());
        QCOMPARE(names(), (QStringList{u"Browser"_s, u"Chess"_s, u"Notes"_s, u"Painter"_s, u"Radio"_s}));
        m_model->setCategory(u"installed"_s);
        QCOMPARE(names(), (QStringList{u"Notes"_s, u"Radio"_s}));
        m_model->setCategory(u"games"_s);
        QCOMPARE(names(), QStringList{u"Chess"_s});
        m_model->setCategory({});
        m_model->setQuery(u"  PICTURES "_s); // only in summaries
        QCOMPARE(names(), (QStringList{u"Browser"_s, u"Painter"_s}));
        m_model->setQuery(u"pictures draw"_s); // all words, any order
        QCOMPARE(names(), QStringList{u"Painter"_s});
        m_model->setQuery(u"r"_s); // names that start with it come first
        QCOMPARE(names().first(), u"Radio"_s);
        m_model->setQuery(u"nothing like this"_s);
        QCOMPARE(m_model->rowCount(), 0);
    }

    void sortsIntoGroups()
    {
        QCOMPARE(categoryOf({u"Qt"_s, u"Network"_s}), u"internet"_s);
        QCOMPARE(categoryOf({u"Network"_s, u"Game"_s}), u"games"_s);
        QCOMPARE(categoryOf({}), u"utilities"_s);
    }

    void installsWithoutQuestions()
    {
        m_model->install(); // no app open
        QVERIFY(m_jobs->calls.isEmpty());
        m_model->show(u"chess"_s);
        m_model->remove(); // not installed
        QVERIFY(m_jobs->calls.isEmpty());
        m_model->install();
        QCOMPARE(m_model->job(), u"preparing"_s);
        m_model->install(); // one at a time
        QCOMPARE(m_jobs->calls.size(), 1);
        Q_EMIT m_jobs->prepared({});
        QCOMPARE(m_model->job(), u"working"_s);
        QCOMPARE(m_jobs->calls, (QStringList{u"prepare 1 chess"_s, u"run 1 chess"_s}));

        m_catalog->packages.insert(u"chess"_s);
        Q_EMIT m_jobs->finished(false);
        QCOMPARE(m_model->job(), u"done"_s);
        QVERIFY(m_model->app().value(u"installed"_s).toBool());
        m_model->dismiss();
        QCOMPARE(m_model->job(), QString());
    }

    void installAsksIfSomethingHasToGo()
    {
        m_model->show(u"chess"_s);
        m_model->install();
        Q_EMIT m_jobs->prepared({u"checkers"_s});
        QCOMPARE(m_model->job(), u"confirm"_s);
        QCOMPARE(m_jobs->calls.size(), 1);
    }

    void removingAlwaysAsks()
    {
        m_model->setCategory(u"installed"_s);
        m_model->show(u"notes"_s);
        m_model->remove();
        Q_EMIT m_jobs->prepared({u"notes"_s});
        QCOMPARE(m_model->job(), u"confirm"_s);
        m_model->cancel();
        QCOMPARE(m_model->job(), QString());
        QCOMPARE(m_jobs->calls, QStringList{u"prepare 2 notes"_s}); // nothing was run

        m_model->remove();
        Q_EMIT m_jobs->prepared({u"notes"_s});
        m_model->show(u"radio"_s); // looking at another app changes nothing
        m_model->confirm();
        QCOMPARE(m_jobs->calls.last(), u"run 2 notes"_s);
        m_catalog->packages.remove(u"notes"_s);
        Q_EMIT m_jobs->finished(false);
        QCOMPARE(m_model->jobName(), u"Notes"_s);
        QCOMPARE(names(), QStringList{u"Radio"_s});
    }

    void listsInstalledSnaps()
    {
        addSnaps();
        QAbstractItemModelTester tester(m_model.get());
        m_model->show(u"notes"_s);
        Q_EMIT m_snaps->installed({FakeSnaps::snap(u"Zebra"_s, true), FakeSnaps::snap(u"camera"_s, true)});
        QCOMPARE(names(), (QStringList{u"Browser"_s, u"camera"_s, u"Chess"_s, u"Notes"_s, u"Painter"_s, u"Radio"_s, u"Zebra"_s}));
        QCOMPARE(m_model->app().value(u"id"_s).toString(), u"notes"_s); // the same app is still open
        m_model->setCategory(u"installed"_s);
        QCOMPARE(names(), (QStringList{u"camera"_s, u"Notes"_s, u"Radio"_s, u"Zebra"_s}));
    }

    void searchesTheSnapStore()
    {
        addSnaps();
        QAbstractItemModelTester tester(m_model.get());
        Q_EMIT m_snaps->installed({FakeSnaps::snap(u"Chess Club"_s, true)});
        m_model->setQuery(u"c"_s);
        QVERIFY(!m_model->searching()); // too short
        m_model->setQuery(u"ch"_s);
        m_model->setQuery(u" chess "_s);
        QVERIFY(m_model->searching());
        QTRY_COMPARE(m_snaps->searches, QStringList{u"chess"_s}); // once, after typing
        Q_EMIT m_snaps->found(u"ch"_s, {FakeSnaps::snap(u"Chat"_s)}); // too late
        QVERIFY(m_model->searching());
        Q_EMIT m_snaps->found(u"chess"_s, {FakeSnaps::snap(u"Chess Club"_s), FakeSnaps::snap(u"Chess Pro"_s), FakeSnaps::snap(u"Other"_s)});
        QVERIFY(!m_model->searching());
        QCOMPARE(names(), (QStringList{u"Chess"_s, u"Chess Club"_s, u"Chess Pro"_s})); // no duplicates
        QVERIFY(m_model->data(m_model->index(1), AppModel::InstalledRole).toBool());
        QVERIFY(m_model->data(m_model->index(2), AppModel::SnapRole).toBool());

        m_model->show(u"snap:chess pro"_s);
        Q_EMIT m_snaps->found(u"chess"_s, {}); // the open one stays
        QCOMPARE(m_model->app().value(u"name"_s).toString(), u"Chess Pro"_s);
    }

    void putsTheExactNameFirst()
    {
        addSnaps();
        auto code = FakeSnaps::snap(u"Visual Studio Code"_s);
        code.package = u"code"_s;
        m_model->setQuery(u"code"_s);
        Q_EMIT m_snaps->found(u"code"_s, {FakeSnaps::snap(u"Code Pro"_s), code});
        QCOMPARE(names(), (QStringList{u"Visual Studio Code"_s, u"Code Pro"_s}));
    }

    void installsAndRemovesSnaps()
    {
        addSnaps();
        m_model->setQuery(u"camera"_s);
        Q_EMIT m_snaps->found(u"camera"_s, {FakeSnaps::snap(u"Camera"_s)});
        m_model->show(u"snap:camera"_s);
        m_model->install();
        Q_EMIT m_snapJobs->prepared({});
        QCOMPARE(m_snapJobs->calls, (QStringList{u"prepare 1 camera"_s, u"run 1 camera"_s}));
        QVERIFY(m_jobs->calls.isEmpty());
        Q_EMIT m_snapJobs->finished(false);
        QCOMPARE(m_snaps->refreshes, 2);
        Q_EMIT m_snaps->installed({FakeSnaps::snap(u"Camera"_s, true)});
        QVERIFY(m_model->app().value(u"installed"_s).toBool());

        m_model->remove();
        Q_EMIT m_snapJobs->prepared({u"camera"_s});
        QCOMPARE(m_model->job(), u"confirm"_s);
        m_model->confirm();
        Q_EMIT m_snapJobs->finished(false);
        Q_EMIT m_snaps->installed({});
        QVERIFY(!m_model->app().value(u"installed"_s).toBool());
        QCOMPARE(m_model->app().value(u"name"_s).toString(), u"Camera"_s);
    }

    void asksBeforeInstallingWithoutSandbox()
    {
        addSnaps();
        m_model->setQuery(u"editor"_s);
        Q_EMIT m_snaps->found(u"editor"_s, {FakeSnaps::snap(u"Editor"_s, false, true)});
        m_model->show(u"snap:editor"_s);
        m_model->install();
        Q_EMIT m_snapJobs->prepared({});
        QCOMPARE(m_model->job(), u"confirm"_s);
        QVERIFY(m_model->fullAccess());
        QCOMPARE(m_snapJobs->calls.size(), 1);
        m_model->confirm();
        QCOMPARE(m_snapJobs->calls.last(), u"run 1 editor/classic"_s);
    }

    void failureShowsWhy()
    {
        m_model->show(u"chess"_s);
        m_model->install();
        Q_EMIT m_jobs->failed(u"no network"_s);
        QCOMPARE(m_model->job(), u"failed"_s);
        QCOMPARE(m_model->error(), u"no network"_s);
        m_model->install(); // can be tried again
        QCOMPARE(m_model->job(), u"preparing"_s);
        QCOMPARE(m_model->error(), QString());
    }
};

QTEST_GUILESS_MAIN(TestAppModel)
#include "tst_appmodel.moc"
