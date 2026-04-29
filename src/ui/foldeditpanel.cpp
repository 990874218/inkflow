#include "foldeditpanel.h"

#include <QHBoxLayout>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QVBoxLayout>
#include <QUndoStack>

#include "core/tasklistmodel.h"
#include "ui/commands.h"

FoldEditPanel::FoldEditPanel(TaskListModel *model, QUndoStack *undo, QWidget *parent)
    : QWidget(parent), m_model(model), m_undo(undo) {
    setObjectName(QStringLiteral("FoldEditPanel"));
    setAttribute(Qt::WA_StyledBackground, true);
    setFocusPolicy(Qt::StrongFocus);

    setFixedWidth(m_panelWidth);
    hide();

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(14, 14, 14, 14);
    root->setSpacing(10);

    auto *top = new QHBoxLayout();
    top->setContentsMargins(0, 0, 0, 0);
    top->setSpacing(8);

    auto *title = new QLabel(tr("书写详情"), this);
    title->setObjectName(QStringLiteral("FoldEditTitle"));
    top->addWidget(title, 1);

    m_closeBtn = new QPushButton(tr("✕"), this);
    m_closeBtn->setObjectName(QStringLiteral("FoldEditClose"));
    m_closeBtn->setFixedSize(28, 28);
    m_closeBtn->setCursor(Qt::PointingHandCursor);
    top->addWidget(m_closeBtn, 0, Qt::AlignRight);
    root->addLayout(top);

    auto *label = new QLabel(tr("墨题"), this);
    root->addWidget(label);

    m_titleEdit = new QLineEdit(this);
    m_titleEdit->setObjectName(QStringLiteral("FoldEditTitleEdit"));
    m_titleEdit->setPlaceholderText(tr("写下标题…"));
    root->addWidget(m_titleEdit);

    auto *descLabel = new QLabel(tr("批注"), this);
    root->addWidget(descLabel);
    m_descEdit = new QLineEdit(this);
    m_descEdit->setPlaceholderText(tr("可写备注…"));
    root->addWidget(m_descEdit);

    auto *metaRow1 = new QHBoxLayout();
    metaRow1->setContentsMargins(0, 0, 0, 0);
    metaRow1->setSpacing(8);
    m_listCombo = new QComboBox(this);
    m_listCombo->addItems({tr("默认"), tr("工作"), tr("生活"), tr("修心")});
    m_priorityCombo = new QComboBox(this);
    m_priorityCombo->addItems({tr("无"), tr("低"), tr("中"), tr("高")});
    metaRow1->addWidget(m_listCombo, 1);
    metaRow1->addWidget(m_priorityCombo, 1);
    root->addLayout(metaRow1);

    auto *metaRow2 = new QHBoxLayout();
    metaRow2->setContentsMargins(0, 0, 0, 0);
    metaRow2->setSpacing(8);
    m_dueEdit = new QDateTimeEdit(this);
    m_dueEdit->setDisplayFormat(QStringLiteral("yyyy.MM.dd HH:mm"));
    m_dueEdit->setCalendarPopup(true);
    m_starredCheck = new QCheckBox(tr("星标"), this);
    metaRow2->addWidget(m_dueEdit, 1);
    metaRow2->addWidget(m_starredCheck, 0);
    root->addLayout(metaRow2);

    root->addStretch(1);

    auto *btnRow = new QHBoxLayout();
    btnRow->setContentsMargins(0, 0, 0, 0);
    btnRow->setSpacing(8);

    m_saveBtn = new QPushButton(tr("存墨"), this);
    m_saveBtn->setCursor(Qt::PointingHandCursor);
    m_cancelBtn = new QPushButton(tr("弃笔"), this);
    m_cancelBtn->setCursor(Qt::PointingHandCursor);
    btnRow->addWidget(m_saveBtn, 1);
    btnRow->addWidget(m_cancelBtn, 1);
    root->addLayout(btnRow);

    m_anim = new QPropertyAnimation(this, "pos", this);
    m_anim->setDuration(350);
    m_anim->setEasingCurve(QEasingCurve::OutBack);
    connect(m_anim, &QPropertyAnimation::finished, this, [this] {
        if (!m_open) {
            hide();
        }
    });

    connect(m_closeBtn, &QPushButton::clicked, this, &FoldEditPanel::closePanel);
    connect(m_cancelBtn, &QPushButton::clicked, this, &FoldEditPanel::closePanel);
    connect(m_saveBtn, &QPushButton::clicked, this, &FoldEditPanel::submitIfChanged);
    connect(m_titleEdit, &QLineEdit::returnPressed, this, &FoldEditPanel::submitIfChanged);
}

void FoldEditPanel::reposition() {
    applyGeometryForState(m_open);
}

void FoldEditPanel::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    applyGeometryForState(m_open);
}

void FoldEditPanel::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        closePanel();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void FoldEditPanel::applyGeometryForState(bool open) {
    if (!parentWidget()) {
        return;
    }
    const int h = parentWidget()->height();
    setFixedHeight(h);

    const int xShown = parentWidget()->width() - width();
    const int xHidden = parentWidget()->width() + 8;
    move(open ? xShown : xHidden, 0);
}

void FoldEditPanel::setOpen(bool open) {
    if (open == m_open) {
        return;
    }
    m_open = open;
    emit openChanged(m_open);
}

void FoldEditPanel::openForIndex(const QModelIndex &index) {
    if (!m_model || !m_undo || !index.isValid()) {
        return;
    }

    m_index = QPersistentModelIndex(index);
    m_titleEdit->setText(index.data(Qt::EditRole).toString());
    m_descEdit->setText(index.data(TaskListModel::DescriptionRole).toString());
    const QString listName = index.data(TaskListModel::ListNameRole).toString();
    const int listIdx = m_listCombo->findText(listName);
    m_listCombo->setCurrentIndex(listIdx >= 0 ? listIdx : 0);
    m_priorityCombo->setCurrentIndex(qBound(0, index.data(TaskListModel::PriorityRole).toInt(), 3));
    m_starredCheck->setChecked(index.data(TaskListModel::StarredRole).toBool());
    const QDateTime due = index.data(TaskListModel::DueDateRole).toDateTime();
    m_dueEdit->setDateTime(due.isValid() ? due.toLocalTime()
                                         : QDateTime::currentDateTime().addDays(1).date().startOfDay().addSecs(18 * 3600));
    m_titleEdit->selectAll();

    if (!parentWidget()) {
        return;
    }

    m_anim->stop();

    setOpen(true);
    show();
    raise();
    applyGeometryForState(false); // ensure start from hidden

    const QPoint from = pos();
    const QPoint to = QPoint(parentWidget()->width() - width(), 0);
    m_anim->setStartValue(from);
    m_anim->setEndValue(to);
    m_anim->setEasingCurve(QEasingCurve::OutBack);
    m_anim->start();

    setFocus();
    m_titleEdit->setFocus();
}

void FoldEditPanel::closePanel() {
    if (!parentWidget() || !m_open) {
        setOpen(false);
        hide();
        return;
    }

    m_anim->stop();

    const QPoint from = pos();
    const QPoint to = QPoint(parentWidget()->width() + 8, 0);
    m_anim->setStartValue(from);
    m_anim->setEndValue(to);
    m_anim->setEasingCurve(QEasingCurve::InCubic);

    setOpen(false);
    m_anim->start();
}

void FoldEditPanel::toggleForIndex(const QModelIndex &index) {
    if (m_open) {
        closePanel();
    } else {
        openForIndex(index);
    }
}

void FoldEditPanel::submitIfChanged() {
    if (!m_model || !m_undo || !m_index.isValid()) {
        closePanel();
        return;
    }

    const QString newTitle = m_titleEdit->text().trimmed();
    const QString oldTitle = m_index.data(Qt::DisplayRole).toString();
    const int taskId = m_index.data(TaskListModel::TaskIdRole).toInt();
    if (!newTitle.isEmpty() && newTitle != oldTitle) {
        m_undo->push(new EditTitleCommand(m_model, taskId, newTitle));
    }
    m_model->updateTaskDetails(taskId,
                               m_descEdit->text().trimmed(),
                               m_priorityCombo->currentIndex(),
                               m_dueEdit->dateTime().toUTC(),
                               m_listCombo->currentText(),
                               m_starredCheck->isChecked(),
                               QDateTime());
    closePanel();
}

