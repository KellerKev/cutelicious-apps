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

class TestAppModel : public QObject
{
    Q_OBJECT

    std::shared_ptr<FakeCatalog> m_catalog;
    std::unique_ptr<FakeJobs> m_jobs;
    std::unique_ptr<AppModel> m_model;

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
