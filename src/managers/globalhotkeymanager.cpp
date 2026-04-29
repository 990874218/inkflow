#include "globalhotkeymanager.h"

#include <QApplication>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {
constexpr int kQuickAddHotkeyId = 0x11AF;
}

GlobalHotkeyManager::GlobalHotkeyManager(QObject *parent) : QObject(parent) {}

GlobalHotkeyManager::~GlobalHotkeyManager() {
    unregisterQuickAddHotkey();
}

bool GlobalHotkeyManager::registerQuickAddHotkey() {
#ifdef Q_OS_WIN
    if (m_registered) {
        return true;
    }
    if (!RegisterHotKey(nullptr, kQuickAddHotkeyId, MOD_CONTROL | MOD_SHIFT, 0x41)) {
        return false;
    }
    qApp->installNativeEventFilter(this);
    m_registered = true;
    return true;
#else
    return false;
#endif
}

void GlobalHotkeyManager::unregisterQuickAddHotkey() {
#ifdef Q_OS_WIN
    if (!m_registered) {
        return;
    }
    qApp->removeNativeEventFilter(this);
    UnregisterHotKey(nullptr, kQuickAddHotkeyId);
    m_registered = false;
#endif
}

bool GlobalHotkeyManager::nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) {
    Q_UNUSED(eventType)
    Q_UNUSED(result)
#ifdef Q_OS_WIN
    MSG *msg = static_cast<MSG *>(message);
    if (msg->message == WM_HOTKEY && static_cast<int>(msg->wParam) == kQuickAddHotkeyId) {
        emit quickAddTriggered();
        return true;
    }
#endif
    return false;
}
