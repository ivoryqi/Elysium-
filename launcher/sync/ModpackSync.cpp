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

#include "ModpackSync.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>

namespace ModpackSync {

QString categoryName(Category c)
{
    switch (c) {
        case Category::Mods:
            return QObject::tr("Mods");
        case Category::ResourcePacks:
            return QObject::tr("Resource packs");
        case Category::ShaderPacks:
            return QObject::tr("Shader packs");
        case Category::TexturePacks:
            return QObject::tr("Texture packs");
        case Category::Options:
            return QObject::tr("Game settings (options.txt)");
        case Category::ModConfigs:
            return QObject::tr("Mod configs");
    }
    return {};
}

QString categoryPath(Category c)
{
    switch (c) {
        case Category::Mods:
            return "mods";
        case Category::ResourcePacks:
            return "resourcepacks";
        case Category::ShaderPacks:
            return "shaderpacks";
        case Category::TexturePacks:
            return "texturepacks";
        case Category::Options:
            return "options.txt";
        case Category::ModConfigs:
            return "config";
    }
    return {};
}

QList<Category> categoryList()
{
    return { Category::Mods,         Category::ResourcePacks, Category::ShaderPacks,
             Category::TexturePacks, Category::Options,       Category::ModConfigs };
}

qint64 Plan::bytesToCopy() const
{
    qint64 n = 0;
    for (const auto& a : actions)
        if (a.kind != ActionKind::Remove)
            n += a.size;
    return n;
}

int Plan::count(ActionKind k) const
{
    int n = 0;
    for (const auto& a : actions)
        n += a.kind == k;
    return n;
}

namespace {

QByteArray sha1Of(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    QCryptographicHash h(QCryptographicHash::Sha1);
    h.addData(&f);
    return h.result();
}

bool sameFile(const QString& a, const QString& b)
{
    QFileInfo ia(a), ib(b);
    if (ia.size() != ib.size())
        return false;
    return sha1Of(a) == sha1Of(b);
}

/// All regular files of one category below root, as relative '/' paths. Symlinks and the backup folder are skipped.
QStringList filesOf(const QString& root, Category c)
{
    QStringList out;
    const QString rel = categoryPath(c);
    const QFileInfo fi(QDir(root).filePath(rel));
    if (fi.isSymLink())
        return out;
    if (fi.isFile()) {
        out << rel;
        return out;
    }
    if (!fi.isDir())
        return out;
    QDir base(root);
    QDirIterator it(fi.absoluteFilePath(), QDir::Files | QDir::NoSymLinks | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        out << base.relativeFilePath(it.filePath());
    }
    out.sort();
    return out;
}

bool safeRel(const QString& rel)
{
    return !rel.isEmpty() && !rel.startsWith('/') && !rel.split('/').contains("..");
}

}  // namespace

Plan plan(const QString& sourceRoot, const QString& targetRoot, Categories cats, Mode mode)
{
    Plan p;
    if (!QFileInfo(sourceRoot).isDir()) {
        p.notes << QObject::tr("The source folder does not exist.");
        return p;
    }
    if (QDir::cleanPath(QFileInfo(sourceRoot).canonicalFilePath()) == QDir::cleanPath(QFileInfo(targetRoot).canonicalFilePath())) {
        p.notes << QObject::tr("Source and target are the same folder.");
        return p;
    }
    for (auto c : categoryList()) {
        if (!cats.testFlag(c))
            continue;
        const auto src = filesOf(sourceRoot, c);
        const auto dst = filesOf(targetRoot, c);
        const QSet<QString> dstSet(dst.begin(), dst.end());
        const QSet<QString> srcSet(src.begin(), src.end());
        for (const auto& rel : src) {
            const QString s = QDir(sourceRoot).filePath(rel);
            const QString t = QDir(targetRoot).filePath(rel);
            if (!dstSet.contains(rel)) {
                p.actions.append({ ActionKind::Add, c, rel, QFileInfo(s).size() });
            } else if (mode != Mode::AddOnly && !sameFile(s, t)) {
                p.actions.append({ ActionKind::Update, c, rel, QFileInfo(s).size() });
            }
        }
        if (mode == Mode::Mirror) {
            for (const auto& rel : dst)
                if (!srcSet.contains(rel))
                    p.actions.append({ ActionKind::Remove, c, rel, QFileInfo(QDir(targetRoot).filePath(rel)).size() });
        }
    }
    return p;
}

Result apply(const QString& sourceRoot, const QString& targetRoot, const Plan& p)
{
    Result r;
    const QString backupRoot = QDir(targetRoot).filePath(".elysium-sync-backup/" + QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss"));
    auto backup = [&](const QString& rel) -> bool {
        const QString t = QDir(targetRoot).filePath(rel);
        if (!QFileInfo::exists(t))
            return true;
        const QString b = QDir(backupRoot).filePath(rel);
        QDir().mkpath(QFileInfo(b).absolutePath());
        return QFile::rename(t, b);
    };
    for (const auto& a : p.actions) {
        if (!safeRel(a.relPath)) {
            r.failed++;
            r.errors << QObject::tr("Refused unsafe path: %1").arg(a.relPath);
            continue;
        }
        const QString s = QDir(sourceRoot).filePath(a.relPath);
        const QString t = QDir(targetRoot).filePath(a.relPath);
        if (a.kind == ActionKind::Remove) {
            if (backup(a.relPath)) {
                r.removed++;
            } else {
                r.failed++;
                r.errors << QObject::tr("Could not remove %1").arg(a.relPath);
            }
            continue;
        }
        if (a.kind == ActionKind::Update && !backup(a.relPath)) {
            r.failed++;
            r.errors << QObject::tr("Could not back up %1").arg(a.relPath);
            continue;
        }
        QDir().mkpath(QFileInfo(t).absolutePath());
        if (QFile::copy(s, t)) {
            (a.kind == ActionKind::Add ? r.added : r.updated)++;
        } else {
            r.failed++;
            r.errors << QObject::tr("Could not copy %1").arg(a.relPath);
        }
    }
    return r;
}

QString snapshotsFolder(const QString& dataDir)
{
    return QDir(dataDir).filePath("sync-profiles");
}

QStringList listSnapshots(const QString& dataDir)
{
    QDir d(snapshotsFolder(dataDir));
    return d.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
}

bool writeSnapshotManifest(const QString& snapshotRoot, const QString& name, Categories cats)
{
    QJsonObject o;
    o["name"] = name;
    o["created"] = QDateTime::currentDateTimeUtc().toString(Qt::ISODate);
    o["format"] = 1;
    QJsonArray a;
    for (auto c : categoryList())
        if (cats.testFlag(c))
            a.append(categoryPath(c));
    o["categories"] = a;
    QDir().mkpath(snapshotRoot);
    QFile f(QDir(snapshotRoot).filePath("snapshot.json"));
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;
    f.write(QJsonDocument(o).toJson());
    return true;
}

Plan withoutPaths(const Plan& p, const QSet<QString>& excluded)
{
    Plan out;
    out.notes = p.notes;
    for (const auto& a : p.actions)
        if (!excluded.contains(a.relPath))
            out.actions.append(a);
    return out;
}

}  // namespace ModpackSync
