#pragma once

#include <QDateTime>
#include <QWidget>

class QLabel;
class QLineEdit;
class QToolButton;
class QComboBox;
class QCheckBox;
class QDateTimeEdit;

struct TaskDraft {
    QString title;
    QString description;
    QString listName = QStringLiteral("默认");
    int priority = 0;
    bool starred = false;
    QDateTime dueDate;
};

class InkAddBar final : public QWidget {
    Q_OBJECT

public:
    explicit InkAddBar(QWidget *parent = nullptr);
    void activateEditor();

signals:
    void submitRequested(const TaskDraft &draft);

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void enterEditMode();
    void exitEditMode();
    void submitIfValid();

    bool m_editing = false;

    QLabel *m_hint = nullptr;
    QWidget *m_editorWrap = nullptr;
    QLineEdit *m_edit = nullptr;
    QLineEdit *m_descEdit = nullptr;
    QComboBox *m_listCombo = nullptr;
    QComboBox *m_priorityCombo = nullptr;
    QCheckBox *m_starredCheck = nullptr;
    QDateTimeEdit *m_dueEdit = nullptr;
    QToolButton *m_submit = nullptr;
};

