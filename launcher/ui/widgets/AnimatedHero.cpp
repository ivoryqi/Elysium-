// SPDX-License-Identifier: GPL-3.0-only
#include "AnimatedHero.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>
#include <cmath>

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
    // Procedural sea artwork painted in code (original work, no external image).
    const QPalette pal = QApplication::palette();
    const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;
    const double t = m_motion ? m_phase.currentValue().toDouble() : 0.0;
    const double a = t * 2 * M_PI;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect());
    QPainterPath clip;
    clip.addRoundedRect(r, 30, 30);
    if (m_squareLeft)
        clip = clip.united([&] { QPainterPath q; q.addRect(QRectF(r.left(), r.top(), r.width() / 2, r.height())); return q; }());
    p.setClipPath(clip);

    QLinearGradient sky(r.topLeft(), r.bottomLeft());
    sky.setColorAt(0.0, dark ? QColor("#0f4c5a") : QColor("#bfe3ea"));
    sky.setColorAt(0.6, dark ? QColor("#0c3a46") : QColor("#e2efee"));
    sky.setColorAt(1.0, dark ? QColor("#08262e") : QColor("#e2efee"));
    p.fillRect(r, sky);

    // sun with a soft halo
    const QPointF sunC(r.width() * 0.72, r.height() * 0.50 + 4 * qSin(a));
    const double sr = r.height() * 0.09;
    QRadialGradient halo(sunC, sr * 3.2);
    QColor hc = dark ? QColor("#98ded6") : QColor("#fff8ea");
    hc.setAlpha(dark ? 60 : 130);
    halo.setColorAt(0, hc);
    hc.setAlpha(0);
    halo.setColorAt(1, hc);
    p.setPen(Qt::NoPen);
    p.setBrush(halo);
    p.drawEllipse(sunC, sr * 3.2, sr * 3.2);
    p.setBrush(dark ? QColor("#98ded6") : QColor("#fbf7ee"));
    p.drawEllipse(sunC, sr, sr);

    // soft clouds drifting right
    auto cloud = [&](double cx, double cy, double w, double h, int alpha) {
        QColor c = dark ? QColor(190, 215, 220) : QColor(255, 255, 255);
        const double x = r.left() + std::fmod(cx * r.width() + t * r.width() * 0.35 + r.width() * 1.4, r.width() * 1.4) - r.width() * 0.2;
        for (int i = 0; i < 5; ++i) {
            QRadialGradient g(QPointF(x + (i - 2) * w * 0.22, cy * r.height() + ((i % 2) ? -h * 0.15 : h * 0.1)), w * 0.3);
            c.setAlpha(alpha);
            g.setColorAt(0, c);
            c.setAlpha(0);
            g.setColorAt(1, c);
            p.setBrush(g);
            p.drawEllipse(QPointF(x + (i - 2) * w * 0.22, cy * r.height() + ((i % 2) ? -h * 0.15 : h * 0.1)), w * 0.3, h * 0.5);
        }
    };
    cloud(0.18, 0.18, r.width() * 0.55, r.height() * 0.12, dark ? 70 : 150);
    cloud(0.60, 0.28, r.width() * 0.45, r.height() * 0.10, dark ? 50 : 120);
    cloud(0.95, 0.12, r.width() * 0.35, r.height() * 0.08, dark ? 40 : 110);

    // layered waves
    const QColor top = dark ? QColor("#15707c") : QColor("#82c4cb");
    const QColor bot = dark ? QColor("#07242c") : QColor("#124f5c");
    for (int i = 0; i < 5; ++i) {
        const double f = i / 4.0;
        const double base = r.height() * (0.58 + 0.10 * i);
        const double amp = r.height() * (0.022 + 0.006 * i);
        const double k = 2 * M_PI / (r.width() * (0.9 - 0.12 * i));
        const double ph = a * (i % 2 ? 1 : -1) + i * 1.7;
        QPainterPath w;
        w.moveTo(r.left(), r.bottom());
        for (double x = r.left(); x <= r.right() + 6; x += 6)
            w.lineTo(x, base + amp * qSin(k * x + ph) + amp * 0.35 * qSin(2.1 * k * x - ph));
        w.lineTo(r.right(), r.bottom());
        w.closeSubpath();
        QColor c(int(top.red() + (bot.red() - top.red()) * f), int(top.green() + (bot.green() - top.green()) * f), int(top.blue() + (bot.blue() - top.blue()) * f));
        p.setBrush(c);
        p.drawPath(w);
    }
}
