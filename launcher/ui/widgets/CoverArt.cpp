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
#include "CoverArt.h"

#include <QLinearGradient>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

namespace {

/// Loader decides the hue family, so two instances of the same loader look related on a shelf.
QColor loaderTint(const QString& loader)
{
    const QString l = loader.toLower();
    if (l.contains("neoforge"))
        return QColor(74, 78, 134);
    if (l.contains("fabric"))
        return QColor(62, 110, 134);
    if (l.contains("forge"))
        return QColor(106, 92, 134);
    if (l.contains("quilt"))
        return QColor(47, 107, 88);
    if (l.contains("paper") || l.contains("server"))
        return QColor(62, 122, 94);
    return QColor(138, 122, 94);  // vanilla: neutral sand
}

/// A stable pseudo-random value in [0,1) from the seed and a salt.
double pick(const QString& seed, int salt)
{
    const uint h = qHash(seed, salt * 2654435761u);
    return double(h % 10000) / 10000.0;
}

}  // namespace

CoverArt::CoverArt(QWidget* parent) : QWidget(parent)
{
    setAttribute(Qt::WA_OpaquePaintEvent, false);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void CoverArt::setSeed(const QString& name, const QString& loader)
{
    m_name = name;
    m_loader = loader;
    update();
}

void CoverArt::setCornerRadius(int r)
{
    m_radius = r;
    update();
}

void CoverArt::setScrim(bool on)
{
    m_scrim = on;
    update();
}

void CoverArt::paintEvent(QPaintEvent*)
{
    if (width() <= 0 || height() <= 0)
        return;

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    QPainterPath clip;
    clip.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), m_radius, m_radius);
    p.setClipPath(clip);

    const QString seed = m_name.isEmpty() ? QStringLiteral("instance") : m_name;
    const QColor tint = loaderTint(m_loader);

    // base wash
    QLinearGradient base(0, 0, width(), height());
    base.setColorAt(0.0, tint.darker(430));
    base.setColorAt(0.55, tint.darker(520));
    base.setColorAt(1.0, QColor(11, 12, 14));
    p.fillRect(rect(), base);

    // three blobs, placed and coloured from the seed
    for (int i = 0; i < 3; ++i) {
        const double p1 = pick(seed, i * 2 + 1);
        const double p2 = pick(seed, i * 2 + 2);
        const double x = (i % 2 == 0) ? (0.02 + 0.40 * p1) : (0.58 + 0.40 * p1);
        const double y = -0.05 + 0.70 * p2;
        const double r = qMin(width(), height()) * (0.55 + 0.45 * pick(seed, i + 11));
        QColor c = QColor::fromHsv((tint.hue() + int(40 * (pick(seed, i + 21) - 0.5)) + 360) % 360,
                                   qBound(60, tint.saturation() + 40, 235),
                                   qBound(70, tint.value() + 10, 150));
        if (i == 1)
            c = QColor::fromHsv((tint.hue() + 300 + int(60 * pick(seed, 31))) % 360, qBound(30, tint.saturation() - 30, 255), qMin(255, tint.value() + 30));
        QRadialGradient g(QPointF(x * width(), y * height()), r);
        g.setColorAt(0.0, QColor(c.red(), c.green(), c.blue(), 170));
        g.setColorAt(0.55, QColor(c.red(), c.green(), c.blue(), 64));
        g.setColorAt(1.0, QColor(c.red(), c.green(), c.blue(), 0));
        p.fillRect(rect(), g);
    }

    // a soft light from the top-left, so the surface reads as glass rather than paint
    QRadialGradient sheen(QPointF(width() * 0.15, 0), qMax(width(), height()) * 0.9);
    sheen.setColorAt(0.0, QColor(255, 255, 255, 16));
    sheen.setColorAt(1.0, QColor(255, 255, 255, 0));
    p.fillRect(rect(), sheen);

    if (m_scrim) {
        QLinearGradient scrim(0, 0, 0, height());
        scrim.setColorAt(0.0, QColor(10, 10, 12, 0));
        scrim.setColorAt(0.45, QColor(10, 10, 12, 70));
        scrim.setColorAt(1.0, QColor(10, 10, 12, 190));
        p.fillRect(rect(), scrim);
    }

    // hairline rim
    p.setClipping(false);
    p.setPen(QPen(QColor(255, 255, 255, 26), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), m_radius, m_radius);
}
