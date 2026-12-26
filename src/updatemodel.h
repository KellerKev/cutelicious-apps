#pragma once

#include "updatesource.h"

#include <QAbstractListModel>

class UpdateModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(int available READ available NOTIFY changed)
    Q_PROPERTY(int security READ security NOTIFY changed)
    Q_PROPERTY(QString downloadSize READ downloadSize NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QStringList removals READ removals NOTIFY changed)
    Q_PROPERTY(int installed READ installed NOTIFY changed)
    Q_PROPERTY(bool restartNeeded READ restartNeeded NOTIFY changed)
    Q_PROPERTY(QString step READ step NOTIFY progressChanged)
    Q_PROPERTY(int percent READ percent NOTIFY progressChanged)
    Q_PROPERTY(QString packageName READ packageName NOTIFY progressChanged)
    Q_PROPERTY(bool canCancel READ canCancel NOTIFY progressChanged)

public:
    enum Role { NameRole = Qt::UserRole + 1, VersionRole, SummaryRole, KindRole, SizeRole };

    explicit UpdateModel(UpdateSource *source, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // "checking", "current", "available" or "failed", and while installing:
    // "preparing", "confirm" (software would be removed), "installing", "installed" or "installfailed"
    QString state() const { return m_state; }
    int available() const;                    // without held back ones
    int security() const;
    QString downloadSize() const;             // empty while unknown
    QString error() const { return m_error; }

    QStringList removals() const { return m_removals; }
    int installed() const { return m_installed; }
    bool restartNeeded() const { return m_restartNeeded; }
    QString step() const { return stepName(m_progress.step); } // "starting", "password", "others", "downloading" or "installing"
    int percent() const { return m_progress.percent; } // -1 while unknown
    QString packageName() const { return m_progress.package; }
    bool canCancel() const { return m_progress.canCancel; }

    Q_INVOKABLE void check(bool refresh);
    Q_INVOKABLE void install(); // everything that is not held back
    Q_INVOKABLE void confirm(); // go on although software is removed
    Q_INVOKABLE void cancel();

Q_SIGNALS:
    void changed();
    void progressChanged();

private:
    void setState(const QString &state);
    void startInstalling();
    void setProgress(const Progress &progress);
    void show(QList<Update> updates);
    void setSizes(const QHash<QString, qint64> &bytesById);
    void fail(const QString &state, const QString &details);

    UpdateSource *m_source;
    QList<Update> m_updates;
    QString m_state;
    QString m_error;
    QStringList m_chosen; // ids being installed
    QStringList m_removals;
    Progress m_progress;
    int m_installed = 0;
    bool m_restartNeeded = false;
};
