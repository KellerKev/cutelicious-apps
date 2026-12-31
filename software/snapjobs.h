#pragma once

#include "packagejobs.h"
#include "snapd.h"

#include <QTimer>

// Installs and removes snaps, one at a time. They update by themselves.
class SnapJobs : public PackageJobs
{
    Q_OBJECT

public:
    explicit SnapJobs(Snapd *snapd, QObject *parent = nullptr);
    void prepare(Action action, const QStringList &packages) override;
    void run(Action action, const QStringList &packages) override;
    void cancel() override;

    void setPollInterval(int milliseconds) { m_timer.setInterval(milliseconds); }

private:
    void poll();
    void read(const QJsonObject &change);

    Snapd *m_snapd;
    QTimer m_timer;
    QString m_change; // snapd's id of the running job
    int m_missed = 0; // questions in a row that snapd did not answer
    bool m_cancelled = false;
};
