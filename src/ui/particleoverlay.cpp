#include "particleoverlay.h"

#include <algorithm>
#include <cmath>
#include <QPainter>
#include <QRandomGenerator>
#include <QTimer>

namespace {
qreal randRange(qreal min, qreal max) {
    return min + (QRandomGenerator::global()->generateDouble() * (max - min));
}
}

ParticleOverlay::ParticleOverlay(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setAttribute(Qt::WA_TranslucentBackground, true);

    m_timer = new QTimer(this);
    m_timer->setInterval(16);
    connect(m_timer, &QTimer::timeout, this, &ParticleOverlay::tick);
}

void ParticleOverlay::burstAt(const QPoint &center, int count) {
    const int capped = qMin(count, 50);
    for (int i = 0; i < capped; ++i) {
        const qreal angle = randRange(0.0, 6.283185307);
        const qreal speed = randRange(20.0, 80.0);
        Particle p;
        p.pos = center;
        p.vel = QPointF(std::cos(angle) * speed, std::sin(angle) * speed - 30.0);
        p.life = 0.0;
        p.ttl = randRange(1.2, 2.2);
        p.radius = randRange(2.0, 6.0);
        p.color = QColor(212, 175, 55);
        m_particles.push_back(p);
    }
    if (!m_particles.isEmpty() && !m_timer->isActive()) {
        m_timer->start();
    }
    update();
}

void ParticleOverlay::burstDrip(const QPoint &center, int count) {
    const int capped = qMin(count, 40);
    for (int i = 0; i < capped; ++i) {
        const qreal spread = randRange(-0.7, 0.7);
        const qreal speed = randRange(40.0, 130.0);
        Particle p;
        p.pos = center + QPointF(randRange(-8.0, 8.0), randRange(-3.0, 3.0));
        p.vel = QPointF(spread * speed * 0.35, std::abs(spread) * 10.0 + speed);
        p.life = 0.0;
        p.ttl = randRange(0.35, 0.9);
        p.radius = randRange(1.6, 4.8);
        p.color = QColor(90, 70, 56);
        m_particles.push_back(p);
    }
    if (!m_particles.isEmpty() && !m_timer->isActive()) {
        m_timer->start();
    }
    update();
}

void ParticleOverlay::tick() {
    const qreal dt = 0.016;
    for (Particle &p : m_particles) {
        p.life += dt;
        p.vel += QPointF(0.0, 28.0 * dt);
        p.pos += p.vel * dt;
    }
    m_particles.erase(std::remove_if(m_particles.begin(), m_particles.end(), [](const Particle &p) {
        return p.life >= p.ttl;
    }),
                      m_particles.end());
    if (m_particles.isEmpty()) {
        m_timer->stop();
    }
    update();
}

void ParticleOverlay::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event)
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setPen(Qt::NoPen);
    for (const Particle &p : m_particles) {
        const qreal alpha = qBound<qreal>(0.0, 1.0 - (p.life / p.ttl), 1.0);
        QColor c = p.color;
        c.setAlpha(static_cast<int>(alpha * 190));
        painter.setBrush(c);
        painter.drawEllipse(p.pos, p.radius, p.radius);
    }
}
