#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QNetworkAccessManager>
#include <QObject>
#include <QString>

#include <functional>

// Talks to snapd, the service behind snaps, over its local socket.
// https://snapcraft.io/docs/snapd-rest-api
class Snapd : public QObject
{
    Q_OBJECT

public:
    struct Reply
    {
        bool ok = false;
        QJsonValue result;
        QString change;    // id of the job that a request started
        QString errorKind; // snapd's name for it, empty if snapd could not be reached
        QString error;
    };
    using Callback = std::function<void(const Reply &)>;

    explicit Snapd(QObject *parent = nullptr, const QString &socket = QStringLiteral("/run/snapd.socket"));

    // The path is already encoded. Neither calls back once this object is gone.
    void get(const QString &path, Callback callback);
    void post(const QString &path, const QJsonObject &body, Callback callback); // may ask for the password

private:
    QNetworkRequest request(const QString &path) const;
    void handle(QNetworkReply *reply, Callback callback);

    QString m_socket;
    QNetworkAccessManager m_network;
};
