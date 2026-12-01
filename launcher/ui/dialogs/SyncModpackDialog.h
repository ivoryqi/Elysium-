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
#include "sync/ModpackSync.h"

class QComboBox;
class QCheckBox;
class QLabel;
class QPushButton;
class QTreeWidget;

/// Sync Modpack (demo): copy mods, packs, settings and configs between instances or a profile snapshot.
class SyncModpackDialog : public QDialog {
    Q_OBJECT
   public:
    explicit SyncModpackDialog(QWidget* parent = nullptr, const QString& preselectSourceInstanceId = {});

   private slots:
    void preview();
    void runSync();
    void endpointsChanged();

   private:
    struct Endpoint {
        QString label;
        QString root;      // game folder
        bool isSnapshot;
        bool isNewSnapshot;
    };
    QList<Endpoint> m_endpoints;

    void reloadEndpoints(const QString& preselectInstanceId);
    QString targetRoot(QString* snapshotName = nullptr) const;
    ModpackSync::Categories categories() const;
    ModpackSync::Mode mode() const;

    QComboBox* m_source;
    QComboBox* m_target;
    QComboBox* m_mode;
    QList<QPair<ModpackSync::Category, QCheckBox*>> m_cats;
    QTreeWidget* m_tree;
    QLabel* m_summary;
    QLabel* m_warning;
    QPushButton* m_previewButton;
    QPushButton* m_syncButton;
    ModpackSync::Plan m_plan;
    bool m_planFresh = false;
};
