#pragma once

#include "updatesource.h"

#include <QTimer>

class DemoSource : public UpdateSource
{
    Q_OBJECT

public:
    // scenario: "updates", "none", "error", "busy", or one that starts installing:
    // "confirm", "installing", "installed" or "installerror"
    explicit DemoSource(const QString &scenario, QObject *parent = nullptr);
    static bool startsInstalling(const QString &scenario);

    void check(bool refresh) override;
    void prepare(const QStringList &ids) override;
    void install(const QStringList &ids) override;
    void cancel() override;

private:
    void step();

    QString m_scenario;
    QTimer m_timer;
    Progress m_progress;
};
