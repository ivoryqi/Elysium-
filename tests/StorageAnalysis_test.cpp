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

#include <QDir>
#include <QFile>
#include <QTemporaryDir>

#include "features/StorageAnalysis.h"

static void put(const QString& path, int bytes)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    QVERIFY(f.open(QIODevice::WriteOnly));
    f.write(QByteArray(bytes, 'x'));
}

class StorageAnalysisTest : public QObject {
    Q_OBJECT
   private slots:
    void categories()
    {
        QTemporaryDir d;
        const QString r = d.path();
        put(r + "/mods/a.jar", 5000);
        put(r + "/mods/b.jar", 3000);
        put(r + "/saves/World/region/r.0.0.mca", 9000);
        put(r + "/logs/latest.log", 100);
        put(r + "/crash-reports/crash-1.txt", 50);
        put(r + "/options.txt", 10);
        auto rep = StorageAnalysis::analyze(r);
        QCOMPARE(rep.total, qint64(17160));
        QCOMPARE(rep.categories.first().id, QString("saves"));
        QCOMPARE(rep.categories.first().bytes, qint64(9000));
        qint64 mods = 0, logs = 0, other = 0;
        for (const auto& c : rep.categories) {
            if (c.id == "mods") mods = c.bytes;
            if (c.id == "logs") logs = c.bytes;
            if (c.id == "other") other = c.bytes;
        }
        QCOMPARE(mods, qint64(8000));
        QCOMPARE(logs, qint64(150));
        QCOMPARE(other, qint64(10));
    }
    void biggestFiles()
    {
        QTemporaryDir d;
        put(d.path() + "/mods/a.jar", 10);
        put(d.path() + "/mods/b.jar", 300);
        put(d.path() + "/mods/c.jar", 20);
        auto rep = StorageAnalysis::analyze(d.path(), 2);
        QCOMPARE(rep.biggest.size(), 2);
        QCOMPARE(rep.biggest[0].relativePath, QString("mods/b.jar"));
        QCOMPARE(rep.biggest[1].relativePath, QString("mods/c.jar"));
    }
    void emptyFolder()
    {
        QTemporaryDir d;
        auto rep = StorageAnalysis::analyze(d.path());
        QCOMPARE(rep.total, qint64(0));
        QVERIFY(rep.categories.isEmpty());
    }
    void humanSizes()
    {
        QCOMPARE(StorageAnalysis::humanSize(512), QString("512 B"));
        QCOMPARE(StorageAnalysis::humanSize(1536), QString("1.5 KB"));
        QCOMPARE(StorageAnalysis::humanSize(5LL * 1024 * 1024 * 1024), QString("5.0 GB"));
    }
};

QTEST_GUILESS_MAIN(StorageAnalysisTest)

#include "StorageAnalysis_test.moc"
