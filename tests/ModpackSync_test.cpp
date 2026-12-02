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

#include "sync/ModpackSync.h"

using namespace ModpackSync;

class ModpackSyncTest : public QObject {
    Q_OBJECT

    static void put(const QString& root, const QString& rel, const QByteArray& data)
    {
        const QString p = QDir(root).filePath(rel);
        QDir().mkpath(QFileInfo(p).absolutePath());
        QFile f(p);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write(data);
    }
    static QByteArray get(const QString& root, const QString& rel)
    {
        QFile f(QDir(root).filePath(rel));
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }

   private slots:
    void selectiveSkipsUncheckedFiles()
    {
        ModpackSync::Plan p;
        p.actions.append({ ModpackSync::ActionKind::Add, ModpackSync::Category::Mods, "mods/a.jar", 10 });
        p.actions.append({ ModpackSync::ActionKind::Update, ModpackSync::Category::Mods, "mods/b.jar", 20 });
        p.notes << "n";
        const auto q = ModpackSync::withoutPaths(p, { "mods/a.jar" });
        QCOMPARE(q.actions.size(), 1);
        QCOMPARE(q.actions[0].relPath, QString("mods/b.jar"));
        QCOMPARE(q.notes, p.notes);
        QCOMPARE(ModpackSync::withoutPaths(p, {}).actions.size(), 2);
    }
    void addAndUpdate()
    {
        QTemporaryDir a, b;
        put(a.path(), "mods/sodium.jar", "v2");
        put(a.path(), "mods/lithium.jar", "L");
        put(a.path(), "options.txt", "fov:90");
        put(a.path(), "config/sodium/options.json", "{}");
        put(a.path(), "shaderpacks/bsl.zip", "S");
        put(b.path(), "mods/sodium.jar", "v1");
        put(b.path(), "mods/extra.jar", "X");

        auto p = plan(a.path(), b.path(), allCategories(), Mode::AddAndUpdate);
        QCOMPARE(p.count(ActionKind::Add), 4);
        QCOMPARE(p.count(ActionKind::Update), 1);
        QCOMPARE(p.count(ActionKind::Remove), 0);

        auto r = apply(a.path(), b.path(), p);
        QVERIFY(r.ok());
        QCOMPARE(r.added, 4);
        QCOMPARE(r.updated, 1);
        QCOMPARE(get(b.path(), "mods/sodium.jar"), QByteArray("v2"));
        QCOMPARE(get(b.path(), "options.txt"), QByteArray("fov:90"));
        QCOMPARE(get(b.path(), "mods/extra.jar"), QByteArray("X"));  // never deleted in this mode
        // The replaced file was moved to the backup folder.
        QDir backups(QDir(b.path()).filePath(".elysium-sync-backup"));
        QCOMPARE(backups.entryList(QDir::Dirs | QDir::NoDotAndDotDot).size(), 1);

        // Running it again changes nothing.
        QVERIFY(plan(a.path(), b.path(), allCategories(), Mode::AddAndUpdate).isEmpty());
    }

    void categoriesAreRespected()
    {
        QTemporaryDir a, b;
        put(a.path(), "mods/m.jar", "m");
        put(a.path(), "options.txt", "o");
        auto p = plan(a.path(), b.path(), Category::Options, Mode::AddAndUpdate);
        QCOMPARE(p.actions.size(), 1);
        QCOMPARE(p.actions[0].relPath, QString("options.txt"));
    }

    void addOnlyKeepsChangedFiles()
    {
        QTemporaryDir a, b;
        put(a.path(), "mods/m.jar", "new");
        put(b.path(), "mods/m.jar", "old");
        QVERIFY(plan(a.path(), b.path(), Category::Mods, Mode::AddOnly).isEmpty());
    }

    void mirrorRemovesExtras()
    {
        QTemporaryDir a, b;
        put(a.path(), "mods/keep.jar", "k");
        put(b.path(), "mods/keep.jar", "k");
        put(b.path(), "mods/gone.jar", "g");
        auto p = plan(a.path(), b.path(), Category::Mods, Mode::Mirror);
        QCOMPARE(p.count(ActionKind::Remove), 1);
        auto r = apply(a.path(), b.path(), p);
        QCOMPARE(r.removed, 1);
        QVERIFY(!QFileInfo::exists(QDir(b.path()).filePath("mods/gone.jar")));
        QVERIFY(QFileInfo::exists(QDir(b.path()).filePath("mods/keep.jar")));
    }

    void refusesUnsafePathsAndSameFolder()
    {
        QTemporaryDir a;
        QVERIFY(!plan(a.path(), a.path(), allCategories(), Mode::Mirror).notes.isEmpty());
        Plan bad;
        bad.actions.append({ ActionKind::Add, Category::Mods, "../evil.jar", 1 });
        QTemporaryDir b;
        auto r = apply(a.path(), b.path(), bad);
        QCOMPARE(r.failed, 1);
    }

    void snapshotManifest()
    {
        QTemporaryDir d;
        const QString snap = QDir(snapshotsFolder(d.path())).filePath("pack1");
        QVERIFY(writeSnapshotManifest(snap, "pack1", Category::Mods | Category::Options));
        QCOMPARE(listSnapshots(d.path()), QStringList{ "pack1" });
        QVERIFY(QFileInfo::exists(QDir(snap).filePath("snapshot.json")));
    }
};

QTEST_GUILESS_MAIN(ModpackSyncTest)

#include "ModpackSync_test.moc"
