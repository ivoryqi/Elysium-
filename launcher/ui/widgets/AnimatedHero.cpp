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
    m_phase.setDuration(14000);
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
    const QColor deep = accent.darker(170);
    const QColor glow = accent.lighter(135);
    const double t = m_motion ? m_phase.currentValue().toDouble() : 0.0;
    const double a = t * 2 * M_PI;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath clip;
    clip.addRoundedRect(r, 22, 22);
    p.setClipPath(clip);

    // base gradient, angle drifts slowly
    QPointF c = r.center();
    QPointF d(qCos(a) * r.width() * 0.5, qSin(a) * r.height() * 0.5);
    QLinearGradient base(c - d, c + d);
    base.setColorAt(0.0, accent);
    base.setColorAt(1.0, deep);
    p.fillRect(r, base);

    // two soft light blobs orbiting at different speeds
    auto blob = [&](QPointF center, double radius, QColor col, int alpha) {
        QRadialGradient g(center, radius);
        col.setAlpha(alpha);
        g.setColorAt(0.0, col);
        col.setAlpha(0);
        g.setColorAt(1.0, col);
        p.fillRect(r, g);
    };
    blob(QPointF(r.width() * (0.25 + 0.2 * qSin(a)), r.height() * (0.35 + 0.25 * qCos(a * 1.0))), r.width() * 0.45, glow, 120);
    blob(QPointF(r.width() * (0.8 + 0.12 * qCos(a * 2)), r.height() * (0.7 + 0.2 * qSin(a * 2))), r.width() * 0.35, glow.lighter(110), 70);

    // thin top highlight for a bit of volume
    QLinearGradient sheen(r.topLeft(), QPointF(r.left(), r.top() + r.height() * 0.5));
    sheen.setColorAt(0.0, QColor(255, 255, 255, 38));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.fillRect(r, sheen);
}
