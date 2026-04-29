#pragma once

#include <QWidget>

class QLabel;
class QListView;
class QPushButton;
class QToolButton;
class QUndoStack;
class QFrame;
class QLineEdit;
class QComboBox;
class QCheckBox;
class QTimer;
class QStackedLayout;

class TaskDatabase;
class TaskListModel;
class TaskFilterProxy;
class DateHeader;
class InkAddBar;
class BambooSidebar;
class FoldEditPanel;
class TrayManager;
class ReminderManager;
class ThemeManager;
class GlobalHotkeyManager;
class ExportManager;
class ParticleOverlay;
class StatsPanel;
class InkTaskDelegate;
class SoundManager;
class FocusManager;
class SyncManager;
class UpdateManager;

class MainWindow final : public QWidget {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    void refreshStats();
    void deleteSelectedTask();
    void clearCompletedTasks();
    void toggleSelectedCompleted();
    void toggleSidebar();
    void openEditPanel();
    void repositionOverlays();
    void updateSidebarByMousePosition(const QPoint &windowPos);
    void focusQuickAdd();
    void toggleThemeWithInk();
    void applyEdgeSnap();
    void triggerCompleteParticles(const QModelIndex &index);
    void exportJson();
    void exportCsv();
    void importJson();
    void toggleFocusSession();
    void exportSyncSnapshot();
    void importSyncSnapshot();

    TaskDatabase *m_db = nullptr;
    TaskListModel *m_model = nullptr;
    TaskFilterProxy *m_proxy = nullptr;
    QUndoStack *m_undo = nullptr;
    TrayManager *m_tray = nullptr;
    ReminderManager *m_reminders = nullptr;
    ThemeManager *m_theme = nullptr;
    GlobalHotkeyManager *m_globalHotkey = nullptr;
    ExportManager *m_export = nullptr;
    SoundManager *m_sound = nullptr;
    FocusManager *m_focus = nullptr;
    SyncManager *m_sync = nullptr;
    UpdateManager *m_update = nullptr;

    QFrame *m_paperCard = nullptr;
    DateHeader *m_dateHeader = nullptr;
    InkAddBar *m_addBar = nullptr;
    BambooSidebar *m_sidebar = nullptr;
    FoldEditPanel *m_editPanel = nullptr;

    QLabel *m_totalLabel = nullptr;
    QLabel *m_pendingLabel = nullptr;
    QPushButton *m_clearCompletedButton = nullptr;
    QToolButton *m_editToggle = nullptr;
    QToolButton *m_themeToggle = nullptr;
    QToolButton *m_focusToggle = nullptr;
    QToolButton *m_exitToggle = nullptr;
    QListView *m_listView = nullptr;
    InkTaskDelegate *m_delegate = nullptr;
    QLineEdit *m_searchEdit = nullptr;
    QComboBox *m_listFilter = nullptr;
    QComboBox *m_priorityFilter = nullptr;
    QComboBox *m_sortMode = nullptr;
    QComboBox *m_completionFilter = nullptr;
    QCheckBox *m_statsToggle = nullptr;
    StatsPanel *m_statsPanel = nullptr;
    ParticleOverlay *m_particleOverlay = nullptr;
    QTimer *m_edgeHideTimer = nullptr;
    QTimer *m_bgAnimTimer = nullptr;
    QTimer *m_searchDebounceTimer = nullptr;
    qreal m_bgPhase = 0.0;
    bool m_themeInkActive = false;
    qreal m_themeInkProgress = 0.0;
    QPointF m_themeInkCenter;
    bool m_hiddenByEdge = false;
    int m_completionStreak = 0;

    bool m_dragging = false;
    QPoint m_dragOffset;
};

