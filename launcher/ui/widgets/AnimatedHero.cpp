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
    // Procedural sea artwork, drawn with QPainter (original work, no external image).
    const QPalette pal = QApplication::palette();
    const QColor accent = pal.color(QPalette::Active, QPalette::Highlight);
    const double t = m_motion ? m_phase.currentValue().toDouble() : 0.0;
    const double a = t * 2 * M_PI;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    QPainterPath clip;
    clip.addRoundedRect(r, 26, 26);
    p.setClipPath(clip);

    // sky and deep water (gradient only inside the artwork)
    QLinearGradient sky(r.topLeft(), r.bottomLeft());
    sky.setColorAt(0.0, accent.darker(320));
    sky.setColorAt(1.0, accent.darker(210));
    p.fillRect(r, sky);

    // soft sun/moon disc
    QColor disc = accent.lighter(190);
    disc.setAlpha(60);
    p.setPen(Qt::NoPen);
    p.setBrush(disc);
    p.drawEllipse(QPointF(r.width() * 0.72, r.height() * 0.30), r.height() * 0.16, r.height() * 0.16);

    // layered waves drifting at different speeds
    for (int i = 0; i < 5; ++i) {
        const double base = r.height() * (0.45 + 0.11 * i);
        const double amp = r.height() * (0.035 + 0.008 * i);
        const double k = 2 * M_PI / (r.width() * (0.55 - 0.05 * i));
        const double ph = a * (1 + i % 2) * (i % 2 ? 1 : -1) + i * 1.7;
        QPainterPath w;
        w.moveTo(r.left(), r.bottom());
        for (double x = r.left(); x <= r.right() + 6; x += 6)
            w.lineTo(x, base + amp * qSin(k * x + ph) + amp * 0.4 * qSin(2.3 * k * x - ph));
        w.lineTo(r.right(), r.bottom());
        w.closeSubpath();
        QColor c = accent.lighter(100 + 7 * i);
        c.setAlpha(60 + 18 * i);
        p.setBrush(c);
        p.drawPath(w);
    }
}
