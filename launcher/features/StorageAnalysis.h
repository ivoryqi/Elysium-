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

// Storage analysis: how much disk space an instance uses, by category, and its biggest files.
#pragma once

#include <QList>
#include <QString>

namespace StorageAnalysis {

struct Category {
    QString id;     // "mods", "saves", ...
    QString label;  // "Mods"
    qint64 bytes = 0;
    int files = 0;
};

struct BigFile {
    QString relativePath;
    qint64 bytes = 0;
};

struct Report {
    qint64 total = 0;
    QList<Category> categories;  // sorted by size, largest first, empty ones omitted
    QList<BigFile> biggest;      // up to `topFiles`, largest first
};

// gameRoot is the instance's .minecraft (or minecraft) folder.
Report analyze(const QString& gameRoot, int topFiles = 8);

QString humanSize(qint64 bytes);

}  // namespace StorageAnalysis
