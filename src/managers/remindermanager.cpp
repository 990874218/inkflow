#include "remindermanager.h"

#include <QDateTime>
#include <QTimer>

#include "core/task.h"
#include "core/taskdatabase.h"
#include "managers/traymanager.h"

ReminderManager::ReminderManager(TaskDatabase *db, TrayManager *tray, QObject *parent)
    : QObject(parent), m_db(db), m_tray(tray) {
    m_timer = new QTimer(this);
    m_timer->setInterval(30 * 1000);
    connect(m_timer, &QTimer::timeout, this, &ReminderManager::poll);
}

void ReminderManager::start() {
    if (!m_db || !m_db->isOpen()) {
        return;
    }
    poll();
    m_timer->start();
}

void ReminderManager::poll() {
    if (!m_db || !m_tray) {
        return;
    }
    const QList<Task> dueTasks = m_db->fetchReminderCandidates(QDateTime::currentDateTimeUtc());
    for (const Task &task : dueTasks) {
        m_tray->showReminder(tr("任务提醒"), tr("「%1」到提醒时间了").arg(task.title));
        m_db->acknowledgeReminder(task.id);
    }
}

void ReminderManager::snoozeTask(int taskId, int minutes) {
    if (!m_db) {
        return;
    }
    m_db->snoozeReminder(taskId, QDateTime::currentDateTimeUtc().addSecs(minutes * 60));
}

void ReminderManager::acknowledgeTask(int taskId) {
    if (!m_db) {
        return;
    }
    m_db->acknowledgeReminder(taskId);
}
