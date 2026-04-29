#pragma once

#include <QObject>

class ThemeManager final : public QObject {
    Q_OBJECT

public:
    enum class Theme {
        Light,
        Dark
    };

    explicit ThemeManager(QObject *parent = nullptr);

    Theme currentTheme() const { return m_theme; }
    bool applyTheme(Theme theme);
    bool toggleTheme();

signals:
    void themeChanged(Theme theme);

private:
    Theme m_theme = Theme::Light;
};
