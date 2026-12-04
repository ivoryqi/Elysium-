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

#include <QElapsedTimer>
#include <cstdio>

GlassPane::GlassPane(QWidget* parent, int radius, bool frost) : QWidget(parent), m_radius(radius), m_frost(frost)
{
    setAttribute(Qt::WA_NoSystemBackground, false);

}

void GlassPane::paintEvent(QPaintEvent*)
{
    static const bool perf = qEnvironmentVariableIsSet("ELYSIUM_PERF");
    QElapsedTimer perfT;
    if (perf)
        perfT.start();
    if (property("flat").toBool())
        return;  // a transparent holder: the panes inside carry the glass, so there is one frame, not two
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
            p.setOpacity(Tokens::glassBlurOpacity);
            p.drawImage(QRectF(rect()), blur, src);
            p.setOpacity(1.0);
            m_sample = blur.copy(src.toRect());
            painted = true;
        }
    }
    if (!painted) {
        QColor base = pal.color(QPalette::Active, QPalette::Base);
        if (ElysiumTheme::translucent()) {
            bool inside = false;
            for (QWidget* w = parentWidget(); w && !inside; w = w->parentWidget())
                inside = dynamic_cast<GlassPane*>(w) != nullptr;
            base.setAlpha(int(Tokens::glassBaseAlpha * (inside ? Tokens::glassNestedScale : 1.0) * ElysiumTheme::panelScale()));
        }
        p.fillRect(rect(), base);
    }

    // Glass wash: keeps text readable over a busy backdrop.
    const QColor surface = pal.color(QPalette::Active, QPalette::Base);
    const QColor window = pal.color(QPalette::Active, QPalette::Window);
    // Glass, not a solid card: the blurred backdrop has to read through. The panel-opacity setting scales this.
    // A pane sitting inside another pane gets less wash, so nesting stays translucent.
    bool nested = false;
    for (QWidget* w = parentWidget(); w && !nested; w = w->parentWidget())
        nested = dynamic_cast<GlassPane*>(w) != nullptr && !w->property("flat").toBool();
    const double nest = nested ? Tokens::glassNestedScale : 1.0;
    int alpha = int((dark ? Tokens::glassWashDark : Tokens::glassWashLight) * nest * ElysiumTheme::panelScale());
    // Elysium: glass is translucent dark, never tinted. Mixing the accent into the wash turned every
    // panel navy, which reads as a colour choice nobody made.
    QColor wash = surface;
    if (painted && !m_sample.isNull()) {
        const QImage probe = m_sample.scaled(1, 1, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        const double lum = probe.pixelColor(0, 0).lightnessF();
        if (dark && lum > 0.5) {
            wash = window;
            alpha = int(110 * nest * ElysiumTheme::panelScale());
        } else if (!dark && lum < 0.45) {
            wash = QColor(255, 255, 255);
            alpha = int(120 * nest * ElysiumTheme::panelScale());
        }
    }
    if (m_frost) {
        wash = QColor(255, 255, 255);
        alpha = 60;
        // Chips carry white text: over a pale backdrop, tint dark instead so the text stays readable.
        if (painted && !m_sample.isNull()) {
            const QImage probe = m_sample.scaled(1, 1, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
            if (probe.pixelColor(0, 0).lightnessF() > 0.55) {
                wash = QColor(20, 20, 20);
                alpha = 150;
            }
        }
    }
    p.fillRect(rect(), QColor(wash.red(), wash.green(), wash.blue(), alpha));

    // Warm wash: a hero surface catching light, warm at the top-left and fading into the tint.
    if (m_warm) {
        QLinearGradient warm(QPointF(0, 0), QPointF(width() * 0.85, height()));
        if (dark) {
            warm.setColorAt(0.0, QColor(255, 186, 130, 26));
            warm.setColorAt(0.55, QColor(255, 210, 170, 10));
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

    if (perf) {
        const double ms = perfT.nsecsElapsed() / 1e6;
        if (ms >= 0.5)
            fprintf(stderr, "PERF GlassPane %dx%d %.2f ms\n", width(), height(), ms);
    }
}
