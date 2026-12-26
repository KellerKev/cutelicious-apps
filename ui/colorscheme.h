#pragma once

#include <QDBusVariant>
#include <QObject>
#include <qqmlregistration.h>

// Whether the desktop asks for dark mode, kept up to date while the app runs.
class ColorScheme : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool dark READ dark NOTIFY darkChanged)
    Q_PROPERTY(Mode mode READ mode WRITE setMode NOTIFY darkChanged)

public:
    enum Mode { System, Light, Dark };
    Q_ENUM(Mode)

    explicit ColorScheme(QObject *parent = nullptr);

    bool dark() const { return m_mode == System ? m_systemDark : m_mode == Dark; }
    Mode mode() const { return m_mode; }
    void setMode(Mode mode);

    // Used by command line options, before any QML is loaded.
    static void setInitialMode(Mode mode);

Q_SIGNALS:
    void darkChanged();

private Q_SLOTS:
    void portalChanged(const QString &group, const QString &key, const QDBusVariant &value);

private:
    void setSystemDark(bool dark);

    static Mode s_initialMode;
    Mode m_mode;
    bool m_systemDark = false;
};
