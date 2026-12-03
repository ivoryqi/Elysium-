// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2023 TheKodeToad <TheKodeToad@proton.me>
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
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Authors: Andrew Okin
 *               Peterix
 *               Orochimarufan <orochimarufan.x3@gmail.com>
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#pragma once

#include <QMainWindow>
#include <QProcess>
#include <QTimer>

#include "minecraft/auth/MinecraftAccount.h"

class EditableLabel;
class LaunchController;
class NewsChecker;
class QLabel;
class QTextEdit;
class QToolButton;
class InstanceProxyModel;
class MinecraftInstance;
class MinecraftLauncher;
class BaseProfilerFactory;
class InstanceView;
class KonamiCode;
class InstanceTask;

namespace Ui {
class MainWindow;
}
class MainWindow : public QMainWindow {
    Q_OBJECT

   public:
    explicit MainWindow(QWidget* parent = 0);
    ~MainWindow();

    bool eventFilter(QObject* obj, QEvent* ev) override;
    void closeEvent(QCloseEvent* event) override;
    void changeEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

    void checkInstancePathForProblems();

    void updatesAllowedChanged(bool allowed);

    void processURLs(QList<QUrl> urls);
   signals:
    void isClosing();

   protected:
    QMenu* createPopupMenu() override;

   private slots:
    void onCatToggled(bool);

    void onCatChanged(int);

    void on_actionAbout_triggered();

    void on_actionAddInstance_triggered();

    void on_actionSyncModpack_triggered();

    void on_actionREDDIT_triggered();

    void on_actionMATRIX_triggered();

    void on_actionDISCORD_triggered();

    void on_actionCopyInstance_triggered();

    void on_actionChangeInstGroup_triggered();

    void on_actionChangeInstIcon_triggered();

    void on_actionViewLauncherRootFolder_triggered();

    void on_actionViewInstanceFolder_triggered();
    void on_actionViewCentralModsFolder_triggered();

    void on_actionViewIconThemeFolder_triggered();
    void on_actionViewWidgetThemeFolder_triggered();
    void on_actionViewCatPackFolder_triggered();
    void on_actionViewIconsFolder_triggered();
    void on_actionViewLogsFolder_triggered();
    void on_actionViewJavaFolder_triggered();
    void on_actionViewTemplateFolder_triggered();

    void on_actionViewSkinsFolder_triggered();

    void on_actionViewSelectedInstFolder_triggered();

    void refreshInstances();

    void checkForUpdates();

    void on_actionSettings_triggered();

    void on_actionManageSkins_triggered();

    void on_actionManageAccounts_triggered();

    void on_actionReportBug_triggered();

    void on_actionClearMetadata_triggered();

#ifdef Q_OS_MACOS
    void on_actionAddToPATH_triggered();
#endif

    void on_actionOpenWiki_triggered();

    void on_actionMoreNews_triggered();

    void newsButtonClicked();

    void on_actionLaunchInstance_triggered();

    void on_actionKillInstance_triggered();

    void on_actionDeleteInstance_triggered();

    void setGroupIcon(QString group);
    void removeGroupIcon(QString group);

    void deleteGroup(QString group);
    void renameGroup(QString group);
    void undoTrashInstance();

    inline void on_actionExportInstance_triggered() { on_actionExportInstanceZip_triggered(); }
    void on_actionExportInstanceZip_triggered();
    void on_actionExportInstanceMrPack_triggered();
    void on_actionExportInstanceFlamePack_triggered();

    void on_actionRenameInstance_triggered();

    void on_actionEditInstance_triggered();

    void on_actionCreateInstanceShortcut_triggered();

    void taskEnd();

    /**
     * called when an icon is changed in the icon model.
     */
    void iconUpdated(QString);

    void showInstanceContextMenu(const QPoint&);

    void updateMainToolBar();

    void updateLaunchButton();

    void updateThemeMenu();

    void instanceActivated(QModelIndex);

    void activateInstanceById(const QString& id);

    void instanceChanged(const QModelIndex& current, const QModelIndex& previous);

    void instanceSelectRequest(QString id);

    void instanceDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight);

    void selectionBad();

    void startTask(Task* task);

    void defaultAccountChanged();

    void changeActiveAccount();

    void repopulateAccountsMenu();

    void updateNewsLabel();

    void konamiTriggered();

    void globalSettingsClosed();

    void setStatusBarVisibility(bool);

    void lockToolbars(bool);

#ifndef Q_OS_MACOS
    void keyReleaseEvent(QKeyEvent* event) override;
#endif

    void refreshCurrentInstance();

   private:
    void retranslateUi();

    void updateInstanceToolBarOrientation(Qt::Orientation orientation);

    void addInstance(const QString& url = QString(), const QMap<QString, QString>& extra_info = {});
    void setCatBackground(bool enabled);
    void updateCatState();
    void updateInstanceToolIcon(QString new_icon);
    void setSelectedInstanceById(const QString& id);
    void updateStatusCenter();
    void setInstanceActionsEnabled(bool enabled);

    void runModalTask(Task* task);
    void instanceFromInstanceTask(InstanceTask* task);

    void handleInstanceRename(const QString& before, const QString& after);

   private:
    Ui::MainWindow* ui;
    // these are managed by Qt's memory management model!
    InstanceView* view = nullptr;
    InstanceProxyModel* proxymodel = nullptr;
    QToolButton* newsLabel = nullptr;
    QLabel* m_statusLeft = nullptr;
    QLabel* m_statusCenter = nullptr;
    QToolButton* m_changeIconButton = nullptr;
    QAction* m_instanceToolBarTopSeparator = nullptr;
    QAction* m_instanceInfoWidget = nullptr;
    QAction* m_catSeparator = nullptr;
    EditableLabel* m_nameLabel = nullptr;
    // Elysium library header
    QLabel* m_heroTitle = nullptr;
    QLabel* m_pillVersion = nullptr;
    QLabel* m_statRam = nullptr;
    QLabel* m_dashCount = nullptr;
    class QVBoxLayout* m_homeRecent = nullptr;
    // Home A: continue-playing hero over a library shelf
    class QGridLayout* m_shelfGrid = nullptr;
    class CoverArt* m_heroCover = nullptr;
    QLabel* m_heroBigEyebrow = nullptr;
    QLabel* m_heroBigTitle = nullptr;
    QLabel* m_heroBigMeta = nullptr;
    QPushButton* m_heroBigPlay = nullptr;
    QPushButton* m_heroBigFolder = nullptr;
    QLabel* m_tileCount = nullptr;
    QLabel* m_tileCountSub = nullptr;
    QLabel* m_tileLast = nullptr;
    QLabel* m_tileLastSub = nullptr;
    QLabel* m_tileSelected = nullptr;
    QLabel* m_tileSelectedSub = nullptr;
    QString m_shelfSig;
    QString m_homeSig;
    QLabel* m_dashLast = nullptr;
    QLabel* m_dashLastCap = nullptr;
    QLabel* m_dashDisk = nullptr;
    QLabel* m_splitKicker = nullptr;
    QLabel* m_cardTitle = nullptr;
    QLabel* m_cardMeta = nullptr;
    QLabel* m_cardIcon = nullptr;
    class QHBoxLayout* m_dotLayout = nullptr;
    QWidget* m_dotHost = nullptr;
    QLabel* m_statMc = nullptr;
    class QHBoxLayout* m_thumbLayout = nullptr;
    QWidget* m_thumbHost = nullptr;
    QLabel* m_pillLoader = nullptr;
    QLabel* m_heroSub = nullptr;
    QLabel* m_libraryCount = nullptr;
    QLabel* m_recentCount = nullptr;  // instance count on the Home recent card
    class QPushButton* m_heroPlay = nullptr;
    class QPushButton* m_heroEdit = nullptr;
    void updateHero();
    /// Pick, store and apply a custom cover image for one instance.
    void chooseCoverForInstance(const QString& id);
    /// Show the first-run card when the library has no instances.
    void updateEmptyState();
    /// Move the main rail (and the library home text pane) to the side chosen in Customize.
    void applyRailSide();
    /// Ctrl+K command bar: every common action behind one search field.
    void openCommandBar();
    /// Drag a modpack onto the window: shows a drop card and hands the file to the import page.
    void updateDropOverlay(bool visible);
    void importDroppedFile(const QString& path);

   protected:
    void dragEnterEvent(QDragEnterEvent* event) override;
    void dragLeaveEvent(QDragLeaveEvent* event) override;
    void dropEvent(QDropEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    /// Collapses the search pill to a bare magnifier when the window is too narrow for the label.
    void updateTopSearch();

   private:
    QWidget* m_dropOverlay = nullptr;
    QWidget* m_emptyState = nullptr;
    QWidget* m_noMatchCard = nullptr;
    QLineEdit* m_librarySearch = nullptr;
    QWidget* m_detailWrap = nullptr;
    bool m_heroMode = true;
    QToolButton* helpMenuButton = nullptr;
    KonamiCode* secretEventFilter = nullptr;

    unique_qobject_ptr<NewsChecker> m_newsChecker;

    MinecraftInstance* m_selectedInstance = nullptr;
    class Sidebar* m_sidebar = nullptr;
    QPushButton* m_topSearch = nullptr;
    QWidget* m_topLead = nullptr;
    QString m_currentInstIcon;

    // managed by the application object
    Task* m_versionLoadTask = nullptr;
};
