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

#include <QApplication>
#include <QEasingCurve>

/// Elysium motion tokens: one place for easing curves and the Reduce Motion gate.
/// Durations (ms) live in ElysiumTokens.h (motionFast/Base/Slow/Spring). Every animation
/// in the app should take its curve from here and its duration through dur(), so the
/// Reduce Motion switch (and ELYSIUM_PERF) turns the whole app instant in one stroke.
namespace Motion {

// standard: moves and fades
inline QEasingCurve easeStandard() { return QEasingCurve(QEasingCurve::OutCubic); }
// enter: presenting surfaces (sheets, popups)
inline QEasingCurve easeEnter() { return QEasingCurve(QEasingCurve::OutQuart); }
// exit: dismissal, faster than entry
inline QEasingCurve easeExit() { return QEasingCurve(QEasingCurve::InQuad); }
// spring: knobs and selection pills. A gently under-overshot OutBack stands in for a
// critically-damped spring (subtle ~3% overshoot, settles without wobble).
inline QEasingCurve easeSpring()
{
    QEasingCurve c(QEasingCurve::OutBack);
    c.setOvershoot(0.45);
    return c;
}

// One global gate. Set from the ReduceMotion setting at startup and by the Appearance
// switch; ELYSIUM_PERF=1 forces it on.
inline bool reduceMotion()
{
    return qApp && qApp->property("elysiumReduceMotion").toBool();
}

// Duration through the gate: 0 under Reduce Motion, so states still change, just instantly.
inline int dur(int ms)
{
    return reduceMotion() ? 0 : ms;
}

}  // namespace Motion
