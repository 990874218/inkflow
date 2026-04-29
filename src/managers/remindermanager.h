#pragma once

#include <QObject>

class QTimer;
class TaskDatabase;
class TrayManager;

class ReminderManager final : public QObject {
    Q_OBJECT

public:
    ReminderManager(TaskDatabase *db, TrayManager *tray, QObject *parent = nullptr);
    void start();

public slots:
    void snoozeTask(int taskId, int minutes = 10);
    void acknowledgeTask(int taskId);

private slots:
    void poll();

private:
    TaskDatabase *m_db = nullptr;
    TrayManager *m_tray = nullptr;
    QTimer *m_timer = nullptr;
};
