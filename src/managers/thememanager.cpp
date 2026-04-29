#include "thememanager.h"

#include <QApplication>
#include <QFile>
#include <QSettings>

namespace {
QString themePath(ThemeManager::Theme theme) {
    return theme == ThemeManager::Theme::Dark ? QStringLiteral(":/qss/app_dark.qss")
                                              : QStringLiteral(":/qss/app_light.qss");
}
}

ThemeManager::ThemeManager(QObject *parent) : QObject(parent) {
    QSettings settings;
    const QString value = settings.value(QStringLiteral("theme"), QStringLiteral("light")).toString();
    m_theme = value == QStringLiteral("dark") ? Theme::Dark : Theme::Light;
}

bool ThemeManager::applyTheme(Theme theme) {
    QFile f(themePath(theme));
    if (f.open(QIODevice::ReadOnly)) {
        qApp->setStyleSheet(QString::fromUtf8(f.readAll()));
    } else {
        // Fallback to ensure theme still switches if qrc fails.
        if (theme == Theme::Dark) {
            qApp->setStyleSheet(QStringLiteral("QWidget{background:#1A1A2E;color:#D4C5B9;}"));
        } else {
            qApp->setStyleSheet(QStringLiteral("QWidget{background:#F4EEE5;color:#3C322A;}"));
        }
    }
    m_theme = theme;
    QSettings().setValue(QStringLiteral("theme"), theme == Theme::Dark ? QStringLiteral("dark") : QStringLiteral("light"));
    emit themeChanged(theme);
    return true;
}

bool ThemeManager::toggleTheme() {
    return applyTheme(m_theme == Theme::Dark ? Theme::Light : Theme::Dark);
}
