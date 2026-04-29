#pragma once

#include <QWidget>

class QTimer;

class ParticleOverlay final : public QWidget {
    Q_OBJECT

public:
    explicit ParticleOverlay(QWidget *parent = nullptr);
    void burstAt(const QPoint &center, int count = 24);
    void burstDrip(const QPoint &center, int count = 18);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    struct Particle {
        QPointF pos;
        QPointF vel;
        qreal life = 0.0;
        qreal ttl = 1.5;
        qreal radius = 2.5;
        QColor color = QColor(212, 175, 55);
    };

    void tick();

    QList<Particle> m_particles;
    QTimer *m_timer = nullptr;
};
