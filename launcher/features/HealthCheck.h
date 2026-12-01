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

// Instance health checks: fast, offline checks of settings and mod filenames. Reports problems
// in plain language with a suggested fix. It never changes anything.
#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace HealthCheck {

struct ModFile {
    QString fileName;
    qint64 bytes = 0;
    bool disabled = false;
};

struct Inputs {
    QString mcVersion;           // "1.20.1", may be empty
    QString loader;              // "fabric", "forge", "neoforge", "quilt" or "" for vanilla
    int javaMajor = 0;           // 0 = unknown or automatic
    qint64 maxMemMiB = 0;        // 0 = unknown
    qint64 systemRamMiB = 0;     // 0 = unknown
    qint64 freeDiskBytes = -1;   // -1 = unknown
    QList<ModFile> mods;
};

enum class Level { Ok, Info, Warning, Problem };

struct Check {
    QString id;
    Level level = Level::Ok;
    QString title;
    QString detail;
};

// Minimum Java major version Minecraft needs (8, 16, 17 or 21). Unknown or empty versions return 0.
int requiredJava(const QString& mcVersion);

QList<Check> run(const Inputs& in);

}  // namespace HealthCheck
