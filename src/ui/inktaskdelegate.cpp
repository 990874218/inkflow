#include "inktaskdelegate.h"

#include <QApplication>
#include <QAbstractItemView>
#include <QDateTime>
#include <QEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QStyle>
#include <QVariantAnimation>
#include <QUndoStack>
#include <cmath>

#include "core/tasklistmodel.h"
#include "ui/commands.h"

InkTaskDelegate::InkTaskDelegate(TaskListModel *model, QUndoStack *undo, QObject *parent)
    : QStyledItemDelegate(parent), m_taskModel(model), m_undo(undo) {
    if (!m_taskModel) {
        return;
    }

    connect(m_taskModel, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &, int first, int last) {
        QList<int> ids;
        ids.reserve(last - first + 1);
        for (int row = first; row <= last; ++row) {
            const QModelIndex idx = m_taskModel->index(row, 0);
            const int taskId = idx.data(TaskListModel::TaskIdRole).toInt();
            if (taskId > 0) {
                ids.push_back(taskId);
            }
        }
        startInsertAnimForTaskIds(ids);
    });
}

QRect InkTaskDelegate::circleRect(const QStyleOptionViewItem &option) const {
    const int size = 14;
    const int leftPad = 8;
    const int y = option.rect.center().y() - size / 2;
    return QRect(option.rect.left() + leftPad, y, size, size);
}

QRect InkTaskDelegate::contentRect(const QStyleOptionViewItem &option) const {
    const QRect c = circleRect(option);
    const int textLeft = c.right() + 8;
    return QRect(textLeft, option.rect.top(), qMax(0, option.rect.right() - 10 - textLeft), option.rect.height());
}

void InkTaskDelegate::paintInkHoverStroke(QPainter *painter, const QRect &rect, quint64 key) const {
    // Cache by size only (good enough for v0.4). Key keeps deterministic slight variation per-row.
    if (m_cachedStrokeSize != rect.size() || m_cachedStrokePath.isEmpty()) {
        m_cachedStrokeSize = rect.size();
        m_cachedStrokePath = {};

        const int h = rect.height();
        const int mid = rect.center().y();
        const int top = mid - qMax(6, h / 4);
        const int bottom = mid + qMax(6, h / 4);

        auto jitter = [key](int i, int amp) {
            // tiny deterministic jitter
            const quint64 x = (key ^ (0x9E3779B97F4A7C15ull * (quint64)(i + 1))) >> 33;
            return (int)(x % (quint64)(amp * 2 + 1)) - amp;
        };

        const int left = rect.left();
        const int right = rect.right();
        const int w = rect.width();
        const int step = qMax(24, w / 5);

        QPainterPath p;
        p.moveTo(left, mid);
        for (int x = left; x <= right; x += step) {
            const int y = mid + jitter((x - left) / step, 3);
            const int cx = x + step / 2;
            const int cy = mid + jitter((x - left) / step + 7, 4);
            p.quadTo(QPointF(cx, cy), QPointF(qMin(x + step, right), y));
        }

        QPainterPath mask;
        mask.addRoundedRect(QRectF(left, top, w, bottom - top), 10, 10);

        QPainterPathStroker stroker;
        stroker.setWidth(bottom - top);
        stroker.setCapStyle(Qt::RoundCap);
        stroker.setJoinStyle(Qt::RoundJoin);
        const QPainterPath stroke = stroker.createStroke(p);

        m_cachedStrokePath = mask.intersected(stroke);
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(240, 229, 216, 160)); // 洒金宣 hover 底
    painter->translate(rect.topLeft());
    painter->drawPath(m_cachedStrokePath);
    painter->restore();
}

void InkTaskDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const {
    QStyleOptionViewItem opt(option);
    initStyleOption(&opt, index);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Insert "fall + fade" animation (render-only).
    const int taskId = index.data(TaskListModel::TaskIdRole).toInt();
    const auto it = m_insertProgress.constFind(taskId);
    if (it != m_insertProgress.constEnd()) {
        const qreal p = qBound<qreal>(0.0, it.value(), 1.0);
        const qreal inv = 1.0 - p;
        painter->setOpacity(painter->opacity() * (0.25 + 0.75 * p));
        painter->translate(0, inv * 16.0);
    }
    const auto deleteIt = m_deleteProgress.constFind(taskId);
    if (deleteIt != m_deleteProgress.constEnd()) {
        const qreal p = qBound<qreal>(0.0, deleteIt.value(), 1.0);
        painter->setOpacity(painter->opacity() * (1.0 - p));
        painter->translate(0, p * 22.0);
    }

    const QWidget *widget = opt.widget;
    QStyle *style = widget ? widget->style() : QApplication::style();
    style->drawPrimitive(QStyle::PE_PanelItemViewItem, &opt, painter, widget);

    const bool completed = index.data(TaskListModel::CompletedRole).toBool();
    const int priority = index.data(TaskListModel::PriorityRole).toInt();
    const QDateTime createdAt = index.data(TaskListModel::CreatedAtRole).toDateTime();
    const QDateTime dueDate = index.data(TaskListModel::DueDateRole).toDateTime();
    const QDateTime completedAt = index.data(TaskListModel::CompletedAtRole).toDateTime();
    const QString listName = index.data(TaskListModel::ListNameRole).toString();
    const bool starred = index.data(TaskListModel::StarredRole).toBool();
    const QString description = index.data(TaskListModel::DescriptionRole).toString();
    const QString title = index.data(Qt::DisplayRole).toString();

    const QRect c = circleRect(opt);
    const QColor ink(0x3C, 0x32, 0x2A);
    const QColor doneInk(0x88, 0x80, 0x78);
    const QColor sepInk(0xE0, 0xD5, 0xC5);

    const QRect textRect = contentRect(opt);

    if (opt.state & QStyle::State_MouseOver) {
        const quint64 key = (quint64)index.data(TaskListModel::TaskIdRole).toInt();
        paintInkHoverStroke(painter, textRect.adjusted(-4, 4, 0, -4), key);
    }

    // completed separator hint
    if (completed) {
        painter->save();
        painter->setPen(QPen(QColor(sepInk.red(), sepInk.green(), sepInk.blue(), 220), 1));
        painter->drawLine(opt.rect.left() + 12, opt.rect.top(), opt.rect.right() - 12, opt.rect.top());
        painter->restore();
    }

    const bool urgent = dueDate.isValid() && dueDate <= QDateTime::currentDateTimeUtc() && !completed;

    // “墨圈”圆圈：外圈 + 内点（完成为淡墨实心）
    painter->save();
    QPen ringPen(completed ? doneInk : (urgent ? QColor(0xC9, 0x4A, 0x3A) : ink));
    ringPen.setWidthF(1.8);
    painter->setPen(ringPen);
    painter->setBrush(Qt::NoBrush);
    painter->drawEllipse(c);
    if (urgent) {
        painter->setPen(QPen(QColor(0xC9, 0x4A, 0x3A, 120), 1.2));
        painter->drawEllipse(c.adjusted(-3, -3, 3, 3));
        const qreal pulse = 0.55 + 0.45 * (0.5 + 0.5 * std::sin(QDateTime::currentMSecsSinceEpoch() / 180.0));
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(0xC9, 0x4A, 0x3A, static_cast<int>(55 * pulse)));
        painter->drawEllipse(c.adjusted(-6, -6, 6, 6));
    }

    const QRect inner = c.adjusted(4, 4, -4, -4);
    painter->setPen(Qt::NoPen);
    QColor innerColor = QColor(ink.red(), ink.green(), ink.blue(), 80);
    if (priority >= 3) {
        innerColor = QColor(0xC9, 0x4A, 0x3A, 180);
    } else if (priority == 2) {
        innerColor = QColor(0xC7, 0x91, 0x4A, 160);
    } else if (priority == 1) {
        innerColor = QColor(0x6B, 0x8E, 0x6B, 150);
    }
    painter->setBrush(completed ? QBrush(doneInk) : QBrush(innerColor));
    painter->drawEllipse(inner);
    if (completed && completedAt.isValid()) {
        const qint64 ageMs = completedAt.msecsTo(QDateTime::currentDateTimeUtc());
        if (ageMs >= 0 && ageMs <= 1600) {
            const qreal t = qBound<qreal>(0.0, ageMs / 1600.0, 1.0);
            painter->setBrush(QColor(212, 175, 55, static_cast<int>((1.0 - t) * 110)));
            painter->drawEllipse(c.adjusted(-8, -8, 8, 8));
        }
    }
    painter->restore();

    QString priorityText = QStringLiteral("无");
    if (priority == 1) {
        priorityText = QStringLiteral("低");
    } else if (priority == 2) {
        priorityText = QStringLiteral("中");
    } else if (priority >= 3) {
        priorityText = QStringLiteral("高");
    }
    QString subtitle = QStringLiteral("%1 · %2").arg(listName.isEmpty() ? QStringLiteral("默认") : listName, priorityText);
    if (starred) {
        subtitle += QStringLiteral(" · 星标");
    }
    if (createdAt.isValid()) {
        subtitle += QStringLiteral(" · 建:%1").arg(createdAt.toLocalTime().toString(QStringLiteral("MM-dd HH:mm")));
    }
    if (dueDate.isValid()) {
        subtitle += QStringLiteral(" · 截:%1").arg(dueDate.toLocalTime().toString(QStringLiteral("MM-dd HH:mm")));
    }
    if (!description.isEmpty()) {
        subtitle += QStringLiteral(" · %1").arg(description.left(12));
    }

    QFont titleFont = opt.font;
    titleFont.setStrikeOut(completed);
    titleFont.setLetterSpacing(QFont::AbsoluteSpacing, 0.6);
    painter->setFont(titleFont);
    // Pending task text should follow current theme colors; using a fixed dark ink
    // makes it hard to read in dark mode.
    painter->setPen(completed ? doneInk : opt.palette.color(QPalette::WindowText));
    painter->drawText(textRect.adjusted(0, -8, 0, -2), Qt::AlignLeft | Qt::AlignVCenter, title);

    QFont metaFont = opt.font;
    metaFont.setPointSizeF(qMax(8.0, metaFont.pointSizeF() - 1.0));
    painter->setFont(metaFont);
    if (completed) {
        painter->setPen(QColor(136, 128, 120, 180));
    } else {
        QColor subtitleInk = opt.palette.color(QPalette::WindowText);
        subtitleInk.setAlpha(190);
        painter->setPen(subtitleInk);
    }
    painter->drawText(textRect.adjusted(0, 12, 0, 4), Qt::AlignLeft | Qt::AlignVCenter, subtitle);

    painter->restore();
}

void InkTaskDelegate::startInsertAnimForTaskIds(const QList<int> &taskIds) {
    if (taskIds.isEmpty()) {
        return;
    }

    auto *view = qobject_cast<QAbstractItemView *>(parent());

    for (const int taskId : taskIds) {
        if (taskId <= 0) {
            continue;
        }

        if (auto *existing = m_insertAnims.value(taskId, nullptr)) {
            existing->stop();
            existing->deleteLater();
        }

        m_insertProgress[taskId] = 0.0;

        auto *anim = new QVariantAnimation(const_cast<InkTaskDelegate *>(this));
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->setDuration(300);
        anim->setEasingCurve(QEasingCurve::OutCubic);

        connect(anim, &QVariantAnimation::valueChanged, this, [this, taskId, view](const QVariant &v) {
            m_insertProgress[taskId] = v.toReal();
            if (view && view->viewport()) {
                view->viewport()->update();
            }
        });

        connect(anim, &QVariantAnimation::finished, this, [this, taskId, view] {
            m_insertProgress.remove(taskId);
            if (auto *a = m_insertAnims.take(taskId)) {
                a->deleteLater();
            }
            if (view && view->viewport()) {
                view->viewport()->update();
            }
        });

        m_insertAnims[taskId] = anim;
        anim->start();
    }
}

bool InkTaskDelegate::editorEvent(QEvent *event,
                                 QAbstractItemModel *model,
                                 const QStyleOptionViewItem &option,
                                 const QModelIndex &index) {
    (void)model;
    if (!m_taskModel || !m_undo) {
        return QStyledItemDelegate::editorEvent(event, model, option, index);
    }

    if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease) {
        auto *me = static_cast<QMouseEvent *>(event);
        if (me->button() != Qt::LeftButton) {
            return true;
        }
        if (circleRect(option).contains(me->pos())) {
            if (event->type() == QEvent::MouseButtonPress) {
                return true;
            }
            const int taskId = index.data(TaskListModel::TaskIdRole).toInt();
            const bool completed = index.data(TaskListModel::CompletedRole).toBool();
            const bool nowCompleted = !completed;
            m_undo->push(new ToggleCompletedCommand(m_taskModel, taskId, nowCompleted));
            emit completionToggled(taskId, nowCompleted);
            return true;
        }
    }

    return QStyledItemDelegate::editorEvent(event, model, option, index);
}

QWidget *InkTaskDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option, const QModelIndex &index) const {
    (void)option;
    (void)index;
    auto *edit = new QLineEdit(parent);
    edit->setFrame(false);
    return edit;
}

void InkTaskDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const {
    auto *edit = qobject_cast<QLineEdit *>(editor);
    if (!edit) {
        return;
    }
    edit->setText(index.data(Qt::EditRole).toString());
    edit->selectAll();
}

void InkTaskDelegate::setModelData(QWidget *editor, QAbstractItemModel *model, const QModelIndex &index) const {
    (void)model;
    auto *edit = qobject_cast<QLineEdit *>(editor);
    if (!edit || !m_taskModel || !m_undo) {
        return;
    }

    const QString newTitle = edit->text().trimmed();
    const QString oldTitle = index.data(Qt::DisplayRole).toString();
    if (newTitle.isEmpty() || newTitle == oldTitle) {
        return;
    }

    const int taskId = index.data(TaskListModel::TaskIdRole).toInt();
    m_undo->push(new EditTitleCommand(m_taskModel, taskId, newTitle));
}

QSize InkTaskDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const {
    QSize s = QStyledItemDelegate::sizeHint(option, index);
    s.setHeight(qMax(s.height(), 54));
    return s;
}

void InkTaskDelegate::triggerDeleteAnimation(int taskId) {
    if (taskId <= 0) {
        return;
    }
    auto *view = qobject_cast<QAbstractItemView *>(parent());
    if (auto *existing = m_deleteAnims.value(taskId, nullptr)) {
        existing->stop();
        existing->deleteLater();
    }
    m_deleteProgress[taskId] = 0.0;

    auto *anim = new QVariantAnimation(this);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    anim->setDuration(260);
    anim->setEasingCurve(QEasingCurve::InCubic);
    connect(anim, &QVariantAnimation::valueChanged, this, [this, taskId, view](const QVariant &v) {
        m_deleteProgress[taskId] = v.toReal();
        if (view && view->viewport()) {
            view->viewport()->update();
        }
    });
    connect(anim, &QVariantAnimation::finished, this, [this, taskId, view] {
        if (auto *a = m_deleteAnims.take(taskId)) {
            a->deleteLater();
        }
        m_deleteProgress.remove(taskId);
        if (view && view->viewport()) {
            view->viewport()->update();
        }
    });
    m_deleteAnims[taskId] = anim;
    anim->start();
}

