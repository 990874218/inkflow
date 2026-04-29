#pragma once

#include <QWidget>

class TaskListModel;
class TaskDatabase;
QT_BEGIN_NAMESPACE
class QLabel;
QT_END_NAMESPACE
class QBarSet;
class QBarSeries;
class QBarCategoryAxis;
class QValueAxis;
class QChartView;
class QPieSeries;

class StatsPanel final : public QWidget {
    Q_OBJECT

public:
    explicit StatsPanel(TaskListModel *model, TaskDatabase *db, QWidget *parent = nullptr);
    void refresh();

private:
    TaskListModel *m_model = nullptr;
    TaskDatabase *m_db = nullptr;
    QLabel *m_total = nullptr;
    QLabel *m_pending = nullptr;
    QLabel *m_completed = nullptr;
    QLabel *m_weekly = nullptr;
    QLabel *m_monthly = nullptr;
    QLabel *m_listRate = nullptr;
    QChartView *m_trendChart = nullptr;
    QChartView *m_rateChart = nullptr;
    QBarSet *m_weekSet = nullptr;
    QBarSeries *m_trendSeries = nullptr;
    QBarCategoryAxis *m_trendAxisX = nullptr;
    QValueAxis *m_trendAxisY = nullptr;
    QPieSeries *m_rateSeries = nullptr;
};
