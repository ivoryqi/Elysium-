// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#pragma once

#include <QWidget>

class QLabel;
class QVBoxLayout;
class QTimer;

/// Downloads: the files the launcher has fetched into its own folder, newest first.
/// Deliberately simple: a card of rows, an empty state, and a way to open the folder.
class DownloadsPage : public QWidget {
    Q_OBJECT
   public:
    explicit DownloadsPage(QWidget* parent = nullptr);

    /// The folder this page lists. Created on first use.
    static QString folder();

    void refresh();
    /// Rebuilds the live task cards from the ActivityTracker.
    void rebuildActivity();

   private:
    QVBoxLayout* m_rows = nullptr;
    QLabel* m_empty = nullptr;
    QLabel* m_hint = nullptr;
    QLabel* m_count = nullptr;
    QVBoxLayout* m_activity = nullptr;
    QTimer* m_coalesce = nullptr;
};
