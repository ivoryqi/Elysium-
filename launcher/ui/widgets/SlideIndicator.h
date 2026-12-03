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

#include <QSet>
#include <QWidget>

class QAbstractButton;
class QPropertyAnimation;

/// Elysium: a rounded pill that slides behind the checked button of a group (segmented
/// controls, the sidebar rail). The buttons' own :checked fill is switched off in the
/// stylesheet; this indicator is the selection, and it moves instead of appearing.
/// Styled by object name in the theme sheet (segIndicator / sideIndicator).
class SlideIndicator : public QWidget {
   public:
    /// Tracks the checked `buttonName` child of `container` and slides to it over
    /// `durationMs`. The container takes ownership.
    static void attach(QWidget* container, const char* buttonName, const QString& indicatorName, int durationMs);

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    SlideIndicator(QWidget* container, const char* buttonName, int durationMs);
    void snap(bool animate);
    QAbstractButton* current() const;

    QString m_buttonName;
    int m_durationMs;
    QPropertyAnimation* m_anim = nullptr;
    QSet<QAbstractButton*> m_hooked;
};
