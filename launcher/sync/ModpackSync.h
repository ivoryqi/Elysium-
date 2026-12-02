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
#pragma once

#include <QDateTime>
#include <QFlags>
#include <QList>
#include <QString>
#include <QSet>
#include <QStringList>

/**
 * Sync Modpack (demo).
 *
 * Copies the "player setup" of one game folder to another: mods, resource packs, shader packs,
 * texture packs, options.txt and mod configs. A "game folder" is either an instance's game root
 * or a profile snapshot folder that uses the same layout (mods/, resourcepacks/, shaderpacks/,
 * texturepacks/, options.txt, config/).
 *
 * Limits of this demo: local folders only, file level comparison (size + SHA-1), no merging inside
 * files, no dependency or loader/version checks (the UI only warns), symlinks are skipped.
 */
namespace ModpackSync {

enum class Category : unsigned {
    Mods = 1 << 0,
    ResourcePacks = 1 << 1,
    ShaderPacks = 1 << 2,
    TexturePacks = 1 << 3,
    Options = 1 << 4,
    ModConfigs = 1 << 5,
};
Q_DECLARE_FLAGS(Categories, Category)
Q_DECLARE_OPERATORS_FOR_FLAGS(Categories)

inline Categories allCategories()
{
    return Category::Mods | Category::ResourcePacks | Category::ShaderPacks | Category::TexturePacks | Category::Options |
           Category::ModConfigs;
}

QString categoryName(Category c);
/// Path of the category relative to a game folder ("mods", "options.txt", ...).
QString categoryPath(Category c);
QList<Category> categoryList();

enum class Mode {
    /// Copy files that are missing in the target and update files that differ. Never deletes.
    AddAndUpdate,
    /// Only copy files that are missing in the target.
    AddOnly,
    /// Make the target match the source: also delete target files that the source does not have.
    Mirror,
};

enum class ActionKind { Add, Update, Remove };

struct Action {
    ActionKind kind;
    Category category;
    QString relPath;  // relative to the game folder, '/' separated
    qint64 size = 0;
};

struct Plan {
    QList<Action> actions;
    QStringList notes;  // warnings, e.g. "source folder missing"
    qint64 bytesToCopy() const;
    int count(ActionKind k) const;
    bool isEmpty() const { return actions.isEmpty(); }
};

struct Result {
    int added = 0;
    int updated = 0;
    int removed = 0;
    int failed = 0;
    QStringList errors;
    bool ok() const { return failed == 0; }
};

/// Copy of a plan without the actions whose relPath is in `excluded` (selective sync).
Plan withoutPaths(const Plan& p, const QSet<QString>& excluded);

/// Compare two game folders and list what a sync would do. Does not change anything.
Plan plan(const QString& sourceRoot, const QString& targetRoot, Categories cats, Mode mode);

/// Run a plan. Files being replaced are first moved to <target>/.elysium-sync-backup/<timestamp>/.
Result apply(const QString& sourceRoot, const QString& targetRoot, const Plan& p);

/// Is this folder usable as a snapshot (has a manifest)? Snapshots are created through apply().
QString snapshotsFolder(const QString& dataDir);
QStringList listSnapshots(const QString& dataDir);
/// Write/refresh snapshot.json (name, created time, categories) in a snapshot folder.
bool writeSnapshotManifest(const QString& snapshotRoot, const QString& name, Categories cats);

}  // namespace ModpackSync
