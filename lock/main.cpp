// The picture behind the password prompt of xsecurelock: wallpaper, clock and date.
// xsecurelock does the locking. If this program fails, the screen just turns dark and stays locked.

#include <QDateTime>
#include <QDir>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QImageReader>
#include <QLocale>
#include <QPainter>
#include <QRasterWindow>
#include <QSettings>
#include <QTimer>

using namespace Qt::StringLiterals;

namespace {
QString wallpaper()
{
    // The one the desktop shows, so it follows light and dark mode.
    const QSettings desktop(QDir::homePath() + u"/.config/pcmanfm-qt/lxqt/settings.conf"_s, QSettings::IniFormat);
    return desktop.value(u"Desktop/Wallpaper"_s).toString();
}

QString hint()
{
    const auto language = QLocale::system().uiLanguages().value(0);
    if (language.startsWith("de"_L1))
        return u"Zum Entsperren Passwort eingeben"_s;
    if (language.startsWith("nl"_L1))
        return u"Typ je wachtwoord om te ontgrendelen"_s;
    return u"Type your password to unlock"_s;
}

class Background : public QRasterWindow
{
public:
    explicit Background(QWindow *parent)
        : QRasterWindow(parent)
    {
        m_timer.setSingleShot(true);
        connect(&m_timer, &QTimer::timeout, this, [this] { update(); });
    }

protected:
    void paintEvent(QPaintEvent *) override
    {
        if (m_picture.size() != size() * devicePixelRatio())
            preparePicture();
        const auto now = QDateTime::currentDateTime();
        QPainter painter(this);
        painter.drawPixmap(0, 0, m_picture);

        QFont font(QFontDatabase::families().contains("Inter"_L1) ? u"Inter"_s : u"Ubuntu"_s);
        const auto line = [&](double top, int pixels, QFont::Weight weight, int alpha, const QString &text) {
            font.setPixelSize(pixels);
            font.setWeight(weight);
            painter.setFont(font);
            painter.setPen(QColor(255, 255, 255, alpha));
            painter.drawText(QRectF(0, top, width(), pixels * 1.4), Qt::AlignCenter, text);
        };
        const double top = height() * 0.11;
        line(top, 96, QFont::Light, 255, now.toString(u"HH:mm"_s));
        line(top + 134, 21, QFont::Normal, 230, QLocale::system().toString(now.date(), u"dddd, d MMMM"_s));
        line(height() - 60, 14, QFont::Normal, 200, hint());

        m_timer.start(60'000 - int(now.time().msecsSinceStartOfDay() % 60'000) + 20); // the next minute
    }

private:
    void preparePicture()
    {
        const auto target = size() * devicePixelRatio();
        m_picture = QPixmap(target);
        m_picture.fill(QColor(0x1b, 0x30, 0x60));
        QPainter painter(&m_picture);
        QImageReader reader(wallpaper());
        if (const auto image = reader.read(); !image.isNull()) {
            const auto scaled = image.scaled(target, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
            painter.drawImage((target.width() - scaled.width()) / 2, (target.height() - scaled.height()) / 2, scaled);
        }
        // The same shade as on the login screen, so white text is readable on any picture.
        QLinearGradient shade(0, 0, 0, target.height());
        shade.setColorAt(0, QColor(0x10, 0x1a, 0x38, 0x59));
        shade.setColorAt(0.5, QColor(0x10, 0x1a, 0x38, 0x33));
        shade.setColorAt(1, QColor(0x10, 0x1a, 0x38, 0x80));
        painter.fillRect(QRect(QPoint(), target), shade);
        painter.end();
        m_picture.setDevicePixelRatio(devicePixelRatio());
    }

    QPixmap m_picture;
    QTimer m_timer;
};
}

int main(int argc, char *argv[])
{
    qputenv("QT_QPA_PLATFORM", "xcb");
    qunsetenv("QT_QPA_PLATFORMTHEME"); // needs nothing from the desktop
    QGuiApplication app(argc, argv);

    bool ok = false;
    const auto id = qEnvironmentVariable("XSCREENSAVER_WINDOW").toULongLong(&ok, 0);
    auto *screen = ok ? QWindow::fromWinId(WId(id)) : nullptr;
    if (!screen) {
        qWarning("Started by xsecurelock only: XSCREENSAVER_WINDOW is missing.");
        return 1;
    }
    Background background(screen);
    background.setFlag(Qt::WindowTransparentForInput);
    background.setGeometry(QRect(QPoint(), screen->size()));
    background.show();
    return app.exec();
}
