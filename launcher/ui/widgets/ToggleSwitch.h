// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#pragma once

#include <QWidget>

class QPropertyAnimation;

/// A 38x22 macOS-style switch: neutral track, a knob that slides, and a short animation that
/// honours the Reduce motion setting.
class ToggleSwitch : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal position READ position WRITE setPosition)

   public:
    explicit ToggleSwitch(QWidget* parent = nullptr);

    bool isChecked() const { return m_on; }
    void setChecked(bool on, bool animate = true);
    qreal position() const { return m_pos; }
    void setPosition(qreal p);

    QSize sizeHint() const override { return { 38, 22 }; }

   signals:
    void toggled(bool on);

   protected:
    void paintEvent(QPaintEvent* event) override;
    bool event(QEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

   private:
    bool m_on = false;
    qreal m_pos = 0.0;
    QPropertyAnimation* m_anim = nullptr;
};
