// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2024 TheKodeToad <TheKodeToad@proton.me>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#include "HintOverrideProxyStyle.h"

#include <QPainter>
#include <QGuiApplication>
#include <QPainterPath>

HintOverrideProxyStyle::HintOverrideProxyStyle(QStyle* style) : QProxyStyle(style)
{
    setObjectName(baseStyle()->objectName());
}

int HintOverrideProxyStyle::styleHint(QStyle::StyleHint hint,
                                      const QStyleOption* option,
                                      const QWidget* widget,
                                      QStyleHintReturn* returnData) const
{
    // Prevent instances from being activated on single click
    if (hint == QStyle::SH_ItemView_ActivateItemOnSingleClick)
        return 0;

    // Make clicks on sliders directly set absolute position
    if (hint == QStyle::SH_Slider_AbsoluteSetButtons)
        return Qt::LeftButton | Qt::MiddleButton;
    if (hint == QStyle::SH_Slider_PageSetButtons)
        return Qt::RightButton;

    // Disable popups, they ignore QComboBox#maxVisibleItems
    if (hint == QStyle::SH_ComboBox_Popup)
        return 0;

    // An always-on mnemonic underline reads as a stray rule under a caption ("Game Window" had a
    // line under one word). Show it only while Alt is held, the way macOS reveals accelerators.
    if (hint == QStyle::SH_UnderlineShortcut && !(QGuiApplication::keyboardModifiers() & Qt::AltModifier))
        return 0;


    return QProxyStyle::styleHint(hint, option, widget, returnData);
}

int HintOverrideProxyStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    // macOS checkboxes and radios are small squares: 14pt, not the chunky box the base style picks.
    if (metric == PM_IndicatorWidth || metric == PM_IndicatorHeight || metric == PM_ExclusiveIndicatorWidth
        || metric == PM_ExclusiveIndicatorHeight)
        return 14;
    return QProxyStyle::pixelMetric(metric, option, widget);
}

namespace {
void paintElysiumChevron(const QStyleOption* option, QPainter* painter, QStyle::PrimitiveElement element)
{
    const QRectF r = option->rect;
    // keep the chevron a constant, quiet size so combo and stepper arrows read the same
    const qreal s = qMin(qMin(r.width(), r.height()) * 0.5, 6.0);
    if (s < 2.5)
        return;
    QColor ink = option->palette.color(QPalette::ButtonText);
    if (!(option->state & QStyle::State_Enabled))
        ink.setAlpha(90);
    else
        ink.setAlpha(210);

    const QPointF c = r.center();
    QPainterPath p;
    if (element == QStyle::PE_IndicatorArrowDown) {
        p.moveTo(c.x() - s * 0.8, c.y() - s * 0.5);
        p.lineTo(c.x(), c.y() + s * 0.55);
        p.lineTo(c.x() + s * 0.8, c.y() - s * 0.5);
    } else if (element == QStyle::PE_IndicatorArrowUp) {
        p.moveTo(c.x() - s * 0.8, c.y() + s * 0.5);
        p.lineTo(c.x(), c.y() - s * 0.55);
        p.lineTo(c.x() + s * 0.8, c.y() + s * 0.5);
    } else if (element == QStyle::PE_IndicatorArrowLeft) {
        p.moveTo(c.x() + s * 0.35, c.y() - s);
        p.lineTo(c.x() - s * 0.45, c.y());
        p.lineTo(c.x() + s * 0.35, c.y() + s);
    } else {
        p.moveTo(c.x() - s * 0.35, c.y() - s);
        p.lineTo(c.x() + s * 0.45, c.y());
        p.lineTo(c.x() - s * 0.35, c.y() + s);
    }
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(ink, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->drawPath(p);
    painter->restore();
}

void paintElysiumMark(const QStyleOption* option, QPainter* painter, bool radio, bool ring)
{
    const QRectF box = option->rect.adjusted(0.5, 0.5, -0.5, -0.5);
    const QPalette pal = option->palette;
    const bool on = option->state & QStyle::State_On;
    const bool off = option->state & QStyle::State_Off;
    const bool hover = option->state & QStyle::State_MouseOver;
    const bool enabled = option->state & QStyle::State_Enabled;
    QColor accent = pal.color(QPalette::Highlight);
    if (!enabled)
        accent.setAlpha(110);
    QColor ink = pal.color(QPalette::WindowText);
    QColor edge = enabled ? QColor(ink.red(), ink.green(), ink.blue(), hover ? 120 : 70) : QColor(ink.red(), ink.green(), ink.blue(), 40);
    QColor fill = on ? accent : QColor(255, 255, 255, enabled ? 150 : 40);
    if (pal.color(QPalette::Window).lightness() < 128 && !on)
        fill = QColor(255, 255, 255, enabled ? 22 : 10);

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setPen(QPen(on ? accent : edge, 1.2));
    painter->setBrush(fill);
    if (radio) {
        const QRectF c = box.adjusted(0.7, 0.7, -0.7, -0.7);
        painter->drawEllipse(c);
        if (on) {
            painter->setPen(Qt::NoPen);
            painter->setBrush(pal.color(QPalette::HighlightedText));
            const qreal d = c.width() * 0.38;
            painter->drawEllipse(c.center(), d / 2, d / 2);
        }
    } else {
        painter->drawRoundedRect(box, 3.6, 3.6);
        if (on) {
            QPainterPath tick;
            const qreal w = box.width();
            tick.moveTo(box.left() + w * 0.26, box.top() + w * 0.53);
            tick.lineTo(box.left() + w * 0.44, box.top() + w * 0.70);
            tick.lineTo(box.left() + w * 0.75, box.top() + w * 0.32);
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(pal.color(QPalette::HighlightedText), qMax(1.3, w * 0.115), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            painter->drawPath(tick);
        }
    }
    if (ring) {
        // The keyboard ring: one hairline on a circle (or rounded box) 1px outside the mark, sized off
        // the mark itself so it can never grow with the row. 200 alpha white over the sheet's 23 reads
        // 205, the same rim the inputs and switches use. Radios had no ring at all before this.
        const bool dark = pal.color(QPalette::Window).lightnessF() < 0.5;
        const QRectF ringRect = box.adjusted(-1, -1, 1, 1);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(dark ? QColor(255, 255, 255, 200) : QColor(0, 0, 0, 150), 1));
        if (radio)
            painter->drawEllipse(ringRect);
        else
            painter->drawRoundedRect(ringRect, 4.6, 4.6);
    }
    painter->restore();
}
}  // namespace

void HintOverrideProxyStyle::drawComplexControl(ComplexControl control,
                                                const QStyleOptionComplex* option,
                                                QPainter* painter,
                                                const QWidget* widget) const
{
    if (control == CC_SpinBox) {
        // Field and text from the base style, but no buttons: the stepper is two chevrons
        // painted inside the field's right edge, the way a macOS number field reads.
        QStyleOptionSpinBox opt;
        opt.rect = option->rect;
        opt.state = option->state;
        opt.palette = option->palette;
        opt.direction = option->direction;
        opt.fontMetrics = option->fontMetrics;
        opt.activeSubControls = option->activeSubControls;
        opt.subControls = option->subControls & ~(SC_SpinBoxUp | SC_SpinBoxDown);
        opt.buttonSymbols = QAbstractSpinBox::UpDownArrows;
        opt.stepEnabled = QAbstractSpinBox::StepUpEnabled | QAbstractSpinBox::StepDownEnabled;
        QProxyStyle::drawComplexControl(control, &opt, painter, widget);

        const bool enabled = option->state & State_Enabled;
        QColor ink = option->palette.color(QPalette::ButtonText);
        ink.setAlpha(enabled ? 200 : 90);

        const QRect r = option->rect;
        const int cx = r.right() - 11;
        const int cy = r.center().y();
        const qreal hw = 3.6, hh = 2.2;
        QPainterPath up;
        up.moveTo(cx - hw, cy - hh - 1.0);
        up.lineTo(cx, cy + hh - 1.0);
        up.lineTo(cx + hw, cy - hh - 1.0);
        QPainterPath down;
        down.moveTo(cx - hw, cy - hh + 4.0);
        down.lineTo(cx, cy + hh + 4.0);
        down.lineTo(cx + hw, cy - hh + 4.0);

        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(ink, 1.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPath(up);
        painter->drawPath(down);
        painter->restore();
        return;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QRect HintOverrideProxyStyle::subControlRect(ComplexControl control,
                                              const QStyleOptionComplex* option,
                                              SubControl subControl,
                                              const QWidget* widget) const
{
    if (control == CC_SpinBox) {
        const QRect r = option->rect;
        const int bw = 18;
        const int top = r.top() + 3;
        const int half = qMax(7, (r.height() - 6) / 2);
        if (subControl == SC_SpinBoxUp)
            return QRect(r.right() - bw + 1, top, bw - 3, half);
        if (subControl == SC_SpinBoxDown)
            return QRect(r.right() - bw + 1, top + half, bw - 3, half);
        if (subControl == SC_SpinBoxEditField)
            return QRect(r.left() + 6, r.top() + 2, r.width() - bw - 8, r.height() - 4);
    }
    return QProxyStyle::subControlRect(control, option, subControl, widget);
}

void HintOverrideProxyStyle::drawPrimitive(PrimitiveElement element,
                                           const QStyleOption* option,
                                           QPainter* painter,
                                           const QWidget* widget) const
{
    if (element == PE_IndicatorCheckBox || element == PE_IndicatorRadioButton) {
        // A zero-size indicator is hidden on purpose (pill toggles); painting the mark anyway
        // leaves a stray nick at the edge of the text.
        if (option->rect.isEmpty())
            return;
        const bool ring = (option->state & State_HasFocus) && (!widget || widget->property("kbFocus").toBool());
        if (qEnvironmentVariableIsSet("ELYSIUM_DEBUG_FOCUS"))
            qWarning("MARK cls=%s focus=%d kb=%d", widget ? widget->metaObject()->className() : "?",
                     int(bool(option->state & State_HasFocus)), widget ? int(widget->property("kbFocus").toBool()) : -1);
        paintElysiumMark(option, painter, element == PE_IndicatorRadioButton, ring);
        return;
    }
    // macOS arrows are thin chevrons, not filled triangles: one painter covers combo boxes,
    // spin boxes, menus and scroll arrows.
    if (element == PE_IndicatorArrowDown || element == PE_IndicatorArrowUp || element == PE_IndicatorArrowLeft
        || element == PE_IndicatorArrowRight) {
        paintElysiumChevron(option, painter, element);
        return;
    }
    // spin box steppers come through as their own primitives, not arrow primitives
    if (element == PE_IndicatorSpinUp || element == PE_IndicatorSpinDown) {
        paintElysiumChevron(option, painter, element == PE_IndicatorSpinUp ? PE_IndicatorArrowUp : PE_IndicatorArrowDown);
        return;
    }
    QProxyStyle::drawPrimitive(element, option, painter, widget);
}
