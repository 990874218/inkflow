#include "tasklistmodel.h"

#include <algorithm>
#include <QBrush>
#include <QFont>
#include <QMimeData>

#include "taskdatabase.h"

TaskListModel::TaskListModel(QObject *parent) : QAbstractListModel(parent) {}

void TaskListModel::setDatabase(TaskDatabase *db) {
    m_db = db;
}

void TaskListModel::reloadFromDatabase() {
    if (!m_db || !m_db->isOpen()) {
        beginResetModel();
        m_tasks.clear();
        m_totalCount = 0;
        m_loadedCount = 0;
        m_pendingCount = 0;
        endResetModel();
        emit statsChanged();
        return;
    }

    m_pagingEnabled = (m_sortMode != SortMode::Manual);

    beginResetModel();
    m_tasks.clear();

    if (!m_pagingEnabled) {
        m_tasks = m_db->fetchAllTasks();
        sortInternal();
        m_loadedCount = m_tasks.size();
        m_totalCount = m_loadedCount;
        int pending = 0;
        for (const auto &t : m_tasks) {
            if (!t.completed) {
                ++pending;
            }
        }
        m_pendingCount = pending;
        endResetModel();
        emit statsChanged();
        return;
    }

    if (!m_db->countTaskStats(m_totalCount, m_pendingCount)) {
        m_totalCount = 0;
        m_pendingCount = 0;
    }
    const int firstPageLimit = qMin(m_fetchLimit, m_totalCount);
    m_tasks = m_db->fetchTasksPage(0, firstPageLimit, static_cast<TaskDatabase::SortMode>(m_sortMode));
    m_loadedCount = m_tasks.size();
    endResetModel();
    emit statsChanged();
}

int TaskListModel::totalCount() const {
    if (m_pagingEnabled) {
        return m_totalCount;
    }
    return m_tasks.size();
}

int TaskListModel::pendingCount() const {
    if (m_pagingEnabled) {
        return m_pendingCount;
    }
    int pending = 0;
    for (const auto &t : m_tasks) {
        if (!t.completed) {
            ++pending;
        }
    }
    return pending;
}

bool TaskListModel::addTask(const QString &title) {
    if (!m_db || !m_db->isOpen()) {
        return false;
    }

    Task t;
    t.title = title;
    t.listName = QStringLiteral("默认");
    if (!m_db->insertTask(t)) {
        return false;
    }

    beginInsertRows(QModelIndex(), m_tasks.size(), m_tasks.size());
    m_tasks.push_back(std::move(t));
    endInsertRows();

    resortAndRefreshAll();
    return true;
}

bool TaskListModel::addTaskWithUndo(Task &createdTask, const QString &title) {
    if (!m_db || !m_db->isOpen()) {
        return false;
    }

    Task t;
    t.title = title;
    t.listName = QStringLiteral("默认");
    if (!m_db->insertTask(t)) {
        return false;
    }

    beginInsertRows(QModelIndex(), m_tasks.size(), m_tasks.size());
    m_tasks.push_back(t);
    endInsertRows();

    createdTask = t;
    resortAndRefreshAll();
    return true;
}

bool TaskListModel::addTaskWithUndo(Task &createdTask, const Task &seedTask) {
    if (!m_db || !m_db->isOpen()) {
        return false;
    }

    Task t = seedTask;
    t.title = t.title.trimmed();
    if (t.title.isEmpty()) {
        return false;
    }
    if (t.listName.trimmed().isEmpty()) {
        t.listName = QStringLiteral("默认");
    }

    if (!m_db->insertTask(t)) {
        return false;
    }

    beginInsertRows(QModelIndex(), m_tasks.size(), m_tasks.size());
    m_tasks.push_back(t);
    endInsertRows();

    createdTask = t;
    resortAndRefreshAll();
    return true;
}

bool TaskListModel::restoreTask(const Task &task) {
    if (!m_db || !m_db->isOpen()) {
        return false;
    }
    if (!m_db->upsertTask(task)) {
        return false;
    }

    const int existing = indexOfTaskId(task.id);
    if (existing >= 0) {
        m_tasks[existing] = task;
        resortAndRefreshAll();
        return true;
    }

    beginInsertRows(QModelIndex(), m_tasks.size(), m_tasks.size());
    m_tasks.push_back(task);
    endInsertRows();
    resortAndRefreshAll();
    return true;
}

bool TaskListModel::deleteTaskById(int taskId, Task *snapshot) {
    if (!m_db || !m_db->isOpen()) {
        return false;
    }
    const int row = indexOfTaskId(taskId);
    if (row < 0) {
        return false;
    }
    if (snapshot) {
        *snapshot = m_tasks.at(row);
    }
    if (!m_db->deleteTask(taskId)) {
        return false;
    }

    beginRemoveRows(QModelIndex(), row, row);
    m_tasks.removeAt(row);
    endRemoveRows();
    emit statsChanged();
    return true;
}

QList<Task> TaskListModel::deleteCompletedWithSnapshots() {
    QList<Task> snapshots;
    if (!m_db || !m_db->isOpen()) {
        return snapshots;
    }

    snapshots = m_db->fetchCompletedTasks();
    if (snapshots.isEmpty()) {
        return snapshots;
    }
    if (!m_db->deleteCompletedTasks()) {
        snapshots.clear();
        return snapshots;
    }

    beginResetModel();
    QList<Task> kept;
    kept.reserve(m_tasks.size());
    for (const auto &t : m_tasks) {
        if (!t.completed) {
            kept.push_back(t);
        }
    }
    m_tasks = std::move(kept);
    sortInternal();
    endResetModel();
    emit statsChanged();
    return snapshots;
}

bool TaskListModel::clearCompleted() {
    if (!m_db || !m_db->isOpen()) {
        return false;
    }
    if (!m_db->deleteCompletedTasks()) {
        return false;
    }

    beginResetModel();
    QList<Task> kept;
    kept.reserve(m_tasks.size());
    for (const auto &t : m_tasks) {
        if (!t.completed) {
            kept.push_back(t);
        }
    }
    m_tasks = std::move(kept);
    endResetModel();
    emit statsChanged();
    return true;
}

int TaskListModel::rowForTaskId(int taskId) const {
    return indexOfTaskId(taskId);
}

Task TaskListModel::taskAtRow(int row) const {
    if (row < 0 || row >= m_tasks.size()) {
        return {};
    }
    return m_tasks.at(row);
}

int TaskListModel::rowCount(const QModelIndex &parent) const {
    if (parent.isValid()) {
        return 0;
    }
    return m_tasks.size();
}

QVariant TaskListModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tasks.size()) {
        return {};
    }
    const Task &t = m_tasks.at(index.row());

    switch (role) {
        case Qt::DisplayRole:
        case Qt::EditRole:
            return t.title;
        case Qt::CheckStateRole:
            return t.completed ? Qt::Checked : Qt::Unchecked;
        case Qt::ForegroundRole:
            if (t.completed) {
                static const QBrush kCompletedBrush(QColor(0x88, 0x80, 0x78));
                return kCompletedBrush;
            }
            return {};
        case Qt::FontRole: {
            if (t.completed) {
                static const QFont kCompletedFont = [] {
                    QFont f;
                    f.setStrikeOut(true);
                    return f;
                }();
                return kCompletedFont;
            }
            return QVariant();
        }
        case TaskIdRole:
            return t.id;
        case CompletedRole:
            return t.completed;
        case DescriptionRole:
            return t.description;
        case PriorityRole:
            return t.priority;
        case DueDateRole:
            return t.dueDate;
        case CreatedAtRole:
            return t.createdAt;
        case CompletedAtRole:
            return t.completedAt;
        case ListNameRole:
            return t.listName;
        case StarredRole:
            return t.starred;
        case SortOrderRole:
            return t.sortOrder;
        default:
            return {};
    }
}

bool TaskListModel::setData(const QModelIndex &index, const QVariant &value, int role) {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_tasks.size()) {
        return false;
    }
    Task &t = m_tasks[index.row()];

    if (role == Qt::EditRole) {
        const QString newTitle = value.toString().trimmed();
        if (newTitle.isEmpty() || newTitle == t.title) {
            return false;
        }
        if (!m_db || !m_db->updateTaskTitle(t.id, newTitle)) {
            return false;
        }
        t.title = newTitle;
        emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
        return true;
    }

    if (role == Qt::CheckStateRole) {
        const bool completed = (value.toInt() == Qt::Checked);
        if (completed == t.completed) {
            return true;
        }
        const QDateTime completedAt = completed ? QDateTime::currentDateTimeUtc() : QDateTime();
        if (!m_db || !m_db->updateTaskCompleted(t.id, completed, completedAt)) {
            return false;
        }
        t.completed = completed;
        t.completedAt = completedAt;

        resortAndRefreshAll();
        return true;
    }

    return false;
}

Qt::ItemFlags TaskListModel::flags(const QModelIndex &index) const {
    if (!index.isValid()) {
        return Qt::ItemIsDropEnabled;
    }
    // Check/toggle is handled via commands (undo/redo), not default CheckStateRole editing.
    Qt::ItemFlags flags = Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsEditable | Qt::ItemIsDropEnabled;
    if (m_sortMode == SortMode::Manual) {
        flags |= Qt::ItemIsDragEnabled;
    }
    return flags;
}

bool TaskListModel::removeRows(int row, int count, const QModelIndex &parent) {
    if (parent.isValid() || count <= 0 || row < 0 || row + count > m_tasks.size()) {
        return false;
    }

    for (int i = 0; i < count; ++i) {
        const int taskId = m_tasks.at(row + i).id;
        if (!m_db || !m_db->deleteTask(taskId)) {
            return false;
        }
    }

    beginRemoveRows(QModelIndex(), row, row + count - 1);
    for (int i = 0; i < count; ++i) {
        m_tasks.removeAt(row);
    }
    endRemoveRows();
    emit statsChanged();
    return true;
}

QHash<int, QByteArray> TaskListModel::roleNames() const {
    auto names = QAbstractListModel::roleNames();
    names[TaskIdRole] = "taskId";
    names[CompletedRole] = "completed";
    names[DescriptionRole] = "description";
    names[PriorityRole] = "priority";
    names[DueDateRole] = "dueDate";
    names[CreatedAtRole] = "createdAt";
    names[CompletedAtRole] = "completedAt";
    names[ListNameRole] = "listName";
    names[StarredRole] = "starred";
    names[SortOrderRole] = "sortOrder";
    return names;
}

void TaskListModel::sortInternal() {
    std::stable_sort(m_tasks.begin(), m_tasks.end(), [this](const Task &a, const Task &b) {
        if (a.completed != b.completed) {
            return a.completed < b.completed;
        }

        if (m_sortMode == SortMode::Priority && a.priority != b.priority) {
            return a.priority > b.priority;
        }
        if (m_sortMode == SortMode::DueDate) {
            const bool aHasDue = a.dueDate.isValid();
            const bool bHasDue = b.dueDate.isValid();
            if (aHasDue != bHasDue) {
                return aHasDue;
            }
            if (aHasDue && a.dueDate != b.dueDate) {
                return a.dueDate < b.dueDate;
            }
        }
        if (m_sortMode == SortMode::CreatedAt && a.createdAt != b.createdAt) {
            return a.createdAt < b.createdAt;
        }
        if (m_sortMode == SortMode::Manual && a.sortOrder != b.sortOrder) {
            return a.sortOrder < b.sortOrder;
        }
        return a.createdAt < b.createdAt;
    });
}

void TaskListModel::resortAndRefreshAll() {
    if (m_pagingEnabled) {
        // Paging mode needs stable ordering across pages; simplest correct strategy:
        // reload the first page from the DB.
        reloadFromDatabase();
        return;
    }
    layoutAboutToBeChanged();
    sortInternal();
    layoutChanged();
    if (rowCount() > 0) {
        emit dataChanged(index(0), index(rowCount() - 1));
    }
    emit statsChanged();
}

bool TaskListModel::canFetchMore(const QModelIndex &parent) const {
    if (!m_pagingEnabled) {
        return false;
    }
    if (parent.isValid()) {
        return false;
    }
    return m_loadedCount < m_totalCount;
}

void TaskListModel::fetchMore(const QModelIndex &parent) {
    if (!canFetchMore(parent)) {
        return;
    }
    if (!m_db || !m_db->isOpen()) {
        return;
    }

    const int offset = m_loadedCount;
    const int remaining = m_totalCount - m_loadedCount;
    const int limit = qMin(m_fetchLimit, remaining);
    if (limit <= 0) {
        return;
    }

    const QList<Task> nextPage = m_db->fetchTasksPage(offset, limit, static_cast<TaskDatabase::SortMode>(m_sortMode));
    if (nextPage.isEmpty()) {
        // Defensive: if DB returned nothing, assume no further rows.
        m_loadedCount = m_totalCount;
        return;
    }

    const int startRow = m_loadedCount;
    const int endRow = m_loadedCount + nextPage.size() - 1;
    beginInsertRows(QModelIndex(), startRow, endRow);
    m_tasks.append(nextPage);
    m_loadedCount += nextPage.size();
    endInsertRows();
    emit statsChanged();
}

int TaskListModel::indexOfTaskId(int id) const {
    for (int i = 0; i < m_tasks.size(); ++i) {
        if (m_tasks.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

bool TaskListModel::updateTaskDetails(int taskId,
                                      const QString &description,
                                      int priority,
                                      const QDateTime &dueDate,
                                      const QString &listName,
                                      bool starred,
                                      const QDateTime &reminderAt) {
    const int row = indexOfTaskId(taskId);
    if (row < 0 || !m_db || !m_db->isOpen()) {
        return false;
    }
    Task updated = m_tasks.at(row);
    updated.description = description;
    updated.priority = qBound(0, priority, 3);
    updated.dueDate = dueDate;
    updated.listName = listName.trimmed().isEmpty() ? QStringLiteral("默认") : listName.trimmed();
    updated.starred = starred;
    updated.reminderAt = reminderAt;
    updated.reminderAcknowledged = !reminderAt.isValid();
    updated.updatedAt = QDateTime::currentDateTimeUtc();

    if (!m_db->upsertTask(updated)) {
        return false;
    }
    m_tasks[row] = updated;
    resortAndRefreshAll();
    return true;
}

bool TaskListModel::moveRows(const QModelIndex &sourceParent,
                             int sourceRow,
                             int count,
                             const QModelIndex &destinationParent,
                             int destinationChild) {
    if (m_sortMode != SortMode::Manual) {
        return false;
    }
    if (sourceParent.isValid() || destinationParent.isValid() || count != 1 || sourceRow < 0 || sourceRow >= m_tasks.size()) {
        return false;
    }
    if (destinationChild < 0 || destinationChild > m_tasks.size()) {
        return false;
    }
    if (destinationChild == sourceRow || destinationChild == sourceRow + 1) {
        return false;
    }

    beginMoveRows(sourceParent, sourceRow, sourceRow, destinationParent, destinationChild);
    const int destinationRow = destinationChild > sourceRow ? destinationChild - 1 : destinationChild;
    Task moved = m_tasks.takeAt(sourceRow);
    m_tasks.insert(destinationRow, moved);
    endMoveRows();

    for (int i = 0; i < m_tasks.size(); ++i) {
        m_tasks[i].sortOrder = i + 1;
    }
    if (!m_db->updateTaskOrder(m_tasks)) {
        return false;
    }
    emit tasksReordered();
    emit statsChanged();
    return true;
}

Qt::DropActions TaskListModel::supportedDropActions() const {
    return Qt::MoveAction;
}

void TaskListModel::setSortMode(SortMode sortMode) {
    if (m_sortMode == sortMode) {
        return;
    }
    m_sortMode = sortMode;
    resortAndRefreshAll();
}

