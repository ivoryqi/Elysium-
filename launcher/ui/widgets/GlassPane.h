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

#include <QImage>
#include <QWidget>

/// A pane that shows a blurred copy of the backdrop behind it, so glass reads as glass rather than a flat wash.
class GlassPane : public QWidget {
    Q_OBJECT
   public:
    explicit GlassPane(QWidget* parent = nullptr, int radius = 26, bool frost = false);

    /// A warm gradient wash over the blur, the way a hero surface catches light. Used by the Home hero card.
    void setWarmWash(bool on) { m_warm = on; update(); }

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    int m_radius;
    bool m_frost;  // light white frost over the blur, for small chips that carry white text
    bool m_warm = false;  // warm gradient wash over the blur (hero surfaces)
    QImage m_sample;  // the piece of backdrop this pane shows, used to pick the wash strength
};
