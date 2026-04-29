#pragma once

#include <QPersistentModelIndex>
#include <QWidget>

class QLineEdit;
class QComboBox;
class QCheckBox;
class QDateTimeEdit;
class QPushButton;
class QPropertyAnimation;
class QUndoStack;
class TaskListModel;

class FoldEditPanel final : public QWidget {
    Q_OBJECT

public:
    explicit FoldEditPanel(TaskListModel *model, QUndoStack *undo, QWidget *parent = nullptr);

    bool isOpen() const { return m_open; }
    void reposition();

public slots:
    void openForIndex(const QModelIndex &index);
    void closePanel();
    void toggleForIndex(const QModelIndex &index);

signals:
    void openChanged(bool open);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void setOpen(bool open);
    void applyGeometryForState(bool open);
    void submitIfChanged();

    TaskListModel *m_model = nullptr;
    QUndoStack *m_undo = nullptr;

    bool m_open = false;
    int m_panelWidth = 260;

    QPropertyAnimation *m_anim = nullptr;

    QPushButton *m_closeBtn = nullptr;
    QLineEdit *m_titleEdit = nullptr;
    QLineEdit *m_descEdit = nullptr;
    QComboBox *m_listCombo = nullptr;
    QComboBox *m_priorityCombo = nullptr;
    QCheckBox *m_starredCheck = nullptr;
    QDateTimeEdit *m_dueEdit = nullptr;
    QPushButton *m_saveBtn = nullptr;
    QPushButton *m_cancelBtn = nullptr;

    QPersistentModelIndex m_index;
};

