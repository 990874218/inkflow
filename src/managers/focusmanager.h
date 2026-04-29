#pragma once

#include <QDateTime>
#include <QObject>

class QTimer;
class TaskDatabase;
class TrayManager;

class FocusManager final : public QObject {
    Q_OBJECT

public:
    FocusManager(TaskDatabase *db, TrayManager *tray, QObject *parent = nullptr);

    bool isRunning() const { return m_running; }
    int activeTaskId() const { return m_taskId; }
    int secondsRemaining() const { return m_secondsRemaining; }

public slots:
    bool startSession(int taskId, int durationMinutes = 25);
    bool stopSession(bool completed = false);

signals:
    void stateChanged(bool running, int secondsRemaining);
    void sessionFinished(int taskId, int durationMinutes);

private slots:
    void tick();

private:
    TaskDatabase *m_db = nullptr;
    TrayManager *m_tray = nullptr;
    QTimer *m_timer = nullptr;
    bool m_running = false;
    int m_taskId = -1;
    int m_sessionId = -1;
    int m_durationMinutes = 25;
    int m_secondsRemaining = 0;
    QDateTime m_startedAtUtc;
};
