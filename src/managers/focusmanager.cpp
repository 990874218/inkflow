#include "focusmanager.h"

#include <QTimer>

#include "core/taskdatabase.h"
#include "managers/traymanager.h"

FocusManager::FocusManager(TaskDatabase *db, TrayManager *tray, QObject *parent)
    : QObject(parent), m_db(db), m_tray(tray) {
    m_timer = new QTimer(this);
    m_timer->setInterval(1000);
    connect(m_timer, &QTimer::timeout, this, &FocusManager::tick);
}

bool FocusManager::startSession(int taskId, int durationMinutes) {
    if (!m_db || !m_db->isOpen() || m_running) {
        return false;
    }
    m_taskId = taskId;
    m_durationMinutes = qMax(1, durationMinutes);
    m_secondsRemaining = m_durationMinutes * 60;
    m_startedAtUtc = QDateTime::currentDateTimeUtc();
    if (!m_db->beginFocusSession(m_taskId, m_startedAtUtc, &m_sessionId)) {
        return false;
    }
    m_running = true;
    m_timer->start();
    emit stateChanged(true, m_secondsRemaining);
    return true;
}

bool FocusManager::stopSession(bool completed) {
    if (!m_running || !m_db || m_sessionId < 0) {
        return false;
    }
    m_timer->stop();
    const QDateTime endedAtUtc = QDateTime::currentDateTimeUtc();
    const int elapsed = qMax(0, static_cast<int>(m_startedAtUtc.secsTo(endedAtUtc)));
    const int durationMinutes = completed ? m_durationMinutes : elapsed / 60;
    if (!m_db->finishFocusSession(m_sessionId, endedAtUtc, durationMinutes)) {
        return false;
    }
    if (completed && m_tray && m_tray->isAvailable()) {
        m_tray->showReminder(tr("专注完成"), tr("本次专注已完成（%1 分钟）").arg(m_durationMinutes));
    }
    emit sessionFinished(m_taskId, durationMinutes);
    m_running = false;
    m_taskId = -1;
    m_sessionId = -1;
    m_secondsRemaining = 0;
    emit stateChanged(false, 0);
    return true;
}

void FocusManager::tick() {
    if (!m_running) {
        return;
    }
    --m_secondsRemaining;
    if (m_secondsRemaining <= 0) {
        stopSession(true);
        return;
    }
    emit stateChanged(true, m_secondsRemaining);
}
