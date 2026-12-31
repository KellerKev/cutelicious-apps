#include "snapd.h"

#include <QJsonDocument>
#include <QNetworkProxy>
#include <QNetworkReply>
#include <QNetworkRequest>

using namespace Qt::StringLiterals;

Snapd::Snapd(QObject *parent, const QString &socket)
    : QObject(parent)
    , m_socket(socket)
{
    m_network.setProxy(QNetworkProxy::NoProxy); // it is on this computer
}

QNetworkRequest Snapd::request(const QString &path) const
{
    QNetworkRequest request(QUrl(u"unix+http://localhost"_s + path));
    request.setAttribute(QNetworkRequest::FullLocalServerNameAttribute, m_socket);
    return request;
}

void Snapd::get(const QString &path, Callback callback)
{
    handle(m_network.get(request(path)), std::move(callback));
}

void Snapd::post(const QString &path, const QJsonObject &body, Callback callback)
{
    auto post = request(path);
    post.setHeader(QNetworkRequest::ContentTypeHeader, u"application/json"_s);
    post.setRawHeader("X-Allow-Interaction", "true"); // lets the desktop show its password dialog
    handle(m_network.post(post, QJsonDocument(body).toJson(QJsonDocument::Compact)), std::move(callback));
}

void Snapd::handle(QNetworkReply *reply, Callback callback)
{
    connect(reply, &QNetworkReply::finished, this, [reply, callback = std::move(callback)] {
        reply->deleteLater();
        const auto answer = QJsonDocument::fromJson(reply->readAll()).object();
        const auto type = answer["type"_L1].toString();
        Reply out;
        out.ok = type == "sync"_L1 || type == "async"_L1;
        out.result = answer["result"_L1];
        out.change = answer["change"_L1].toString();
        if (!out.ok) {
            out.errorKind = out.result["kind"_L1].toString();
            out.error = out.result["message"_L1].toString(reply->errorString());
        }
        callback(out);
    });
}
