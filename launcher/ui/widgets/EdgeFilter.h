// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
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
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#pragma once

#include <QColor>
#include <QObject>

/// Qt's stylesheet renderer draws a widget's border as four mitered side paths, and the
/// joints poke a square stub past each rounded corner (visible at 2x as "sharp corners"
/// on pills, fields and panels). Widgets that opt in carry `border: none` in the sheet and
/// get this one-stroke rounded edge painted after their normal paint instead, so fill and
/// edge always share the same radius.
///
/// Opt in with EdgeFilter::apply(widget, radius, edgeColour). The stroke strengthens when a
/// checkable widget is on and when the widget has keyboard focus, so the same layer doubles
/// as the focus ring.
class EdgeFilter : public QObject {
    Q_OBJECT
   public:
    static void apply(QWidget* w, qreal radius, const QColor& edge);
    /// Shared instance; install it on QApplication to auto-attach edges to the standard
    /// rounded surfaces (inputs, views, page cards, sidebars, ghost pills) as they polish.
    static EdgeFilter* autoFilter();

   protected:
    bool eventFilter(QObject* obj, QEvent* ev) override;

   private:
    explicit EdgeFilter(QObject* parent = nullptr);
};
