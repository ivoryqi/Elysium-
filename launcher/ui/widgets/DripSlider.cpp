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
#include "DripSlider.h"

#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>

namespace {
constexpr int kPad = 10;      // side padding so the handle never clips
constexpr int kTrackH = 8;    // groove thickness
constexpr int kKnobR = 8;     // handle radius
constexpr int kPillH = 20;    // value pill height
}  // namespace

DripSlider::DripSlider(QWidget* parent) : QSlider(Qt::Horizontal, parent)
{
    setMinimumHeight(kTrackH + kKnobR * 2 + kPillH + 6);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
}

QSize DripSlider::sizeHint() const
{
    return { 220, kTrackH + kKnobR * 2 + kPillH + 6 };
}

int DripSlider::valueAt(int x) const
{
    const int span = qMax(1, width() - kPad * 2);
    const double f = qBound(0.0, double(x - kPad) / span, 1.0);
    return minimum() + int(std::lround(f * (maximum() - minimum())));
}

void DripSlider::mousePressEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && orientation() == Qt::Horizontal) {
        setValue(valueAt(int(event->position().x())));
        event->accept();
        return;
    }
    QSlider::mousePressEvent(event);
}

void DripSlider::mouseMoveEvent(QMouseEvent* event)
{
    if ((event->buttons() & Qt::LeftButton) && orientation() == Qt::Horizontal) {
        setValue(valueAt(int(event->position().x())));
        event->accept();
        return;
    }
    QSlider::mouseMoveEvent(event);
}

void DripSlider::enterEvent(QEnterEvent* event)
{
    m_hover = true;
    update();
    QSlider::enterEvent(event);
}

void DripSlider::leaveEvent(QEvent* event)
{
    m_hover = false;
    update();
    QSlider::leaveEvent(event);
}

void DripSlider::paintEvent(QPaintEvent*)
{
    const QPalette pal = QApplication::palette();
    const QColor accent = pal.color(QPalette::Active, QPalette::Highlight);
    const QColor onAccent = pal.color(QPalette::Active, QPalette::HighlightedText);
    const QColor track = pal.color(QPalette::Active, QPalette::Mid);
    const QColor surface = pal.color(QPalette::Active, QPalette::Base);
    const QColor text = pal.color(QPalette::Active, QPalette::WindowText);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const double span = qMax(1, width() - kPad * 2);
    const double range = qMax(1, maximum() - minimum());
    const double f = (value() - minimum()) / range;
    const double knobX = kPad + span * f;
    const double trackY = height() - kPad - kTrackH;
    const QRectF groove(kPad, trackY, span, kTrackH);

    QPainterPath groovePath;
    groovePath.addRoundedRect(groove, kTrackH / 2.0, kTrackH / 2.0);
    p.setPen(Qt::NoPen);
    p.setBrush(track);
    p.drawPath(groovePath);

    if (f > 0.001) {
        QPainterPath fillPath;
        fillPath.addRoundedRect(QRectF(kPad, trackY, span * f, kTrackH), kTrackH / 2.0, kTrackH / 2.0);
        p.setBrush(accent);
        p.drawPath(fillPath);
    }

    // handle: a soft halo on hover, then the knob itself
    if (m_hover || hasFocus()) {
        p.setBrush(QColor(accent.red(), accent.green(), accent.blue(), 60));
        p.drawEllipse(QPointF(knobX, trackY + kTrackH / 2.0), kKnobR + 5, kKnobR + 5);
    }
    p.setBrush(surface);
    p.setPen(QPen(accent, 3));
    p.drawEllipse(QPointF(knobX, trackY + kTrackH / 2.0), kKnobR - 1.5, kKnobR - 1.5);

    // value pill riding above the knob, clamped inside the widget
    const QString label = QString::number(value());
    QFont pf = font();
    pf.setPointSizeF(qMax(7.5, pf.pointSizeF() - 1.5));
    pf.setBold(true);
    p.setFont(pf);
    const double pillW = qMax(30.0, p.fontMetrics().horizontalAdvance(label) + 20.0);
    double pillX = qBound(0.0, knobX - pillW / 2.0, double(width()) - pillW);
    const QRectF pill(pillX, 0, pillW, kPillH);
    QPainterPath pillPath;
    pillPath.addRoundedRect(pill, kPillH / 2.0, kPillH / 2.0);
    p.setPen(Qt::NoPen);
    p.setBrush(accent);
    p.drawPath(pillPath);
    p.setPen(onAccent);
    p.drawText(pill, Qt::AlignCenter, label);
    Q_UNUSED(text);
}
