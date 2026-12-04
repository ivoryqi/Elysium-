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

class QStackedLayout;
class QStackedWidget;
class QScrollArea;
class QWidget;

/// Elysium motion helpers for navigation and scrolling. Everything here goes through the
/// Reduce Motion gate (Motion::dur), so the whole file is inert when motion is reduced.
namespace PageFx {

/// Switch a stack to a new page with a crossfade plus a 12px upward drift (motionBase,
/// enter easing). The outgoing page fades out over the incoming one. Under Reduce Motion,
/// or when the stack is not visible, this is a plain setCurrent*.
void animateStackSwitch(QStackedWidget* stack, QWidget* page);
void animateStackSwitch(QStackedLayout* stack, int index);

/// Give the mouse wheel a 120ms eased glide in every scroll area and item view (touchpad
/// per-pixel scrolling is left alone). A notch moves an eighth of the viewport. Under Reduce
/// Motion, or over a spin box, slider, combo box or tab bar, wheel events pass through untouched.
void smoothScrollAll();

/// Same thing, kept for the sheet call sites that pass their own scroll area.
void smoothWheelScroll(QScrollArea* area);

/// Application-wide menu fade: 120ms opacity fade-in, 100ms fade-out. The out-fade is a
/// grab ghost where the menu stood (a QMenu's hide cannot be delayed); on Wayland the
/// ghost is skipped because windows cannot be placed at global coordinates there.
/// Idempotent. Under Reduce Motion menus pop instantly as before.
void fadeMenus();

}  // namespace PageFx
