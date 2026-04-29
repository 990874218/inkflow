#pragma once

#include <QObject>

class QSoundEffect;

class SoundManager final : public QObject {
    Q_OBJECT

public:
    explicit SoundManager(QObject *parent = nullptr);
    bool enabled() const { return m_enabled; }
    void setEnabled(bool enabled);

public slots:
    void playAdd();
    void playComplete();
    void playDelete();

private:
    void playEffect(QSoundEffect *effect, int fallbackBeeps = 1) const;

    bool m_enabled = true;
    QSoundEffect *m_add = nullptr;
    QSoundEffect *m_complete = nullptr;
    QSoundEffect *m_delete = nullptr;
};
