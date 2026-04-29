#include "inkaddbar.h"

#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QCheckBox>
#include <QComboBox>
#include <QDateTimeEdit>
#include <QToolButton>
#include <QVBoxLayout>

InkAddBar::InkAddBar(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("InkAddBar"));
    setFocusPolicy(Qt::StrongFocus);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    m_hint = new QLabel(tr("轻触落笔，添加新墨"), this);
    m_hint->setObjectName(QStringLiteral("InkAddHint"));
    m_hint->setAlignment(Qt::AlignCenter);
    root->addWidget(m_hint);

    m_editorWrap = new QWidget(this);
    m_editorWrap->setObjectName(QStringLiteral("InkAddEditorWrap"));
    auto *editorLayout = new QVBoxLayout(m_editorWrap);
    editorLayout->setContentsMargins(10, 8, 10, 8);
    editorLayout->setSpacing(6);

    auto *row = new QHBoxLayout();
    row->setSpacing(8);

    m_edit = new QLineEdit(m_editorWrap);
    m_edit->setObjectName(QStringLiteral("InkAddEdit"));
    m_edit->setPlaceholderText(tr("写下一个标题…"));
    row->addWidget(m_edit, 1);

    m_submit = new QToolButton(m_editorWrap);
    m_submit->setObjectName(QStringLiteral("InkAddSubmit"));
    m_submit->setText(tr("落笔"));
    row->addWidget(m_submit);
    editorLayout->addLayout(row);

    auto *metaRow = new QHBoxLayout();
    metaRow->setSpacing(6);
    m_listCombo = new QComboBox(m_editorWrap);
    m_listCombo->addItems({tr("默认"), tr("工作"), tr("生活"), tr("修心")});
    m_priorityCombo = new QComboBox(m_editorWrap);
    m_priorityCombo->addItems({tr("无"), tr("低"), tr("中"), tr("高")});
    m_starredCheck = new QCheckBox(tr("星标"), m_editorWrap);
    m_dueEdit = new QDateTimeEdit(m_editorWrap);
    m_dueEdit->setCalendarPopup(true);
    m_dueEdit->setDisplayFormat(QStringLiteral("yyyy.MM.dd HH:mm"));
    const QDateTime defaultDue = QDateTime::currentDateTime().addDays(1).date().startOfDay().addSecs(18 * 3600);
    m_dueEdit->setDateTime(defaultDue);
    metaRow->addWidget(m_listCombo, 1);
    metaRow->addWidget(m_priorityCombo, 1);
    metaRow->addWidget(m_dueEdit, 1);
    metaRow->addWidget(m_starredCheck, 0);
    editorLayout->addLayout(metaRow);

    m_descEdit = new QLineEdit(m_editorWrap);
    m_descEdit->setPlaceholderText(tr("备注（可选）"));
    editorLayout->addWidget(m_descEdit);

    root->addWidget(m_editorWrap);
    m_editorWrap->hide();

    connect(m_submit, &QToolButton::clicked, this, &InkAddBar::submitIfValid);
    connect(m_edit, &QLineEdit::returnPressed, this, &InkAddBar::submitIfValid);
}

void InkAddBar::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        enterEditMode();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void InkAddBar::keyPressEvent(QKeyEvent *event) {
    if (event->key() == Qt::Key_Escape) {
        exitEditMode();
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void InkAddBar::enterEditMode() {
    if (m_editing) {
        m_edit->setFocus();
        return;
    }
    m_editing = true;
    m_hint->hide();
    m_editorWrap->show();
    m_edit->setFocus();
    m_edit->selectAll();
}

void InkAddBar::exitEditMode() {
    m_editing = false;
    m_edit->clear();
    if (m_descEdit) {
        m_descEdit->clear();
    }
    if (m_listCombo) {
        m_listCombo->setCurrentIndex(0);
    }
    if (m_priorityCombo) {
        m_priorityCombo->setCurrentIndex(0);
    }
    if (m_starredCheck) {
        m_starredCheck->setChecked(false);
    }
    if (m_dueEdit) {
        const QDateTime defaultDue = QDateTime::currentDateTime().addDays(1).date().startOfDay().addSecs(18 * 3600);
        m_dueEdit->setDateTime(defaultDue);
    }
    m_editorWrap->hide();
    m_hint->show();
    clearFocus();
}

void InkAddBar::submitIfValid() {
    TaskDraft draft;
    draft.title = m_edit->text().trimmed();
    if (draft.title.isEmpty()) {
        exitEditMode();
        return;
    }
    draft.description = m_descEdit ? m_descEdit->text().trimmed() : QString();
    draft.listName = m_listCombo ? m_listCombo->currentText() : QStringLiteral("默认");
    draft.priority = m_priorityCombo ? m_priorityCombo->currentIndex() : 0;
    draft.starred = m_starredCheck && m_starredCheck->isChecked();
    draft.dueDate = m_dueEdit ? m_dueEdit->dateTime().toUTC() : QDateTime();

    emit submitRequested(draft);
    exitEditMode();
}

void InkAddBar::activateEditor() {
    enterEditMode();
}

