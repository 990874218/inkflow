#pragma once

#include <QObject>

class TaskDatabase;
class TaskListModel;

class SyncManager final : public QObject {
    Q_OBJECT

public:
    SyncManager(TaskDatabase *db, TaskListModel *model, QObject *parent = nullptr);
    bool exportSnapshot(const QString &filePath);
    bool importSnapshot(const QString &filePath);
    QString currentCursor() const;

signals:
    void syncCompleted(const QString &cursor);

private:
    TaskDatabase *m_db = nullptr;
    TaskListModel *m_model = nullptr;
};
