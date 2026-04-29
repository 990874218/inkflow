#include "mainwindow.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QCursor>
#include <QDateTime>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFrame>
#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QShortcut>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QToolButton>
#include <QUndoStack>
#include <QVariantAnimation>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <cmath>

#include "core/taskdatabase.h"
#include "core/taskfilterproxy.h"
#include "core/tasklistmodel.h"
#include "managers/exportmanager.h"
#include "managers/globalhotkeymanager.h"
#include "managers/focusmanager.h"
#include "managers/remindermanager.h"
#include "managers/soundmanager.h"
#include "managers/syncmanager.h"
#include "managers/thememanager.h"
#include "managers/traymanager.h"
#include "managers/updatemanager.h"
#include "ui/bamboosidebar.h"
#include "ui/commands.h"
#include "ui/dateheader.h"
#include "ui/foldeditpanel.h"
#include "ui/inkaddbar.h"
#include "ui/inktaskdelegate.h"
#include "ui/particleoverlay.h"
#include "ui/statspanel.h"

namespace {
struct FontLoadResult {
    bool customLoaded = false;
    QString appliedFamily;
    QStringList missingResources;
};

FontLoadResult loadAppFonts() {
    FontLoadResult result;
    const QString wenkaiRes = QStringLiteral(":/fonts/LXGWWenKai-Light.ttf");
    const QString serifRes = QStringLiteral(":/fonts/SourceHanSerifSC-Regular.otf");
    if (!QFile::exists(wenkaiRes)) {
        result.missingResources << wenkaiRes;
    }
    if (!QFile::exists(serifRes)) {
        result.missingResources << serifRes;
    }
    const int wenkaiId = QFontDatabase::addApplicationFont(wenkaiRes);
    const int serifId = QFontDatabase::addApplicationFont(serifRes);

    QStringList families;
    if (wenkaiId >= 0) {
        families << QFontDatabase::applicationFontFamilies(wenkaiId);
    }
    if (serifId >= 0) {
        families << QFontDatabase::applicationFontFamilies(serifId);
    }
    families.removeAll(QString());

    QFont appFont = QApplication::font();
    if (!families.isEmpty()) {
        appFont.setFamily(families.first());
        result.customLoaded = true;
        result.appliedFamily = families.first();
    } else {
        const QStringList fallbackFamilies = {
            QStringLiteral("Microsoft YaHei UI"),
            QStringLiteral("Microsoft YaHei"),
            QStringLiteral("Source Han Serif SC"),
            QStringLiteral("SimSun")
        };
        const QFontDatabase db;
        for (const QString &family : fallbackFamilies) {
            if (db.families().contains(family)) {
                appFont.setFamily(family);
                result.appliedFamily = family;
                break;
            }
        }
        if (result.appliedFamily.isEmpty()) {
            result.appliedFamily = appFont.family();
        }
    }
    const int savedSize = QSettings().value(QStringLiteral("ui/font_point_size"), 12).toInt();
    appFont.setPointSize(qBound(10, savedSize, 18));
    QApplication::setFont(appFont);
    return result;
}

bool applyGlobalFontStepFromWheel(QWheelEvent *event) {
    if (!event || !(event->modifiers() & Qt::ControlModifier)) {
        return false;
    }
    QFont f = QApplication::font();
    const int delta = event->angleDelta().y();
    if (delta == 0) {
        event->accept();
        return true;
    }
    const int next = qBound(10, f.pointSize() + (delta > 0 ? 1 : -1), 18);
    if (next != f.pointSize()) {
        f.setPointSize(next);
        QApplication::setFont(f);
        QSettings().setValue(QStringLiteral("ui/font_point_size"), next);
    }
    event->accept();
    return true;
}
} // namespace

MainWindow::MainWindow(QWidget *parent) : QWidget(parent) {
    setWindowTitle(QStringLiteral("InkFlow"));
    resize(456, 744);
    setMinimumSize(384, 576);

    setWindowFlags(Qt::FramelessWindowHint | Qt::Window);
    setAttribute(Qt::WA_TranslucentBackground, false);
    setMouseTracking(true);

    const FontLoadResult fontLoad = loadAppFonts();
    if (!fontLoad.customLoaded) {
        const QString detail = fontLoad.missingResources.isEmpty()
                                   ? tr("内置字体加载失败，已回退到系统字体：%1").arg(fontLoad.appliedFamily)
                                   : tr("缺少字体资源：\n%1\n\n已回退到系统字体：%2")
                                         .arg(fontLoad.missingResources.join(QLatin1Char('\n')), fontLoad.appliedFamily);
        QMessageBox::warning(this, tr("字体资源未生效"), detail);
    }

    m_db = new TaskDatabase(this);
    if (!m_db->open()) {
        QMessageBox::critical(this, tr("数据库错误"), m_db->lastErrorText());
    }

    m_model = new TaskListModel(this);
    m_model->setDatabase(m_db);
    m_model->reloadFromDatabase();
    m_proxy = new TaskFilterProxy(this);
    m_proxy->setSourceModel(m_model);
    m_proxy->setSortRole(TaskListModel::SortOrderRole);
    m_proxy->sort(0);

    m_undo = new QUndoStack(this);
    m_theme = new ThemeManager(this);
    m_theme->applyTheme(m_theme->currentTheme());
    m_export = new ExportManager(m_model, this);
    m_sound = new SoundManager(this);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(22, 22, 22, 22); // reserve space for shadow
    root->setSpacing(0);

    m_paperCard = new QFrame(this);
    m_paperCard->setObjectName(QStringLiteral("PaperCard"));
    m_paperCard->setMouseTracking(true);
    auto *shadow = new QGraphicsDropShadowEffect(m_paperCard);
    shadow->setBlurRadius(28);
    shadow->setOffset(0, 10);
    shadow->setColor(QColor(0, 0, 0, 80));
    m_paperCard->setGraphicsEffect(shadow);
    root->addWidget(m_paperCard, 1);

    auto *cardLayout = new QVBoxLayout(m_paperCard);
    cardLayout->setContentsMargins(17, 17, 17, 17);
    cardLayout->setSpacing(12);

    auto *topRow = new QHBoxLayout();
    topRow->setContentsMargins(0, 0, 0, 0);
    topRow->setSpacing(10);
    topRow->addStretch(1);
    m_exitToggle = new QToolButton(m_paperCard);
    m_exitToggle->setText(tr("收笔"));
    m_exitToggle->setToolTip(tr("最小化到托盘"));
    topRow->addWidget(m_exitToggle, 0, Qt::AlignRight);
    m_editToggle = new QToolButton(m_paperCard);
    m_editToggle->setObjectName(QStringLiteral("FoldEditToggle"));
    m_editToggle->setText(tr("折页"));
    m_editToggle->setCursor(Qt::PointingHandCursor);
    topRow->addWidget(m_editToggle, 0, Qt::AlignRight);
    m_themeToggle = new QToolButton(m_paperCard);
    m_themeToggle->setText(tr("明/暗"));
    topRow->addWidget(m_themeToggle, 0, Qt::AlignRight);
    m_focusToggle = new QToolButton(m_paperCard);
    m_focusToggle->setText(tr("专注"));
    topRow->addWidget(m_focusToggle, 0, Qt::AlignRight);
    cardLayout->addLayout(topRow);

    m_dateHeader = new DateHeader(m_paperCard);
    cardLayout->addWidget(m_dateHeader);

    m_addBar = new InkAddBar(m_paperCard);
    cardLayout->addWidget(m_addBar);

    auto *filterRow = new QHBoxLayout();
    filterRow->setSpacing(8);
    m_searchEdit = new QLineEdit(m_paperCard);
    m_searchEdit->setPlaceholderText(tr("搜索标题或备注"));
    m_searchEdit->setMinimumWidth(75);
    m_searchEdit->setMaximumWidth(100);
    m_searchEdit->setToolTip(tr("按关键词搜索任务"));
    m_listFilter = new QComboBox(m_paperCard);
    m_listFilter->addItems({tr("全部"), tr("默认"), tr("工作"), tr("生活"), tr("修心")});
    m_priorityFilter = new QComboBox(m_paperCard);
    m_priorityFilter->addItems({tr("优先级:全部"), tr("无"), tr("低"), tr("中"), tr("高")});
    m_completionFilter = new QComboBox(m_paperCard);
    m_completionFilter->addItems({tr("状态:全部"), tr("未完成"), tr("已完成")});
    m_sortMode = new QComboBox(m_paperCard);
    m_sortMode->addItems({tr("手动"), tr("创建时间"), tr("优先级"), tr("截止日期")});
    filterRow->addWidget(m_searchEdit, 2);
    filterRow->addWidget(m_listFilter, 1);
    filterRow->addWidget(m_priorityFilter, 1);
    filterRow->addWidget(m_completionFilter, 1);
    filterRow->addWidget(m_sortMode, 1);
    cardLayout->addLayout(filterRow);

    m_listView = new QListView(this);
    m_listView->installEventFilter(this);
    m_listView->viewport()->installEventFilter(this);
    m_listView->setModel(m_proxy);
    m_delegate = new InkTaskDelegate(m_model, m_undo, m_listView);
    m_listView->setItemDelegate(m_delegate);
    m_listView->setSelectionMode(QAbstractItemView::SingleSelection);
    // DoubleClicked 编辑容易在频繁点左侧圆圈时误触发；改为只响应快捷键，
    // 并在 eventFilter 中按“圆圈外双击”手动启动编辑。
    m_listView->setEditTriggers(QAbstractItemView::EditKeyPressed);
    m_listView->setMouseTracking(true);
    m_listView->setDragEnabled(true);
    m_listView->setAcceptDrops(true);
    m_listView->setDropIndicatorShown(true);
    m_listView->setDragDropMode(QAbstractItemView::InternalMove);
    m_listView->setDefaultDropAction(Qt::MoveAction);
    m_listView->setUniformItemSizes(true);
    m_listView->setLayoutMode(QListView::Batched);
    m_listView->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    cardLayout->addWidget(m_listView, 1);

    connect(m_delegate, &InkTaskDelegate::completionToggled, this, [this](int taskId, bool nowCompleted) {
        if (!nowCompleted) {
            m_completionStreak = 0;
            return;
        }

        ++m_completionStreak;
        if (m_sound) {
            m_sound->playComplete();
        }

        // The model is modified by m_undo->push() immediately; defer particle positioning
        // to the next event loop and remap using taskId to avoid stale QModelIndex.
        QTimer::singleShot(0, this, [this, taskId] {
            if (!m_model || !m_proxy) {
                return;
            }
            if (!m_particleOverlay) {
                return;
            }
            const int row = m_model->rowForTaskId(taskId);
            if (row < 0) {
                return;
            }
            const QModelIndex srcIndex = m_model->index(row, 0);
            const QModelIndex proxyIndex = m_proxy->mapFromSource(srcIndex);
            triggerCompleteParticles(proxyIndex);
        });

        if (m_completionStreak > 0 && m_completionStreak % 5 == 0 && m_tray && m_tray->isAvailable()) {
            m_tray->showReminder(tr("完成彩蛋"), tr("已连续完成 %1 项任务，墨香满卷！").arg(m_completionStreak));
            if (m_particleOverlay) {
                const QRect rect = m_listView->viewport()->rect();
                const QPoint globalPos = m_listView->viewport()->mapToGlobal(rect.center());
                const QPoint overlayPos = m_particleOverlay->mapFromGlobal(globalPos);
                m_particleOverlay->burstAt(overlayPos, 36);
            }
        }
    });

    m_clearCompletedButton = new QPushButton(tr("清空已完成"), this);
    cardLayout->addWidget(m_clearCompletedButton);
    m_statsToggle = new QCheckBox(tr("显示统计面板"), this);
    cardLayout->addWidget(m_statsToggle);
    m_statsPanel = new StatsPanel(m_model, m_db, m_paperCard);
    m_statsPanel->installEventFilter(this);
    m_statsPanel->hide();
    cardLayout->addWidget(m_statsPanel);

    connect(m_clearCompletedButton, &QPushButton::clicked, this, &MainWindow::clearCompletedTasks);
    connect(m_editToggle, &QToolButton::clicked, this, &MainWindow::openEditPanel);
    connect(m_themeToggle, &QToolButton::clicked, this, &MainWindow::toggleThemeWithInk);
    connect(m_focusToggle, &QToolButton::clicked, this, &MainWindow::toggleFocusSession);
    connect(m_exitToggle, &QToolButton::clicked, this, [this] {
        if (m_tray && m_tray->isAvailable()) {
            hide();
            return;
        }
        showMinimized();
    });
    connect(m_addBar, &InkAddBar::submitRequested, this, [this](const TaskDraft &draft) {
        Task seed;
        seed.title = draft.title;
        seed.description = draft.description;
        seed.listName = draft.listName;
        seed.priority = draft.priority;
        seed.starred = draft.starred;
        seed.dueDate = draft.dueDate;
        m_undo->push(new AddTaskCommand(m_model, seed));
        if (m_sound) {
            m_sound->playAdd();
        }
        // Keep newly added task visible if user had active filters.
        if (m_searchEdit && !m_searchEdit->text().isEmpty()) {
            m_searchEdit->clear();
        }
        if (m_completionFilter) {
            m_completionFilter->setCurrentIndex(0);
        }
        if (m_listFilter) {
            m_listFilter->setCurrentIndex(0);
        }
        if (m_priorityFilter) {
            m_priorityFilter->setCurrentIndex(0);
        }
        if (m_listView && m_proxy && m_proxy->rowCount() > 0) {
            m_listView->setCurrentIndex(m_proxy->index(0, 0));
        }
    });
    connect(m_searchEdit, &QLineEdit::textChanged, this, [this] {
        if (m_searchDebounceTimer) {
            m_searchDebounceTimer->start();
        }
    });
    connect(m_listFilter, &QComboBox::currentTextChanged, m_proxy, &TaskFilterProxy::setListFilter);
    connect(m_priorityFilter, &QComboBox::currentIndexChanged, this, [this](int idx) {
        m_proxy->setPriorityFilter(idx - 1);
    });
    connect(m_completionFilter, &QComboBox::currentIndexChanged, this, [this](int idx) {
        using CF = TaskFilterProxy::CompletionFilter;
        if (idx == 1) {
            m_proxy->setCompletionFilter(CF::PendingOnly);
        } else if (idx == 2) {
            m_proxy->setCompletionFilter(CF::CompletedOnly);
        } else {
            m_proxy->setCompletionFilter(CF::All);
        }
    });
    connect(m_sortMode, &QComboBox::currentIndexChanged, this, [this](int idx) {
        using SM = TaskListModel::SortMode;
        const SM mode = idx == 1 ? SM::CreatedAt : idx == 2 ? SM::Priority : idx == 3 ? SM::DueDate : SM::Manual;
        m_model->setSortMode(mode);
        m_listView->setDragEnabled(mode == SM::Manual);
    });
    connect(m_statsToggle, &QCheckBox::toggled, m_statsPanel, &QWidget::setVisible);

    auto *delShortcut = new QShortcut(QKeySequence::Delete, this);
    connect(delShortcut, &QShortcut::activated, this, &MainWindow::deleteSelectedTask);

    auto *undoShortcut = new QShortcut(QKeySequence::Undo, this);
    connect(undoShortcut, &QShortcut::activated, m_undo, &QUndoStack::undo);
    auto *redoShortcut = new QShortcut(QKeySequence::Redo, this);
    connect(redoShortcut, &QShortcut::activated, m_undo, &QUndoStack::redo);

    auto *toggleShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+D")), this);
    connect(toggleShortcut, &QShortcut::activated, this, &MainWindow::toggleSelectedCompleted);

    auto *sidebarShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+B")), this);
    connect(sidebarShortcut, &QShortcut::activated, this, &MainWindow::toggleSidebar);

    auto *editShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+E")), this);
    connect(editShortcut, &QShortcut::activated, this, &MainWindow::openEditPanel);
    auto *searchShortcut = new QShortcut(QKeySequence::Find, this);
    connect(searchShortcut, &QShortcut::activated, this, [this] { m_searchEdit->setFocus(); });
    auto *previewShortcut = new QShortcut(QKeySequence(Qt::Key_Space), this);
    connect(previewShortcut, &QShortcut::activated, this, &MainWindow::openEditPanel);
    auto *themeShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+T")), this);
    connect(themeShortcut, &QShortcut::activated, this, &MainWindow::toggleThemeWithInk);
    auto *quickAddShortcut = new QShortcut(QKeySequence(QStringLiteral("Ctrl+N")), this);
    connect(quickAddShortcut, &QShortcut::activated, this, &MainWindow::focusQuickAdd);
    auto *exportShortcut = new QShortcut(QKeySequence::Save, this);
    connect(exportShortcut, &QShortcut::activated, this, &MainWindow::exportJson);

    m_listView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_listView, &QListView::customContextMenuRequested, this, [this](const QPoint &pos) {
        const QModelIndex index = m_listView->indexAt(pos);
        const QModelIndex sourceIndex = m_proxy->mapToSource(index);
        QMenu menu(this);
        QAction *del = menu.addAction(tr("删除"));
        del->setEnabled(index.isValid());
        QAction *exportJsonAction = menu.addAction(tr("导出 JSON"));
        QAction *exportCsvAction = menu.addAction(tr("导出 CSV"));
        QAction *importJsonAction = menu.addAction(tr("导入 JSON"));
        QAction *exportSyncAction = menu.addAction(tr("导出同步快照"));
        QAction *importSyncAction = menu.addAction(tr("导入同步快照"));
        menu.addSeparator();
        QAction *toggle = menu.addAction(tr("完成/取消完成"));
        toggle->setEnabled(index.isValid());
        QAction *snooze = menu.addAction(tr("10分钟后提醒"));
        snooze->setEnabled(index.isValid());
        menu.addSeparator();
        QAction *clearCompleted = menu.addAction(tr("清空已完成"));

        QAction *chosen = menu.exec(m_listView->viewport()->mapToGlobal(pos));
        if (chosen == del) {
            m_listView->setCurrentIndex(m_proxy->mapFromSource(sourceIndex));
            deleteSelectedTask();
        } else if (chosen == exportJsonAction) {
            exportJson();
        } else if (chosen == exportCsvAction) {
            exportCsv();
        } else if (chosen == importJsonAction) {
            importJson();
        } else if (chosen == exportSyncAction) {
            exportSyncSnapshot();
        } else if (chosen == importSyncAction) {
            importSyncSnapshot();
        } else if (chosen == toggle) {
            m_listView->setCurrentIndex(m_proxy->mapFromSource(sourceIndex));
            toggleSelectedCompleted();
        } else if (chosen == snooze && sourceIndex.isValid()) {
            const int taskId = m_model->data(sourceIndex, TaskListModel::TaskIdRole).toInt();
            m_model->updateTaskDetails(taskId,
                                       m_model->data(sourceIndex, TaskListModel::DescriptionRole).toString(),
                                       m_model->data(sourceIndex, TaskListModel::PriorityRole).toInt(),
                                       m_model->data(sourceIndex, TaskListModel::DueDateRole).toDateTime(),
                                       m_model->data(sourceIndex, TaskListModel::ListNameRole).toString(),
                                       m_model->data(sourceIndex, TaskListModel::StarredRole).toBool(),
                                       QDateTime::currentDateTimeUtc().addSecs(10 * 60));
        } else if (chosen == clearCompleted) {
            clearCompletedTasks();
        }
    });

    connect(m_model, &TaskListModel::statsChanged, this, &MainWindow::refreshStats);
    connect(m_model, &TaskListModel::statsChanged, m_statsPanel, &StatsPanel::refresh);
    refreshStats();

    m_sidebar = new BambooSidebar(m_paperCard);
    m_sidebar->installEventFilter(this);
    m_sidebar->raise();

    m_editPanel = new FoldEditPanel(m_model, m_undo, m_paperCard);
    m_editPanel->installEventFilter(this);
    m_editPanel->raise();
    m_particleOverlay = new ParticleOverlay(m_paperCard);
    m_particleOverlay->raise();

    m_tray = new TrayManager(this, this);
    if (m_tray->isAvailable()) {
        m_tray->show();
    }
    connect(m_tray, &TrayManager::showRequested, this, [this] {
        showNormal();
        raise();
        activateWindow();
    });
    connect(m_tray, &TrayManager::quickAddRequested, this, &MainWindow::focusQuickAdd);
    connect(m_tray, &TrayManager::exitRequested, qApp, &QApplication::quit);

    m_reminders = new ReminderManager(m_db, m_tray, this);
    m_reminders->start();

    m_globalHotkey = new GlobalHotkeyManager(this);
    m_globalHotkey->registerQuickAddHotkey();
    connect(m_globalHotkey, &GlobalHotkeyManager::quickAddTriggered, this, &MainWindow::focusQuickAdd);

    m_edgeHideTimer = new QTimer(this);
    m_edgeHideTimer->setInterval(350);
    connect(m_edgeHideTimer, &QTimer::timeout, this, &MainWindow::applyEdgeSnap);
    m_edgeHideTimer->start();

    m_bgAnimTimer = new QTimer(this);
    m_bgAnimTimer->setInterval(100);
    m_bgAnimTimer->setTimerType(Qt::CoarseTimer);
    connect(m_bgAnimTimer, &QTimer::timeout, this, [this] {
        if (!isVisible()) {
            return;
        }
        m_bgPhase += 0.015;
        if (m_bgPhase > 1000.0) {
            m_bgPhase = 0.0;
        }
        update();
    });
    m_bgAnimTimer->start();

    m_searchDebounceTimer = new QTimer(this);
    m_searchDebounceTimer->setSingleShot(true);
    m_searchDebounceTimer->setInterval(150);
    m_searchDebounceTimer->setTimerType(Qt::CoarseTimer);
    connect(m_searchDebounceTimer, &QTimer::timeout, this, [this] {
        if (m_proxy && m_searchEdit) {
            m_proxy->setKeyword(m_searchEdit->text());
        }
    });

    m_focus = new FocusManager(m_db, m_tray, this);
    connect(m_focus, &FocusManager::stateChanged, this, [this](bool running, int secondsLeft) {
        if (!m_focusToggle) {
            return;
        }
        if (!running) {
            m_focusToggle->setText(tr("专注"));
            return;
        }
        const int mm = secondsLeft / 60;
        const int ss = secondsLeft % 60;
        m_focusToggle->setText(tr("专注 %1:%2").arg(mm, 2, 10, QChar('0')).arg(ss, 2, 10, QChar('0')));
    });
    connect(m_focus, &FocusManager::sessionFinished, this, [this](int taskId, int durationMinutes) {
        Q_UNUSED(taskId)
        Q_UNUSED(durationMinutes)
        if (m_sound) {
            m_sound->playComplete();
        }
    });

    m_sync = new SyncManager(m_db, m_model, this);
    m_update = new UpdateManager(this);
    connect(m_update, &UpdateManager::updateReady, this, [this](const QString &version, const QString &, const QString &notes) {
        const QString details = notes.isEmpty() ? tr("发现新版本 %1，已下载完成。请在空闲时重启并手动安装。").arg(version)
                                                : tr("发现新版本 %1。\n\n%2\n\n已下载完成，请在空闲时重启并手动安装。")
                                                      .arg(version, notes);
        QMessageBox::information(this, tr("更新就绪"), details);
    });
    connect(m_update, &UpdateManager::updateError, this, [this](const QString &message) {
        if (m_tray && m_tray->isAvailable()) {
            m_tray->showReminder(tr("更新检查失败"), message);
        }
    });
    QTimer::singleShot(3500, this, [this] {
        if (m_update) {
            m_update->checkForUpdates(true);
        }
    });
    repositionOverlays();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    Q_UNUSED(watched)
    if (event && event->type() == QEvent::Wheel) {
        auto *wheel = static_cast<QWheelEvent *>(event);
        if (applyGlobalFontStepFromWheel(wheel)) {
            return true;
        }
    }

    // Prevent accidental edit when double-clicking the left “completion circle”.
    if (event && event->type() == QEvent::MouseButtonDblClick) {
        if (!m_listView || !m_proxy) {
            return QWidget::eventFilter(watched, event);
        }
        // Only handle double click inside the list viewport.
        if (watched == m_listView->viewport()) {
            auto *me = static_cast<QMouseEvent *>(event);
            const QModelIndex proxyIndex = m_listView->indexAt(me->pos());
            if (proxyIndex.isValid()) {
                const QRect itemRect = m_listView->visualRect(proxyIndex);
                const int size = 14;
                const int leftPad = 12;
                const int y = itemRect.center().y() - size / 2;
                const QRect circleRect(itemRect.left() + leftPad, y, size, size);
                if (circleRect.contains(me->pos())) {
                    return true; // swallow dblclick on circle
                }
                m_listView->edit(proxyIndex);
                return true;
            }
        }
    }

    return QWidget::eventFilter(watched, event);
}

void MainWindow::refreshStats() {
    const int total = m_model->totalCount();
    const int pending = m_model->pendingCount();
    m_dateHeader->setCounts(total, pending, total - pending);
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    repositionOverlays();
}

void MainWindow::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event)
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const bool dark = m_theme && m_theme->currentTheme() == ThemeManager::Theme::Dark;
    p.fillRect(rect(), dark ? QColor(26, 26, 46) : QColor(244, 238, 229));

    const int w = width();
    const int h = height();
    const qreal x = (std::sin(m_bgPhase) * 0.5 + 0.5) * w;

    QLinearGradient g1(QPointF(0, 0), QPointF(w, h));
    if (dark) {
        g1.setColorAt(0.0, QColor(44, 44, 74, 190));
        g1.setColorAt(0.5, QColor(63, 55, 102, 165));
        g1.setColorAt(1.0, QColor(22, 22, 40, 120));
    } else {
        g1.setColorAt(0.0, QColor(246, 235, 220, 190));
        g1.setColorAt(0.5, QColor(224, 197, 164, 165));
        g1.setColorAt(1.0, QColor(245, 239, 230, 120));
    }
    p.fillRect(rect(), g1);

    QRadialGradient glow(QPointF(x, h * 0.35), h * 0.55);
    glow.setColorAt(0.0, dark ? QColor(201, 168, 76, 60) : QColor(212, 175, 55, 78));
    glow.setColorAt(1.0, QColor(212, 175, 55, 0));
    p.setBrush(glow);
    p.setPen(Qt::NoPen);
    p.drawEllipse(QPointF(x, h * 0.35), h * 0.55, h * 0.55);

    // Paper-fiber texture lines that drift slowly.
    p.setBrush(Qt::NoBrush);
    for (int i = 0; i < 34; ++i) {
        const qreal yBase = (h / 34.0) * i + std::sin(m_bgPhase * 0.65 + i * 0.6) * 3.2;
        const int alpha = 14 + (i % 6);
        p.setPen(QPen(dark ? QColor(120, 118, 150, alpha + 2) : QColor(110, 95, 80, alpha), 1));
        p.drawLine(QPointF(0, yBase), QPointF(w, yBase + std::sin(m_bgPhase * 1.2 + i) * 2.0));
    }

    if (m_themeInkActive) {
        const qreal maxR = std::hypot(width(), height());
        const qreal r = qBound<qreal>(0.0, m_themeInkProgress, 1.0) * maxR;
        QRadialGradient ink(m_themeInkCenter, r);
        ink.setColorAt(0.0, QColor(40, 32, 24, 120));
        ink.setColorAt(0.7, QColor(40, 32, 24, 60));
        ink.setColorAt(1.0, QColor(40, 32, 24, 0));
        p.setBrush(ink);
        p.setPen(Qt::NoPen);
        p.drawEllipse(m_themeInkCenter, r, r);
    }
}

void MainWindow::toggleThemeWithInk() {
    if (m_themeToggle) {
        m_themeInkCenter = m_themeToggle->mapTo(this, m_themeToggle->rect().center());
    } else {
        m_themeInkCenter = rect().center();
    }
    m_themeInkActive = true;
    m_themeInkProgress = 0.0;
    const ThemeManager::Theme targetTheme =
        (m_theme->currentTheme() == ThemeManager::Theme::Dark) ? ThemeManager::Theme::Light : ThemeManager::Theme::Dark;
    bool themeApplied = false;

    auto *anim = new QVariantAnimation(this);
    anim->setDuration(520);
    anim->setStartValue(0.0);
    anim->setEndValue(1.0);
    connect(anim, &QVariantAnimation::valueChanged, this, [this, targetTheme, themeApplied](const QVariant &v) mutable {
        const qreal p = v.toReal();
        m_themeInkProgress = p;
        if (!themeApplied && p >= 0.45) {
            m_theme->applyTheme(targetTheme);
            themeApplied = true;
        }
        update();
    });
    connect(anim, &QVariantAnimation::finished, this, [this, anim] {
        m_themeInkProgress = 1.0;
        m_themeInkActive = false;
        update();
        anim->deleteLater();
    });
    anim->start();
}

void MainWindow::deleteSelectedTask() {
    const QModelIndex proxyIndex = m_listView->currentIndex();
    const QModelIndex index = m_proxy->mapToSource(proxyIndex);
    if (!index.isValid()) {
        return;
    }

    const QString title = m_model->data(index, Qt::DisplayRole).toString();
    if (QMessageBox::question(this, tr("删除任务"), tr("确定删除“%1”？").arg(title)) != QMessageBox::Yes) {
        return;
    }

    const int taskId = m_model->data(index, TaskListModel::TaskIdRole).toInt();
    if (m_particleOverlay) {
        const QRect rect = m_listView->visualRect(proxyIndex);
        const QPoint bottomCenter(rect.center().x(), rect.bottom() - 2);
        const QPoint globalPos = m_listView->viewport()->mapToGlobal(bottomCenter);
        const QPoint overlayPos = m_particleOverlay->mapFromGlobal(globalPos);
        m_particleOverlay->burstDrip(overlayPos, 24);
    }
    if (m_delegate) {
        m_delegate->triggerDeleteAnimation(taskId);
    }
    QTimer::singleShot(190, this, [this, taskId] {
        m_undo->push(new DeleteTaskCommand(m_model, taskId));
        if (m_sound) {
            m_sound->playDelete();
        }
    });
}

void MainWindow::clearCompletedTasks() {
    if (QMessageBox::question(this, tr("清空已完成"), tr("确定清空所有已完成任务？")) != QMessageBox::Yes) {
        return;
    }
    m_undo->push(new ClearCompletedCommand(m_model));
    if (m_sound) {
        m_sound->playDelete();
    }
}

void MainWindow::toggleSelectedCompleted() {
    const QModelIndex proxyIndex = m_listView->currentIndex();
    const QModelIndex index = m_proxy->mapToSource(proxyIndex);
    if (!index.isValid()) {
        return;
    }
    const int taskId = m_model->data(index, TaskListModel::TaskIdRole).toInt();
    const bool completed = m_model->data(index, TaskListModel::CompletedRole).toBool();
    m_undo->push(new ToggleCompletedCommand(m_model, taskId, !completed));
    if (!completed) {
        ++m_completionStreak;
        triggerCompleteParticles(proxyIndex);
        if (m_sound) {
            m_sound->playComplete();
        }
        if (m_completionStreak > 0 && m_completionStreak % 5 == 0 && m_tray && m_tray->isAvailable()) {
            m_tray->showReminder(tr("完成彩蛋"), tr("已连续完成 %1 项任务，墨香满卷！").arg(m_completionStreak));
            if (m_particleOverlay) {
                const QRect rect = m_listView->viewport()->rect();
                const QPoint globalPos = m_listView->viewport()->mapToGlobal(rect.center());
                const QPoint overlayPos = m_particleOverlay->mapFromGlobal(globalPos);
                m_particleOverlay->burstAt(overlayPos, 36);
            }
        }
    } else {
        m_completionStreak = 0;
    }
}

void MainWindow::toggleSidebar() {
    if (!m_sidebar) {
        return;
    }
    m_sidebar->toggle();
    if (m_editToggle) {
        m_editToggle->raise();
    }
}

void MainWindow::openEditPanel() {
    if (!m_editPanel || !m_listView) {
        return;
    }
    const QModelIndex proxyIndex = m_listView->currentIndex();
    const QModelIndex index = m_proxy->mapToSource(proxyIndex);
    if (!index.isValid()) {
        QMessageBox::information(this, tr("折页"), tr("请先选择一条任务再打开折页。"));
        return;
    }
    m_editPanel->toggleForIndex(index);
}

void MainWindow::repositionOverlays() {
    if (!m_paperCard) {
        return;
    }

    if (m_sidebar) {
        // Sidebar is a child of PaperCard; keep it aligned to card origin.
        m_sidebar->setFixedHeight(m_paperCard->height());
        // Trigger internal geometry logic using current state.
        m_sidebar->setExpanded(m_sidebar->isExpanded());
    }

    if (m_editPanel) {
        m_editPanel->setFixedHeight(m_paperCard->height());
        m_editPanel->reposition();
    }
    if (m_particleOverlay) {
        m_particleOverlay->setGeometry(m_paperCard->rect());
    }
}

void MainWindow::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = true;
        m_dragOffset = event->globalPosition().toPoint() - frameGeometry().topLeft();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void MainWindow::mouseMoveEvent(QMouseEvent *event) {
    if (m_dragging && (event->buttons() & Qt::LeftButton)) {
        move(event->globalPosition().toPoint() - m_dragOffset);
        event->accept();
        return;
    }
    updateSidebarByMousePosition(event->position().toPoint());
    QWidget::mouseMoveEvent(event);
}

void MainWindow::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_dragging = false;
    }
    QWidget::mouseReleaseEvent(event);
}

void MainWindow::wheelEvent(QWheelEvent *event) {
    if (!applyGlobalFontStepFromWheel(event)) {
        QWidget::wheelEvent(event);
    }
}

void MainWindow::focusQuickAdd() {
    showNormal();
    raise();
    activateWindow();
    if (m_addBar) {
        m_addBar->activateEditor();
    }
}

void MainWindow::applyEdgeSnap() {
    if (!windowHandle() || !screen()) {
        return;
    }
    updateSidebarByMousePosition(mapFromGlobal(QCursor::pos()));
    const QRect available = screen()->availableGeometry();
    const QRect g = frameGeometry();
    const int threshold = 8;
    if (!m_hiddenByEdge && std::abs(g.left() - available.left()) <= threshold) {
        move(available.left() - width() + 24, y());
        setWindowOpacity(0.45);
        m_hiddenByEdge = true;
    } else if (m_hiddenByEdge && QCursor::pos().x() <= available.left() + 2) {
        move(available.left(), y());
        setWindowOpacity(1.0);
        m_hiddenByEdge = false;
    }
}

void MainWindow::triggerCompleteParticles(const QModelIndex &index) {
    if (!m_particleOverlay || !index.isValid()) {
        return;
    }
    const QRect rect = m_listView->visualRect(index);
    const QPoint center = rect.center();
    const QPoint globalPos = m_listView->viewport()->mapToGlobal(center);
    const QPoint mapped = m_particleOverlay->mapFromGlobal(globalPos);
    m_particleOverlay->burstAt(mapped);
}

void MainWindow::exportJson() {
    const QString path = QFileDialog::getSaveFileName(this, tr("导出 JSON"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), tr("JSON Files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (!m_export->exportJson(path)) {
        QMessageBox::warning(this, tr("导出失败"), tr("无法导出 JSON"));
    }
}

void MainWindow::exportCsv() {
    const QString path = QFileDialog::getSaveFileName(this, tr("导出 CSV"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), tr("CSV Files (*.csv)"));
    if (path.isEmpty()) {
        return;
    }
    if (!m_export->exportCsv(path)) {
        QMessageBox::warning(this, tr("导出失败"), tr("无法导出 CSV"));
    }
}

void MainWindow::importJson() {
    const QString path = QFileDialog::getOpenFileName(this, tr("导入 JSON"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), tr("JSON Files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (!m_export->importJson(path)) {
        QMessageBox::warning(this, tr("导入失败"), tr("JSON 文件格式错误或内容不可导入"));
    }
}

void MainWindow::toggleFocusSession() {
    if (!m_focus || !m_listView || !m_proxy || !m_model) {
        return;
    }
    if (m_focus->isRunning()) {
        m_focus->stopSession(false);
        return;
    }
    int taskId = -1;
    const QModelIndex proxyIndex = m_listView->currentIndex();
    const QModelIndex srcIndex = m_proxy->mapToSource(proxyIndex);
    if (srcIndex.isValid()) {
        taskId = srcIndex.data(TaskListModel::TaskIdRole).toInt();
    }
    m_focus->startSession(taskId, 25);
}

void MainWindow::exportSyncSnapshot() {
    if (!m_sync) {
        return;
    }
    const QString path = QFileDialog::getSaveFileName(this, tr("导出同步快照"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), tr("JSON Files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (!m_sync->exportSnapshot(path)) {
        QMessageBox::warning(this, tr("导出失败"), tr("无法导出同步快照"));
    }
}

void MainWindow::importSyncSnapshot() {
    if (!m_sync) {
        return;
    }
    const QString path = QFileDialog::getOpenFileName(this, tr("导入同步快照"), QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation), tr("JSON Files (*.json)"));
    if (path.isEmpty()) {
        return;
    }
    if (!m_sync->importSnapshot(path)) {
        QMessageBox::warning(this, tr("导入失败"), tr("同步快照格式错误"));
    }
}

void MainWindow::updateSidebarByMousePosition(const QPoint &windowPos) {
    if (!m_sidebar || !m_paperCard) {
        return;
    }
    const QPoint p = m_paperCard->mapFrom(this, windowPos);
    const QRect cardRect = m_paperCard->rect();
    // Trigger only in the top-left corner area.
    const QRect hotZone(cardRect.left(), cardRect.top(), 36, 36);
    const QRect keepZone(cardRect.left(), cardRect.top(), 180, cardRect.height());

    if (hotZone.contains(p)) {
        m_sidebar->setExpanded(true);
    } else if (!keepZone.contains(p)) {
        m_sidebar->setExpanded(false);
    }
}

