#pragma once

#include <QAbstractNativeEventFilter>
#include <QObject>

class GlobalHotkeyManager final : public QObject, public QAbstractNativeEventFilter {
    Q_OBJECT

public:
    explicit GlobalHotkeyManager(QObject *parent = nullptr);
    ~GlobalHotkeyManager() override;

    bool registerQuickAddHotkey();
    void unregisterQuickAddHotkey();

signals:
    void quickAddTriggered();

protected:
    bool nativeEventFilter(const QByteArray &eventType, void *message, qintptr *result) override;

private:
    bool m_registered = false;
};
