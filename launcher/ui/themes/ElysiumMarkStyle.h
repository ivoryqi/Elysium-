// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include <QProxyStyle>

/** Draws the check and radio marks itself.
 *
 *  A stylesheet cannot do this job: Qt refuses to paint an `image:` on a QCheckBox or
 *  QRadioButton indicator, so a styled box comes out either blank or with the stock glyph.
 *  The mark is drawn here instead, in the palette's own colours, so it follows the accent of
 *  whatever theme is applied: a neutral box, a tick that inverts against the accent, and a
 *  radio that fills from the middle out.
 */
class ElysiumMarkStyle : public QProxyStyle {
   public:
    explicit ElysiumMarkStyle(QStyle* base) : QProxyStyle(base) {}

    void drawPrimitive(PrimitiveElement element, const QStyleOption* option, QPainter* painter, const QWidget* widget = nullptr) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption* option = nullptr, const QWidget* widget = nullptr) const override;
};
