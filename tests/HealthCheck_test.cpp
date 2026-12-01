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

#include <QTest>

#include "features/HealthCheck.h"

using namespace HealthCheck;

static const Check* find(const QList<Check>& l, const QString& id)
{
    for (const auto& c : l)
        if (c.id == id)
            return &c;
    return nullptr;
}

class HealthCheckTest : public QObject {
    Q_OBJECT
   private slots:
    void requiredJavaVersions()
    {
        QCOMPARE(requiredJava("1.12.2"), 8);
        QCOMPARE(requiredJava("1.16.5"), 8);
        QCOMPARE(requiredJava("1.17.1"), 16);
        QCOMPARE(requiredJava("1.20.1"), 17);
        QCOMPARE(requiredJava("1.20.5"), 21);
        QCOMPARE(requiredJava("1.21"), 21);
        QCOMPARE(requiredJava("snapshot"), 0);
    }
    void oldJava()
    {
        Inputs in;
        in.mcVersion = "1.20.1";
        in.javaMajor = 8;
        auto r = run(in);
        QVERIFY(find(r, "java"));
        QCOMPARE(find(r, "java")->level, Level::Problem);
    }
    void memory()
    {
        Inputs in;
        in.maxMemMiB = 15000;
        in.systemRamMiB = 16000;
        QCOMPARE(find(run(in), "memory")->level, Level::Warning);
        in.maxMemMiB = 2048;
        in.systemRamMiB = 16000;
        for (int i = 0; i < 50; ++i) in.mods.append({ QString("m%1-1.0.jar").arg(i), 1, false });
        QCOMPARE(find(run(in), "memory")->level, Level::Warning);
        in.maxMemMiB = 6144;
        QCOMPARE(find(run(in), "memory")->level, Level::Ok);
    }
    void loaderMismatch()
    {
        Inputs in;
        in.loader = "fabric";
        in.mcVersion = "1.20.1";
        in.mods = { { "sodium-fabric-0.5.3+mc1.20.1.jar", 1, false }, { "jei-1.20.1-forge-15.2.jar", 1, false } };
        auto r = run(in);
        QVERIFY(find(r, "loader-mismatch"));
        QVERIFY(find(r, "loader-mismatch")->detail.contains("jei"));
        QVERIFY(!find(r, "loader-mismatch")->detail.contains("sodium"));
    }
    void versionMismatch()
    {
        Inputs in;
        in.loader = "forge";
        in.mcVersion = "1.20.1";
        in.mods = { { "coolmod-forge-1.19.2-3.0.jar", 1, false }, { "other-forge-1.20.1.jar", 1, false } };
        auto r = run(in);
        QVERIFY(find(r, "version-mismatch"));
        QVERIFY(find(r, "version-mismatch")->detail.contains("coolmod"));
    }
    void duplicates()
    {
        Inputs in;
        in.loader = "fabric";
        in.mods = { { "lithium-fabric-0.11.2.jar", 1, false }, { "lithium-fabric-0.12.0.jar", 1, false }, { "sodium-0.5.jar", 1, false } };
        auto r = run(in);
        QVERIFY(find(r, "duplicates"));
        QVERIFY(find(r, "duplicates")->title.contains("twice"));
    }
    void disabledModsIgnored()
    {
        Inputs in;
        in.loader = "fabric";
        in.mods = { { "lithium-0.11.jar", 1, false }, { "lithium-0.10.jar.disabled", 1, true } };
        QVERIFY(!find(run(in), "duplicates"));
    }
    void lowDisk()
    {
        Inputs in;
        in.freeDiskBytes = 500LL * 1024 * 1024;
        QVERIFY(find(run(in), "disk"));
    }
    void vanillaWithMods()
    {
        Inputs in;
        in.mods = { { "a-1.0.jar", 1, false } };
        QVERIFY(find(run(in), "vanilla-mods"));
    }
};

QTEST_GUILESS_MAIN(HealthCheckTest)

#include "HealthCheck_test.moc"
