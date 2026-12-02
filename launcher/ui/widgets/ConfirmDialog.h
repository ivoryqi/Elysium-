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

#include <QDialog>

/// A compact glass confirmation card for a destructive step. Returns true when the user goes ahead.
class ConfirmDialog : public QDialog {
    Q_OBJECT
   public:
    ConfirmDialog(QWidget* parent, const QString& title, const QString& body, const QString& confirmText, bool destructive = true);

    /// Show the card and return whether the user confirmed.
    static bool ask(QWidget* parent, const QString& title, const QString& body, const QString& confirmText, bool destructive = true);
};
