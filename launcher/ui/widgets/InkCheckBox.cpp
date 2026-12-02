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
#include "InkCheckBox.h"

#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include "Application.h"
#include "settings/SettingsObject.h"

InkCheckBox::InkCheckBox(const QString& text, QWidget* parent) : QCheckBox(text, parent)
{
    setCursor(Qt::PointingHandCursor);
    m_fill = isChecked() ? 1.0 : 0.0;
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(220);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_fill = v.toDouble();
        update();
    });
    // Keep the ink in step with programmatic setChecked() as well as clicks.
    connect(this, &QCheckBox::toggled, this, [this](bool on) { animateTo(on ? 1.0 : 0.0); });
}

void InkCheckBox::animateTo(double target)
{
    const bool motion = !(APPLICATION && APPLICATION->settings() && APPLICATION->settings()->get("ReduceMotion").toBool());
    m_anim->stop();
    if (!motion) {
        m_fill = target;
        update();
        return;
    }
    m_anim->setStartValue(m_fill);
    m_anim->setEndValue(target);
    m_anim->start();
}

void InkCheckBox::nextCheckState()
{
    QCheckBox::nextCheckState();
    animateTo(isChecked() ? 1.0 : 0.0);
}

void InkCheckBox::paintEvent(QPaintEvent*)
{
    const QPalette pal = QApplication::palette();
    const QColor ink = pal.color(QPalette::Active, QPalette::Highlight);
    const QColor inkText = pal.color(QPalette::Active, QPalette::HighlightedText);
    const QColor border = pal.color(QPalette::Active, QPalette::Mid);
    const QColor textColor = isEnabled() ? pal.color(QPalette::Active, QPalette::WindowText) : pal.color(QPalette::Disabled, QPalette::WindowText);

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const int box = 20;
    const QRectF boxRect(1, (height() - box) / 2.0, box, box);
    QPainterPath rr;
    rr.addRoundedRect(boxRect, 7, 7);

    p.setPen(QPen(border, 1.4));
    p.setBrush(Qt::NoBrush);
    p.drawPath(rr);

    if (m_fill > 0.001) {
        p.save();
        QPainterPath clip;
        clip.addRect(QRectF(boxRect.left(), boxRect.top(), boxRect.width() * m_fill, boxRect.height()));
        p.setClipPath(clip.intersected(rr));
        p.setPen(Qt::NoPen);
        p.setBrush(ink);
        p.drawPath(rr);
        p.restore();
    }

    // tick, drawn with the ink's own contrast color and faded in with the fill
    if (m_fill > 0.02) {
        QPen tick(inkText, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        p.setOpacity(qMin(1.0, m_fill * 1.4));
        p.setPen(tick);
        QPainterPath path;
        path.moveTo(boxRect.left() + 4.6, boxRect.center().y() + 0.4);
        path.lineTo(boxRect.left() + 8.4, boxRect.center().y() + 4.2);
        path.lineTo(boxRect.left() + 15.2, boxRect.center().y() - 4.4);
        p.drawPath(path);
        p.setOpacity(1.0);
    }

    if (!text().isEmpty()) {
        p.setPen(textColor);
        QFont f = font();
        p.setFont(f);
        const QRectF textRect(boxRect.right() + 10, 0, width() - boxRect.right() - 10, height());
        p.drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, fontMetrics().elidedText(text(), Qt::ElideRight, int(textRect.width())));
    }
}
