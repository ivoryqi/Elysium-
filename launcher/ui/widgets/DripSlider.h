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
#pragma once

#include <QSlider>

/// A horizontal slider drawn as a thick groove with accent ink up to the handle and a value pill riding above it.
class DripSlider : public QSlider {
    Q_OBJECT
   public:
    explicit DripSlider(QWidget* parent = nullptr);
    QSize sizeHint() const override;

   protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void enterEvent(QEnterEvent* event) override;
    void leaveEvent(QEvent* event) override;

   private:
    int valueAt(int x) const;
    bool m_hover = false;
};
