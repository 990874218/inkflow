#include "commands.h"

#include <QDateTime>

#include "core/tasklistmodel.h"

AddTaskCommand::AddTaskCommand(TaskListModel *model, Task seedTask, QUndoCommand *parent)
    : QUndoCommand(parent), m_model(model), m_seedTask(std::move(seedTask)) {
    setText(QObject::tr("添加任务"));
}

void AddTaskCommand::redo() {
    if (!m_model) {
        return;
    }
    if (m_hasCreated) {
        m_model->restoreTask(m_created);
        return;
    }

    if (m_model->addTaskWithUndo(m_created, m_seedTask)) {
        m_hasCreated = true;
    }
}

void AddTaskCommand::undo() {
    if (!m_model || !m_hasCreated) {
        return;
    }
    m_model->deleteTaskById(m_created.id, nullptr);
}

DeleteTaskCommand::DeleteTaskCommand(TaskListModel *model, int taskId, QUndoCommand *parent)
    : QUndoCommand(parent), m_model(model), m_taskId(taskId) {
    setText(QObject::tr("删除任务"));
}

void DeleteTaskCommand::redo() {
    if (!m_model) {
        return;
    }
    m_hasSnapshot = m_model->deleteTaskById(m_taskId, &m_snapshot);
}

void DeleteTaskCommand::undo() {
    if (!m_model || !m_hasSnapshot) {
        return;
    }
    m_model->restoreTask(m_snapshot);
}

ToggleCompletedCommand::ToggleCompletedCommand(TaskListModel *model, int taskId, bool newCompleted, QUndoCommand *parent)
    : QUndoCommand(parent), m_model(model), m_taskId(taskId), m_newCompleted(newCompleted) {
    setText(QObject::tr("切换完成"));
}

void ToggleCompletedCommand::redo() {
    if (!m_model) {
        return;
    }

    const int row = m_model->rowForTaskId(m_taskId);
    if (row < 0) {
        // In paging mode the task might not be loaded currently.
        // If we already cached `m_before`, we can still restore from snapshot.
        if (!m_hasBefore) {
            return;
        }
    } else {
        if (!m_hasBefore) {
            m_before = m_model->taskAtRow(row);
            m_hasBefore = true;
        }
    }

    Task after = m_before;
    after.completed = m_newCompleted;
    after.completedAt = m_newCompleted ? QDateTime::currentDateTimeUtc() : QDateTime();
    after.updatedAt = QDateTime::currentDateTimeUtc();
    m_model->restoreTask(after);
}

void ToggleCompletedCommand::undo() {
    if (!m_model || !m_hasBefore) {
        return;
    }
    m_model->restoreTask(m_before);
}

EditTitleCommand::EditTitleCommand(TaskListModel *model, int taskId, QString newTitle, QUndoCommand *parent)
    : QUndoCommand(parent), m_model(model), m_taskId(taskId), m_newTitle(std::move(newTitle)) {
    setText(QObject::tr("编辑标题"));
}

void EditTitleCommand::redo() {
    if (!m_model) {
        return;
    }
    const int row = m_model->rowForTaskId(m_taskId);
    if (row < 0) {
        // In paging mode the task might not be loaded currently.
        // If we already cached `m_before`, we can still restore from snapshot.
        if (!m_hasBefore) {
            return;
        }
    } else {
        if (!m_hasBefore) {
            m_before = m_model->taskAtRow(row);
            m_hasBefore = true;
        }
    }

    Task after = m_before;
    after.title = m_newTitle;
    after.updatedAt = QDateTime::currentDateTimeUtc();
    m_model->restoreTask(after);
}

void EditTitleCommand::undo() {
    if (!m_model || !m_hasBefore) {
        return;
    }
    m_model->restoreTask(m_before);
}

ClearCompletedCommand::ClearCompletedCommand(TaskListModel *model, QUndoCommand *parent) : QUndoCommand(parent), m_model(model) {
    setText(QObject::tr("清空已完成"));
}

void ClearCompletedCommand::redo() {
    if (!m_model) {
        return;
    }
    if (!m_didRedo) {
        m_removed = m_model->deleteCompletedWithSnapshots();
        m_didRedo = true;
        return;
    }

    // Redo after undo: remove the same tasks again.
    for (const auto &t : m_removed) {
        m_model->deleteTaskById(t.id, nullptr);
    }
}

void ClearCompletedCommand::undo() {
    if (!m_model || !m_didRedo) {
        return;
    }
    for (const auto &t : m_removed) {
        m_model->restoreTask(t);
    }
}

