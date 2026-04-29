#include "statspanel.h"

#include <QDate>
#include <QLabel>
#include <QMap>
#include <QPalette>
#include <QVBoxLayout>
#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QChartView>
#include <QtCharts/QPieSeries>
#include <QtCharts/QValueAxis>

#include "core/task.h"
#include "core/taskdatabase.h"
#include "core/tasklistmodel.h"

StatsPanel::StatsPanel(TaskListModel *model, TaskDatabase *db, QWidget *parent)
    : QWidget(parent), m_model(model), m_db(db) {
    setObjectName(QStringLiteral("StatsPanel"));
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(12); // make panel more breathable

    m_total = new QLabel(this);
    m_pending = new QLabel(this);
    m_completed = new QLabel(this);
    m_weekly = new QLabel(this);
    m_monthly = new QLabel(this);
    m_listRate = new QLabel(this);
    m_weekSet = new QBarSet(tr("完成数"));
    m_trendSeries = new QBarSeries(this);
    m_trendSeries->append(m_weekSet);
    m_trendAxisX = new QBarCategoryAxis(this);
    m_trendAxisY = new QValueAxis(this);
    m_trendAxisY->setLabelFormat(QStringLiteral("%d"));
    m_trendAxisY->setMin(0.0);
    auto *trendChart = new QChart();
    trendChart->addSeries(m_trendSeries);
    trendChart->addAxis(m_trendAxisX, Qt::AlignBottom);
    trendChart->addAxis(m_trendAxisY, Qt::AlignLeft);
    m_trendSeries->attachAxis(m_trendAxisX);
    m_trendSeries->attachAxis(m_trendAxisY);
    trendChart->legend()->hide();
    trendChart->setTitle(tr("最近 7 天完成趋势"));
    trendChart->setBackgroundVisible(false);
    trendChart->setMargins(QMargins(0, 0, 0, 0));
    m_trendChart = new QChartView(trendChart, this);
    m_trendChart->setMinimumHeight(220);
    m_trendChart->setRenderHint(QPainter::Antialiasing, true);
    m_trendChart->hide(); // paging mode may make chart stats misleading; keep panel compact.

    m_rateSeries = new QPieSeries(this);
    auto *rateChart = new QChart();
    rateChart->addSeries(m_rateSeries);
    rateChart->setTitle(tr("分组完成率"));
    rateChart->legend()->setAlignment(Qt::AlignBottom);
    rateChart->setBackgroundVisible(false);
    rateChart->setMargins(QMargins(0, 0, 0, 0));
    m_rateChart = new QChartView(rateChart, this);
    m_rateChart->setMinimumHeight(220);
    m_rateChart->setRenderHint(QPainter::Antialiasing, true);
    m_rateChart->hide(); // paging mode may make chart stats misleading; keep panel compact.

    layout->addWidget(m_total);
    layout->addWidget(m_pending);
    layout->addWidget(m_completed);
    layout->addWidget(m_weekly);
    layout->addWidget(m_monthly);
    layout->addWidget(m_listRate);
    layout->addWidget(m_trendChart);
    layout->addWidget(m_rateChart);
    refresh();
}

void StatsPanel::refresh() {
    if (!m_model) {
        return;
    }
    const int total = m_model->totalCount();
    const int pending = m_model->pendingCount();
    const int completed = total - pending;
    const QColor textColor = palette().color(QPalette::WindowText);
    m_total->setText(tr("总任务：%1").arg(total));
    m_pending->setText(tr("待完成：%1").arg(pending));
    m_completed->setText(tr("已完成：%1").arg(completed));
    // Avoid duplicating the same number in both "待完成" and "待办数量".
    // When there are pending tasks, hide the "待办数量" row; when cleared, show praise.
    m_weekly->setVisible(pending == 0);

    if (pending > 0) {
        m_monthly->setText(tr("继续把墨迹落下去"));
        m_listRate->setText(tr("专注越久，收束越轻"));
        return;
    }

    int focusMinutes = 0;
    if (m_db && m_db->isOpen()) {
        focusMinutes = m_db->totalFocusMinutes();
    }

    QString praise;
    if (focusMinutes < 30) {
        praise = tr("刚刚起笔，也很漂亮。继续保持专注！");
    } else if (focusMinutes < 90) {
        praise = tr("收束得很稳，待办清空只是一个开始。");
    } else if (focusMinutes < 180) {
        praise = tr("专注成墨，恭喜完成清空，继续书写！");
    } else if (focusMinutes < 360) {
        praise = tr("专注已经成章，今天的收束真漂亮。");
    } else {
        praise = tr("专注深如墨海，恭喜完成全清空的漂亮收束！");
    }

    m_weekly->setText(praise);
    m_monthly->setText(tr("专注总计：%1 分钟").arg(focusMinutes));
    m_listRate->setText(tr("已完成待办全部内容，收笔安稳"));

    m_trendChart->hide();
    m_rateChart->hide();
}
