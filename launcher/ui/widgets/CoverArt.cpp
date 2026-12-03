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
#include <QPolygonF>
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

void CoverArt::setCustomImage(const QString& path)
{
    m_image = path.isEmpty() ? QImage() : QImage(path);
    m_hasCustom = !m_image.isNull();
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

    if (m_hasCustom) {
        // centre-crop to the widget's aspect so the same file serves the card and the hero
        const double targetAspect = double(width()) / double(qMax(1, height()));
        const double srcAspect = double(m_image.width()) / double(qMax(1, m_image.height()));
        QRect src(0, 0, m_image.width(), m_image.height());
        if (srcAspect > targetAspect) {
            const int w = int(m_image.height() * targetAspect);
            src = QRect((m_image.width() - w) / 2, 0, w, m_image.height());
        } else if (srcAspect < targetAspect) {
            const int h = int(m_image.width() / targetAspect);
            src = QRect(0, (m_image.height() - h) / 2, m_image.width(), h);
        }
        p.drawImage(rect(), m_image, src);
    } else {
        paintGenerated(p);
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

void CoverArt::paintGenerated(QPainter& p)
{
    const QString seed = m_name.isEmpty() ? QStringLiteral("instance") : m_name;
    QColor tint = loaderTint(m_loader);
    // the same loader still gives each instance its own colour, a little off the family hue
    tint = QColor::fromHsv((tint.hue() + int(24 * (pick(seed, 101) - 0.5)) + 360) % 360,
                           qBound(50, tint.saturation() + int(40 * (pick(seed, 102) - 0.5)), 235),
                           qBound(70, tint.value() + int(30 * (pick(seed, 103) - 0.5)), 170));

    // base wash
    QLinearGradient base(0, 0, width(), height());
    base.setColorAt(0.0, tint.darker(430));
    base.setColorAt(0.55, tint.darker(520));
    base.setColorAt(1.0, QColor(11, 12, 14));
    p.fillRect(rect(), base);

    const int variant = int(qHash(seed) % 3);

    if (variant == 0) {
        // layered gradient mesh
        for (int i = 0; i < 3; ++i) {
            const double p1 = pick(seed, i * 2 + 1);
            const double p2 = pick(seed, i * 2 + 2);
            const double x = (i % 2 == 0) ? (0.02 + 0.40 * p1) : (0.58 + 0.40 * p1);
            const double y = -0.05 + 0.70 * p2;
            const double r = qMin(width(), height()) * (0.55 + 0.45 * pick(seed, i + 11));
            QColor c = QColor::fromHsv((tint.hue() + int(40 * (pick(seed, i + 21) - 0.5)) + 360) % 360,
                                       qBound(60, tint.saturation() + 40, 235), qBound(70, tint.value() + 10, 150));
            if (i == 1)
                c = QColor::fromHsv((tint.hue() + 300) % 360, qBound(40, tint.saturation(), 200), qBound(70, tint.value() + 20, 160));
            QRadialGradient g(QPointF(x * width(), y * height()), r);
            g.setColorAt(0.0, QColor(c.red(), c.green(), c.blue(), 170));
            g.setColorAt(0.55, QColor(c.red(), c.green(), c.blue(), 64));
            g.setColorAt(1.0, QColor(c.red(), c.green(), c.blue(), 0));
            p.fillRect(rect(), g);
        }
    } else if (variant == 1) {
        // contour lines: stacked curves with a phase from the seed
        const double phase = 6.0 * pick(seed, 7);
        QColor line = tint.lighter(190);
        for (int i = 0; i < 8; ++i) {
            QPainterPath path;
            const double yBase = height() * (0.10 + 0.11 * i);
            path.moveTo(-2, yBase);
            for (int x = 0; x <= width() + 2; x += 6) {
                const double t = double(x) / qMax(1, width());
                const double y = yBase + qSin(t * 6.283 + phase + i * 0.55) * height() * 0.045;
                path.lineTo(x, y);
            }
            line.setAlpha(90 - i * 8);
            p.setPen(QPen(line, 1.1));
            p.setBrush(Qt::NoBrush);
            p.drawPath(path);
        }
    } else {
        // faceted shards
        const int n = 7;
        for (int i = 0; i < n; ++i) {
            const double x0 = -0.1 + 1.2 * pick(seed, i * 3 + 1);
            const double y0 = -0.2 + 1.2 * pick(seed, i * 3 + 2);
            const double w = 0.25 + 0.5 * pick(seed, i * 3 + 3);
            const double h = 0.3 + 0.6 * pick(seed, i * 3 + 4);
            QPolygonF poly;
            poly << QPointF(x0 * width(), y0 * height())
                 << QPointF((x0 + w) * width(), (y0 + h * 0.25) * height())
                 << QPointF((x0 + w * 0.7) * width(), (y0 + h) * height())
                 << QPointF((x0 + w * 0.1) * width(), (y0 + h * 0.8) * height());
            QColor c = tint.lighter(int(110 + 40 * pick(seed, i + 31)));
            c.setAlpha(48 + int(40 * pick(seed, i + 41)));
            p.setPen(QPen(QColor(255, 255, 255, 16), 1));
            p.setBrush(c);
            p.drawPolygon(poly);
        }
    }
}
