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

#include "InstanceCompare.h"

#include <QHash>
#include <QRegularExpression>
#include <QSet>

namespace InstanceCompare {

static QString baseName(QString f)
{
    f = f.toLower();
    f.remove(QRegularExpression("\\.jar$"));
    const int i = f.indexOf(QRegularExpression("[-_+ ]v?\\d"));
    if (i > 0)
        f = f.left(i);
    f.remove(QRegularExpression("[-_]?(fabric|forge|neoforge|quilt)$"));
    return f;
}

Result compare(const QStringList& left, const QStringList& right)
{
    Result r;
    const QSet<QString> L(left.begin(), left.end()), R(right.begin(), right.end());
    QHash<QString, QString> lb, rb;
    for (const auto& f : left)
        if (!R.contains(f))
            lb.insert(baseName(f), f);
    for (const auto& f : right)
        if (!L.contains(f))
            rb.insert(baseName(f), f);
    r.same = (L & R).size();
    for (auto it = lb.cbegin(); it != lb.cend(); ++it) {
        if (rb.contains(it.key()))
            r.versionDiffers.append({ it.key(), it.value(), rb.value(it.key()) });
        else
            r.onlyLeft << it.value();
    }
    for (auto it = rb.cbegin(); it != rb.cend(); ++it)
        if (!lb.contains(it.key()))
            r.onlyRight << it.value();
    r.onlyLeft.sort(Qt::CaseInsensitive);
    r.onlyRight.sort(Qt::CaseInsensitive);
    std::sort(r.versionDiffers.begin(), r.versionDiffers.end(), [](const Change& a, const Change& b) { return a.mod < b.mod; });
    return r;
}

}  // namespace InstanceCompare
