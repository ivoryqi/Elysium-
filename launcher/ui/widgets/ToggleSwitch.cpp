// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#include "ToggleSwitch.h"
#include "ui/widgets/InkQss.h"
#include "ui/themes/ElysiumMotion.h"
#include "ui/themes/ElysiumTokens.h"

#include <QApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPropertyAnimation>

ToggleSwitch::ToggleSwitch(QWidget* parent) : QWidget(parent)
{
    setFixedSize(44, 28);  // 38x22 track plus a 3px margin for the focus ring
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    m_anim = new QPropertyAnimation(this, "position", this);
    m_anim->setDuration(Tokens::motionKnob);
    m_anim->setEasingCurve(Motion::easeSpring());
}

void ToggleSwitch::setPosition(qreal p)
{
    m_pos = qBound(0.0, p, 1.0);
    update();
}

void ToggleSwitch::setChecked(bool on, bool animate)
{
    if (m_on == on && m_pos == (on ? 1.0 : 0.0))
        return;
    m_on = on;
    const bool reduce = qApp && qApp->property("elysiumReduceMotion").toBool();
    if (animate && !reduce) {
        m_anim->stop();
        m_anim->setStartValue(m_pos);
        m_anim->setEndValue(on ? 1.0 : 0.0);
        m_anim->start();
    } else {
        m_anim->stop();
        setPosition(on ? 1.0 : 0.0);
    }
    update();
}

void ToggleSwitch::keyPressEvent(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Space || event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
        setChecked(!m_on);
        emit toggled(m_on);
        event->accept();
        return;
    }
    QWidget::keyPressEvent(event);
}

void ToggleSwitch::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && rect().contains(event->pos())) {
        setChecked(!m_on);
        emit toggled(m_on);
    }
    QWidget::mouseReleaseEvent(event);
}

// The keyboard ring depends on the kbFocus property, which changes after the focus event, so repaint
// whenever the style or the focus state is refreshed.
bool ToggleSwitch::event(QEvent* e)
{
    if (e->type() == QEvent::StyleChange || e->type() == QEvent::FocusIn || e->type() == QEvent::FocusOut)
        update();
    return QWidget::event(e);
}

void ToggleSwitch::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    // The widget keeps a 3px transparent margin so the focus ring can sit outside the track, in the
    // margin, concentric with the pill. A ring inside the track crossed the knob and clipped at the
    // widget edge; a ring outside the widget was cut off.
    const QRectF track = trackRect();
    // Light surface: the same switch with the roles inverted, a dark track when on and a grey one
    // when off, and a white knob with a soft edge so it never dissolves into a white card.
    const bool dark = uiIsDark(this);
    QColor trackColor = dark ? (m_on ? QColor(237, 237, 239, 235) : QColor(255, 255, 255, 41))
                             : (m_on ? QColor(28, 29, 31, 235) : QColor(0, 0, 0, 48));
    p.setPen(QPen(dark ? (m_on ? QColor(255, 255, 255, 30) : QColor(255, 255, 255, 26))
                       : QColor(0, 0, 0, m_on ? 20 : 46), 1));
    p.setBrush(trackColor);
    p.drawRoundedRect(track, track.height() / 2.0, track.height() / 2.0);

    const qreal knob = 18.0;
    const qreal x = track.left() + 1.5 + m_pos * (track.width() - knob - 3.0);
    const QRectF knobRect(x, track.top() + 1.5, knob, knob);
    p.setPen(Qt::NoPen);
    if (!dark) {
        p.setBrush(QColor(0, 0, 0, 34));
        p.drawEllipse(knobRect.adjusted(-0.5, 0, 0.5, 1.5));
    }
    p.setBrush(dark ? (m_on ? QColor(23, 24, 26) : QColor(237, 237, 239)) : QColor(255, 255, 255));
    p.drawEllipse(knobRect);

    if (hasFocus() && property("kbFocus").toBool()) {  // keyboard focus only
        p.setPen(QPen(dark ? QColor(255, 255, 255, 200) : QColor(0, 0, 0, 200), 1.0));  // the same weight the inputs and segBtn use
        p.setBrush(Qt::NoBrush);
        const QRectF ring = track.adjusted(-1.5, -1.5, 1.5, 1.5);
        p.drawRoundedRect(ring, ring.height() / 2.0, ring.height() / 2.0);
    }
}
