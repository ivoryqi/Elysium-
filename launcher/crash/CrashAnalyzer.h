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

// Rule-based crash and log analyzer. Reads latest.log, crash reports and hs_err text and returns
// plain-language findings: what happened, which mod is suspected, and what to try.
#pragma once

#include <QString>
#include <QStringList>
#include <QList>

namespace CrashAnalyzer {

enum class Severity { Info, Warning, Error };

struct Finding {
    QString id;        // stable rule id, e.g. "out-of-memory"
    QString title;     // short headline
    QString cause;     // what most likely went wrong
    QString fix;       // what to try
    QString suspect;   // mod, library or driver blamed, may be empty
    QString evidence;  // the log line that matched
    Severity severity = Severity::Error;
};

// Analyze one block of text (a log or crash report). Findings are ordered most specific first.
QList<Finding> analyze(const QString& text);

// Analyze several files' contents together (latest.log, crash report, hs_err). Duplicates are merged.
QList<Finding> analyzeAll(const QStringList& texts);

// Render findings as plain text for the "copy" button.
QString toPlainText(const QList<Finding>& findings);

}  // namespace CrashAnalyzer
