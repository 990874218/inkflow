#pragma once

#include <QWidget>

class QPushButton;
class QPropertyAnimation;

class BambooSidebar final : public QWidget {
    Q_OBJECT

public:
    explicit BambooSidebar(QWidget *parent = nullptr);

    bool isExpanded() const { return m_expanded; }

public slots:
    void setExpanded(bool expanded);
    void toggle();

signals:
    void expandedChanged(bool expanded);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void applyGeometryForState(bool expanded);

    bool m_expanded = false;
    int m_sidebarWidth = 140;

    QPropertyAnimation *m_anim = nullptr;

    QPushButton *m_allBtn = nullptr;
    QPushButton *m_todayBtn = nullptr;
    QPushButton *m_starBtn = nullptr;
    QPushButton *m_workBtn = nullptr;
    QPushButton *m_lifeBtn = nullptr;
    QPushButton *m_mindBtn = nullptr;
};

