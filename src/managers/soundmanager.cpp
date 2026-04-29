#include "soundmanager.h"

#include <QApplication>
#include <QSettings>
#include <QSoundEffect>

namespace {
QSoundEffect *createEffect(const QString &resourcePath, QObject *parent) {
    auto *effect = new QSoundEffect(parent);
    effect->setSource(QUrl(resourcePath));
    effect->setLoopCount(1);
    effect->setVolume(0.78f);
    return effect;
}
}

SoundManager::SoundManager(QObject *parent) : QObject(parent) {
    QSettings settings;
    m_enabled = settings.value(QStringLiteral("sound/enabled"), true).toBool();
    m_add = createEffect(QStringLiteral("qrc:/sounds/add.wav"), this);
    m_complete = createEffect(QStringLiteral("qrc:/sounds/complete.wav"), this);
    m_delete = createEffect(QStringLiteral("qrc:/sounds/delete.wav"), this);
}

void SoundManager::setEnabled(bool enabled) {
    if (m_enabled == enabled) {
        return;
    }
    m_enabled = enabled;
    QSettings().setValue(QStringLiteral("sound/enabled"), m_enabled);
}

void SoundManager::playAdd() {
    playEffect(m_add, 1);
}

void SoundManager::playComplete() {
    playEffect(m_complete, 2);
}

void SoundManager::playDelete() {
    playEffect(m_delete, 1);
}

void SoundManager::playEffect(QSoundEffect *effect, int fallbackBeeps) const {
    if (!m_enabled) {
        return;
    }
    if (effect && effect->status() != QSoundEffect::Error && effect->source().isValid()) {
        effect->play();
        return;
    }
    for (int i = 0; i < qMax(1, fallbackBeeps); ++i) {
        QApplication::beep();
    }
}
