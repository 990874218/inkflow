#pragma once

#include <QAbstractListModel>

#include "task.h"

class TaskDatabase;

class TaskListModel final : public QAbstractListModel {
    Q_OBJECT

public:
    enum Roles {
        TaskIdRole = Qt::UserRole + 1,
        CompletedRole,
        DescriptionRole,
        PriorityRole,
        DueDateRole,
        CreatedAtRole,
        CompletedAtRole,
        ListNameRole,
        StarredRole,
        SortOrderRole
    };

    enum class SortMode {
        Manual,
        CreatedAt,
        Priority,
        DueDate
    };

    explicit TaskListModel(QObject *parent = nullptr);

    void setDatabase(TaskDatabase *db);
    void reloadFromDatabase();

    int totalCount() const;
    int pendingCount() const;

    bool addTask(const QString &title);
    bool addTaskWithUndo(Task &createdTask, const QString &title);
    bool addTaskWithUndo(Task &createdTask, const Task &seedTask);
    bool restoreTask(const Task &task);
    bool deleteTaskById(int taskId, Task *snapshot = nullptr);
    QList<Task> deleteCompletedWithSnapshots();
    bool clearCompleted();
    bool updateTaskDetails(int taskId,
                           const QString &description,
                           int priority,
                           const QDateTime &dueDate,
                           const QString &listName,
                           bool starred,
                           const QDateTime &reminderAt);
    bool moveRows(const QModelIndex &sourceParent,
                  int sourceRow,
                  int count,
                  const QModelIndex &destinationParent,
                  int destinationChild) override;
    Qt::DropActions supportedDropActions() const override;
    void setSortMode(SortMode sortMode);
    SortMode sortMode() const { return m_sortMode; }

    int rowForTaskId(int taskId) const;
    Task taskAtRow(int row) const;

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    bool removeRows(int row, int count, const QModelIndex &parent = QModelIndex()) override;
    bool canFetchMore(const QModelIndex &parent) const override;
    void fetchMore(const QModelIndex &parent) override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void statsChanged();
    void tasksReordered();

private:
    void sortInternal();
    void resortAndRefreshAll();
    int indexOfTaskId(int id) const;

    TaskDatabase *m_db = nullptr;
    QList<Task> m_tasks;
    SortMode m_sortMode = SortMode::Manual;

    // Paging state (only enabled when sortMode != Manual).
    bool m_pagingEnabled = false;
    int m_fetchLimit = 50;
    int m_totalCount = 0;      // total tasks in DB
    int m_loadedCount = 0;     // how many tasks currently loaded into m_tasks
    int m_pendingCount = 0;    // pending tasks in DB (used for global stats)
};

