#pragma once

#include <QPainterPath>
#include <QStyledItemDelegate>

class QUndoStack;
class TaskListModel;
class QVariantAnimation;

class InkTaskDelegate final : public QStyledItemDelegate {
    Q_OBJECT

public:
    InkTaskDelegate(TaskListModel *model, QUndoStack *undo, QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool editorEvent(QEvent *event,
                     QAbstractItemModel *model,
                     const QStyleOptionViewItem &option,
                     const QModelIndex &index) override;

    QWidget *createEditor(QWidget *parent,
                          const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    void triggerDeleteAnimation(int taskId);

signals:
    void completionToggled(int taskId, bool nowCompleted);

private:
    QRect circleRect(const QStyleOptionViewItem &option) const;
    QRect contentRect(const QStyleOptionViewItem &option) const;
    void paintInkHoverStroke(QPainter *painter, const QRect &rect, quint64 key) const;
    void startInsertAnimForTaskIds(const QList<int> &taskIds);

    TaskListModel *m_taskModel = nullptr;
    QUndoStack *m_undo = nullptr;

    // Simple cache for hover strokes (keyed by size).
    mutable QSize m_cachedStrokeSize;
    mutable QPainterPath m_cachedStrokePath;

    // Insert animation per taskId: 0..1
    mutable QHash<int, qreal> m_insertProgress;
    mutable QHash<int, QVariantAnimation *> m_insertAnims;
    mutable QHash<int, qreal> m_deleteProgress;
    mutable QHash<int, QVariantAnimation *> m_deleteAnims;
};

