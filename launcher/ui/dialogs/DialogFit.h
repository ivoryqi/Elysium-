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
 */

#pragma once

#include <QDialog>
#include <QPoint>
#include <QSize>
#include <QWidget>

/**
 * Elysium: give a dialog a preferred size that never hangs off the window it belongs to, then
 * centre it on that window. A sheet that is wider than its parent overlaps the sidebar and the
 * top bar, and on a small screen it can run off the display entirely.
 */
inline void elysiumFitDialog(QDialog* dialog, const QSize& preferred, const QSize& floor = QSize(560, 440))
{
    QSize size = preferred;
    if (auto* host = dialog->parentWidget()) {
        const QSize room = host->size() - QSize(80, 80);
        size = size.boundedTo(QSize(qMax(floor.width(), room.width()), qMax(floor.height(), room.height())));
    }
    dialog->resize(size);
    if (auto* host = dialog->parentWidget()) {
        const QPoint offset((host->width() - size.width()) / 2, (host->height() - size.height()) / 2);
        dialog->move(host->mapToGlobal(offset));
    }
}
