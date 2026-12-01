// SPDX-License-Identifier: GPL-3.0-only
#include "AnimatedHero.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>

AnimatedHero::AnimatedHero(QWidget* parent) : QFrame(parent)
{
    m_phase.setStartValue(0.0);
    m_phase.setEndValue(1.0);
    m_phase.setDuration(30000);
    m_phase.setLoopCount(-1);
    m_phase.setEasingCurve(QEasingCurve::Linear);
    connect(&m_phase, &QVariantAnimation::valueChanged, this, [this] { update(); });
}

void AnimatedHero::setMotionEnabled(bool on)
{
    m_motion = on;
    if (on && isVisible())
        m_phase.start();
    else
        m_phase.pause();
    update();
}

void AnimatedHero::showEvent(QShowEvent* e)
{
    QFrame::showEvent(e);
    if (m_motion)
        m_phase.start();
}

void AnimatedHero::hideEvent(QHideEvent* e)
{
    QFrame::hideEvent(e);
    m_phase.pause();
}

void AnimatedHero::paintEvent(QPaintEvent*)
{
    const QPalette pal = QApplication::palette();
    const QColor accent = pal.color(QPalette::Active, QPalette::Highlight);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath clip;
    clip.addRoundedRect(r, 26, 26);
    p.setClipPath(clip);

    // flat solid fill, no decorative gradients
    p.fillRect(r, pal.color(QPalette::Active, QPalette::Base));
}
