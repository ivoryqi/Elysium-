// SPDX-License-Identifier: GPL-3.0-only
// Elysium Launcher: hero card with slowly drifting gradient light. Honors the ReduceMotion setting.
#pragma once

#include <QElapsedTimer>
#include <QFrame>
#include <QVariantAnimation>

class AnimatedHero : public QFrame {
    Q_OBJECT
   public:
    explicit AnimatedHero(QWidget* parent = nullptr);
    void setMotionEnabled(bool on);
    void setSquareLeft(bool on) { m_squareLeft = on; update(); }
    /// Bare: paint no panel at all, so the window surface shows and cards float directly on it.
    void setBare(bool on) { m_bare = on; update(); }
    /// The current backdrop rendered small and scaled back up: a cheap, stable blur for glass panes.
    QImage blurredBackdrop();

   protected:
    void paintEvent(QPaintEvent* e) override;
    void showEvent(QShowEvent* e) override;
    void hideEvent(QHideEvent* e) override;

   private:
    QImage m_blurCache;
    QSize m_blurSize;
    QString m_blurKey;
    QVariantAnimation m_phase;
    int m_paintedStep = -1;  // the drift step the backdrop was last repainted at
    bool m_motion = true;
    bool m_squareLeft = false;
    bool m_bare = false;
};
