#include "colorscheme.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QGuiApplication>
#include <QStyleHints>

using namespace Qt::StringLiterals;

namespace {
const QString Service = u"org.freedesktop.portal.Desktop"_s;
const QString Path = u"/org/freedesktop/portal/desktop"_s;
const QString Interface = u"org.freedesktop.portal.Settings"_s;
const QString Group = u"org.freedesktop.appearance"_s;
const QString Key = u"color-scheme"_s;
constexpr uint PreferDark = 1;
}

ColorScheme::Mode ColorScheme::s_initialMode = ColorScheme::System;

ColorScheme::ColorScheme(QObject *parent)
    : QObject(parent)
    , m_mode(s_initialMode)
{
    // What Qt knows is the fallback; the desktop portal is right on LXQt too.
    m_systemDark = QGuiApplication::styleHints()->colorScheme() == Qt::ColorScheme::Dark;

    auto bus = QDBusConnection::sessionBus();
    bus.connect(Service, Path, Interface, u"SettingChanged"_s, this,
                SLOT(portalChanged(QString, QString, QDBusVariant)));

    auto call = QDBusMessage::createMethodCall(Service, Path, Interface, u"ReadOne"_s);
    call << Group << Key;
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(call, 3000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        const QDBusPendingReply<QDBusVariant> reply = *watcher;
        if (reply.isValid())
            setSystemDark(reply.value().variant().toUInt() == PreferDark);
        watcher->deleteLater();
    });
}

void ColorScheme::setInitialMode(Mode mode)
{
    s_initialMode = mode;
}

void ColorScheme::setMode(Mode mode)
{
    if (m_mode == mode)
        return;
    m_mode = mode;
    Q_EMIT darkChanged();
}

void ColorScheme::portalChanged(const QString &group, const QString &key, const QDBusVariant &value)
{
    if (group == Group && key == Key)
        setSystemDark(value.variant().toUInt() == PreferDark);
}

void ColorScheme::setSystemDark(bool dark)
{
    if (m_systemDark == dark)
        return;
    m_systemDark = dark;
    Q_EMIT darkChanged();
}
