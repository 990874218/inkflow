#pragma once

#include <QObject>

class QMenu;
class QSystemTrayIcon;
class QWidget;

class TrayManager final : public QObject {
    Q_OBJECT

public:
    explicit TrayManager(QWidget *mainWindow, QObject *parent = nullptr);
    ~TrayManager() override;

    bool isAvailable() const;
    void show();
    void showReminder(const QString &title, const QString &message);

signals:
    void showRequested();
    void quickAddRequested();
    void exitRequested();

private:
    QWidget *m_mainWindow = nullptr;
    QSystemTrayIcon *m_tray = nullptr;
    QMenu *m_menu = nullptr;
};
