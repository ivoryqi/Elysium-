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

#include <QDialog>

class QListWidget;
class QLabel;
class QPushButton;
class QComboBox;

/// Templates: save an instance's mods, packs, options and configs as a reusable template, apply it to
/// another instance later. Built on ModpackSync snapshots (local folders, file level, never deletes).
class TemplatesDialog : public QDialog {
    Q_OBJECT
   public:
    explicit TemplatesDialog(QWidget* parent = nullptr, const QString& preselectInstanceId = {});

   private slots:
    void saveTemplate();
    void applyTemplate();
    void deleteTemplate();
    void selectionChanged();

   private:
    void reload();
    QString currentTemplate() const;
    QListWidget* m_list;
    QLabel* m_detail;
    QComboBox* m_instance;
    QPushButton* m_save;
    QPushButton* m_apply;
    QPushButton* m_delete;
};
