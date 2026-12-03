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
#include <QString>
#include <QStringList>
#include <QList>
#include <QString>
#include "ITheme.h"

/// Colors that define one Elysium theme variant (a family like "Ember" has a dark and a light one).
struct ElysiumPalette {
    QString family;     // "Ember"
    QString familyId;   // "ember"
    bool dark;
    QColor bg;          // window background
    QColor rail;        // sidebar / toolbar rail
    QColor surface;     // cards, lists, inputs
    QColor surfaceHi;   // hovered / raised surfaces
    QColor border;
    QColor text;
    QColor muted;
    QColor accent;
    QColor accentText;  // text drawn on top of accent
    QColor danger;
};

class ElysiumTheme : public ITheme {
   public:
    // User-selectable fonts (Customize > Fonts)
    static QString displayFont();
    static QString monoFont();
    static QStringList displayFontChoices() { return { "Instrument Serif", "Crimson Pro", "DM Serif Display" }; }
    static QStringList monoFontChoices() { return { "Azeret Mono", "JetBrains Mono" }; }

   public:
    explicit ElysiumTheme(ElysiumPalette p);
    virtual ~ElysiumTheme() {}

    /// All built-in Elysium themes: every family in a dark and a light variant.
    static QList<ElysiumPalette> builtinPalettes();
    static QString defaultThemeId() { return "frost-dark"; }
    /// The style sheet shared by every Elysium theme, with colors substituted from a palette.
    static QString renderStyleSheet(const ElysiumPalette& p);
    /// The palette with the user's Customize accent (if any) applied over the theme's own accent.
    static ElysiumPalette withUserAccent(ElysiumPalette p);
    /// UI density multiplier from Customize (compact 0.82, cozy 1.0, roomy 1.22).
    static double densityScale();
    /// True when the window should be genuinely translucent (alpha window, desktop shows through).
    /// False for the opaque fallback: setting off, ELYSIUM_OPAQUE set, or a platform without alpha.
    static bool translucent();
    // Paints the translucent window base (shared by the main window and the instance window).
    static void paintWindowBase(class QWidget* w, double minAlpha = 0.0);
    /// True when a popup (menu, combo dropdown) can be a translucent frosted panel. Popups are small
    /// and their own windows, so they stay translucent even when the main window is set opaque: a
    /// menu is where the frosted look is most visible and where an opaque fill reads as a slab.
    static bool popupTranslucent();
    /// 0..1 alpha of the window background in translucent mode (1 when opaque).
    static double windowAlpha();
    /// 0.3..1 multiplier applied to glass surface alpha tiers.
    static double panelScale();
    /// 0..10 in-app backdrop blur strength.
    static int blurStrength();
    /// Suggested accents offered in Customize.
    static QStringList accentPresets();

    QString id() override;
    QString name() override;
    QString tooltip() override;
    bool hasStyleSheet() override { return true; }
    QString appStyleSheet() override;
    QString qtTheme() override { return "Fusion"; }
    QPalette colorScheme() override;
    QColor fadeColor() override { return m_p.bg; }
    double fadeAmount() override { return 0.45; }
    ElysiumPalette palette() const { return withUserAccent(m_p); }

   private:
    ElysiumPalette m_p;
};
