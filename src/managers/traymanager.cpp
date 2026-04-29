#include "traymanager.h"

#include <QApplication>
#include <QIcon>
#include <QMenu>
#include <QSystemTrayIcon>
#include <QWidget>

TrayManager::TrayManager(QWidget *mainWindow, QObject *parent) : QObject(parent), m_mainWindow(mainWindow) {
    if (!QSystemTrayIcon::isSystemTrayAvailable()) {
        return;
    }
    m_tray = new QSystemTrayIcon(this);
    m_tray->setIcon(QIcon(QStringLiteral(":/icon/app.ico")));
    m_tray->setToolTip(tr("InkFlow"));

    m_menu = new QMenu();
    QAction *showAction = m_menu->addAction(tr("显示主窗口"));
    QAction *quickAddAction = m_menu->addAction(tr("快速添加"));
    m_menu->addSeparator();
    QAction *exitAction = m_menu->addAction(tr("退出"));

    connect(showAction, &QAction::triggered, this, &TrayManager::showRequested);
    connect(quickAddAction, &QAction::triggered, this, &TrayManager::quickAddRequested);
    connect(exitAction, &QAction::triggered, this, &TrayManager::exitRequested);
    connect(m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger || reason == QSystemTrayIcon::DoubleClick) {
            emit showRequested();
        }
    });
    m_tray->setContextMenu(m_menu);
}

TrayManager::~TrayManager() {
    delete m_menu;
}

bool TrayManager::isAvailable() const {
    return m_tray != nullptr;
}

void TrayManager::show() {
    if (m_tray) {
        m_tray->show();
    }
}

void TrayManager::showReminder(const QString &title, const QString &message) {
    if (!m_tray) {
        return;
    }
    m_tray->showMessage(title, message, QSystemTrayIcon::Information, 6000);
}
