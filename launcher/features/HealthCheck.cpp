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

#include "HealthCheck.h"

#include <QHash>
#include <QRegularExpression>

namespace HealthCheck {

int requiredJava(const QString& v)
{
    const auto m = QRegularExpression("^1\\.(\\d+)(?:\\.(\\d+))?").match(v);
    if (!m.hasMatch())
        return 0;
    const int minor = m.captured(1).toInt();
    const int patch = m.captured(2).toInt();
    if (minor > 20 || (minor == 20 && patch >= 5))
        return 21;
    if (minor >= 18)
        return 17;
    if (minor == 17)
        return 16;
    return 8;
}

static QString baseName(QString f)
{
    f = f.toLower();
    f.remove(QRegularExpression("\\.(jar|disabled)$"));
    f.remove(QRegularExpression("\\.jar$"));
    // cut at the first "-<digit>" or "_<digit>" or "+<digit>" (start of the version)
    const int i = f.indexOf(QRegularExpression("[-_+ ]v?\\d"));
    if (i > 0)
        f = f.left(i);
    f.remove(QRegularExpression("[-_]?(fabric|forge|neoforge|quilt)$"));
    return f;
}

QList<Check> run(const Inputs& in)
{
    QList<Check> out;
    auto add = [&out](const QString& id, Level l, const QString& t, const QString& d) { out.append({ id, l, t, d }); };

    // Java
    const int need = requiredJava(in.mcVersion);
    if (need && in.javaMajor && in.javaMajor < need)
        add("java", Level::Problem, QString("Java %1 or newer is needed").arg(need), QString("Minecraft %1 needs Java %2 and this instance uses Java %3. Pick a newer Java in the instance settings.").arg(in.mcVersion).arg(need).arg(in.javaMajor));
    else if (need && in.javaMajor)
        add("java", Level::Ok, "Java version fits", QString("Java %1 is fine for Minecraft %2.").arg(in.javaMajor).arg(in.mcVersion));

    // Memory
    int enabledMods = 0;
    for (const auto& m : in.mods)
        if (!m.disabled)
            ++enabledMods;
    if (in.maxMemMiB && in.systemRamMiB && in.maxMemMiB > in.systemRamMiB * 0.8)
        add("memory", Level::Warning, "Memory setting is very high", QString("The game may use %1 MiB of %2 MiB. Leave at least 2 GB for the system or the computer will slow down.").arg(in.maxMemMiB).arg(in.systemRamMiB));
    else if (in.maxMemMiB && in.maxMemMiB < 3072 && enabledMods > 40)
        add("memory", Level::Warning, "Memory may be too low for this many mods", QString("%1 mods with %2 MiB of memory often runs out. Try 4096 to 8192 MiB.").arg(enabledMods).arg(in.maxMemMiB));
    else if (in.maxMemMiB && in.maxMemMiB > 16384)
        add("memory", Level::Info, "More memory is not always better", "Above 16 GB the game can stutter more during garbage collection. 6 to 10 GB suits most modpacks.");
    else if (in.maxMemMiB)
        add("memory", Level::Ok, "Memory setting looks reasonable", QString("%1 MiB for %2 mods.").arg(in.maxMemMiB).arg(enabledMods));

    // Disk
    if (in.freeDiskBytes >= 0 && in.freeDiskBytes < qint64(2) * 1024 * 1024 * 1024)
        add("disk", Level::Warning, "Low disk space", "Less than 2 GB is free on the drive. Worlds and logs may fail to save.");

    // Mods versus loader and version
    QStringList wrongLoader, wrongVersion;
    QHash<QString, QStringList> bases;
    const QStringList loaders = { "fabric", "forge", "neoforge", "quilt" };
    for (const auto& m : in.mods) {
        if (m.disabled)
            continue;
        const QString low = m.fileName.toLower();
        bases[baseName(m.fileName)].append(m.fileName);
        if (!in.loader.isEmpty()) {
            for (const auto& l : loaders) {
                if (l == in.loader)
                    continue;
                // "forge" appears inside "neoforge"; ignore that overlap
                const QRegularExpression re(QString("(?<![a-z])%1(?![a-z])").arg(l));
                if (re.match(low).hasMatch() && !(in.loader == "neoforge" && l == "forge") && !(in.loader == "quilt" && l == "fabric")) {
                    const bool mentionsOwn = QRegularExpression(QString("(?<![a-z])%1(?![a-z])").arg(in.loader)).match(low).hasMatch();
                    if (!mentionsOwn)
                        wrongLoader << m.fileName;
                }
            }
        }
        if (!in.mcVersion.isEmpty()) {
            const auto it = QRegularExpression("(?<![0-9.])(1\\.\\d{1,2}(?:\\.\\d{1,2})?)(?![0-9])").globalMatch(m.fileName);
            QStringList found;
            auto g = it;
            while (g.hasNext())
                found << g.next().captured(1);
            if (!found.isEmpty()) {
                const QString mm = in.mcVersion.section('.', 0, 1);
                bool ok = false;
                for (const auto& f : found)
                    if (f == in.mcVersion || f.section('.', 0, 1) == mm)
                        ok = true;
                if (!ok)
                    wrongVersion << m.fileName;
            }
        }
    }
    if (!wrongLoader.isEmpty())
        add("loader-mismatch", Level::Problem, QString("%1 mod(s) look like they are for a different loader").arg(wrongLoader.size()), QString("This instance uses %1. File names suggest another loader: %2.").arg(in.loader, wrongLoader.mid(0, 5).join(", ")));
    if (!wrongVersion.isEmpty())
        add("version-mismatch", Level::Warning, QString("%1 mod(s) mention a different Minecraft version").arg(wrongVersion.size()), QString("The instance is Minecraft %1. Check: %2.").arg(in.mcVersion, wrongVersion.mid(0, 5).join(", ")));
    QStringList dups;
    for (auto it = bases.cbegin(); it != bases.cend(); ++it)
        if (it.value().size() > 1 && !it.key().isEmpty())
            dups << it.value().join(" + ");
    if (!dups.isEmpty())
        add("duplicates", Level::Problem, "The same mod may be installed twice", dups.mid(0, 4).join("; "));
    if (in.loader.isEmpty() && enabledMods > 0)
        add("vanilla-mods", Level::Info, "Mods are installed but no mod loader is set", "Add Fabric, Forge, NeoForge or Quilt in the Version page or the mods will be ignored.");
    if (enabledMods > 0 && wrongLoader.isEmpty() && wrongVersion.isEmpty() && dups.isEmpty())
        add("mods", Level::Ok, "Mod files look consistent", QString("%1 mods checked by file name.").arg(enabledMods));
    return out;
}

}  // namespace HealthCheck
