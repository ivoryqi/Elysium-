// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#include "GlassPane.h"
#include "ui/themes/ElysiumTheme.h"
#include "ui/themes/ElysiumTokens.h"

#include <QApplication>
#include <QPainter>
#include <QLinearGradient>
#include <QPainterPath>
#include "AnimatedHero.h"

GlassPane::GlassPane(QWidget* parent, int radius, bool frost) : QWidget(parent), m_radius(radius), m_frost(frost)
{
    setAttribute(Qt::WA_NoSystemBackground, false);

}

void GlassPane::paintEvent(QPaintEvent*)
{
    const QPalette pal = QApplication::palette();
    const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath path;
    path.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), m_radius, m_radius);
    p.setClipPath(path);

    // The blurred backdrop, sampled from the hero this pane sits on.
    AnimatedHero* hero = nullptr;
    for (QWidget* w = parentWidget(); w; w = w->parentWidget()) {
        if (auto* h = qobject_cast<AnimatedHero*>(w)) {
            hero = h;
            break;
        }
    }
    bool painted = false;
    if (hero) {
        const QImage blur = hero->blurredBackdrop();
        if (!blur.isNull() && !hero->size().isEmpty()) {
            const QRect g(mapTo(hero, QPoint(0, 0)), size());
            const double sx = double(blur.width()) / hero->width();
            const double sy = double(blur.height()) / hero->height();
            const QRectF src(g.left() * sx, g.top() * sy, g.width() * sx, g.height() * sy);
            p.drawImage(QRectF(rect()), blur, src);
            m_sample = blur.copy(src.toRect());
            painted = true;
        }
    }
    if (!painted) {
        QColor base = pal.color(QPalette::Active, QPalette::Base);
        if (ElysiumTheme::translucent())
            base.setAlpha(int(Tokens::glassStrongAlphaDark * ElysiumTheme::panelScale()));
        p.fillRect(rect(), base);
    }

    // Glass wash: keeps text readable over a busy backdrop.
    const QColor surface = pal.color(QPalette::Active, QPalette::Base);
    const QColor window = pal.color(QPalette::Active, QPalette::Window);
    int alpha = int((dark ? 168 : 150) * ElysiumTheme::panelScale());
    QColor wash = surface;
    if (dark) {
        // a tint of the accent in the glass: charcoal alone reads flat, tinted glass reads like material
        const QColor accent = pal.color(QPalette::Active, QPalette::Highlight);
        auto mix = [](int a, int b, double f) { return int(a + (b - a) * f); };
        wash = QColor(mix(surface.red(), accent.red(), 0.09), mix(surface.green(), accent.green(), 0.09), mix(surface.blue(), accent.blue(), 0.12));
    }
    if (painted && !m_sample.isNull()) {
        const QImage probe = m_sample.scaled(1, 1, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const double lum = probe.pixelColor(0, 0).lightnessF();
        if (dark && lum > 0.5) {
            wash = window;
            alpha = int(205 * ElysiumTheme::panelScale());
        } else if (!dark && lum < 0.45) {
            wash = QColor(255, 255, 255);
            alpha = int(200 * ElysiumTheme::panelScale());
        }
    }
    if (m_frost) {
        wash = QColor(255, 255, 255);
        alpha = 60;
        // Chips carry white text: over a pale backdrop, tint dark instead so the text stays readable.
        if (painted && !m_sample.isNull()) {
            const QImage probe = m_sample.scaled(1, 1, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            if (probe.pixelColor(0, 0).lightnessF() > 0.55) {
                wash = QColor(14, 52, 62);
                alpha = 150;
            }
        }
    }
    p.fillRect(rect(), QColor(wash.red(), wash.green(), wash.blue(), alpha));

    // Warm wash: a hero surface catching light, warm at the top-left and fading into the tint.
    if (m_warm) {
        QLinearGradient warm(QPointF(0, 0), QPointF(width() * 0.85, height()));
        if (dark) {
            warm.setColorAt(0.0, QColor(255, 172, 96, 34));
            warm.setColorAt(0.55, QColor(150, 110, 190, 20));
            warm.setColorAt(1.0, QColor(0, 0, 0, 0));
        } else {
            warm.setColorAt(0.0, QColor(255, 205, 152, 130));
            warm.setColorAt(0.5, QColor(255, 234, 210, 84));
            warm.setColorAt(1.0, QColor(255, 255, 255, 0));
        }
        p.fillRect(rect(), warm);
    }

    // Contact shadow, painted inside the card: a soft band under the bottom edge.
    // Painted here rather than as a QGraphicsDropShadowEffect so it never leaks
    // outside the pane and degrades cleanly with no compositor.
    {
        const double band = qMin<double>(height() * 0.26, 64.0);
        QLinearGradient contact(QPointF(0, height() - band), QPointF(0, height()));
        contact.setColorAt(0.0, QColor(0, 0, 0, 0));
        contact.setColorAt(0.55, QColor(0, 0, 0, dark ? 22 : 12));
        contact.setColorAt(1.0, QColor(0, 0, 0, dark ? 56 : 30));
        p.fillRect(QRectF(0, height() - band, width(), band), contact);
    }

    // Inner hairline highlight along the top edge: the tell of a real material rather than a filled rect.
    {
        QPainterPath inner;
        inner.addRoundedRect(QRectF(rect()).adjusted(1.5, 1.5, -1.5, -1.5), m_radius - 1, m_radius - 1);
        p.setClipping(false);
        p.setClipPath(path);
        p.setPen(QPen(dark ? QColor(255, 255, 255, 34) : QColor(255, 255, 255, 110), 1.0));
        p.setBrush(Qt::NoBrush);
        p.drawPath(inner);
        p.setClipping(false);
    }

    p.setClipping(false);
    // Light glass gets a dark hairline: a white one on a white card reads as a thick ring.
    p.setPen(QPen(dark ? QColor(255, 255, 255, 38) : QColor(0, 0, 0, 18), 1));
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
}
