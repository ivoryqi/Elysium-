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

// Compare the mod lists of two instances by file name.
#pragma once

#include <QString>
#include <QStringList>

namespace InstanceCompare {

struct Change {
    QString mod;   // readable base name
    QString left;  // file name in A
    QString right; // file name in B
};

struct Result {
    QStringList onlyLeft;   // file names present only in A
    QStringList onlyRight;  // file names present only in B
    QList<Change> versionDiffers;  // same mod, different file name
    int same = 0;           // identical file names
};

// Enabled mods only; ".jar.disabled" files are ignored by the caller.
Result compare(const QStringList& left, const QStringList& right);

}  // namespace InstanceCompare
