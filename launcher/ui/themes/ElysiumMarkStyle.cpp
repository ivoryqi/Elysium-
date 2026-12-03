// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "ElysiumMarkStyle.h"

#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>

namespace {
constexpr int kMarkSize = 15;
constexpr qreal kRadius = 4.5;
}  // namespace

int ElysiumMarkStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    switch (metric) {
        case PM_IndicatorWidth:
        case PM_IndicatorHeight:
        case PM_ExclusiveIndicatorWidth:
        case PM_ExclusiveIndicatorHeight:
            return kMarkSize;
        default:
            return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

void ElysiumMarkStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element != PE_IndicatorCheckBox && element != PE_IndicatorRadioButton) {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }

    const QPalette pal = option->palette;
    const bool on = option->state & State_On;
    const bool partial = option->state & State_NoChange;
    const bool enabled = option->state & State_Enabled;
    const bool radio = element == PE_IndicatorRadioButton;

    const QColor accent = pal.color(QPalette::Highlight);
    const QColor onAccent = pal.color(QPalette::HighlightedText);
    const QColor fill = pal.color(QPalette::Base).lighter(112);
    const QColor edge = enabled ? pal.color(QPalette::Mid) : pal.color(QPalette::Mid).darker(115);

    const QRectF box = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(edge, 1));
    painter->setBrush((on || partial) && enabled ? accent : fill);

    if (radio) {
        painter->drawEllipse(box);
        if (on) {
            QRectF dot = box.adjusted(4.5, 4.5, -4.5, -4.5);
            painter->setPen(Qt::NoPen);
            painter->setBrush(enabled ? onAccent : edge);
            painter->drawEllipse(dot);
        }
    } else {
        painter->drawRoundedRect(box, kRadius, kRadius);
        if (on || partial) {
            // The tick is drawn, not loaded: it inverts with the accent, so a light accent gets a
            // dark tick and never a white tick on a white box.
            const qreal w = box.width();
            QPainterPath tick;
            tick.moveTo(box.left() + w * 0.24, box.top() + w * 0.52);
            tick.lineTo(box.left() + w * 0.43, box.top() + w * 0.71);
            tick.lineTo(box.left() + w * 0.76, box.top() + w * 0.31);
            painter->setPen(QPen(enabled ? onAccent : edge, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(tick);
        }
    }
    painter->restore();
}
