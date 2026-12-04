// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (C) 2022 TheKodeToad <TheKodeToad@proton.me>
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

#include "ui/widgets/WebpFallback.h"
#include "WorldListPage.h"
#include "AssertHelpers.h"
#include "Commandline.h"
#include "minecraft/WorldList.h"
#include "settings/SettingsObject.h"
#include "tasks/ConcurrentTask.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/ProgressDialog.h"
#include "ui_WorldListPage.h"

#include <ui/widgets/PageContainer.h>
#include <QClipboard>
#include <QCursor>
#include <QDialogButtonBox>
#include <QEvent>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMenu>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QTreeView>
#include <QListView>
#include <QScrollBar>
#include <QTimer>
#include <QDateTime>
#include <QLocale>
#include <QPainter>
#include <QPainterPath>
#include <QStyledItemDelegate>
#include <QFileInfo>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "ui/widgets/GlassPane.h"
#include "ui/themes/ElysiumTokens.h"

#include <Qt>
#include <algorithm>
#include <memory>

#include "FileSystem.h"

#include "DesktopServices.h"
#include "Json.h"
#include "ui/GuiUtil.h"
#include "ui/MultiDecorationItemDelegate.h"

#include "Application.h"
#include "DataPackPage.h"
#include "settings/Setting.h"

namespace {
class WorldListProxyModel : public QSortFilterProxyModel {
    Q_OBJECT

   public:
    explicit WorldListProxyModel(QObject* parent) : QSortFilterProxyModel(parent) {}

    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override
    {
        QModelIndex sourceIndex = mapToSource(index);

        if (index.column() == 0 && role == Qt::DecorationRole) {
            QList<MultiDecorationItemDelegate::Icon> icons;

            auto* worlds = qobject_cast<WorldList*>(sourceModel());
            auto iconFile = worlds->data(sourceIndex, WorldList::IconFileRole).toString();
            // NOTE: Minecraft uses the same placeholder for servers AND worlds
            const auto icon = !iconFile.isNull() ? QIcon(QPixmap::fromImage(WebpFallback::load(iconFile))) : QIcon::fromTheme("unknown_server");
            icons.append({
                .icon = icon,
                .size = { 64, 64 },
            });

            if (worlds->data(sourceIndex, WorldList::LinkedRole).toBool()) {
                icons.append({
                    .icon = QIcon::fromTheme("status-linked"),
                    .size = { 16, 16 },
                });
            }

            QVariant result;
            result.setValue(icons);
            return result;
        }

        return sourceIndex.data(role);
    }
};
}  // namespace

namespace {
class WorldRowDelegate : public QStyledItemDelegate {
   public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex&) const override { return QSize(0, 60); }
    void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setRenderHint(QPainter::SmoothPixmapTransform);
        const QColor fg = opt.palette.color(QPalette::Text);
        QRect r = opt.rect.adjusted(2, 2, -2, -2);
        if (opt.state & (QStyle::State_Selected | QStyle::State_MouseOver)) {
            QColor c = fg;
            c.setAlpha(opt.state & QStyle::State_Selected ? 34 : 14);
            p->setPen(Qt::NoPen);
            p->setBrush(c);
            p->drawRoundedRect(r, 12, 12);
        }
        QString name = idx.data(Qt::DisplayRole).toString();
        const QString folder = QFileInfo(idx.data(WorldList::FolderRole).toString()).fileName();
        if (name.isEmpty())
            name = folder;
        const QRectF tile(r.left() + 8, r.center().y() - 20, 40, 40);
        QPixmap px(idx.data(WorldList::IconFileRole).toString());
        if (!px.isNull()) {
            QPainterPath clip;
            clip.addRoundedRect(tile, 10, 10);
            p->save();
            p->setClipPath(clip);
            p->drawPixmap(tile.toRect(), px);
            p->restore();
        } else {
            QLinearGradient g(tile.topLeft(), tile.bottomRight());
            QColor a = QColor::fromHsvF((qHash(name) % 360) / 360.0, 0.38, 0.62);
            g.setColorAt(0, a.lighter(120));
            g.setColorAt(1, a.darker(140));
            p->setPen(Qt::NoPen);
            p->setBrush(g);
            p->drawRoundedRect(tile, 10, 10);
            QFont f = opt.font;
            f.setPixelSize(15);
            f.setWeight(QFont::DemiBold);
            p->setFont(f);
            p->setPen(QColor(255, 255, 255, 235));
            p->drawText(tile, Qt::AlignCenter, name.left(1).toUpper());
        }
        const int tx = int(tile.right()) + 12;
        const int tw = r.right() - 10 - tx;
        QFont f = opt.font;
        f.setPixelSize(13);
        f.setWeight(QFont::DemiBold);
        p->setFont(f);
        p->setPen(fg);
        p->drawText(QRect(tx, r.top() + 9, tw, 18), Qt::AlignLeft | Qt::AlignVCenter, QFontMetrics(f).elidedText(name, Qt::ElideRight, tw));
        f.setWeight(QFont::Normal);
        f.setPixelSize(11);
        p->setFont(f);
        QColor dim = fg;
        dim.setAlpha(150);
        p->setPen(dim);
        p->drawText(QRect(tx, r.top() + 29, tw, 16), Qt::AlignLeft | Qt::AlignVCenter,
                    idx.siblingAtColumn(1).data().toString());
        p->restore();
    }
};
}  // namespace

WorldListPage::WorldListPage(MinecraftInstance* inst, WorldList* worlds, QWidget* parent)
    : QMainWindow(parent), m_inst(inst), m_ui(new Ui::WorldListPage), m_worlds(worlds), m_worldToolsMenu(new QMenu(this))
{
    m_ui->setupUi(this);

    m_ui->toolBar->insertSpacer(m_ui->actionRefresh);

    auto* proxy = new WorldListProxyModel(this);
    proxy->setSortCaseSensitivity(Qt::CaseInsensitive);
    proxy->setSourceModel(m_worlds);
    proxy->setSortRole(Qt::UserRole);
    m_ui->worldTreeView->setSortingEnabled(true);
    m_ui->worldTreeView->setModel(proxy);
    m_ui->worldTreeView->installEventFilter(this);
    m_ui->worldTreeView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_ui->worldTreeView->setIconSize(QSize(64, 64));
    m_ui->worldTreeView->setItemDelegate(new MultiDecorationItemDelegate(this));
    connect(m_ui->worldTreeView, &QTreeView::customContextMenuRequested, this, &WorldListPage::ShowContextMenu);
    connect(m_ui->worldTreeView, &QAbstractItemView::activated, this, [this] {
        if (m_ui->actionJoin->isEnabled()) {
            on_actionJoin_triggered();
        }
    });

    auto* head = m_ui->worldTreeView->header();
    head->setSectionResizeMode(0, QHeaderView::Stretch);
    head->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    head->setSectionResizeMode(4, QHeaderView::ResizeToContents);

    connect(m_ui->worldTreeView->selectionModel(), &QItemSelectionModel::selectionChanged, this, &WorldListPage::worldChanged);
    connect(proxy, &QAbstractItemModel::rowsRemoved, this, &WorldListPage::worldChanged);
    connect(proxy, &QAbstractItemModel::modelReset, this, &WorldListPage::worldChanged);

    m_ui->actionWorldTools->setMenu(m_worldToolsMenu);
    connect(m_ui->actionWorldTools, &QAction::triggered, this, [this] {
        if (getSelectedWorld().isValid() && !m_worldToolsMenu->isEmpty()) {
            m_worldToolsMenu->popup(QCursor::pos());
        }
    });
    connect(APPLICATION->settings()->getSetting("WorldTools").get(), &Setting::SettingChanged, this, [this] { populateWorldToolsMenu(); });

    worldChanged();
    useInspectorLayout();
}

void WorldListPage::useInspectorLayout()
{
    QWidget* host = m_ui->worldTreeView->parentWidget();
    auto* proxy = m_ui->worldTreeView->model();
    m_ui->worldTreeView->hide();
    m_ui->toolBar->hide();

    auto* wrap = new QWidget(host);
    auto* hl = new QHBoxLayout(wrap);
    hl->setContentsMargins(0, 0, 0, 0);
    hl->setSpacing(14);

    auto* listPane = new GlassPane(wrap, Tokens::radiusLg);
    listPane->setObjectName("inspectorList");
    listPane->setFixedWidth(330);
    auto* ll = new QVBoxLayout(listPane);
    ll->setContentsMargins(8, 8, 8, 8);
    {
        auto* top = new QHBoxLayout();
        top->setSpacing(0);
        auto* addb = new QPushButton(tr("Add world"), listPane);
        addb->setObjectName("quietAction");
        addb->setAutoDefault(false);
        addb->setCursor(Qt::PointingHandCursor);
        connect(addb, &QPushButton::clicked, m_ui->actionAdd, &QAction::trigger);
        auto* more = new QPushButton(tr("More"), listPane);
        more->setObjectName("quietAction");
        more->setAutoDefault(false);
        more->setCursor(Qt::PointingHandCursor);
        connect(more, &QPushButton::clicked, this, [this, more] {
            QMenu menu(more);
            menu.addAction(m_ui->actionRefresh);
            menu.addAction(m_ui->actionView_Folder);
            menu.exec(more->mapToGlobal(QPoint(0, more->height())));
        });
        top->addWidget(addb);
        top->addStretch(1);
        top->addWidget(more);
        ll->addLayout(top);
    }
    auto* list = new QListView(listPane);
    list->setObjectName("inspectorListView");
    list->setFrameShape(QFrame::NoFrame);
    list->setModel(proxy);
    list->setModelColumn(0);
    list->setItemDelegate(new WorldRowDelegate(list));
    list->setSpacing(2);
    list->setSelectionModel(m_ui->worldTreeView->selectionModel());
    list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setContextMenuPolicy(Qt::CustomContextMenu);
    list->setAttribute(Qt::WA_TranslucentBackground);
    list->viewport()->setAutoFillBackground(false);
    list->setStyleSheet("QListView{background:transparent;border:none;} QListView::item{padding:8px;border-radius:10px;} "
                        "QListView::item:hover{background:rgba(255,255,255,0.07);} QListView::item:selected{background:rgba(255,255,255,0.16);}");
    connect(list, &QWidget::customContextMenuRequested, this, [this, list](const QPoint& pos) {
        auto* menu = m_ui->toolBar->createContextMenu(this, tr("Context menu"));
        menu->exec(list->mapToGlobal(pos));
    });
    connect(list, &QAbstractItemView::activated, this, [this] {
        if (m_ui->actionJoin->isEnabled())
            on_actionJoin_triggered();
    });
    // An empty list says so, in the same quiet voice as the other empty states, instead of leaving a blank pane.
    {
        auto* empty = new QLabel(tr("No worlds yet.\nWorlds you create in the game appear here."), list->viewport());
        empty->setObjectName("emptyStateSub");
        empty->setAlignment(Qt::AlignCenter);
        empty->setWordWrap(true);
        empty->setAttribute(Qt::WA_TransparentForMouseEvents);
        auto* vl = new QVBoxLayout(list->viewport());
        vl->setContentsMargins(12, 0, 12, 0);
        vl->addWidget(empty);
        auto sync = [empty, proxy] { empty->setVisible(proxy->rowCount() == 0); };
        connect(proxy, &QAbstractItemModel::rowsInserted, empty, sync);
        connect(proxy, &QAbstractItemModel::rowsRemoved, empty, sync);
        connect(proxy, &QAbstractItemModel::modelReset, empty, sync);
        connect(proxy, &QAbstractItemModel::layoutChanged, empty, sync);
        sync();
    }
    ll->addWidget(list);
    hl->addWidget(listPane);

    auto* detail = new GlassPane(wrap, Tokens::radiusLg);
    detail->setObjectName("inspectorDetail");
    auto* dl = new QVBoxLayout(detail);
    dl->setContentsMargins(28, 26, 28, 24);
    dl->setSpacing(0);
    auto* title = new QLabel(detail);
    title->setObjectName("heroName");
    title->setWordWrap(true);
    auto* sub = new QLabel(detail);
    sub->setObjectName("pageSub");
    auto* facts = new QLabel(detail);
    facts->setObjectName("monoLabel");
    facts->setWordWrap(true);
    facts->setTextInteractionFlags(Qt::TextSelectableByMouse);
    dl->addWidget(title);
    dl->addSpacing(6);
    dl->addWidget(sub);
    dl->addSpacing(18);
    dl->addWidget(facts);
    dl->addStretch(1);
    auto mkRow = [&](const QList<QPair<QString, QAction*>>& items, int stretchAt) {
        auto* row = new QHBoxLayout();
        row->setSpacing(8);
        int i = 0;
        for (const auto& it : items) {
            if (i == stretchAt)
                row->addStretch(1);
            auto* b = new QPushButton(it.first, detail);
            b->setAutoDefault(false);
            b->setCursor(Qt::PointingHandCursor);
            // A detail pane's actions are a quiet text row, the same as an action column: Play in the
            // sidebar header is the only filled control on an instance page.
            b->setObjectName("quietAction");
            QAction* act = it.second;
            connect(b, &QPushButton::clicked, act, &QAction::trigger);
            connect(act, &QAction::changed, b, [b, act] { b->setEnabled(act->isEnabled()); });
            b->setEnabled(act->isEnabled());
            row->addWidget(b);
            ++i;
        }
        // Right-align the row: the actions cluster to the trailing edge, so both rows end level and
        // the gaps inside each row stay even.
        if (stretchAt < 0)
            row->insertStretch(0);
        dl->addLayout(row);
    };
    // Two balanced rows rather than one sparse row and one crowded one: what you do with a world,
    // then what you do to its files, with the destructive actions last on the bottom row.
    mkRow({ { tr("Play"), m_ui->actionJoin }, { tr("Rename"), m_ui->actionRename }, { tr("Copy"), m_ui->actionCopy },
            { tr("Data packs"), m_ui->actionData_Packs }, { tr("Tools"), m_ui->actionWorldTools } },
          -1);
    dl->addSpacing(8);
    // Same even gap on both rows: a stretch on one row only read as accidental. Delete stays last,
    // at the end of the second row, where a destructive action belongs.
    mkRow({ { tr("Copy seed"), m_ui->actionCopy_Seed }, { tr("Reset icon"), m_ui->actionReset_Icon }, { tr("Delete"), m_ui->actionRemove } },
          -1);
    hl->addWidget(detail, 1);

    if (auto* gl = qobject_cast<QHBoxLayout*>(host->layout())) {
        gl->addWidget(wrap, 1);
    }

    auto refresh = [this, title, sub, facts, proxy] {
        const auto rows = m_ui->worldTreeView->selectionModel()->selectedRows();
        const QModelIndex cur = rows.isEmpty() ? QModelIndex() : rows.first();
        if (!cur.isValid()) {
            title->setText(tr("Nothing selected"));
            sub->setText(tr("Pick a world to see its details."));
            facts->clear();
            return;
        }
        auto col = [&](int c) { return proxy->index(cur.row(), c, cur.parent()).data(Qt::DisplayRole).toString(); };
        QString nm = col(0);
        if (nm.isEmpty())
            nm = QFileInfo(proxy->index(cur.row(), 0, cur.parent()).data(WorldList::FolderRole).toString()).fileName();
        title->setText(nm);
        const QModelIndex c0 = proxy->index(cur.row(), 0, cur.parent());
        QStringList bits;
        const QString mode = col(1);
        if (!mode.isEmpty() && mode != tr("Undefined") && mode != QStringLiteral("Undefined"))
            bits << mode;
        const QDateTime lp = c0.data(WorldList::LastPlayedRole).toDateTime();
        if (lp.isValid() && lp.toMSecsSinceEpoch() > 0)
            bits << tr("last played %1").arg(QLocale().toString(lp, QLocale::ShortFormat));
        sub->setText(bits.join(QStringLiteral("  ·  ")));
        sub->setVisible(!bits.isEmpty());
        QStringList fl;
        const qlonglong bytes = c0.data(WorldList::SizeRole).toLongLong();
        if (bytes > 0)
            fl << tr("Size  %1").arg(col(3));
        const QVariant seedv = c0.data(WorldList::SeedRole);
        if (seedv.toLongLong() != 0)
            fl << tr("Seed  %1").arg(seedv.toLongLong());
        facts->setText(fl.join(QLatin1Char('\n')));
        facts->setVisible(!fl.isEmpty());
    };
    connect(m_ui->worldTreeView->selectionModel(), &QItemSelectionModel::selectionChanged, this, refresh);
    connect(m_ui->worldTreeView->selectionModel(), &QItemSelectionModel::currentChanged, this, refresh);
    connect(proxy, &QAbstractItemModel::modelReset, this, refresh);
    connect(proxy, &QAbstractItemModel::dataChanged, this, refresh);
    connect(proxy, &QAbstractItemModel::rowsInserted, this, refresh);
    connect(proxy, &QAbstractItemModel::layoutChanged, this, refresh);
    refresh();
    auto selectFirst = [this, proxy] {
        auto* sm = m_ui->worldTreeView->selectionModel();
        if (!sm->hasSelection() && proxy->rowCount() > 0)
            sm->setCurrentIndex(proxy->index(0, 0), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
    };
    connect(proxy, &QAbstractItemModel::modelReset, this, selectFirst);
    connect(proxy, &QAbstractItemModel::rowsInserted, this, selectFirst);
    QTimer::singleShot(0, this, selectFirst);
}

void WorldListPage::openedImpl()
{
    m_worlds->startWatching();

    if ((m_inst == nullptr) || !m_inst->traits().contains("feature:is_quick_play_singleplayer")) {
        m_ui->toolBar->removeAction(m_ui->actionJoin);
    }

    populateWorldToolsMenu();
}

void WorldListPage::closedImpl()
{
    m_worlds->stopWatching();
}

WorldListPage::~WorldListPage()
{
    delete m_ui;
}

void WorldListPage::ShowContextMenu(const QPoint& pos)
{
    auto* menu = m_ui->toolBar->createContextMenu(this, tr("Context menu"));
    menu->exec(m_ui->worldTreeView->mapToGlobal(pos));
    delete menu;
}
QMenu* WorldListPage::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(m_ui->toolBar->toggleViewAction());
    return filteredMenu;
}

bool WorldListPage::shouldDisplay() const
{
    return true;
}

void WorldListPage::retranslate()
{
    m_ui->retranslateUi(this);
}

bool WorldListPage::worldListFilter(QKeyEvent* ev)
{
    if (ev->key() == Qt::Key_Delete) {
        on_actionRemove_triggered();
        return true;
    }
    return QWidget::eventFilter(m_ui->worldTreeView, ev);
}

bool WorldListPage::eventFilter(QObject* obj, QEvent* ev)
{
    if (ev->type() != QEvent::KeyPress) {
        return QWidget::eventFilter(obj, ev);
    }
    auto* keyEvent = static_cast<QKeyEvent*>(ev);
    if (obj == m_ui->worldTreeView) {
        return worldListFilter(keyEvent);
    }
    return QWidget::eventFilter(obj, ev);
}

void WorldListPage::on_actionRemove_triggered()
{
    const auto selected = getSelectedWorlds();
    if (selected.isEmpty()) {
        return;
    }

    QString text;
    if (selected.size() == 1) {
        const auto& world = m_worlds->allWorlds().at(selected.first().row());
        text = tr("You are about to delete \"%1\".\n"
                  "The world may be gone forever (A LONG TIME).\n\n"
                  "Are you sure?")
                   .arg(world.name());
    } else {
        text =
            tr("You are about to delete %n world(s).\n"
               "These worlds may be gone forever (A LONG TIME).\n\n"
               "Are you sure?",
               nullptr, static_cast<int>(selected.size()));
    }

    auto result = CustomMessageBox::selectable(this, tr("Confirm Deletion"), text, QMessageBox::Warning, QMessageBox::Yes | QMessageBox::No,
                                               QMessageBox::No)
                      ->exec();

    if (result != QMessageBox::Yes) {
        return;
    }

    auto task = std::make_unique<ConcurrentTask>(tr("Deleting worlds"));
    for (const auto& index : selected) {
        if (auto deleteTask = m_worlds->createDeleteWorldTask(index.row())) {
            task->addTask(Task::Ptr(deleteTask.release()));
        }
    }

    m_worlds->stopWatching();

    ProgressDialog dialog(this);
    dialog.execWithTask(std::move(task));

    m_worlds->startWatching();
}

void WorldListPage::on_actionView_Folder_triggered()
{
    DesktopServices::openPath(m_worlds->dir().absolutePath(), true);
}

void WorldListPage::on_actionData_Packs_triggered()
{
    QModelIndex index = getSelectedWorld();

    if (!index.isValid()) {
        return;
    }

    if (!worldSafetyNagQuestion(tr("Manage Data Packs"))) {
        return;
    }

    const QString fullPath = m_worlds->data(index, WorldList::FolderRole).toString();
    const QString folder = FS::PathCombine(fullPath, "datapacks");

    auto* dialog = new QDialog(this);
    dialog->setWindowTitle(tr("Data packs for %1").arg(m_worlds->data(index, WorldList::NameRole).toString()));
    dialog->setWindowModality(Qt::WindowModal);

    dialog->resize(static_cast<int>(std::max(0.5 * window()->width(), 400.0)),
                   static_cast<int>(std::max(0.75 * window()->height(), 400.0)));
    dialog->restoreGeometry(QByteArray::fromBase64(APPLICATION->settings()->get("DataPackDownloadGeometry").toByteArray()));

    GenericPageProvider provider(dialog->windowTitle());

    bool isIndexed = !APPLICATION->settings()->get("ModMetadataDisabled").toBool();
    m_datapackModel = std::make_unique<DataPackFolderModel>(folder, m_inst, isIndexed, true);

    provider.addPageCreator([this] { return new DataPackPage(m_inst, m_datapackModel.get(), this); });

    auto* layout = new QVBoxLayout(dialog);

    auto* focusStealer = new QPushButton(dialog);
    layout->addWidget(focusStealer);
    focusStealer->setDefault(true);
    focusStealer->hide();

    auto* pageContainer = new PageContainer(&provider, {}, dialog);
    pageContainer->hidePageList();
    layout->addWidget(pageContainer);

    auto* buttonBox = new QDialogButtonBox(QDialogButtonBox::Close | QDialogButtonBox::Help);
    connect(buttonBox, &QDialogButtonBox::rejected, dialog, &QDialog::reject);
    connect(buttonBox, &QDialogButtonBox::helpRequested, pageContainer, &PageContainer::help);
    layout->addWidget(buttonBox);

    dialog->setLayout(layout);

    dialog->setAttribute(Qt::WA_DeleteOnClose);

    connect(dialog, &QDialog::finished, this,
            [dialog] { APPLICATION->settings()->set("DataPackDownloadGeometry", dialog->saveGeometry().toBase64()); });

    dialog->open();
}

void WorldListPage::on_actionReset_Icon_triggered()
{
    for (const auto& index : getSelectedWorlds()) {
        m_worlds->resetIcon(index.row());
    }
    worldChanged();
}

QModelIndex WorldListPage::getSelectedWorld()
{
    const auto selected = getSelectedWorlds();
    return selected.size() == 1 ? selected.first() : QModelIndex();
}

QModelIndexList WorldListPage::getSelectedWorlds()
{
    auto* proxy = dynamic_cast<QSortFilterProxyModel*>(m_ui->worldTreeView->model());
    QModelIndexList result;
    for (const auto& index : m_ui->worldTreeView->selectionModel()->selectedRows()) {
        result.append(proxy->mapToSource(index));
    }
    return result;
}

void WorldListPage::on_actionCopy_Seed_triggered()
{
    QModelIndex index = getSelectedWorld();

    if (!index.isValid()) {
        return;
    }
    int64_t seed = m_worlds->data(index, WorldList::SeedRole).toLongLong();
    APPLICATION->clipboard()->setText(QString::number(seed));
}

void WorldListPage::populateWorldToolsMenu()
{
    m_worldToolsMenu->clear();
    const QVariantMap tools = Json::toMap(APPLICATION->settings()->get("WorldTools").toString());

    if (tools.isEmpty()) {
        auto* noToolsAction = m_worldToolsMenu->addAction(tr("No Tools Added"));
        noToolsAction->setEnabled(false);
        m_worldToolsMenu->addSeparator();
        auto* settingsAction = m_worldToolsMenu->addAction(tr("Open Settings"));
        connect(settingsAction, &QAction::triggered, this, [] { APPLICATION->ShowGlobalSettings(nullptr, "external-tools"); });
    } else {
        for (auto it = tools.constBegin(); it != tools.constEnd(); ++it) {
            if (ASSERT_NEVER(it.key().isEmpty())) {
                continue;
            }
            auto* action = m_worldToolsMenu->addAction(it.key());
            connect(action, &QAction::triggered, this,
                    [this, name = it.key(), command = it.value().toString()] { launchWorldTool(name, command); });
        }
    }

    m_ui->actionWorldTools->setEnabled(getSelectedWorld().isValid());
}

void WorldListPage::launchWorldTool(const QString& name, const QString& command)
{
    const QModelIndex index = getSelectedWorld();
    if (!index.isValid()) {
        return;
    }

    if (!worldSafetyNagQuestion(name)) {
        return;
    }

    const auto folderPath = m_worlds->data(index, WorldList::FolderRole).toString();
    QProcessEnvironment vars;
    vars.insert("WORLD_PATH", folderPath);

    auto args = Commandline::process(command, vars);
    if (args.isEmpty()) {
        QMessageBox::warning(this->parentWidget(), tr("Invalid command"), tr("The tool command is empty."));
        return;
    }

    const auto program = args.takeFirst();
    auto* process = new QProcess(this);
    process->setWorkingDirectory(folderPath);
    process->start(program, args);
    if (!process->waitForStarted()) {
        QMessageBox::warning(this->parentWidget(), tr("Tool failed to start!"),
                             tr("The tool could not be started.\nError: %1").arg(process->errorString()));
        process->deleteLater();
    }
}

void WorldListPage::worldChanged()
{
    QModelIndex index = getSelectedWorld();
    bool enable = index.isValid();
    m_ui->actionCopy_Seed->setEnabled(enable);
    m_ui->actionRemove->setEnabled(m_ui->worldTreeView->selectionModel()->hasSelection());
    m_ui->actionCopy->setEnabled(enable);
    m_ui->actionRename->setEnabled(enable);
    m_ui->actionData_Packs->setEnabled(enable);
    m_ui->actionWorldTools->setEnabled(enable);
    const auto selected = getSelectedWorlds();
    const bool anyHasIcon = std::ranges::any_of(selected, [](const auto& world) { return !world.data(WorldList::IconFileRole).isNull(); });
    m_ui->actionReset_Icon->setEnabled(anyHasIcon);

    auto supportsJoin = (m_inst != nullptr) && m_inst->traits().contains("feature:is_quick_play_singleplayer");
    m_ui->actionJoin->setEnabled(enable && supportsJoin);

    if (!supportsJoin) {
        m_ui->toolBar->removeAction(m_ui->actionJoin);
    }
}

void WorldListPage::on_actionAdd_triggered()
{
    auto list = GuiUtil::browseForFiles(displayName(), tr("Select a Minecraft world zip"), tr("Minecraft World Zip File") + " (*.zip)",
                                        QString(), this->parentWidget());
    if (list.empty()) {
        return;
    }

    m_worlds->stopWatching();
    for (const auto& filename : list) {
        auto task = m_worlds->createInstallWorldTask(QFileInfo(filename));
        if (!task) {
            continue;
        }
        ProgressDialog dialog(this);
        dialog.execWithTask(std::move(task));
    }
    m_worlds->startWatching();
}

bool WorldListPage::isWorldSafe(QModelIndex /*unused*/)
{
    return !m_inst->isRunning();
}

bool WorldListPage::worldSafetyNagQuestion(const QString& actionType)
{
    if (!isWorldSafe(getSelectedWorld())) {
        auto result = QMessageBox::question(
            this, actionType, tr("Changing a world while Minecraft is running is potentially unsafe.\nDo you wish to proceed?"));
        if (result == QMessageBox::No) {
            return false;
        }
    }
    return true;
}

void WorldListPage::on_actionCopy_triggered()
{
    QModelIndex index = getSelectedWorld();
    if (!index.isValid()) {
        return;
    }

    if (!worldSafetyNagQuestion(tr("Copy World"))) {
        return;
    }

    const auto world = m_worlds->allWorlds().at(index.row());

    bool ok = false;
    QString name =
        QInputDialog::getText(this, tr("World name"), tr("Enter a new name for the copy."), QLineEdit::Normal, world.name(), &ok);

    if (!ok || name.isEmpty()) {
        return;
    }

    auto task = m_worlds->createCopyWorldTask(index.row(), name);
    if (!task) {
        return;
    }

    m_worlds->stopWatching();

    ProgressDialog dialog(this);
    dialog.execWithTask(std::move(task));

    m_worlds->startWatching();
}

void WorldListPage::on_actionRename_triggered()
{
    QModelIndex index = getSelectedWorld();
    if (!index.isValid()) {
        return;
    }

    if (!worldSafetyNagQuestion(tr("Rename World"))) {
        return;
    }

    auto worldVariant = m_worlds->data(index, WorldList::ObjectRole);
    auto* world = static_cast<World*>(worldVariant.value<void*>());

    bool ok = false;
    QString name = QInputDialog::getText(this, tr("World name"), tr("Enter a new world name."), QLineEdit::Normal, world->name(), &ok);

    if (ok && name.length() > 0) {
        world->rename(name);
    }
}

void WorldListPage::on_actionRefresh_triggered()
{
    m_worlds->update();
}

void WorldListPage::on_actionJoin_triggered()
{
    QModelIndex index = getSelectedWorld();
    if (!index.isValid()) {
        return;
    }
    auto worldVariant = m_worlds->data(index, WorldList::ObjectRole);
    auto* world = static_cast<World*>(worldVariant.value<void*>());
    APPLICATION->launch(m_inst, LaunchMode::Normal, std::make_shared<MinecraftTarget>(MinecraftTarget::parse(world->folderName(), true)));
}

#include "WorldListPage.moc"
