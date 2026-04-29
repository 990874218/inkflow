#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QSqlError>

#include "task.h"

class TaskDatabase final : public QObject {
    Q_OBJECT

public:
    explicit TaskDatabase(QObject *parent = nullptr);

    struct FocusSessionLog {
        int sessionId = -1;
        int taskId = -1;              // may be -1/NULL in DB
        QString taskTitle;           // empty if task removed
        QDateTime startTimeUtc;
        QDateTime endTimeUtc;
        int durationMinutes = 0;
    };

    bool open();
    bool isOpen() const;

    QString lastErrorText() const;

    enum class SortMode {
        Manual = 0,
        CreatedAt = 1,
        Priority = 2,
        DueDate = 3
    };

    QList<Task> fetchAllTasks() const;
    QList<Task> fetchCompletedTasks() const;
    bool countTaskStats(int &total, int &pending) const;
    int countTasks() const;
    int countPendingTasks() const;
    QList<Task> fetchTasksPage(int offset, int limit, SortMode sortMode) const;
    bool insertTask(Task &task);
    bool upsertTask(const Task &task);
    bool updateTaskTitle(int taskId, const QString &title);
    bool updateTaskCompleted(int taskId, bool completed, const QDateTime &completedAt);
    bool updateTaskOrder(const QList<Task> &orderedTasks);
    bool deleteTask(int taskId);
    bool deleteCompletedTasks();
    QList<Task> fetchReminderCandidates(const QDateTime &nowUtc) const;
    bool snoozeReminder(int taskId, const QDateTime &nextReminderUtc);
    bool acknowledgeReminder(int taskId);
    bool beginFocusSession(int taskId, const QDateTime &startUtc, int *sessionId = nullptr);
    bool finishFocusSession(int sessionId, const QDateTime &endUtc, int durationMinutes);
    int totalFocusMinutesForTask(int taskId) const;
    int totalFocusMinutes() const;
    QList<FocusSessionLog> fetchRecentFocusSessions(int limit) const;
    bool saveSyncCursor(const QString &cursorValue);
    QString loadSyncCursor() const;

private:
    bool ensureSchema();
    bool ensureIndexes();
    bool migrateToLatestSchema();
    bool configureConnectionPragmas();
    int schemaVersion() const;
    bool setSchemaVersion(int version);
    bool addColumnIfMissing(const QString &table, const QString &column, const QString &definition);
    QString dbPath() const;
    QString iso(const QDateTime &dt) const;
    QDateTime fromIso(const QString &s) const;

    mutable QSqlError m_lastError;
    QSqlDatabase m_db;
};

