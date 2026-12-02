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

#include "features/InstanceCompare.h"

class InstanceCompareTest : public QObject {
    Q_OBJECT
   private slots:
    void basic()
    {
        auto r = InstanceCompare::compare({ "sodium-fabric-0.5.3.jar", "lithium-0.11.jar", "iris-1.6.jar", "same-1.0.jar" },
                                          { "sodium-fabric-0.5.8.jar", "lithium-0.11.jar", "modmenu-7.0.jar", "same-1.0.jar" });
        QCOMPARE(r.same, 2);
        QCOMPARE(r.onlyLeft, QStringList({ "iris-1.6.jar" }));
        QCOMPARE(r.onlyRight, QStringList({ "modmenu-7.0.jar" }));
        QCOMPARE(r.versionDiffers.size(), 1);
        QCOMPARE(r.versionDiffers[0].mod, QString("sodium"));
        QCOMPARE(r.versionDiffers[0].left, QString("sodium-fabric-0.5.3.jar"));
        QCOMPARE(r.versionDiffers[0].right, QString("sodium-fabric-0.5.8.jar"));
    }
    void empty()
    {
        auto r = InstanceCompare::compare({}, { "a-1.jar" });
        QCOMPARE(r.onlyRight.size(), 1);
        QVERIFY(r.onlyLeft.isEmpty());
        QCOMPARE(r.same, 0);
    }
    void identical()
    {
        auto r = InstanceCompare::compare({ "a-1.jar" }, { "a-1.jar" });
        QCOMPARE(r.same, 1);
        QVERIFY(r.versionDiffers.isEmpty() && r.onlyLeft.isEmpty() && r.onlyRight.isEmpty());
    }
};

QTEST_GUILESS_MAIN(InstanceCompareTest)

#include "InstanceCompare_test.moc"
