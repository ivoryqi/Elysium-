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

#include "StorageAnalysis.h"

#include <QDir>
#include <QDirIterator>
#include <algorithm>

namespace StorageAnalysis {

QString humanSize(qint64 b)
{
    const char* units[] = { "B", "KB", "MB", "GB", "TB" };
    double v = double(b);
    int u = 0;
    while (v >= 1024.0 && u < 4) {
        v /= 1024.0;
        ++u;
    }
    return u == 0 ? QString("%1 B").arg(b) : QString("%1 %2").arg(v, 0, 'f', v >= 100 ? 0 : 1).arg(units[u]);
}

Report analyze(const QString& gameRoot, int topFiles)
{
    struct Def {
        const char* id;
        const char* label;
        const char* dir;
    };
    static const Def defs[] = {
        { "mods", "Mods", "mods" },
        { "saves", "Worlds", "saves" },
        { "resourcepacks", "Resource packs", "resourcepacks" },
        { "shaderpacks", "Shader packs", "shaderpacks" },
        { "screenshots", "Screenshots", "screenshots" },
        { "logs", "Logs and crash reports", "logs" },
        { "crash", "Logs and crash reports", "crash-reports" },
        { "config", "Configs", "config" },
        { "backups", "Sync backups", ".elysium-sync-backup" },
    };
    Report r;
    QHash<QString, Category> cats;
    QList<BigFile> all;
    const QDir root(gameRoot);
    QDirIterator it(gameRoot, QDir::Files | QDir::Hidden | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo fi = it.fileInfo();
        const QString rel = root.relativeFilePath(fi.absoluteFilePath());
        const QString top = rel.section('/', 0, 0);
        QString id = "other", label = "Everything else";
        for (const auto& d : defs) {
            if (top == d.dir) {
                id = QString::fromLatin1(d.id);
                label = QString::fromLatin1(d.label);
                if (id == "crash")
                    id = "logs";
                break;
            }
        }
        auto& c = cats[id];
        c.id = id;
        c.label = label;
        c.bytes += fi.size();
        c.files += 1;
        r.total += fi.size();
        all.append({ rel, fi.size() });
    }
    r.categories = cats.values();
    std::sort(r.categories.begin(), r.categories.end(), [](const Category& a, const Category& b) { return a.bytes > b.bytes; });
    std::sort(all.begin(), all.end(), [](const BigFile& a, const BigFile& b) { return a.bytes > b.bytes; });
    r.biggest = all.mid(0, topFiles);
    return r;
}

}  // namespace StorageAnalysis
