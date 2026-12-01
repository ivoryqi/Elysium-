// SPDX-License-Identifier: GPL-3.0-only
// Elysium Launcher: hero card with slowly drifting gradient light. Honors the ReduceMotion setting.
#pragma once

#include <QFrame>
#include <QVariantAnimation>

class AnimatedHero : public QFrame {
   public:
    explicit AnimatedHero(QWidget* parent = nullptr);
    void setMotionEnabled(bool on);
    void setSquareLeft(bool on) { m_squareLeft = on; update(); }

   protected:
    void paintEvent(QPaintEvent* e) override;
    void showEvent(QShowEvent* e) override;
    void hideEvent(QHideEvent* e) override;

   private:
    QVariantAnimation m_phase;
    bool m_motion = true;
    bool m_squareLeft = false;
};
