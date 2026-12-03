// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2023 Trial97 <alexandru.tripon97@gmail.com>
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

#include "ExternalResourcesPage.h"
#include <QTreeView>
#include "ui/MultiDecorationItemDelegate.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui_ExternalResourcesPage.h"

#include <QGridLayout>
#include <QLabel>
#include <QTimer>
#include <QVBoxLayout>

#include "DesktopServices.h"
#include "minecraft/mod/ResourceFolderModel.h"
#include "ui/GuiUtil.h"
#include "ui/widgets/SheetOverlay.h"

#include <QHeaderView>
#include <QKeyEvent>
#include <QMenu>
#include <QStyledItemDelegate>
#include <algorithm>

namespace {
/// The Name column is the stretch column, so on a narrow window the columns that size to their contents
/// squeezed it down to the icon and the pack name was clipped to nothing. Give it a floor and let the list
/// scroll sideways instead.
class NameColumnFloor : public QObject {
   public:
    NameColumnFloor(QTreeView* view, int column, int floor) : QObject(view), m_view(view), m_column(column), m_floor(floor)
    {
        view->viewport()->installEventFilter(this);
        connect(view->header(), &QHeaderView::sectionResized, this, [this](int logical, int, int) {
            if (logical != m_column)
                fit();
        });
        QTimer::singleShot(0, this, [this] { fit(); });
    }
    void fit()
    {
        if (m_busy || !m_view)
            return;
        m_busy = true;
        auto* h = m_view->header();
        int others = 0;
        for (int i = 0; i < h->count(); ++i)
            if (i != m_column && !h->isSectionHidden(i))
                others += h->sectionSize(i);
        h->setSectionResizeMode(m_column, QHeaderView::Fixed);
        h->resizeSection(m_column, qMax(m_floor, m_view->viewport()->width() - others));
        m_view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        m_busy = false;
    }

   protected:
    bool eventFilter(QObject* o, QEvent* e) override
    {
        if (e->type() == QEvent::Resize)
            fit();
        return QObject::eventFilter(o, e);
    }

   private:
    QTreeView* m_view;
    int m_column;
    int m_floor;
    bool m_busy = false;
};
}  // namespace

ExternalResourcesPage::ExternalResourcesPage(MinecraftInstance* instance, ResourceFolderModel* model, QWidget* parent)
    : QMainWindow(parent)
    , m_instance(instance)
    , m_ui(new Ui::ExternalResourcesPage)
    , m_model(model)
    , m_filterModel(ResourceFolderModel::createFilterProxyModel(this))
{
    m_ui->setupUi(this);

    m_ui->actionsToolbar->insertSpacer(m_ui->actionViewFolder);

    m_filterModel->setDynamicSortFilter(true);
    m_filterModel->setFilterCaseSensitivity(Qt::CaseInsensitive);
    m_filterModel->setSortCaseSensitivity(Qt::CaseInsensitive);
    m_filterModel->setSourceModel(m_model);
    m_filterModel->setFilterKeyColumn(-1);
    m_ui->treeView->setModel(m_filterModel);

    m_ui->treeView->setItemDelegate(new MultiDecorationItemDelegate(this));
    // must come after setModel
    const auto& resizeModes = m_model->columnResizeModes();
    for (int i = 0; i < resizeModes.count(); ++i) {
        m_ui->treeView->header()->setSectionResizeMode(i, resizeModes[i]);
    }
    if (resizeModes.count() > 1 && resizeModes[1] == QHeaderView::Stretch)
        new NameColumnFloor(m_ui->treeView, 1, 240);

    m_ui->treeView->installEventFilter(this);

    // Elysium: an empty list is not an empty page. Say what belongs here, the way a macOS view
    // does, instead of showing a blank table under a header row. The panel is a sibling of the
    // view in the page grid, so it gets the same space and paints without fighting the viewport.
    {
        QWidget* host = m_ui->treeView->parentWidget();
        auto* holder = new QWidget(host);
        holder->setObjectName("emptyState");
        auto* vl = new QVBoxLayout(holder);
        vl->setContentsMargins(32, 32, 32, 32);
        vl->setSpacing(6);
        vl->addStretch(1);
        auto* title = new QLabel(holder);
        title->setObjectName("emptyStateTitle");
        title->setAlignment(Qt::AlignCenter);
        auto* sub = new QLabel(tr("Use the buttons beside the list to add one, or drag files in."), holder);
        sub->setObjectName("emptyStateSub");
        sub->setAlignment(Qt::AlignCenter);
        sub->setWordWrap(true);
        vl->addWidget(title);
        vl->addWidget(sub);
        vl->addStretch(1);
        if (auto* grid = qobject_cast<QGridLayout*>(host->layout()))
            grid->addWidget(holder, 2, 1, 1, 2);
        holder->hide();
        m_emptyState = holder;
        auto refresh = [this, holder] {
            const bool empty = m_filterModel->rowCount() == 0;
            holder->setVisible(empty);
            m_ui->treeView->setVisible(!empty);
        };
        connect(m_filterModel, &QAbstractItemModel::rowsInserted, this, [refresh] { refresh(); });
        connect(m_filterModel, &QAbstractItemModel::rowsRemoved, this, [refresh] { refresh(); });
        connect(m_filterModel, &QAbstractItemModel::modelReset, this, [refresh] { refresh(); });
        connect(m_filterModel, &QAbstractItemModel::layoutChanged, this, [refresh] { refresh(); });
        QTimer::singleShot(0, this, refresh);
    }
    m_ui->treeView->sortByColumn(1, Qt::AscendingOrder);
    m_ui->treeView->setContextMenuPolicy(Qt::CustomContextMenu);

    // The default function names by Qt are pretty ugly, so let's just connect the actions manually,
    // to make it easier to read :)
    connect(m_ui->actionAddItem, &QAction::triggered, this, &ExternalResourcesPage::addItem);
    connect(m_ui->actionRemoveItem, &QAction::triggered, this, &ExternalResourcesPage::removeItem);
    connect(m_ui->actionEnableItem, &QAction::triggered, this, &ExternalResourcesPage::enableItem);
    connect(m_ui->actionDisableItem, &QAction::triggered, this, &ExternalResourcesPage::disableItem);
    connect(m_ui->actionViewHomepage, &QAction::triggered, this, &ExternalResourcesPage::viewHomepage);
    connect(m_ui->actionViewConfigs, &QAction::triggered, this, &ExternalResourcesPage::viewConfigs);
    connect(m_ui->actionViewFolder, &QAction::triggered, this, &ExternalResourcesPage::viewFolder);

    connect(m_ui->treeView, &QWidget::customContextMenuRequested, this, &ExternalResourcesPage::showContextMenu);
    connect(m_ui->treeView, &QAbstractItemView::activated, this, &ExternalResourcesPage::itemActivated);

    connect(m_ui->actionLockUpdates, &QAction::triggered, this, &ExternalResourcesPage::lockUpdates);
    connect(m_ui->actionUnlockUpdates, &QAction::triggered, this, &ExternalResourcesPage::unlockUpdates);

    auto* selectionModel = m_ui->treeView->selectionModel();

    connect(selectionModel, &QItemSelectionModel::currentChanged, this, [this](const QModelIndex& current) {
        if (!current.isValid()) {
            m_ui->frame->clear();
            return;
        }

        updateFrame(current);
    });

    connect(selectionModel, &QItemSelectionModel::selectionChanged, this, &ExternalResourcesPage::updateCounts);
    connect(model, &ResourceFolderModel::updateFinished, this, &ExternalResourcesPage::updateCounts);
    connect(model, &ResourceFolderModel::parseFinished, this, &ExternalResourcesPage::updateCounts);
    updateCounts();

    connect(selectionModel, &QItemSelectionModel::selectionChanged, this, [this] { updateActions(); });
    connect(m_model, &ResourceFolderModel::rowsInserted, this, [this] { updateActions(); });
    connect(m_model, &ResourceFolderModel::rowsRemoved, this, [this] { updateActions(); });
    connect(m_model, &ResourceFolderModel::dataChanged, this, [this] { updateActions(); });
    connect(m_model, &ResourceFolderModel::iconChanged, this, [this, selectionModel](int row) {
        const int currentRow = m_filterModel->mapToSource(selectionModel->currentIndex()).row();
        if (row == currentRow) {
            updateFrame(selectionModel->currentIndex());
        }
    });
    connect(m_model, &ResourceFolderModel::sizeHintChanged, m_ui->treeView->itemDelegate(),
            [this] { m_ui->treeView->itemDelegate()->sizeHintChanged(QModelIndex()); });

    auto* viewHeader = m_ui->treeView->header();
    viewHeader->setContextMenuPolicy(Qt::CustomContextMenu);

    connect(viewHeader, &QHeaderView::customContextMenuRequested, this, &ExternalResourcesPage::showHeaderContextMenu);

    // always use the smallest possible size to avoid wasted space
    m_ui->treeView->header()->resizeSection(0, 0);

    m_model->loadColumns(m_ui->treeView);
    connect(m_ui->treeView->header(), &QHeaderView::sectionResized, this, [this] { m_model->saveColumns(m_ui->treeView); });
    connect(m_ui->filterEdit, &QLineEdit::textChanged, this, &ExternalResourcesPage::filterTextChanged);
    updateActions();
}

ExternalResourcesPage::~ExternalResourcesPage()
{
    delete m_ui;
}

QMenu* ExternalResourcesPage::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(m_ui->actionsToolbar->toggleViewAction());
    return filteredMenu;
}

void ExternalResourcesPage::showContextMenu(const QPoint& pos)
{
    auto* menu = m_ui->actionsToolbar->createContextMenu(this, tr("Context menu"));
    menu->exec(m_ui->treeView->mapToGlobal(pos));
    delete menu;
}

void ExternalResourcesPage::showHeaderContextMenu(const QPoint& pos)
{
    auto* menu = m_model->createHeaderContextMenu(m_ui->treeView);
    menu->exec(m_ui->treeView->mapToGlobal(pos));
    menu->deleteLater();
}

void ExternalResourcesPage::openedImpl()
{
    m_model->startWatching();
}

void ExternalResourcesPage::closedImpl()
{
    m_model->stopWatching();
}

void ExternalResourcesPage::retranslate()
{
    m_ui->retranslateUi(this);
    updateCounts();
}

void ExternalResourcesPage::itemActivated(const QModelIndex& /*unused*/)
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection());
    m_model->setResourceEnabled(selection.indexes(), EnableAction::TOGGLE);
}

void ExternalResourcesPage::filterTextChanged(const QString& newContents)
{
    m_viewFilter = newContents;
    m_filterModel->setFilterRegularExpression(m_viewFilter);
    updateCounts();
}

bool ExternalResourcesPage::shouldDisplay() const
{
    return true;
}

bool ExternalResourcesPage::listFilter(QKeyEvent* keyEvent)
{
    switch (keyEvent->key()) {
        case Qt::Key_Delete:
            removeItem();
            return true;
        case Qt::Key_Plus:
            addItem();
            return true;
        default:
            break;
    }
    return QWidget::eventFilter(m_ui->treeView, keyEvent);
}

void ExternalResourcesPage::presentDialog(QDialog* dialog)
{
    if (!dialog)
        return;
    // The main window hosts sheets; the instance window keeps plain dialogs until its own pass.
    if (auto* top = window(); top && top->inherits("MainWindow")) {
        if (auto* central = top->findChild<QWidget*>(QStringLiteral("centralWidget"))) {
            SheetOverlay::present(dialog, central);
            return;
        }
    }
    dialog->open();
}

bool ExternalResourcesPage::event(QEvent* ev)
{
    // displayName() is virtual, so it is only safe to ask once the page is fully built and shown.
    if (ev->type() == QEvent::Show && m_emptyState) {
        m_emptyTitle = tr("No %1 yet").arg(displayName().toLower());
        if (auto* title = m_emptyState->findChild<QLabel*>("emptyStateTitle"))
            title->setText(m_emptyTitle);
    }
    if (ev->type() == QEvent::StyleChange) {
        // NOTE: style can change minimum size
        m_ui->treeView->header()->resizeSection(0, 0);
    }
    return true;
}

bool ExternalResourcesPage::eventFilter(QObject* obj, QEvent* ev)
{
    if (ev->type() != QEvent::KeyPress) {
        return QWidget::eventFilter(obj, ev);
    }

    auto* keyEvent = static_cast<QKeyEvent*>(ev);
    if (obj == m_ui->treeView) {
        return listFilter(keyEvent);
    }

    return QWidget::eventFilter(obj, ev);
}

void ExternalResourcesPage::addItem()
{
    auto list = GuiUtil::browseForFiles(
        helpPage(), tr("Select %1", "Select whatever type of files the page contains. Example: 'Loader Mods'").arg(displayName()),
        m_fileSelectionFilter.arg(displayName()), APPLICATION->settings()->get("CentralModsDir").toString(), this->parentWidget());

    if (!list.isEmpty()) {
        for (const auto& filename : list) {
            m_model->installResource(filename);
        }
    }
}

void ExternalResourcesPage::removeItem()
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection());

    int count = 0;
    bool folder = false;
    for (auto& i : selection.indexes()) {
        if (i.column() == 0) {
            count++;

            // if a folder is selected, show the confirmation dialog
            if (m_model->at(i.row()).fileinfo().isDir()) {
                folder = true;
            }
        }
    }

    QString text;
    bool multiple = count > 1;

    if (multiple) {
        text = tr("You are about to remove %n items.\n"
                  "These items will be sent to your %1 if possible - if not they will be permanently gone!\n\n"
                  "Are you sure?",
                  "", count)
                   .arg(GuiUtil::trashName());
    } else if (folder) {
        text = tr("You are about to remove the folder \"%1\".\n"
                  "This folder will be sent to your %2 if possible - if not it will be permanently gone!\n\n"
                  "Are you sure?")
                   .arg(m_model->at(selection.indexes().at(0).row()).fileinfo().fileName())
                   .arg(GuiUtil::trashName());
    }

    if (!text.isEmpty()) {
        auto response = CustomMessageBox::selectable(this, tr("Confirm Removal"), text, QMessageBox::Warning,
                                                     QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                            ->exec();

        if (response != QMessageBox::Yes) {
            return;
        }
    }

    removeItems(selection);
}

void ExternalResourcesPage::removeItems(const QItemSelection& selection)
{
    if (m_instance != nullptr && m_instance->isRunning()) {
        auto response = CustomMessageBox::selectable(this, tr("Confirm Delete"),
                                                     tr("If you remove this resource while the game is running it may crash your game.\n"
                                                        "Are you sure you want to do this?"),
                                                     QMessageBox::Warning, QMessageBox::Yes | QMessageBox::No, QMessageBox::No)
                            ->exec();

        if (response != QMessageBox::Yes) {
            return;
        }
    }
    m_model->deleteResources(selection.indexes());
}

void ExternalResourcesPage::enableItem()
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection());
    m_model->setResourceEnabled(selection.indexes(), EnableAction::ENABLE);
}

void ExternalResourcesPage::disableItem()
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection());
    m_model->setResourceEnabled(selection.indexes(), EnableAction::DISABLE);
}

void ExternalResourcesPage::viewHomepage()
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection()).indexes();
    for (auto* resource : m_model->selectedResources(selection)) {
        auto url = resource->homepage();
        if (!url.isEmpty()) {
            DesktopServices::openUrl(url);
        }
    }
}

void ExternalResourcesPage::viewConfigs()
{
    DesktopServices::openPath(m_instance->instanceConfigFolder(), true);
}

void ExternalResourcesPage::viewFolder()
{
    DesktopServices::openPath(m_model->dir().absolutePath(), true);
}

void ExternalResourcesPage::updateActions()
{
    const bool hasSelection = m_ui->treeView->selectionModel()->hasSelection();
    const QModelIndexList selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection()).indexes();
    const QList<Resource*> selectedResources = m_model->selectedResources(selection);
    const bool hasUpdatesUnlocked = hasSelection && std::ranges::any_of(selectedResources, [](Resource* resource) {
                                        return resource->metadata() && !resource->lockUpdate();
                                    });
    const bool hasUpdatesLocked = hasSelection && std::ranges::any_of(selectedResources, [](Resource* resource) {
                                      return resource->metadata() && resource->lockUpdate();
                                  });
    const bool allSelectedUpdatesLocked =
        hasSelection && std::ranges::all_of(selectedResources, [](Resource* resource) { return resource->lockUpdate(); });

    m_ui->actionUpdateItem->setEnabled(!m_model->empty() && !allSelectedUpdatesLocked);
    m_ui->actionResetItemMetadata->setEnabled(hasSelection);

    m_ui->actionChangeVersion->setEnabled(selectedResources.size() == 1 && selectedResources[0]->metadata() != nullptr);

    m_ui->actionRemoveItem->setEnabled(hasSelection);
    m_ui->actionEnableItem->setEnabled(hasSelection);
    m_ui->actionDisableItem->setEnabled(hasSelection);

    m_ui->actionViewHomepage->setEnabled(hasSelection && std::any_of(selectedResources.begin(), selectedResources.end(),
                                                                     [](Resource* resource) { return !resource->homepage().isEmpty(); }));

    m_ui->actionLockUpdates->setEnabled(hasUpdatesUnlocked);
    m_ui->actionUnlockUpdates->setEnabled(hasUpdatesLocked);
    m_ui->actionExportMetadata->setEnabled(!m_model->empty());
}

void ExternalResourcesPage::updateFrame(const QModelIndex& current)
{
    auto sourceCurrent = m_filterModel->mapToSource(current);
    int row = sourceCurrent.row();
    const Resource& resource = m_model->at(row);
    m_ui->frame->updateWithResource(resource);
}

void ExternalResourcesPage::lockUpdates()
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection());
    m_model->setUpdateLock(selection.indexes(), EnableAction::ENABLE);
    updateActions();
}

void ExternalResourcesPage::unlockUpdates()
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection());
    m_model->setUpdateLock(selection.indexes(), EnableAction::DISABLE);
    updateActions();
}

void ExternalResourcesPage::updateCounts()
{
    auto selection = m_filterModel->mapSelectionToSource(m_ui->treeView->selectionModel()->selection()).indexes();
    if (const auto selectedCount = std::count_if(selection.cbegin(), selection.cend(), [](auto v) { return v.column() == 0; });
        selectedCount > 1) {
        m_ui->counts->setText(tr("%n items selected", "", static_cast<int>(selectedCount)));
        return;
    }

    if (!m_filterModel->filterRegularExpression().pattern().isEmpty()) {
        m_ui->counts->setText(tr("%n search results", "", m_filterModel->rowCount()));
        return;
    }

    const auto resources = m_model->allResources();
    const auto enabledCount = std::ranges::count_if(resources, [](Resource* res) { return res->enabled(); });

    if (resources.count() == enabledCount) {
        m_ui->counts->setText(tr("%1 installed and enabled").arg(resources.count()));
    } else {
        m_ui->counts->setText(tr("%1 installed, %2 enabled").arg(resources.count()).arg(enabledCount));
    }
}
