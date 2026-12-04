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

#include <QApplication>
#include <QIcon>
#include <QPainter>
#include <QPixmap>
#include <QPainterPath>
#include <QStyleOption>
#include <QStyleOptionMenuItem>

namespace {
constexpr int kMarkSize = 16;
constexpr qreal kRadius = 5.0;
}  // namespace

int ElysiumMarkStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    switch (metric) {
        case PM_IndicatorWidth:
        case PM_IndicatorHeight:
        case PM_ExclusiveIndicatorWidth:
        case PM_ExclusiveIndicatorHeight:
            return kMarkSize;
        case PM_MenuHMargin:
        case PM_MenuVMargin:
            return 4;
        case PM_MenuPanelWidth:
            return 0;
        default:
            return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

void ElysiumMarkStyle::drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element == PE_PanelMenu) {
        // The stylesheet no longer styles QMenu, so the panel is painted here: the same translucent
        // fill and hairline the other floating surfaces use.
        const QPalette pal = option->palette;
        const bool dark = pal.color(QPalette::Window).lightnessF() < 0.5;
        QColor fill = dark ? QColor(45, 45, 45) : pal.color(QPalette::Window);
        QColor edge = dark ? QColor(90, 90, 90) : pal.color(QPalette::Mid);
        edge.setAlpha(dark ? 255 : 90);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(QPen(edge, 1));
        painter->setBrush(fill);
        painter->drawRoundedRect(QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5), 13, 13);
        painter->restore();
        return;
    }

    if (element != PE_IndicatorCheckBox && element != PE_IndicatorRadioButton) {
        QProxyStyle::drawPrimitive(element, option, painter, widget);
        return;
    }
    // A zero-size indicator is hidden on purpose (pill toggles); painting the mark anyway
    // leaves a stray nick at the edge of the text.
    if (option->rect.isEmpty())
        return;

    const QPalette pal = option->palette;
    const bool dark_ = pal.color(QPalette::Window).lightnessF() < 0.5;
    const bool on = option->state & State_On;
    const bool partial = option->state & State_NoChange;
    const bool enabled = option->state & State_Enabled;
    const bool radio = element == PE_IndicatorRadioButton;

    const QColor accent = pal.color(QPalette::Highlight);
    const QColor onAccent = pal.color(QPalette::HighlightedText);
    // Off is a plain 14% white fill with no border; on is a solid accent block. The reference has
    // no outline at rest, and a hairline on a 16px box reads as a heavier control than it is.
    // At rest the box needs a visible hairline: without one it reads as a disabled slot rather than a
    // control someone is meant to press. The fill stays faint so the border, not the fill, carries the
    // shape, and the checked state keeps its solid accent block with the drawn tick.
    const QColor off = dark_ ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 18);
    const QColor offEdge = dark_ ? QColor(255, 255, 255, 92) : QColor(0, 0, 0, 80);
    const QColor edge = enabled ? QColor(0, 0, 0, 0) : off;

    const QRectF box = QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    const bool filled = (on || partial) && enabled;
    painter->setPen(filled ? QPen(Qt::NoPen) : QPen(enabled ? offEdge : off, 1));
    painter->setBrush(filled ? accent : off);

    if (radio) {
        painter->drawEllipse(box);
        if (on) {
            QRectF dot = box.adjusted(5.0, 5.0, -5.0, -5.0);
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
            painter->setPen(QPen(enabled ? onAccent : edge, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(tick);
        }
    }
    // The keyboard ring, the same 1px hairline the inputs, segBtn and switches use: a circle for a
    // radio, a rounded box for a checkbox, 1px outside the mark so the mark itself is untouched.
    if ((option->state & State_HasFocus) && (!widget || widget->property("kbFocus").toBool())) {
        const QRectF ring = box.adjusted(-1, -1, 1, 1);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(dark_ ? QColor(255, 255, 255, 200) : QColor(0, 0, 0, 150), 1));
        if (radio)
            painter->drawEllipse(ring);
        else
            painter->drawRoundedRect(ring, kRadius + 1, kRadius + 1);
    }
    painter->restore();
}

void ElysiumMarkStyle::drawControl(ControlElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget) const
{
    if (element != CE_MenuItem) {
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }
    const auto* mi = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
    if (!mi) {
        QProxyStyle::drawControl(element, option, painter, widget);
        return;
    }

    const QPalette pal = mi->palette;
    const bool dark = pal.color(QPalette::Window).lightnessF() < 0.5;
    const bool enabled = mi->state & State_Enabled;
    const bool selected = (mi->state & State_Selected) && enabled;

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    if (mi->menuItemType == QStyleOptionMenuItem::Separator) {
        // The rule stops short of both edges, the way the reference groups separate.
        QColor line = dark ? QColor(65, 65, 65) : pal.color(QPalette::Mid);
        if (!dark)
            line.setAlpha(90);
        const int y = mi->rect.center().y();
        painter->setPen(QPen(line, 1));
        painter->drawLine(mi->rect.left() + 12, y, mi->rect.right() - 12, y);
        painter->restore();
        return;
    }

    // The selection sits inside the panel's own padding instead of running edge to edge.
    const QRectF row = QRectF(mi->rect).adjusted(4, 1, -4, -1);
    if (selected) {
        QColor fill = pal.color(QPalette::Highlight);
        fill.setAlpha(dark ? 34 : 26);
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        painter->drawRoundedRect(row, 5, 5);
    }

    int left = mi->rect.left() + 12;
    const int mid = mi->rect.center().y();

    // Check column: a drawn tick, in the label's own colour, never the stock glyph.
    if (mi->checkType != QStyleOptionMenuItem::NotCheckable) {
        if (mi->checked) {
            QColor mark = enabled ? pal.color(QPalette::Text) : pal.color(QPalette::PlaceholderText);
            QPainterPath tick;
            const qreal s = 11.5;
            const qreal x = left + 1;
            const qreal y = mid - s / 2.0;
            tick.moveTo(x, y + s * 0.52);
            tick.lineTo(x + s * 0.34, y + s * 0.82);
            tick.lineTo(x + s * 0.92, y + s * 0.18);
            painter->setPen(QPen(mark, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->setBrush(Qt::NoBrush);
            painter->drawPath(tick);
        }
        left += 20;
    }

    if (!mi->icon.isNull()) {
        const int side = mi->maxIconWidth > 0 ? mi->maxIconWidth - 6 : 16;
        const QRect iconRect(left, mid - side / 2, side, side);
        mi->icon.paint(painter, iconRect, Qt::AlignCenter, enabled ? QIcon::Normal : QIcon::Disabled);
        left += side + 8;
    }

    // Shortcut column: right-aligned, and quieter than the label, which is the point of it.
    QRect textRect(mi->rect.left() + left - mi->rect.left(), mi->rect.top(), 0, mi->rect.height());
    textRect.setLeft(left);
    textRect.setRight(mi->rect.right() - 14);
    if (mi->menuItemType == QStyleOptionMenuItem::SubMenu)
        textRect.setRight(textRect.right() - 18);

    const int tabAt = mi->text.indexOf(QLatin1Char('\t'));
    if (mi->reservedShortcutWidth > 0 && tabAt > 0) {
        QRect sc = textRect;
        sc.setLeft(sc.right() - mi->reservedShortcutWidth);
        textRect.setRight(sc.left() - 12);
        QColor shortcut = dark ? QColor(142, 142, 147) : pal.color(QPalette::PlaceholderText);
        if (!enabled)
            shortcut.setAlpha(dark ? 120 : 150);
        painter->setFont(mi->font);
        painter->setPen(shortcut);
        painter->drawText(sc, Qt::AlignRight | Qt::AlignVCenter, mi->text.mid(tabAt + 1).trimmed());
    }

    QString label = mi->text;
    const int tab = label.indexOf(QLatin1Char('\t'));
    if (tab >= 0)
        label = label.left(tab);
    label.replace(QLatin1Char('&'), QString());

    painter->setFont(mi->font);
    painter->setPen(enabled ? pal.color(QPalette::Text) : pal.color(QPalette::PlaceholderText));
    const QString elided = painter->fontMetrics().elidedText(label, Qt::ElideRight, textRect.width());
    painter->drawText(textRect, Qt::AlignLeft | Qt::AlignVCenter, elided);

    if (mi->menuItemType == QStyleOptionMenuItem::SubMenu) {
        // A chevron, not the platform arrow glyph.
        const qreal cx = mi->rect.right() - 15;
        const qreal cy = mid;
        QColor mark = enabled ? pal.color(QPalette::Text) : pal.color(QPalette::PlaceholderText);
        QPainterPath chev;
        chev.moveTo(cx - 2, cy - 4);
        chev.lineTo(cx + 2, cy);
        chev.lineTo(cx - 2, cy + 4);
        painter->setPen(QPen(mark, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->setBrush(Qt::NoBrush);
        painter->drawPath(chev);
    }

    painter->restore();
}

QSize ElysiumMarkStyle::sizeFromContents(ContentsType type, const QStyleOption* option, const QSize& size, const QWidget* widget) const
{
    QSize out = QProxyStyle::sizeFromContents(type, option, size, widget);
    if (type == CT_MenuItem) {
        const auto* mi = qstyleoption_cast<const QStyleOptionMenuItem*>(option);
        if (!mi)
            return out;
        if (mi->menuItemType == QStyleOptionMenuItem::Separator)
            return QSize(out.width(), 9);
        // 13px text with 3px of air above and below lands on the reference row pitch (~24px).
        const int textHeight = mi->fontMetrics.height();
        out.setHeight(qMax(out.height(), textHeight + 6));
    }
    return out;
}

// The stock command-link arrow is a green round pixmap. Draw a quiet chevron in the app's own text
// color instead, so the row stays greyscale in both themes.
QIcon ElysiumMarkStyle::standardIcon(StandardPixmap sp, const QStyleOption* option, const QWidget* widget) const
{
    if (sp != SP_CommandLink)
        return QProxyStyle::standardIcon(sp, option, widget);
    const qreal dpr = 2.0;
    QPixmap pm(QSize(20, 20) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter pt(&pm);
    pt.setRenderHint(QPainter::Antialiasing, true);
    QColor c = QApplication::palette().color(QPalette::WindowText);
    c.setAlphaF(0.85);
    pt.setPen(QPen(c, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    pt.drawLine(QPointF(7.5, 5.5), QPointF(12.5, 10));
    pt.drawLine(QPointF(12.5, 10), QPointF(7.5, 14.5));
    pt.end();
    return QIcon(pm);
}
