#pragma once

#include <QSortFilterProxyModel>

class TaskFilterProxy final : public QSortFilterProxyModel {
    Q_OBJECT

public:
    enum class CompletionFilter {
        All,
        PendingOnly,
        CompletedOnly
    };

    explicit TaskFilterProxy(QObject *parent = nullptr);

    void setKeyword(const QString &keyword);
    void setListFilter(const QString &listName);
    void setPriorityFilter(int priority);
    void setCompletionFilter(CompletionFilter filter);

    QString keyword() const { return m_keyword; }
    QString listFilter() const { return m_listFilter; }
    int priorityFilter() const { return m_priorityFilter; }
    CompletionFilter completionFilter() const { return m_completionFilter; }

protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex &sourceParent) const override;
    bool lessThan(const QModelIndex &left, const QModelIndex &right) const override;

private:
    QString m_keyword;
    QString m_listFilter;
    int m_priorityFilter = -1;
    CompletionFilter m_completionFilter = CompletionFilter::All;
};
