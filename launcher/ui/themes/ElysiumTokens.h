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

#include <QString>

/// Elysium design tokens: the single source for scales used by the stylesheet and by custom painting.
/// Colours live in ElysiumPalette (one per theme variant); everything else that should stay consistent
/// across screens is here.
namespace Tokens {

// Radius scale. Four steps only; use the smallest that fits the control.
constexpr int radiusXs = 6;    // chips, checkboxes, list rows
constexpr int radiusSm = 10;   // buttons, inputs, menus
constexpr int radiusMd = 16;   // cards, tiles, dialogs' inner blocks
constexpr int radiusLg = 22;   // panes, dialogs, toasts, large glass surfaces

// Spacing scale (px, before density scaling).
constexpr int space1 = 4;
constexpr int space2 = 8;
constexpr int space3 = 12;
constexpr int space4 = 16;
constexpr int space5 = 24;
constexpr int space6 = 32;

// Type scale (px). Weights: 400 body, 500 labels and buttons, 600 titles.
constexpr int fontMicro = 10;    // mono micro-labels
constexpr int fontCaption = 11;  // metadata
constexpr int fontBody = 13;     // default text
constexpr int fontLabel = 13;    // buttons, nav items
constexpr int fontTitle = 18;    // section and card titles
constexpr int fontHeading = 24;  // page titles
constexpr int fontDisplay = 34;  // hero headline only

// Motion (ms). Reduce Motion sets all of them to 0.
constexpr int motionFast = 120;
constexpr int motionBase = 200;
constexpr int motionSlow = 320;
constexpr int motionSpring = 260;  // selection pills, larger knobs
constexpr int motionKnob = 160;    // switch knob

// Surfaces. Alpha is 0..255 over the blurred backdrop.
constexpr int glassAlphaDark = 186;
constexpr int glassAlphaLight = 170;
constexpr int glassStrongAlphaDark = 220;
constexpr int glassStrongAlphaLight = 220;
// One place for how see-through a GlassPane is. A pane inside another pane is scaled down so stacked
// panels do not add up to a solid slab.
constexpr int glassWashDark = 60;
constexpr int glassWashLight = 88;
constexpr int glassBaseAlpha = 56;  // under the wash, on pages with no blurred hero behind them
constexpr double glassBlurOpacity = 0.5;  // how much of the blurred hero shows through a pane
constexpr double glassNestedScale = 0.45;
constexpr double instanceWindowFloor = 0.0;  // INSTANCE WINDOW ONLY: min base alpha (0 = follows WindowOpacity fully)
constexpr int blurDownscale = 7;  // backdrop is rendered at 1/7 size and smoothed up

// Shadows (blur radius, y offset, alpha).
constexpr int shadowCardBlur = 40;
constexpr int shadowCardOffset = 12;
constexpr int shadowCardAlpha = 80;
constexpr int shadowPaneBlur = 50;
constexpr int shadowPaneOffset = 14;
constexpr int shadowPaneAlpha = 60;

// Icon sizes.
// One shared left margin for the top bar and the page content, so the search tile lines up
// with the page title below it.
constexpr int topBarPadX = 36;

constexpr int iconSm = 16;
constexpr int iconMd = 20;
constexpr int iconLg = 28;

// Layout.
constexpr int sidebarWidth = 208;
constexpr int sidebarCollapsedWidth = 64;
constexpr int toolbarHeight = 52;
constexpr int pageMargin = 24;

// Translucency defaults (user settings: WindowTranslucent, WindowOpacity, PanelOpacity, GlassBlur).
// Window opacity is the alpha of the window background itself, which the desktop compositor blurs.
// Panel opacity scales every glass tier below it. Glass blur is the in-app backdrop blur strength (0..10).
constexpr int windowOpacityDefault = 72;  // percent
constexpr int windowOpacityMin = 20;
constexpr int panelOpacityDefault = 100;  // percent multiplier on the surface tiers
constexpr int panelOpacityMin = 30;
constexpr int glassBlurDefault = 4;
constexpr int glassBlurMax = 10;
/// Divisor used to downscale the backdrop before smoothing it back up: bigger means blurrier.
constexpr double blurFactor(int strength) { return 2.0 + strength * 1.2; }

/// Opaque fallback is used when the backdrop cannot be sampled (no hero behind a pane).
constexpr bool opaqueFallbackWhenNoBackdrop = true;

}  // namespace Tokens
