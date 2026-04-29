#include "bamboosidebar.h"

#include <QPropertyAnimation>
#include <QPushButton>
#include <QVBoxLayout>

namespace {
QPushButton *makeItemButton(const QString &text, QWidget *parent) {
    auto *b = new QPushButton(text, parent);
    b->setFlat(true);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::NoFocus);
    return b;
}
} // namespace

BambooSidebar::BambooSidebar(QWidget *parent) : QWidget(parent) {
    setObjectName(QStringLiteral("BambooSidebar"));
    setFixedWidth(m_sidebarWidth);
    setAttribute(Qt::WA_StyledBackground, true);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 14, 12, 14);
    root->setSpacing(6);

    m_allBtn = makeItemButton(tr("所有"), this);
    m_todayBtn = makeItemButton(tr("今日"), this);
    m_starBtn = makeItemButton(tr("星标"), this);
    m_workBtn = makeItemButton(tr("工作"), this);
    m_lifeBtn = makeItemButton(tr("生活"), this);
    m_mindBtn = makeItemButton(tr("修心"), this);

    root->addWidget(m_allBtn);
    root->addWidget(m_todayBtn);
    root->addWidget(m_starBtn);
    root->addSpacing(6);
    root->addWidget(m_workBtn);
    root->addWidget(m_lifeBtn);
    root->addWidget(m_mindBtn);
    root->addStretch(1);

    m_anim = new QPropertyAnimation(this, "pos", this);
    m_anim->setDuration(260);
    connect(m_anim, &QPropertyAnimation::finished, this, [this] {
        if (!m_expanded) {
            hide();
        }
    });

    applyGeometryForState(false);
    hide();
}

void BambooSidebar::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    applyGeometryForState(m_expanded);
}

void BambooSidebar::applyGeometryForState(bool expanded) {
    if (!parentWidget()) {
        return;
    }

    const int h = parentWidget()->height();
    setFixedHeight(h);

    const int y = 0;
    const int xShown = 0;
    const int xHidden = -width() - 8;
    move(expanded ? xShown : xHidden, y);
}

void BambooSidebar::setExpanded(bool expanded) {
    if (expanded == m_expanded) {
        return;
    }
    m_expanded = expanded;
    emit expandedChanged(m_expanded);

    if (!parentWidget()) {
        return;
    }

    m_anim->stop();

    // Ensure layout/size is up-to-date before animating.
    setFixedHeight(parentWidget()->height());

    const QPoint from = pos();
    const QPoint to = QPoint(expanded ? 0 : (-width() - 8), 0);

    if (expanded) {
        show();
        raise();
        setAttribute(Qt::WA_TransparentForMouseEvents, false);
        m_anim->setEasingCurve(QEasingCurve::OutCubic);
    } else {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        m_anim->setEasingCurve(QEasingCurve::InCubic);
    }

    m_anim->setStartValue(from);
    m_anim->setEndValue(to);

    m_anim->start();
}

void BambooSidebar::toggle() {
    setExpanded(!m_expanded);
}

