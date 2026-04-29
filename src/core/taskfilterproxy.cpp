#include "taskfilterproxy.h"

#include "tasklistmodel.h"

TaskFilterProxy::TaskFilterProxy(QObject *parent) : QSortFilterProxyModel(parent) {
    setDynamicSortFilter(true);
    setFilterCaseSensitivity(Qt::CaseInsensitive);
}

void TaskFilterProxy::setKeyword(const QString &keyword) {
    const QString normalized = keyword.trimmed();
    if (m_keyword == normalized) {
        return;
    }
    beginFilterChange();
    m_keyword = normalized;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

void TaskFilterProxy::setListFilter(const QString &listName) {
    if (m_listFilter == listName) {
        return;
    }
    beginFilterChange();
    m_listFilter = listName;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

void TaskFilterProxy::setPriorityFilter(int priority) {
    if (m_priorityFilter == priority) {
        return;
    }
    beginFilterChange();
    m_priorityFilter = priority;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

void TaskFilterProxy::setCompletionFilter(CompletionFilter filter) {
    if (m_completionFilter == filter) {
        return;
    }
    beginFilterChange();
    m_completionFilter = filter;
    endFilterChange(QSortFilterProxyModel::Direction::Rows);
}

bool TaskFilterProxy::filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const {
    if (!sourceModel()) {
        return false;
    }
    const QModelIndex idx = sourceModel()->index(sourceRow, 0, sourceParent);
    if (!idx.isValid()) {
        return false;
    }

    if (!m_keyword.isEmpty()) {
        const QString title = idx.data(Qt::DisplayRole).toString();
        if (!title.contains(m_keyword, Qt::CaseInsensitive)) {
            const QString desc = idx.data(TaskListModel::DescriptionRole).toString();
            if (!desc.contains(m_keyword, Qt::CaseInsensitive)) {
                return false;
            }
        }
    }

    if (!m_listFilter.isEmpty() && m_listFilter != QStringLiteral("全部")) {
        const QString list = idx.data(TaskListModel::ListNameRole).toString();
        if (list != m_listFilter) {
            return false;
        }
    }

    if (m_priorityFilter >= 0) {
        const int priority = idx.data(TaskListModel::PriorityRole).toInt();
        if (priority != m_priorityFilter) {
            return false;
        }
    }

    if (m_completionFilter != CompletionFilter::All) {
        const bool completed = idx.data(TaskListModel::CompletedRole).toBool();
        if (m_completionFilter == CompletionFilter::PendingOnly && completed) {
            return false;
        }
        if (m_completionFilter == CompletionFilter::CompletedOnly && !completed) {
            return false;
        }
    }

    return true;
}

bool TaskFilterProxy::lessThan(const QModelIndex &left, const QModelIndex &right) const {
    const bool leftCompleted = left.data(TaskListModel::CompletedRole).toBool();
    const bool rightCompleted = right.data(TaskListModel::CompletedRole).toBool();
    if (leftCompleted != rightCompleted) {
        return !leftCompleted;
    }
    return QSortFilterProxyModel::lessThan(left, right);
}
