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

#include "ui/widgets/WebpFallback.h"
#include "ExternalResourcesPage.h"
#include <QTreeView>
#include <QListView>
#include <QSortFilterProxyModel>
#include <QCoreApplication>
#include <QAbstractProxyModel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QMouseEvent>
#include "minecraft/mod/Mod.h"
#include "ui/widgets/GlassPane.h"
#include "ui/themes/ElysiumTokens.h"
#include "ui/MultiDecorationItemDelegate.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui_ExternalResourcesPage.h"
#include "Application.h"
#include "modplatform/ModIndex.h"
#include "modplatform/modrinth/ModrinthAPI.h"
#include "modplatform/flame/FlameAPI.h"
#include "net/ApiRequest.h"
#include "net/NetJob.h"
#include <QPixmapCache>
#include <QPointer>
#include <QCryptographicHash>
#include <unordered_map>
#include <memory>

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

namespace {
QPushButton* makeMoreButton(QWidget* parent, QWidget* bar, const QList<QAction*>& skip);
}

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
        auto* holder = new GlassPane(host, Tokens::radiusLg);
        holder->setObjectName("emptyListCard");
        auto* vl = new QVBoxLayout(holder);
        vl->setContentsMargins(24, 24, 24, 24);
        vl->setSpacing(6);
        vl->addStretch(1);
        auto* title = new QLabel(holder);
        title->setObjectName("emptyStateTitle");
        title->setAlignment(Qt::AlignCenter);
        auto* sub = new QLabel(tr("Use the buttons below to add one, or drag files in."), holder);
        sub->setObjectName("emptyStateSub");
        sub->setAlignment(Qt::AlignCenter);
        sub->setWordWrap(true);
        vl->addWidget(title);
        vl->addWidget(sub);
        // The list pane carries Download / Add file / More, but an empty page hides that pane, so the
        // hint pointed at buttons that were not on screen. The empty state offers the same actions.
        {
            auto* acts = new QHBoxLayout();
            acts->setSpacing(0);
            acts->addStretch(1);
            auto* dl = new QPushButton(m_ui->actionDownloadItem->text().remove('&'), holder);
            dl->setObjectName("quietAction");
            dl->setAutoDefault(false);
            dl->setCursor(Qt::PointingHandCursor);
            connect(dl, &QPushButton::clicked, m_ui->actionDownloadItem, &QAction::trigger);
            auto* add = new QPushButton(tr("Add file"), holder);
            add->setObjectName("quietAction");
            add->setAutoDefault(false);
            add->setCursor(Qt::PointingHandCursor);
            connect(add, &QPushButton::clicked, m_ui->actionAddItem, &QAction::trigger);
            acts->addWidget(dl);
            acts->addWidget(add);
            acts->addWidget(makeMoreButton(holder, m_ui->actionsToolbar,
                                           { m_ui->actionDownloadItem, m_ui->actionAddItem, m_ui->actionViewHomepage, m_ui->actionViewFolder,
                                             m_ui->actionRemoveItem, m_ui->actionEnableItem, m_ui->actionDisableItem, m_ui->actionChangeVersion,
                                             m_ui->actionLockUpdates }));
            acts->addStretch(1);
            vl->addSpacing(10);
            vl->addLayout(acts);
        }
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


namespace {
/// Elysium inspector list row: art tile, name, version, and a toggle. Painted from the palette so it follows light and dark.
// Platform logo fallback: installed resources whose files carry no bundled icon
// get their platform (Modrinth/CurseForge) project logo, fetched once per
// provider:projectId and cached on disk via the meta cache. Loaded logos are
// announced through watched views.
class PlatformIconCache : public QObject {
   public:
    static PlatformIconCache& instance()
    {
        static PlatformIconCache inst;
        return inst;
    }

    void watch(QListView* view)
    {
        if (!m_views.contains(view))
            m_views.append(view);
    }

    QPixmap icon(const Resource& res, const QSize& size)
    {
        const auto meta = res.metadata();
        if (!meta || meta->projectId.isNull())
            return {};
        const QString key = QString("%1:%2").arg(meta->provider == ModPlatform::ResourceProvider::MODRINTH ? "mr" : "cf",
                                                 meta->projectId.toString());
        if (QPixmap hit; QPixmapCache::find(key, &hit))
            return hit.scaled(size, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (m_pending.contains(key) || m_failed.contains(key))
            return {};
        m_pending.insert(key);
        fetchProject(key, meta->provider, meta->projectId.toString());
        return {};
    }

   private:
    void fetchProject(const QString& key, ModPlatform::ResourceProvider provider, const QString& projectId)
    {
        // shared_ptr type-erases the deleter, which is needed because ~ResourceAPI is protected.
        std::shared_ptr<ResourceAPI> api = provider == ModPlatform::ResourceProvider::MODRINTH
                                               ? std::shared_ptr<ResourceAPI>(new ModrinthAPI)
                                               : std::shared_ptr<ResourceAPI>(new FlameAPI);
        auto [job, pack] = api->getProjectTask(projectId, false, false);
        auto* jobPtr = job.get();
        m_jobs.emplace(jobPtr, std::make_pair(job, std::move(api)));
        connect(jobPtr, &Task::succeeded, this, [this, key, pack] {
            const QUrl logoUrl = pack->logoUrl;
            if (!logoUrl.isValid() || logoUrl.isEmpty()) {
                m_pending.remove(key);
                m_failed.insert(key);
                return;
            }
            auto entry = APPLICATION->metacache()->resolveEntry(
                "platform-icons", QString("logos/%1").arg(QString(QCryptographicHash::hash(logoUrl.toEncoded(), QCryptographicHash::Sha1).toHex())));
            const QString fullPath = entry->getFullPath();
            auto fetch = Net::ApiRequest::makeCached(logoUrl, entry);
            connect(fetch.get(), &Task::succeeded, this, [this, key, fullPath] {
                m_pending.remove(key);
                const QImage image = WebpFallback::load(fullPath);  // Modrinth logos are WebP
                const QPixmap px = QPixmap::fromImage(image);
                if (px.isNull()) {
                    m_failed.insert(key);
                    return;
                }
                QPixmapCache::insert(key, px);
                announce();
            });
            connect(fetch.get(), &Task::failed, this, [this, key] {
                m_pending.remove(key);
                m_failed.insert(key);
            });
            bool fresh = false;
            if (!m_iconJob) {
                m_iconJob.reset(new NetJob("PlatformIconJob", APPLICATION->network()));
                connect(m_iconJob.get(), &Task::finished, this, [this] { m_iconJob.reset(); });
                fresh = true;
            }
            m_iconJob->addNetAction(fetch);
            if (fresh)
                m_iconJob->start();
        });
        connect(jobPtr, &Task::finished, this, [this, jobPtr] { m_jobs.erase(jobPtr); });
        jobPtr->start();
    }

    void announce()
    {
        for (const auto& view : std::as_const(m_views)) {
            if (view)
                view->viewport()->update();
        }
    }

    QSet<QString> m_pending;
    QSet<QString> m_failed;
    std::unordered_map<Task*, std::pair<NetJob::Ptr, std::shared_ptr<ResourceAPI>>> m_jobs;
    NetJob::Ptr m_iconJob;
    QList<QPointer<QListView>> m_views;
};

class InspectorDelegate : public QStyledItemDelegate {
    Q_DECLARE_TR_FUNCTIONS(InspectorDelegate)
   public:
    using QStyledItemDelegate::QStyledItemDelegate;
    bool grouped = false;
    ResourceFolderModel* resModel = nullptr;
    QSortFilterProxyModel* resFilter = nullptr;
    QPixmap realIcon(const QModelIndex& idx) const
    {
        if (!resModel || !resFilter)
            return {};
        // The list may sit behind more than one proxy (the grouped list adds one), so unwind the index
        // through every proxy to the folder model instead of assuming a single filter.
        QModelIndex src = idx.siblingAtColumn(0);
        while (const auto* proxy = qobject_cast<const QAbstractProxyModel*>(src.model()))
            src = proxy->mapToSource(src);
        const int row = src.row();
        if (src.model() != resModel || row < 0 || row >= resModel->rowCount())
            return {};
        const Resource& res = resModel->at(row);
        QPixmap px = res.icon(QSize(96, 96));
        if (px.isNull()) {
            const_cast<Resource&>(res).loadIcon();  // async; the model's iconChanged repaints the list
            px = PlatformIconCache::instance().icon(res, QSize(96, 96));  // platform logo fallback
        }
        return px;
    }
    static bool isOn(const QModelIndex& i) { return i.siblingAtColumn(0).data(Qt::CheckStateRole).toInt() == Qt::Checked; }
    bool headerAbove(const QModelIndex& i) const
    {
        if (!grouped)
            return false;
        return i.row() == 0 || isOn(i.model()->index(i.row() - 1, 0)) != isOn(i);
    }
    static QRectF toggleRect(const QRect& r) { return QRectF(r.right() - 46, r.center().y() - 9, 32, 18); }
    static QColor tileColor(const QString& name)
    {
        return QColor::fromHsvF((qHash(name) % 360) / 360.0, 0.38, 0.62);
    }
    QSize sizeHint(const QStyleOptionViewItem&, const QModelIndex& i) const override { return QSize(0, 52 + (headerAbove(i) ? 34 : 0)); }
    void paint(QPainter* p, const QStyleOptionViewItem& opt, const QModelIndex& idx) const override
    {
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const QPalette& pal = opt.palette;
        QColor fg = pal.color(QPalette::Text);
        QRect r = opt.rect.adjusted(2, 2, -2, -2);
        if (headerAbove(idx)) {
            QFont hf = opt.font;
            hf.setPixelSize(13);
            hf.setWeight(QFont::DemiBold);
            p->setFont(hf);
            p->setPen(fg);
            int n = 0;
            const bool on0 = isOn(idx);
            for (int k = idx.row(); k < idx.model()->rowCount() && isOn(idx.model()->index(k, 0)) == on0; ++k)
                ++n;
            p->drawText(QRect(r.left() + 6, r.top() + 2, r.width(), 26), Qt::AlignLeft | Qt::AlignVCenter, (on0 ? tr("On") : tr("Off")) + QStringLiteral("   ") + QString::number(n));
            r.setTop(r.top() + 34);
        }
        const bool on = idx.siblingAtColumn(0).data(Qt::CheckStateRole).toInt() == Qt::Checked;
        if (opt.state & QStyle::State_Selected) {
            QColor c = fg;
            c.setAlpha(34);
            p->setPen(Qt::NoPen);
            p->setBrush(c);
            p->drawRoundedRect(r, 12, 12);
        } else if (opt.state & QStyle::State_MouseOver) {
            QColor c = fg;
            c.setAlpha(14);
            p->setPen(Qt::NoPen);
            p->setBrush(c);
            p->drawRoundedRect(r, 12, 12);
        }
        p->setOpacity(on ? 1.0 : 0.55);
        const QString name = idx.siblingAtColumn(1).data().toString();
        const QRectF tile(r.left() + 8, r.center().y() - 16, 32, 32);
        QLinearGradient g(tile.topLeft(), tile.bottomRight());
        QColor a = tileColor(name);
        g.setColorAt(0, a.lighter(120));
        g.setColorAt(1, a.darker(140));
        p->setPen(Qt::NoPen);
        QFont f = opt.font;
        const QPixmap real = realIcon(idx);
        if (!real.isNull()) {
            QPainterPath clip;
            clip.addRoundedRect(tile, 9, 9);
            p->save();
            p->setClipPath(clip);
            p->setRenderHint(QPainter::SmoothPixmapTransform);
            p->drawPixmap(tile.toRect(), real);
            p->restore();
            p->setBrush(Qt::NoBrush);
            p->setPen(QPen(QColor(255, 255, 255, 40), 1));
            p->drawRoundedRect(tile.adjusted(0.5, 0.5, -0.5, -0.5), 9, 9);
            p->setPen(Qt::NoPen);
        } else {
            p->setBrush(g);
            p->drawRoundedRect(tile, 10, 10);
            f.setPixelSize(13);
            f.setWeight(QFont::DemiBold);
            p->setFont(f);
            p->setPen(QColor(255, 255, 255, 235));
            p->drawText(tile, Qt::AlignCenter, name.left(1).toUpper());
        }
        f.setPixelSize(13);
        f.setWeight(QFont::DemiBold);
        const int tx = int(tile.right()) + 12;
        const int tw = r.right() - 56 - tx;
        p->setPen(fg);
        f.setPixelSize(13);
        p->setFont(f);
        const QString verTxt = idx.siblingAtColumn(2).data().toString();
        const bool noVer = verTxt.isEmpty() || verTxt == QStringLiteral("Unknown") || verTxt == tr("Unknown");
        p->drawText(QRect(tx, noVer ? r.center().y() - 9 : r.top() + 7, tw, 18), Qt::AlignLeft | Qt::AlignVCenter, QFontMetrics(f).elidedText(name, Qt::ElideRight, tw));
        f.setWeight(QFont::Normal);
        f.setPixelSize(11);
        f.setFamily("monospace");
        p->setFont(f);
        QColor dim = fg;
        dim.setAlpha(150);
        p->setPen(dim);
        {
            QString ver = idx.siblingAtColumn(2).data().toString();
            if (ver == QStringLiteral("Unknown") || ver == tr("Unknown"))
                ver.clear();
            if (!ver.isEmpty())
                p->drawText(QRect(tx, r.top() + 26, tw, 16), Qt::AlignLeft | Qt::AlignVCenter, ver);
        }
        // toggle
        const QRectF t = toggleRect(r);
        QColor track = on ? pal.color(QPalette::Text) : fg;
        track.setAlpha(on ? 225 : 50);
        p->setOpacity(1.0);
        p->setPen(Qt::NoPen);
        p->setBrush(track);
        p->drawRoundedRect(t, 9, 9);
        p->setBrush(on ? pal.color(QPalette::Base) : QColor(255, 255, 255, 235));
        p->drawEllipse(QPointF(on ? t.right() - 9 : t.left() + 9, t.center().y()), 7, 7);
        p->restore();
    }
    bool editorEvent(QEvent* ev, QAbstractItemModel* model, const QStyleOptionViewItem& opt, const QModelIndex& idx) override
    {
        if (ev->type() == QEvent::MouseButtonRelease) {
            auto* me = static_cast<QMouseEvent*>(ev);
            if (me->button() == Qt::LeftButton && toggleRect(opt.rect.adjusted(2, headerAbove(idx) ? 36 : 2, -2, -2)).adjusted(-6, -6, 6, 6).contains(me->position())) {
                model->setData(idx.siblingAtColumn(0), Qt::Unchecked, Qt::CheckStateRole);
                return true;
            }
        }
        return QStyledItemDelegate::editorEvent(ev, model, opt, idx);
    }
};
}  // namespace

namespace {
/// "More" button: every toolbar action not already shown in the page, in a menu. The toolbar itself is hidden.
QPushButton* makeMoreButton(QWidget* parent, QWidget* bar, const QList<QAction*>& skip)
{
    auto* b = new QPushButton(QObject::tr("More"), parent);
    b->setObjectName("quietAction");
    b->setAutoDefault(false);
    b->setCursor(Qt::PointingHandCursor);
    QObject::connect(b, &QPushButton::clicked, b, [b, bar, skip] {
        QMenu menu(b);
        for (QAction* a : bar->actions()) {
            if (skip.contains(a) || a->text().isEmpty() || a->isSeparator())
                continue;
            menu.addAction(a);
        }
        menu.exec(b->mapToGlobal(QPoint(0, b->height())));
    });
    return b;
}
}  // namespace

void ExternalResourcesPage::useInspectorLayout()
{
    QWidget* host = m_ui->treeView->parentWidget();
    auto* grid = qobject_cast<QGridLayout*>(host->layout());
    if (!grid)
        return;
    m_ui->treeView->hide();
    m_ui->frame->hide();
    m_ui->frame->setFixedSize(0, 0);  // the inspector pane replaces the old info strip
    if (m_emptyState)
        m_emptyState->setProperty("elysiumInspector", true);

    auto* wrap = new QWidget(host);
    auto* hl = new QHBoxLayout(wrap);
    hl->setContentsMargins(0, 0, 0, 0);
    hl->setSpacing(14);

    auto* listPane = new GlassPane(wrap, Tokens::radiusLg);
    listPane->setObjectName("inspectorList");
    listPane->setFixedWidth(330);
    auto* ll = new QVBoxLayout(listPane);
    ll->setContentsMargins(8, 8, 8, 8);
    m_ui->actionsToolbar->hide();
    {
        auto* top = new QHBoxLayout();
        top->setSpacing(0);
        auto* dlb = new QPushButton(m_ui->actionDownloadItem->text().remove('&'), listPane);
        dlb->setObjectName("quietAction");
        dlb->setAutoDefault(false);
        dlb->setCursor(Qt::PointingHandCursor);
        connect(dlb, &QPushButton::clicked, m_ui->actionDownloadItem, &QAction::trigger);
        auto* addb = new QPushButton(tr("Add file"), listPane);
        addb->setObjectName("quietAction");
        addb->setAutoDefault(false);
        addb->setCursor(Qt::PointingHandCursor);
        connect(addb, &QPushButton::clicked, m_ui->actionAddItem, &QAction::trigger);
        top->addWidget(dlb);
        top->addWidget(addb);
        top->addWidget(makeMoreButton(listPane, m_ui->actionsToolbar,
                                    { m_ui->actionDownloadItem, m_ui->actionAddItem, m_ui->actionViewHomepage, m_ui->actionViewFolder, m_ui->actionRemoveItem,
                                      m_ui->actionEnableItem, m_ui->actionDisableItem, m_ui->actionChangeVersion, m_ui->actionLockUpdates }));
        top->addStretch(1);
        ll->addLayout(top);
    }
    auto* list = new QListView(listPane);
    list->setObjectName("inspectorListView");
    list->setFrameShape(QFrame::NoFrame);
    list->setModel(m_filterModel);
    list->setModelColumn(1);
    list->setSelectionModel(m_ui->treeView->selectionModel());
    list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    {
        auto* d = new InspectorDelegate(list);
        d->resModel = m_model;
        d->resFilter = m_filterModel;
        list->setItemDelegate(d);
        PlatformIconCache::instance().watch(list);
        connect(m_model, &ResourceFolderModel::iconChanged, list, [list] { list->viewport()->update(); });
    }
    list->setMouseTracking(true);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setContextMenuPolicy(Qt::CustomContextMenu);
    list->setAttribute(Qt::WA_TranslucentBackground);
    list->viewport()->setAutoFillBackground(false);
    list->setStyleSheet("QListView{background:transparent;border:none;}");
    connect(list, &QWidget::customContextMenuRequested, this, [this, list](const QPoint& pos) {
        auto* menu = m_ui->actionsToolbar->createContextMenu(this, tr("Context menu"));
        menu->exec(list->mapToGlobal(pos));
    });
    connect(list, &QAbstractItemView::activated, this, &ExternalResourcesPage::itemActivated);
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
    sub->setWordWrap(true);
    auto* facts = new QLabel(detail);
    facts->setObjectName("monoLabel");
    facts->setWordWrap(true);
    facts->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto* blurb = new QLabel(detail);
    blurb->setWordWrap(true);
    blurb->setObjectName("pageSub");
    dl->addWidget(title);
    dl->addSpacing(6);
    dl->addWidget(sub);
    dl->addSpacing(18);
    dl->addWidget(facts);
    dl->addSpacing(16);
    dl->addWidget(blurb);
    dl->addStretch(1);
    auto* btns = new QHBoxLayout();
    btns->setSpacing(0);
    auto mk = [&](const QString& text, QAction* act, bool primary) {
        auto* b = new QPushButton(text, detail);
        b->setObjectName("quietAction");
        b->setAutoDefault(false);
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, act, &QAction::trigger);
        connect(act, &QAction::changed, b, [b, act] { b->setEnabled(act->isEnabled()); });
        b->setEnabled(act->isEnabled());
        btns->addWidget(b);
        return b;
    };
    auto* toggle = new QPushButton(tr("Turn off"), detail);
    toggle->setObjectName("quietAction");
    toggle->setAutoDefault(false);
    toggle->setCursor(Qt::PointingHandCursor);
    connect(toggle, &QPushButton::clicked, this, [this] {
        const auto sel = m_ui->treeView->selectionModel()->selectedRows();
        for (const auto& i : sel)
            m_filterModel->setData(i.siblingAtColumn(0), Qt::Unchecked, Qt::CheckStateRole);
    });
    btns->addWidget(toggle);
    mk(tr("Website"), m_ui->actionViewHomepage, false);
    mk(tr("Show in folder"), m_ui->actionViewFolder, false);
    btns->addStretch(1);
    mk(tr("Remove"), m_ui->actionRemoveItem, false);
    dl->addLayout(btns);
    {
        auto* second = new QHBoxLayout();
        second->setSpacing(0);
        btns = second;
        dl->addSpacing(8);
        mk(tr("Change version"), m_ui->actionChangeVersion, false);
        mk(tr("Lock updates"), m_ui->actionLockUpdates, false);
        btns->addStretch(1);
        dl->addLayout(second);
    }
    hl->addWidget(detail, 1);

    grid->addWidget(wrap, 2, 1, 1, 2);
    {
        // "N installed" and Search sit together in one soft card above the list.
        auto* bar = new GlassPane(host, Tokens::radiusLg);
        auto* bl = new QHBoxLayout(bar);
        bl->setContentsMargins(16, 8, 10, 8);
        bl->setSpacing(12);
        m_ui->counts->setMinimumWidth(0);
        bl->addWidget(m_ui->counts);
        bl->addStretch(1);
        m_ui->filterEdit->setMinimumWidth(240);
        bl->addWidget(m_ui->filterEdit);
        grid->addWidget(bar, 1, 1, 1, 2);
    }

    auto refresh = [this, title, sub, facts, blurb, toggle, wrap] {
        const QModelIndex cur = m_ui->treeView->selectionModel()->currentIndex();
        if (!cur.isValid()) {
            title->setText(tr("Nothing selected"));
            sub->setText(tr("Pick one from the list to see its details."));
            facts->clear();
            blurb->clear();
            toggle->setEnabled(false);
            return;
        }
        const int row = m_filterModel->mapToSource(cur).row();
        const Resource& res = m_model->at(row);
        title->setText(res.name());
        QStringList bits;
        const QString unk = QObject::tr("Unknown");
        if (!res.version().isEmpty() && res.version() != unk && res.version() != QStringLiteral("Unknown"))
            bits << res.version();
        if (!res.provider().isEmpty() && res.provider() != unk && res.provider() != QStringLiteral("Unknown"))
            bits << res.provider();
        sub->setText(bits.join(QStringLiteral(" \u00b7 ")));
        facts->setText(tr("FILE  %1\nSIZE  %2\nADDED %3").arg(res.fileinfo().fileName(), res.sizeStr(), res.dateTimeChanged().toString("d MMM yyyy")));
        blurb->setText(res.homepage().isEmpty() ? QString() : res.homepage());
        if (auto* mod = dynamic_cast<const Mod*>(&res)) {
            const QStringList au = mod->authors();
            if (!mod->description().isEmpty())
                blurb->setText(mod->description() + (au.isEmpty() ? QString() : tr("\n\nBy %1").arg(au.join(", "))));
        }
        toggle->setEnabled(true);
        toggle->setText(res.enabled() ? tr("Turn off") : tr("Turn on"));
    };
    connect(m_ui->treeView->selectionModel(), &QItemSelectionModel::currentChanged, this, [refresh] { refresh(); });
    connect(m_model, &ResourceFolderModel::dataChanged, this, [refresh] { refresh(); });
    refresh();
    // open on the first item so the pane is never empty while there is something to show
    auto pickFirst = [this, list] {
        if (m_filterModel->rowCount() > 0 && !m_ui->treeView->selectionModel()->currentIndex().isValid())
            list->setCurrentIndex(m_filterModel->index(0, 1));
    };
    connect(m_filterModel, &QAbstractItemModel::rowsInserted, this, [pickFirst] { pickFirst(); });
    connect(m_filterModel, &QAbstractItemModel::modelReset, this, [pickFirst] { pickFirst(); });
    connect(m_filterModel, &QAbstractItemModel::layoutChanged, this, [pickFirst] { pickFirst(); });
    QTimer::singleShot(50, this, pickFirst);

    // the empty state replaces the whole inspector when there is nothing to list
    if (m_emptyState) {
        auto sync = [this, wrap] { wrap->setVisible(m_filterModel->rowCount() > 0); m_ui->treeView->hide(); };
        connect(m_filterModel, &QAbstractItemModel::rowsInserted, this, [sync] { sync(); });
        connect(m_filterModel, &QAbstractItemModel::rowsRemoved, this, [sync] { sync(); });
        connect(m_filterModel, &QAbstractItemModel::modelReset, this, [sync] { sync(); });
        connect(m_filterModel, &QAbstractItemModel::layoutChanged, this, [sync] { sync(); });
        QTimer::singleShot(10, this, sync);
    }
}

namespace {
/// Orders rows On first, then Off, each by name, so the delegate can draw group headers.
class GroupProxy : public QSortFilterProxyModel {
   public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    bool lessThan(const QModelIndex& a, const QModelIndex& b) const override
    {
        const bool ea = a.siblingAtColumn(0).data(Qt::CheckStateRole).toInt() == Qt::Checked;
        const bool eb = b.siblingAtColumn(0).data(Qt::CheckStateRole).toInt() == Qt::Checked;
        if (ea != eb)
            return ea;
        return a.siblingAtColumn(1).data().toString().compare(b.siblingAtColumn(1).data().toString(), Qt::CaseInsensitive) < 0;
    }
};
}  // namespace

void ExternalResourcesPage::useGroupsLayout()
{
    QWidget* host = m_ui->treeView->parentWidget();
    auto* grid = qobject_cast<QGridLayout*>(host->layout());
    if (!grid)
        return;
    m_ui->treeView->hide();
    m_ui->frame->hide();
    m_ui->frame->setFixedSize(0, 0);

    auto* wrap = new QWidget(host);
    auto* hl = new QHBoxLayout(wrap);
    hl->setContentsMargins(0, 0, 0, 0);
    hl->setSpacing(14);

    auto* listPane = new GlassPane(wrap, Tokens::radiusLg);
    listPane->setObjectName("inspectorList");
    auto* ll = new QVBoxLayout(listPane);
    ll->setContentsMargins(10, 8, 10, 8);
    auto* list = new QListView(listPane);
    list->setFrameShape(QFrame::NoFrame);
    auto* groups = new GroupProxy(list);
    groups->setSourceModel(m_filterModel);
    groups->setDynamicSortFilter(true);
    groups->sort(0);
    list->setModel(groups);
    list->setModelColumn(1);
    list->setSelectionMode(QAbstractItemView::ExtendedSelection);
    auto* del = new InspectorDelegate(list);
    del->resModel = m_model;
    del->resFilter = m_filterModel;
    connect(m_model, &ResourceFolderModel::iconChanged, list, [list] { list->viewport()->update(); });
    del->grouped = true;
    list->setItemDelegate(del);
    PlatformIconCache::instance().watch(list);
    list->setMouseTracking(true);
    list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    list->setContextMenuPolicy(Qt::CustomContextMenu);
    list->viewport()->setAutoFillBackground(false);
    list->setStyleSheet("QListView{background:transparent;border:none;}");
    // keep the page's own selection model in step so Remove / Enable / Disable act on what is picked here
    connect(list->selectionModel(), &QItemSelectionModel::selectionChanged, this, [this, list, groups] {
        auto* sm = m_ui->treeView->selectionModel();
        sm->clearSelection();
        for (const auto& i : list->selectionModel()->selectedRows(1)) {
            const QModelIndex src = groups->mapToSource(i);
            sm->select(src, QItemSelectionModel::Select | QItemSelectionModel::Rows);
        }
        sm->setCurrentIndex(groups->mapToSource(list->selectionModel()->currentIndex()), QItemSelectionModel::NoUpdate);
    });
    connect(list, &QWidget::customContextMenuRequested, this, [this, list](const QPoint& pos) {
        auto* menu = m_ui->actionsToolbar->createContextMenu(this, tr("Context menu"));
        menu->exec(list->mapToGlobal(pos));
    });
    ll->addWidget(list);
    hl->addWidget(listPane, 1);

    auto* card = new GlassPane(wrap, Tokens::radiusLg);
    card->setObjectName("inspectorDetail");
    card->setFixedWidth(250);
    auto* cl = new QVBoxLayout(card);
    cl->setContentsMargins(18, 18, 18, 18);
    cl->setSpacing(8);
    auto* big = new QLabel(card);
    big->setObjectName("heroName");
    auto* line = new QLabel(card);
    line->setObjectName("pageSub");
    line->setWordWrap(true);
    cl->addWidget(big);
    cl->addWidget(line);
    cl->addSpacing(10);
    cl->addStretch(1);  // the actions sit at the bottom right, like the Mods and Shaders panes
    auto* row1 = new QHBoxLayout();
    auto* row2 = new QHBoxLayout();
    row1->setSpacing(0);
    row2->setSpacing(0);
    row1->addStretch(1);
    row2->addStretch(1);
    auto mk = [&](QHBoxLayout* row, const QString& text, QAction* act) {
        auto* b = new QPushButton(text, card);
        b->setObjectName("quietAction");
        b->setAutoDefault(false);
        b->setCursor(Qt::PointingHandCursor);
        connect(b, &QPushButton::clicked, act, &QAction::trigger);
        connect(act, &QAction::changed, b, [b, act] { b->setEnabled(act->isEnabled()); });
        b->setEnabled(act->isEnabled());
        row->addWidget(b);
    };
    mk(row1, tr("Browse more"), m_ui->actionDownloadItem);
    mk(row1, tr("Add file"), m_ui->actionAddItem);
    mk(row2, tr("Open folder"), m_ui->actionViewFolder);
    row2->addWidget(makeMoreButton(card, m_ui->actionsToolbar, { m_ui->actionDownloadItem, m_ui->actionAddItem, m_ui->actionViewFolder }));
    cl->addLayout(row1);
    cl->addSpacing(8);
    cl->addLayout(row2);
    m_ui->actionsToolbar->hide();
    hl->addWidget(card);
    grid->addWidget(wrap, 2, 1, 1, 2);
    {
        // "N installed" and Search sit together in one soft card above the list.
        auto* bar = new GlassPane(host, Tokens::radiusLg);
        auto* bl = new QHBoxLayout(bar);
        bl->setContentsMargins(16, 8, 10, 8);
        bl->setSpacing(12);
        m_ui->counts->setMinimumWidth(0);
        bl->addWidget(m_ui->counts);
        bl->addStretch(1);
        m_ui->filterEdit->setMinimumWidth(240);
        bl->addWidget(m_ui->filterEdit);
        grid->addWidget(bar, 1, 1, 1, 2);
    }

    auto summary = [this, big, line] {
        int on = 0;
        const int n = m_model->rowCount();
        for (int i = 0; i < n; ++i)
            if (m_model->at(i).enabled())
                ++on;
        big->setText(tr("%1 of %2 on").arg(on).arg(n));
        line->setText(n == 0 ? tr("Nothing here yet.") : tr("Tap a switch to turn a pack on or off."));
    };
    connect(m_model, &ResourceFolderModel::dataChanged, this, [summary] { summary(); });
    connect(m_model, &ResourceFolderModel::rowsInserted, this, [summary] { summary(); });
    connect(m_model, &ResourceFolderModel::rowsRemoved, this, [summary] { summary(); });
    summary();

    auto sync = [this, wrap] { wrap->setVisible(m_filterModel->rowCount() > 0); m_ui->treeView->hide(); };
    connect(m_filterModel, &QAbstractItemModel::rowsInserted, this, [sync] { sync(); });
    connect(m_filterModel, &QAbstractItemModel::rowsRemoved, this, [sync] { sync(); });
    connect(m_filterModel, &QAbstractItemModel::modelReset, this, [sync] { sync(); });
    connect(m_filterModel, &QAbstractItemModel::layoutChanged, this, [sync] { sync(); });
    QTimer::singleShot(10, this, sync);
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
