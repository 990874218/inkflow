#pragma once

#include <QUndoCommand>

#include "core/task.h"

class TaskListModel;

class AddTaskCommand final : public QUndoCommand {
public:
    AddTaskCommand(TaskListModel *model, Task seedTask, QUndoCommand *parent = nullptr);

    void redo() override;
    void undo() override;

private:
    TaskListModel *m_model = nullptr;
    Task m_seedTask;
    Task m_created;
    bool m_hasCreated = false;
};

class DeleteTaskCommand final : public QUndoCommand {
public:
    DeleteTaskCommand(TaskListModel *model, int taskId, QUndoCommand *parent = nullptr);

    void redo() override;
    void undo() override;

private:
    TaskListModel *m_model = nullptr;
    int m_taskId = -1;
    Task m_snapshot;
    bool m_hasSnapshot = false;
};

class ToggleCompletedCommand final : public QUndoCommand {
public:
    ToggleCompletedCommand(TaskListModel *model, int taskId, bool newCompleted, QUndoCommand *parent = nullptr);

    void redo() override;
    void undo() override;

private:
    TaskListModel *m_model = nullptr;
    int m_taskId = -1;
    bool m_newCompleted = false;
    Task m_before;
    bool m_hasBefore = false;
};

class EditTitleCommand final : public QUndoCommand {
public:
    EditTitleCommand(TaskListModel *model, int taskId, QString newTitle, QUndoCommand *parent = nullptr);

    void redo() override;
    void undo() override;

private:
    TaskListModel *m_model = nullptr;
    int m_taskId = -1;
    QString m_newTitle;
    Task m_before;
    bool m_hasBefore = false;
};

class ClearCompletedCommand final : public QUndoCommand {
public:
    explicit ClearCompletedCommand(TaskListModel *model, QUndoCommand *parent = nullptr);

    void redo() override;
    void undo() override;

private:
    TaskListModel *m_model = nullptr;
    QList<Task> m_removed;
    bool m_didRedo = false;
};

