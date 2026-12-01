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

#include "crash/CrashAnalyzer.h"

class CrashAnalyzerTest : public QObject {
    Q_OBJECT
   private slots:
    void javaVersion()
    {
        auto f = CrashAnalyzer::analyze("Caused by: java.lang.UnsupportedClassVersionError: net/foo/Bar has been compiled by a more recent version of the Java Runtime (class file version 65.0), this version of the Java Runtime only recognizes class file versions up to 61.0");
        QCOMPARE(f.size(), 1);
        QCOMPARE(f[0].id, QString("java-version"));
        QVERIFY(f[0].cause.contains("Java 21"));
    }
    void outOfMemory()
    {
        auto f = CrashAnalyzer::analyze("Exception in thread \"main\" java.lang.OutOfMemoryError: Java heap space");
        QVERIFY(!f.isEmpty());
        QCOMPARE(f[0].id, QString("out-of-memory"));
    }
    void reserveHeap()
    {
        auto f = CrashAnalyzer::analyze("Error occurred during initialization of VM\nCould not reserve enough space for 8388608KB object heap");
        QCOMPARE(f[0].id, QString("out-of-memory"));
        QVERIFY(f[0].title.contains("too high"));
    }
    void duplicateMods()
    {
        auto f = CrashAnalyzer::analyze("net.minecraftforge.fml.loading.moddiscovery.ModDiscoverer$DuplicateModsFoundException");
        QCOMPARE(f[0].id, QString("duplicate-mods"));
    }
    void missingDependency()
    {
        auto f = CrashAnalyzer::analyze("Mod 'Sodium Extra' requires mod sodium, which is missing!");
        QVERIFY(!f.isEmpty());
        QCOMPARE(f[0].id, QString("missing-dependency"));
        QCOMPARE(f[0].suspect, QString("Sodium Extra"));
    }
    void mixin()
    {
        auto f = CrashAnalyzer::analyze("org.spongepowered.asm.mixin.transformer.throwables.MixinTransformerError: An unexpected critical error was encountered\nMixin apply failed examplemod.mixins.json:ClientMixin");
        QVERIFY(!f.isEmpty());
        QCOMPARE(f[0].id, QString("mixin-failure"));
        QCOMPARE(f[0].suspect, QString("examplemod"));
    }
    void noClassDef()
    {
        auto f = CrashAnalyzer::analyze("Caused by: java.lang.NoClassDefFoundError: com/example/coolmod/Thing");
        QCOMPARE(f[0].id, QString("mod-incompatible"));
        QCOMPARE(f[0].suspect, QString("example"));
    }
    void nativeGpu()
    {
        auto f = CrashAnalyzer::analyze("# A fatal error has been detected by the Java Runtime Environment:\n#  EXCEPTION_ACCESS_VIOLATION (0xc0000005)\n# Problematic frame:\n# C  [nvoglv64.dll+0x1234]");
        QCOMPARE(f[0].id, QString("native-crash"));
        QVERIFY(f[0].title.contains("Graphics"));
        QCOMPARE(f[0].suspect, QString("nvoglv64.dll"));
    }
    void tickCrash()
    {
        auto f = CrashAnalyzer::analyze("---- Minecraft Crash Report ----\nDescription: Ticking entity\n\nEntity Type: mobs:big_zombie (com.x.BigZombie)\n");
        QVERIFY(!f.isEmpty());
        QCOMPARE(f[0].id, QString("tick-crash"));
        QVERIFY(f[0].suspect.contains("big_zombie"));
    }
    void unknownCrashFallback()
    {
        auto f = CrashAnalyzer::analyze("---- Minecraft Crash Report ----\nDescription: Rendering screen\nSuspected Mods: Cool Mod (coolmod)\n");
        QCOMPARE(f[0].id, QString("unknown-crash"));
        QVERIFY(f[0].suspect.contains("Cool Mod"));
    }
    void cleanLog()
    {
        QVERIFY(CrashAnalyzer::analyze("[12:00:00] [main/INFO]: Loading Minecraft 1.20.1\n[12:00:05] [Render thread/INFO]: Setting user: Steve").isEmpty());
    }
    void mergeAndText()
    {
        auto f = CrashAnalyzer::analyzeAll({ "java.lang.OutOfMemoryError: Java heap space", "java.lang.OutOfMemoryError: GC overhead limit exceeded" });
        QCOMPARE(f.size(), 1);
        QVERIFY(CrashAnalyzer::toPlainText(f).contains("Fix:"));
    }
};

QTEST_GUILESS_MAIN(CrashAnalyzerTest)

#include "CrashAnalyzer_test.moc"
