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

#include "ui/themes/ElysiumTheme.h"
#include "ui/widgets/Sidebar.h"
#include "Application.h"
#include "BuildConfig.h"
#include "FileSystem.h"

#include "MainWindow.h"
#include <QTimer>
#include <QGraphicsOpacityEffect>
#include <QVariantAnimation>
#include "ui/GuiUtil.h"
#include "ui_MainWindow.h"

#include <QDir>
#include <QFileInfo>
#include <QUrl>
#include <QUrlQuery>
#include <QVariant>

#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QButtonGroup>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QListWidget>
#include <QComboBox>
#include <QKeyEvent>
#include <QLabel>
#include <QMainWindow>
#include <QMenu>
#include <functional>
#include <QFontDatabase>
#include <QGraphicsDropShadowEffect>
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressDialog>
#include <QShortcut>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>
#include <QUrl>
#include "ui/pages/modplatform/ImportPage.h"
#include "ui/pages/instance/ModFolderPage.h"
#include "ui/pages/instance/ResourcePackPage.h"
#include "ui/pages/instance/ShaderPackPage.h"
#include "ui/pages/instance/WorldListPage.h"
#include <QStatusBar>
#include <QTextEdit>
#include <QToolBar>
#include <QStorageInfo>
#include <QDateTime>
#include <QToolButton>
#include <QWidget>
#include <QWidgetAction>
#include <memory>

#include <BaseInstance.h>
#include <BuildConfig.h>
#include <DesktopServices.h>
#include <InstanceList.h>
#include <MMCZip.h>
#include <icons/IconList.h>
#include <java/JavaInstallList.h>
#include <java/JavaUtils.h>
#include <launch/LaunchTask.h>
#include <minecraft/MinecraftInstance.h>
#include <minecraft/auth/AccountList.h>
#include <net/ApiRequest.h>
#include <net/NetJob.h>
#include <news/NewsChecker.h>
#include <tools/BaseProfiler.h>
#include <updater/ExternalUpdater.h>
#include "InstanceWindow.h"
#include <QFrame>
#include <QEventLoop>
#include <QElapsedTimer>
#include <QPainter>
#include <QPainterPath>
#include "ui/pages/DownloadsPage.h"
#include "ui/widgets/AnimatedHero.h"
#include <QLineEdit>
#include <QPushButton>
#include "ui/ActivityTracker.h"
#include <QStackedWidget>
#include "ui/widgets/PageTransition.h"

#include <QVBoxLayout>
#include <QDialog>
#include "ui/widgets/AppearanceWidget.h"
#include "ui/widgets/ToastStack.h"
#include "ui/widgets/ConfirmDialog.h"
#include "ui/dialogs/CommandBar.h"
#include "ui/widgets/CoverArt.h"
#include "ui/widgets/GlassPane.h"
#include <QShortcut>

#include "ui/dialogs/AboutDialog.h"
#include "ui/dialogs/CopyInstanceDialog.h"
#include "ui/dialogs/CreateShortcutDialog.h"
#include "ui/dialogs/SyncModpackDialog.h"
#include "ui/widgets/SheetOverlay.h"
#include "ui/dialogs/TemplatesDialog.h"
#include "ui/themes/ElysiumTokens.h"
#include "ui/themes/ElysiumTheme.h"
#include "settings/Setting.h"
#include "ui/dialogs/CrashAnalysisDialog.h"
#include "ui/dialogs/StorageDialog.h"
#include "ui/dialogs/HealthDialog.h"
#include "ui/dialogs/CompareDialog.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/pagedialog/PageDialog.h"
#include "sync/ModpackSync.h"
#include "ui/dialogs/CustomMessageBox.h"
#include "ui/dialogs/ExportInstanceDialog.h"
#include "ui/dialogs/ExportPackDialog.h"
#include "ui/dialogs/IconPickerDialog.h"
#include "ui/dialogs/ImportResourceDialog.h"
#include "ui/dialogs/NewInstanceDialog.h"
#include "ui/dialogs/NewsDialog.h"
#include "ui/dialogs/ProgressDialog.h"
#include "ui/dialogs/skins/SkinManageDialog.h"
#include "ui/instanceview/InstanceDelegate.h"
#include "ui/instanceview/InstanceProxyModel.h"
#include "ui/instanceview/InstanceView.h"
#include "ui/themes/ITheme.h"
#include "ui/themes/ThemeManager.h"
#include "ui/widgets/EditableLabel.h"

#include "minecraft/PackProfile.h"
#include "minecraft/VersionFile.h"
#include "minecraft/WorldList.h"
#include "minecraft/mod/ModFolderModel.h"
#include "minecraft/mod/ResourcePackFolderModel.h"
#include "minecraft/mod/ShaderPackFolderModel.h"
#include "minecraft/mod/TexturePackFolderModel.h"
#include "minecraft/mod/tasks/LocalResourceParse.h"

#include "modplatform/ModIndex.h"
#include "modplatform/flame/FlameAPI.h"
#include "modplatform/flame/FlameModIndex.h"
#include "modplatform/modrinth/ModrinthAPI.h"

#include "KonamiCode.h"

#include "InstanceCopyTask.h"
#include "InstanceDirUpdate.h"

#include "Json.h"

#include "MMCTime.h"

namespace {
QString profileInUseFilter(const QString& profile, bool used)
{
    if (used) {
        return QObject::tr("%1 (in use)").arg(profile);
    } else {
        return profile;
    }
}
}  // namespace

/* Elysium: the command chip carries a keyboard hint at its trailing edge. On a narrow window the
 * hint and the placeholder collide, so the hint is dropped before the label has to fight it. */
/* Elysium: a thin outline magnifier, drawn so the collapsed search button needs no asset. */
static QIcon elysiumSearchGlyph(const QColor& ink, int px = 18)
{
    QPixmap pm(px * 2, px * 2);
    pm.setDevicePixelRatio(2.0);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QPen pen(ink, 2.2);
    pen.setCapStyle(Qt::RoundCap);
    p.setPen(pen);
    const qreal s = px;
    p.drawEllipse(QRectF(s * 0.16, s * 0.16, s * 0.52, s * 0.52));
    p.drawLine(QPointF(s * 0.62, s * 0.62), QPointF(s * 0.86, s * 0.86));
    p.end();
    return QIcon(pm);
}

/* Elysium: a straight slim bar on the Home hero while the selected instance is busy. No wave, no percent. */
class HeroActivityBar : public QWidget {
   public:
    explicit HeroActivityBar(QWidget* parent) : QWidget(parent)
    {
        setFixedHeight(34);  // 12 px of clear air under the bar, above the buttons
        setMaximumWidth(360);
        hide();
        connect(&ActivityTracker::instance(), &ActivityTracker::changed, this, [this] { sync(); });
        if (qEnvironmentVariableIsSet("ELYSIUM_DEMO_ACTIVITY") && ActivityTracker::instance().entries().isEmpty())
            ActivityTracker::instance().injectDemo();
    }
    void setInstance(const QString& id)
    {
        m_id = id;
        sync();
    }
   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        p.setPen(QColor(255, 255, 255, 215));
        QFont f = font();
        f.setPixelSize(11);
        p.setFont(f);
        p.drawText(QRect(0, 0, width(), 13), Qt::AlignLeft | Qt::AlignVCenter, m_text);
        const QRectF bar(0, height() - 16, width(), 4);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 55));
        p.drawRoundedRect(bar, 2, 2);
        p.setBrush(QColor(255, 255, 255, 235));
        const double v = m_v < 0 ? 0.25 : m_v;
        p.drawRoundedRect(QRectF(0, bar.top(), qMax(4.0, width() * v), 4), 2, 2);
    }
   private:
    void sync()
    {
        const double prog = ActivityTracker::instance().progressFor(m_id);
        if (m_id.isEmpty() || prog < -1.5) {
            hide();
            return;
        }
        m_v = prog;
        m_text = tr("Installing");
        for (const auto& e : ActivityTracker::instance().entries())
            if (e.state == ActivityTracker::State::Running && e.instanceId == m_id && !e.status.isEmpty())
                m_text = e.status;
        show();
        update();
    }
    QString m_id, m_text;
    double m_v = -1;
};
static HeroActivityBar* g_heroBar = nullptr;

/* Elysium: the recent rows are buttons, so they have no activated() of their own. A double click
 * has to reach the same handler the instance grid uses. */
class ElysiumDoubleClickRow : public QPushButton {
   public:
    using QPushButton::QPushButton;
    std::function<void()> onDoubleClick;
    void mouseDoubleClickEvent(QMouseEvent* event) override
    {
        if (onDoubleClick)
            onDoubleClick();
        QPushButton::mouseDoubleClickEvent(event);
    }
};

/* Elysium: hosts the instance content pages (mods, resource packs, shader packs, worlds) inside the main
 * window instead of opening a separate instance window. Pages are built on first use and thrown away
 * when the selected instance changes. */
class ContentHost : public QWidget {
   public:
    explicit ContentHost(QWidget* parent) : QWidget(parent)
    {
        setObjectName("contentHost");
        // The host scrolls vertically when the window is shorter than the header plus the page:
        // nothing may clip off the top edge at small sizes. The header scrolls away with the page,
        // the way a scrolled window's title does.
        auto* self = new QVBoxLayout(this);
        self->setContentsMargins(0, 0, 0, 0);
        self->setSpacing(0);
        auto* scroll = new QScrollArea(this);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidgetResizable(true);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        scroll->setFocusPolicy(Qt::NoFocus);
        scroll->setStyleSheet("QScrollArea{background:transparent;border:none;} QScrollArea > QWidget > QWidget{background:transparent;}");
        scroll->viewport()->setAutoFillBackground(false);
        auto* body = new QWidget();
        auto* outer = new QVBoxLayout(body);
        outer->setContentsMargins(18, 6, 18, 18);
        outer->setSpacing(10);

        auto* head = new QHBoxLayout();
        head->setSpacing(12);
        auto* titles = new QVBoxLayout();
        titles->setSpacing(2);
        m_kicker = new QLabel(tr("INSTANCE CONTENT"), body);
        m_kicker->setObjectName("monoAccent");
        m_title = new QLabel(body);
        m_title->setObjectName("homeTitle");
        m_sub = new QLabel(body);
        m_sub->setObjectName("pageSub");  // a quiet grey line, not a letter-spaced mono label
        titles->addWidget(m_kicker);
        titles->addWidget(m_title);
        titles->addWidget(m_sub);
        head->addLayout(titles);
        head->addStretch(1);
        m_edit = new QPushButton(tr("Edit instance"), body);
        m_edit->setObjectName("pillAction");
        m_edit->setAutoDefault(false);
        m_edit->setCursor(Qt::PointingHandCursor);
        head->addWidget(m_edit, 0, Qt::AlignBottom);
        outer->addLayout(head);

        m_stack = new QStackedWidget(body);
        outer->addWidget(m_stack, 1);
        scroll->setWidget(body);
        self->addWidget(scroll);
    }

    QPushButton* editButton() const { return m_edit; }

    void showPage(MinecraftInstance* inst, const QString& kind)
    {
        if (!inst && kind != "downloads")
            return;
        if (m_instance != inst) {
            clearPages();
            m_instance = inst;
        }
        QWidget* page = m_pages.value(kind);
        if (!page) {
            page = createPage(kind);
            if (!page)
                return;
            m_pages.insert(kind, page);
            m_stack->addWidget(page);
        }
        if (m_opened && m_opened != page)
            if (auto* bp = dynamic_cast<BasePage*>(rawOf(m_opened)))
                bp->closed();
        PageFx::animateStackSwitch(m_stack, page);
        if (auto* bp = dynamic_cast<BasePage*>(rawOf(page))) {
            if (m_opened != page)
                bp->opened();
            m_title->setText(bp->displayName());
        } else if (kind == "downloads") {
            m_title->setText(tr("Downloads"));
        }
        m_opened = page;
        m_kicker->setText(kind == "downloads" ? tr("LIBRARY") : tr("INSTANCE CONTENT"));
        m_sub->setText(kind == "downloads" || !inst ? tr("Files the launcher fetched") : inst->name());
        m_edit->setVisible(kind != "downloads");
    }

   private:
    /// The page itself, unwrapped: the stack holds a frosted card around it.
    QWidget* rawOf(QWidget* w) const { return m_raw.value(w, w); }

    QWidget* createPage(const QString& kind)
    {
        auto* inst = m_instance;
        QWidget* raw = nullptr;
        if (kind == "downloads") {
            raw = new DownloadsPage();
            auto* card = new GlassPane(nullptr, Tokens::radiusLg);
            card->setObjectName("pageCard");
            auto* lay = new QVBoxLayout(card);
            lay->setContentsMargins(14, 12, 14, 14);
            lay->addWidget(raw);
            m_raw.insert(card, raw);
            return card;
        }
        if (!inst)
            return nullptr;
        if (kind == "mods") {
            auto* page = new ModFolderPage(inst, inst->loaderModList());
            page->setFilter("%1 (*.zip *.jar *.litemod *.nilmod)");
            raw = page;
        } else if (kind == "resourcepacks") {
            raw = new ResourcePackPage(inst, inst->resourcePackList());
        } else if (kind == "shaders") {
            raw = new ShaderPackPage(inst, inst->shaderPackList());
        } else if (kind == "worlds") {
            raw = new WorldListPage(inst, inst->worldList());
        }
        if (!raw)
            return nullptr;
        // the page floats on its own frosted card, like every other surface in the window
        auto* card = new GlassPane(nullptr, Tokens::radiusLg);
        card->setObjectName("pageCard");
        card->setProperty("flat", true);  // the inspector panes are the surfaces; no outer frame around them
        auto* lay = new QVBoxLayout(card);
        lay->setContentsMargins(14, 12, 14, 14);
        lay->setSpacing(0);
        lay->addWidget(raw);
        m_raw.insert(card, raw);
        return card;
    }

    void clearPages()
    {
        if (m_opened)
            if (auto* bp = dynamic_cast<BasePage*>(rawOf(m_opened)))
                bp->closed();
        m_opened = nullptr;
        for (auto* page : m_pages) {
            m_stack->removeWidget(page);
            page->deleteLater();
        }
        m_pages.clear();
        m_raw.clear();
        m_instance = nullptr;
    }

    QLabel* m_kicker = nullptr;
    QLabel* m_title = nullptr;
    QLabel* m_sub = nullptr;
    QPushButton* m_edit = nullptr;
    QStackedWidget* m_stack = nullptr;
    MinecraftInstance* m_instance = nullptr;
    QWidget* m_opened = nullptr;
    QMap<QString, QWidget*> m_pages;
    QMap<QWidget*, QWidget*> m_raw;  // card -> the page widget inside it
};


MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent), ui(new Ui::MainWindow)
{
    // Elysium: bundled OFL fonts (see resources/fonts/README.md)
    Q_INIT_RESOURCE(fonts);
    for (const QString& f : QDir(":/fonts").entryList({ "*.ttf" }))
        QFontDatabase::addApplicationFont(":/fonts/" + f);

    ui->setupUi(this);

    // Translucent window: the desktop compositor (for example Hyprland) blurs what shows through.
    // The attribute has to be set before the native window exists; toggling later re-creates it.
    setAttribute(Qt::WA_TranslucentBackground, ElysiumTheme::translucent());
    connect(APPLICATION->settings()->getSetting("WindowTranslucent").get(), &Setting::SettingChanged, this, [this] {
        const bool want = ElysiumTheme::translucent();
        if (testAttribute(Qt::WA_TranslucentBackground) == want)
            return;
        const bool wasVisible = isVisible();
        if (wasVisible)
            hide();
        setAttribute(Qt::WA_TranslucentBackground, want);
        APPLICATION->themeManager()->applyCurrentlySelectedTheme();
        if (wasVisible)
            show();
    });

    setWindowIcon(APPLICATION->logo());
    setWindowTitle(APPLICATION->applicationDisplayName());
#ifndef QT_NO_ACCESSIBILITY
    setAccessibleName(BuildConfig.LAUNCHER_DISPLAYNAME);
#endif

    // instance toolbar stuff
    {
        connect(ui->instanceToolBar, &QToolBar::orientationChanged, this, &MainWindow::updateInstanceToolBarOrientation);

        // FIXME: why doesn't this work when done in the UI file?
        ui->instanceToolBar->setMinimumWidth(200);

        // if you try to add a widget to a toolbar in a .ui file
        // qt designer will delete it when you save the file >:(
        // HACK: the toolbar interferes with the sizing for some reason
        auto* infoWidget = new QWidget(this);
        auto* infoLayout = new QVBoxLayout(infoWidget);
        infoLayout->setContentsMargins(2, 0, 2, 10);
        infoLayout->setSpacing(10);

        m_changeIconButton = new QToolButton(infoWidget);
        m_changeIconButton->setObjectName(QStringLiteral("changeIconButton"));
        m_changeIconButton->setIconSize({ ui->instanceToolBar->minimumWidth(), 120 });
        m_changeIconButton->setAutoRaise(true);
        updateInstanceToolIcon("default");
        m_changeIconButton->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        connect(m_changeIconButton, &QToolButton::clicked, this, &MainWindow::on_actionChangeInstIcon_triggered);
        infoLayout->addWidget(m_changeIconButton);

        m_nameLabel = new EditableLabel(infoWidget);
        m_nameLabel->setObjectName(QStringLiteral("nameLabel"));
        m_nameLabel->setText(tr("No Instance Selected"));
        connect(m_nameLabel, &EditableLabel::textChanged, this, [this](const QString& newName) {
            if (m_selectedInstance == nullptr) {
                return;
            }
            auto* instances = APPLICATION->instances();
            const auto oldName = m_selectedInstance->name();
            const bool ok = instances->setData(instances->index(instances->getInstIndex(m_selectedInstance)), newName, Qt::EditRole);
            if (!ok) {
                m_nameLabel->setText(m_selectedInstance->name());
                return;
            }

            handleInstanceRename(oldName, m_selectedInstance->name());
            m_nameLabel->setText(m_selectedInstance->name());
        });

        infoLayout->addWidget(m_nameLabel);

        m_instanceInfoWidget = ui->instanceToolBar->insertWidgetBefore(ui->actionLaunchInstance, infoWidget);
        Q_ASSERT(m_instanceInfoWidget != nullptr);

        m_instanceToolBarTopSeparator = ui->instanceToolBar->insertSeparator(ui->actionLaunchInstance);
    }

    // set the menu for the folders help, accounts, and export tool buttons
    {
        auto foldersMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionFoldersButton));
        ui->actionFoldersButton->setMenu(ui->foldersMenu);
        foldersMenuButton->setPopupMode(QToolButton::InstantPopup);

        helpMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionHelpButton));
        ui->actionHelpButton->setMenu(new QMenu(this));
        ui->actionHelpButton->menu()->addActions(ui->helpMenu->actions());
        ui->actionHelpButton->menu()->removeAction(ui->actionCheckUpdate);
        helpMenuButton->setPopupMode(QToolButton::InstantPopup);
        // Help lives in the sidebar/command bar now; the toolbar entry is gone.
        ui->actionHelpButton->setVisible(false);

        auto accountMenuButton = dynamic_cast<QToolButton*>(ui->mainToolBar->widgetForAction(ui->actionAccountsButton));
        accountMenuButton->setPopupMode(QToolButton::InstantPopup);

        auto exportInstanceMenu = new QMenu(this);
        exportInstanceMenu->addAction(ui->actionExportInstanceZip);
        exportInstanceMenu->addAction(ui->actionExportInstanceMrPack);
        exportInstanceMenu->addAction(ui->actionExportInstanceFlamePack);
        ui->actionExportInstance->setMenu(exportInstanceMenu);
    }

    // hide, disable and show stuff
    {
        ui->actionReportBug->setVisible(!BuildConfig.BUG_TRACKER_URL.isEmpty());
        ui->actionMATRIX->setVisible(!BuildConfig.MATRIX_URL.isEmpty());
        ui->actionDISCORD->setVisible(!BuildConfig.DISCORD_URL.isEmpty());
        ui->actionREDDIT->setVisible(!BuildConfig.SUBREDDIT_URL.isEmpty());

        ui->actionCheckUpdate->setVisible(APPLICATION->updaterEnabled());

#ifndef Q_OS_MACOS
        ui->actionAddToPATH->setVisible(false);
#endif

        // disabled until we have an instance selected
        ui->instanceToolBar->setEnabled(false);
        setInstanceActionsEnabled(false);

        // add a close button at the end of the main toolbar when running on gamescope / steam deck
        // this is only needed on gamescope because it defaults to an X11/XWayland session and
        // does not implement decorations
        if (qgetenv("XDG_CURRENT_DESKTOP") == "gamescope") {
            ui->mainToolBar->addAction(ui->actionCloseWindow);
        }

        ui->actionViewJavaFolder->setEnabled(BuildConfig.JAVA_DOWNLOADER_ENABLED);
    }

    {  // logs viewing
        connect(ui->actionViewLog, &QAction::triggered, this, [] { APPLICATION->showLogWindow(); });
    }

    // add the toolbar toggles to the view menu
    ui->viewMenu->addAction(ui->instanceToolBar->toggleViewAction());
    ui->viewMenu->addAction(ui->newsToolBar->toggleViewAction());

    updateThemeMenu();
    updateMainToolBar();
    // OSX magic.
    setUnifiedTitleAndToolBarOnMac(true);

    // Global shortcuts
    {
        // you can't set QKeySequence::StandardKey shortcuts in qt designer >:(
        ui->actionAddInstance->setShortcut(QKeySequence::New);
        ui->actionSettings->setShortcut(QKeySequence::Preferences);
        ui->actionUndoTrashInstance->setShortcut(QKeySequence::Undo);
        ui->actionDeleteInstance->setShortcuts({ QKeySequence(tr("Backspace")), QKeySequence::Delete });
        ui->actionCloseWindow->setShortcut(QKeySequence::Close);
        connect(ui->actionCloseWindow, &QAction::triggered, APPLICATION, &Application::closeCurrentWindow);

        // FIXME: This is kinda weird. and bad. We need some kind of managed shutdown.
        auto q = new QShortcut(QKeySequence::Quit, this);
        connect(q, &QShortcut::activated, APPLICATION, &Application::quit);
    }

    // Konami Code
    {
        secretEventFilter = new KonamiCode(this);
        connect(secretEventFilter, &KonamiCode::triggered, this, &MainWindow::konamiTriggered);
    }

    // Add the news label to the news toolbar.
    {
        m_newsChecker.reset(new NewsChecker(APPLICATION->network(), BuildConfig.NEWS_RSS_URL));
        newsLabel = new QToolButton();
        newsLabel->setIcon(QIcon::fromTheme("news"));
        newsLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
        newsLabel->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        newsLabel->setFocusPolicy(Qt::NoFocus);
        ui->newsToolBar->insertWidget(ui->actionMoreNews, newsLabel);

        connect(newsLabel, &QAbstractButton::clicked, this, &MainWindow::newsButtonClicked);
        connect(m_newsChecker.get(), &NewsChecker::newsLoaded, this, &MainWindow::updateNewsLabel);
        updateNewsLabel();
    }

    // Create the instance list widget
    {
        view = new InstanceView(ui->centralWidget);
        view->setFocusPolicy(Qt::StrongFocus);

        view->setSelectionMode(QAbstractItemView::SingleSelection);
        // FIXME: leaks ListViewDelegate
        auto delegate = new ListViewDelegate(this);
        view->setItemDelegate(delegate);
        view->setMouseTracking(true);
        {
            auto* cyc = new QShortcut(QKeySequence(Qt::CTRL | Qt::ALT | Qt::Key_C), this);
            connect(cyc, &QShortcut::activated, this, [this]() {
                ListViewDelegate::setCardStyle(ListViewDelegate::cardStyle() + 1);
                emit proxymodel->layoutChanged();
                view->viewport()->update();
            });
        }
        connect(delegate, &ListViewDelegate::animationTick, view->viewport(), qOverload<>(&QWidget::update));
        view->setFrameShape(QFrame::NoFrame);
        // do not show ugly blue border on the mac
        view->setAttribute(Qt::WA_MacShowFocusRect, false);
        connect(delegate, &ListViewDelegate::textChanged, this, &MainWindow::handleInstanceRename);

        view->installEventFilter(this);
        view->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(view, &QWidget::customContextMenuRequested, this, &MainWindow::showInstanceContextMenu);
        connect(view, &InstanceView::droppedURLs, this, &MainWindow::processURLs, Qt::QueuedConnection);

        proxymodel = new InstanceProxyModel(this);
        proxymodel->setSourceModel(APPLICATION->instances());
        proxymodel->sort(0);
        connect(proxymodel, &InstanceProxyModel::dataChanged, this, &MainWindow::instanceDataChanged);

        view->setModel(proxymodel);
        view->setSourceOfGroupCollapseStatus(
            [](const QString& groupName) -> bool { return APPLICATION->instances()->isGroupCollapsed(groupName); });
        connect(view, &InstanceView::groupStateChanged, APPLICATION->instances(), &InstanceList::on_GroupStateChanged);
        // Elysium library layout: header (title, search) + hero card for the selected instance + grid.
        auto* library = new AnimatedHero(ui->centralWidget);
        library->setBare(true);  // banner cards float on the window surface, same as Home
        library->setMotionEnabled(!APPLICATION->settings()->get("ReduceMotion").toBool());
        auto* lv = new QVBoxLayout(library);
        lv->setContentsMargins(32, 32, 32, 0);
        lv->setSpacing(24);
        auto* top = new QHBoxLayout();
        auto* titles = new QVBoxLayout();
        titles->setSpacing(0);
        auto* libTitle = new QLabel(library);
        libTitle->setText(tr("Your library"));
        libTitle->setObjectName("libraryTitle");
        m_libraryCount = new QLabel(library);
        m_libraryCount->setObjectName("libraryCount");
        m_libraryCount->setProperty("muted", true);
        titles->addWidget(m_libraryCount);
        titles->addWidget(libTitle);
        top->addLayout(titles);
        top->addStretch(1);
        auto* search = new QLineEdit(library);
        m_librarySearch = search;
        search->setObjectName("librarySearch");
        search->setPlaceholderText(tr("Search instances"));
        search->setClearButtonEnabled(true);
        // search sits in its own frosted pane (blurred backdrop, translucent), the field itself is clear
        auto* searchHost = new GlassPane(library, Tokens::radiusMd, true);
        searchHost->setObjectName("searchHost");
        auto* shl = new QHBoxLayout(searchHost);
        shl->setContentsMargins(4, 0, 4, 0);
        shl->addWidget(search);
        searchHost->hide();  // search lives in the top bar (Ctrl K); the field stays only for the command bar hooks
        top->addWidget(searchHost, 0, Qt::AlignVCenter);
        lv->addLayout(top);
        connect(search, &QLineEdit::textChanged, this, [this](const QString& t) {
            proxymodel->setFilterCaseSensitivity(Qt::CaseInsensitive);
            proxymodel->setFilterFixedString(t);
            updateHero();
        });

        lv->addWidget(view, 1);
        // Elysium: first-run card. Shown instead of an empty grid.
        {
            m_emptyState = new QWidget(library);
            auto* ev = new QVBoxLayout(m_emptyState);
            ev->setContentsMargins(0, 0, 0, 24);
            auto* card = new QFrame(m_emptyState);
            card->setObjectName("emptyCard");
            card->setMaximumWidth(560);
            auto* cv = new QVBoxLayout(card);
            cv->setContentsMargins(32, 32, 32, 32);
            cv->setSpacing(10);
            auto* kick = new QLabel(tr("NOTHING HERE YET"), card);
            kick->setObjectName("monoAccent");
            cv->addWidget(kick);
            auto* big = new QLabel(tr("Your library is empty"), card);
            big->setObjectName("emptyTitle");
            cv->addWidget(big);
            auto* body = new QLabel(tr("Make an instance to get started: pick a Minecraft version and a loader, "
                                       "or import a modpack you already have. Everything you create lands here."),
                                   card);
            body->setObjectName("confirmBody");
            body->setWordWrap(true);
            cv->addWidget(body);
            cv->addSpacing(6);
            auto* row = new QHBoxLayout();
            row->setSpacing(10);
            auto* addBtn = new QPushButton(tr("Add instance"), card);
            addBtn->setObjectName("pillLaunch");
            addBtn->setCursor(Qt::PointingHandCursor);
            row->addWidget(addBtn);
            auto* importBtn = new QPushButton(tr("Import a modpack"), card);
            importBtn->setObjectName("heroGhostSmall");
            importBtn->setCursor(Qt::PointingHandCursor);
            row->addWidget(importBtn);
            row->addStretch(1);
            cv->addLayout(row);
            ev->addStretch(1);
            ev->addWidget(card, 0, Qt::AlignHCenter);
            ev->addStretch(1);
            lv->addWidget(m_emptyState, 1);
            m_emptyState->hide();
            // Second card: a search that matches nothing.
            m_noMatchCard = new QFrame(m_emptyState);
            m_noMatchCard->setObjectName("emptyCard");
            m_noMatchCard->setMaximumWidth(560);
            auto* nv = new QVBoxLayout(m_noMatchCard);
            nv->setContentsMargins(32, 32, 32, 32);
            nv->setSpacing(10);
            auto* nkick = new QLabel(tr("NO MATCHES"), m_noMatchCard);
            nkick->setObjectName("monoAccent");
            nv->addWidget(nkick);
            auto* nbig = new QLabel(tr("No matches"), m_noMatchCard);
            nbig->setObjectName("emptyTitle");
            nv->addWidget(nbig);
            auto* nbody = new QLabel(tr("Nothing in your library goes by that name. Clear the search to see everything again."), m_noMatchCard);
            nbody->setObjectName("confirmBody");
            nbody->setWordWrap(true);
            nv->addWidget(nbody);
            nv->addSpacing(6);
            auto* nrow = new QHBoxLayout();
            auto* clearBtn = new QPushButton(tr("Clear search"), m_noMatchCard);
            clearBtn->setObjectName("pillLaunch");
            clearBtn->setCursor(Qt::PointingHandCursor);
            nrow->addWidget(clearBtn);
            nrow->addStretch(1);
            nv->addLayout(nrow);
            // Same slot as the first-run card, so whichever is showing stays centred.
            ev->insertWidget(ev->indexOf(card) + 1, m_noMatchCard, 0, Qt::AlignHCenter);
            m_noMatchCard->hide();
            connect(clearBtn, &QPushButton::clicked, this, [this] {
                if (m_librarySearch)
                    m_librarySearch->clear();
            });
            if (search)
                connect(search, &QLineEdit::textChanged, this, [this](const QString&) { updateEmptyState(); });
            connect(addBtn, &QPushButton::clicked, this, [this] { ui->actionAddInstance->trigger(); });
            connect(importBtn, &QPushButton::clicked, this, [this] { ui->actionAddInstance->trigger(); });
            auto refresh = [this] { updateEmptyState(); };
            connect(proxymodel, &QAbstractItemModel::rowsInserted, this, refresh);
            connect(proxymodel, &QAbstractItemModel::rowsRemoved, this, refresh);
            connect(proxymodel, &QAbstractItemModel::modelReset, this, refresh);
            connect(proxymodel, &QAbstractItemModel::layoutChanged, this, refresh);
        }
        {
            // grid view sits on the chosen backdrop, framed like the hero view
            auto* libWrap = new QWidget(ui->centralWidget);
            libWrap->setObjectName("libraryWrap");
            auto* lw = new QVBoxLayout(libWrap);
            lw->setContentsMargins(18, 18, 18, 22);
            lw->addWidget(library);
            if (!qEnvironmentVariableIsSet("ELYSIUM_NOFX")) {
                auto* ls = new QGraphicsDropShadowEffect(library);
                ls->setBlurRadius(50);
                ls->setOffset(0, 14);
                ls->setColor(QColor(0, 0, 0, 60));
                library->setGraphicsEffect(ls);
            }
            ui->horizontalLayout->addWidget(libWrap);
        }
        // Elysium: floating detail card replaces the old instance toolbar
        {
            auto* wrap = new QWidget(this);
            m_detailWrap = wrap;
            wrap->setFixedWidth(280);
            auto* wl = new QVBoxLayout(wrap);
            wl->setContentsMargins(6, 20, 22, 24);
            auto* cardFrame = new QFrame(wrap);
            cardFrame->setObjectName("detailCard");
            auto* shadow = new QGraphicsDropShadowEffect(cardFrame);
            shadow->setBlurRadius(48);
            shadow->setOffset(0, 12);
            shadow->setColor(QColor(0, 0, 0, 70));
            if (!qEnvironmentVariableIsSet("ELYSIUM_NOFX")) cardFrame->setGraphicsEffect(shadow);
            wl->addWidget(cardFrame);
            auto* cl = new QVBoxLayout(cardFrame);
            cl->setContentsMargins(20, 20, 20, 20);
            cl->setSpacing(16);
            m_changeIconButton->setParent(cardFrame);
            m_changeIconButton->setIconSize({ 128, 128 });
            m_changeIconButton->setMinimumHeight(176);
            cl->addWidget(m_changeIconButton);
            m_nameLabel->setParent(cardFrame);
            if (auto* nl = m_nameLabel->findChild<QLabel*>())
                nl->setWordWrap(true);
            m_nameLabel->setMinimumHeight(40);
            cl->addWidget(m_nameLabel);
            auto* pills = new QHBoxLayout();
            pills->setSpacing(8);
            m_pillVersion = new QLabel(cardFrame);
            m_pillVersion->setObjectName("pill");
            m_pillLoader = new QLabel(cardFrame);
            m_pillLoader->setObjectName("pill");
            pills->addWidget(m_pillVersion);
            pills->addWidget(m_pillLoader);
            pills->addStretch(1);
            cl->addLayout(pills);
            cl->addSpacing(4);
            auto* launch = new QPushButton(tr("Launch"), cardFrame);
            launch->setObjectName("pillLaunch");
            launch->setAutoDefault(false);
            launch->setCursor(Qt::PointingHandCursor);
            connect(launch, &QPushButton::clicked, ui->actionLaunchInstance, &QAction::trigger);
            auto syncLaunch = [this, launch] {
                const bool running = ui->actionKillInstance->isEnabled();
                launch->setEnabled(ui->actionLaunchInstance->isEnabled());
                launch->setText(running ? tr("Running") : tr("Launch"));
            };
            connect(ui->actionLaunchInstance, &QAction::changed, launch, syncLaunch);
            connect(ui->actionKillInstance, &QAction::changed, launch, syncLaunch);
            syncLaunch();
            cl->addWidget(launch);
            auto* row = new QHBoxLayout();
            row->setSpacing(10);
            auto mk = [&](const QString& label, QAction* act) {
                auto* b = new QPushButton(cardFrame);
                b->setObjectName("roundAction");
                b->setText(QString());
                b->setIcon(act->icon());
                b->setIconSize({ 20, 20 });
                b->setMinimumHeight(66);
                
                b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                b->setCursor(Qt::PointingHandCursor);
                b->setEnabled(act->isEnabled());
                connect(act, &QAction::changed, b, [b, act] { b->setEnabled(act->isEnabled()); });
                return b;
            };
            auto* edit = mk(tr("Edit"), ui->actionEditInstance);
            connect(edit, &QPushButton::clicked, ui->actionEditInstance, &QAction::trigger);
            auto* folder = mk(tr("Folder"), ui->actionViewSelectedInstFolder);
            connect(folder, &QPushButton::clicked, ui->actionViewSelectedInstFolder, &QAction::trigger);
            auto* more = mk(tr("More"), ui->actionChangeInstGroup);
            more->setIcon(QIcon::fromTheme("menu"));
            more->setEnabled(true);
            auto* moreMenu = new QMenu(more);
            moreMenu->addAction(ui->actionKillInstance);
            moreMenu->addSeparator();
            moreMenu->addAction(ui->actionChangeInstGroup);
            {
                auto* storage = moreMenu->addAction(tr("Storage..."));
                connect(storage, &QAction::triggered, this, [this] {
                    if (!m_selectedInstance) return;
                    SheetOverlay::present(new StorageDialog(m_selectedInstance->name(), m_selectedInstance->gameRoot(), this),
                                         ui->centralWidget);
                });
            }
            {
                auto* health = moreMenu->addAction(tr("Health check..."));
                connect(health, &QAction::triggered, this, [this] {
                    auto* mi = m_selectedInstance;
                    if (!mi) return;
                    SheetOverlay::present(new HealthDialog(mi, this), ui->centralWidget);
                });
            }
            {
                auto* cmp = moreMenu->addAction(tr("Compare mods..."));
                connect(cmp, &QAction::triggered, this, [this] {
                    if (!m_selectedInstance) return;
                    SheetOverlay::present(new CompareDialog(m_selectedInstance, this), ui->centralWidget);
                });
            }
            moreMenu->addAction(ui->actionExportInstance);
            moreMenu->addAction(ui->actionCopyInstance);
            moreMenu->addAction(ui->actionCreateInstanceShortcut);
            moreMenu->addSeparator();
            moreMenu->addAction(ui->actionDeleteInstance);
            more->setMenu(moreMenu);
            
            auto wrapBtn = [&](QPushButton* b, const QString& label) {
                b->setText(QString());
                
                b->setMinimumHeight(0);
                b->setFixedSize(52, 52);
                b->setToolTip(label);
                auto* col = new QVBoxLayout();
                col->setSpacing(6);
                col->addWidget(b, 0, Qt::AlignHCenter);
                auto* l = new QLabel(label, cardFrame);
                l->setObjectName("monoLabel");
                l->setAlignment(Qt::AlignHCenter);
                col->addWidget(l);
                row->addLayout(col, 1);
            };
            if (more->icon().isNull()) more->setIcon(QIcon::fromTheme("view-more-symbolic", edit->icon()));
            wrapBtn(edit, tr("EDIT"));
            wrapBtn(folder, tr("FOLDER"));
            wrapBtn(more, tr("MORE"));
            cl->addLayout(row);
            cl->addStretch(1);
            ui->horizontalLayout->addWidget(wrap);
            // ---- Elysium: split library home (text pane + full-bleed sea pane) ----
            auto* split = new AnimatedHero(this);
            split->setMotionEnabled(!APPLICATION->settings()->get("ReduceMotion").toBool());
            split->setObjectName("splitFrame");
            auto* sh = new QHBoxLayout(split);
            sh->setContentsMargins(0, 0, 0, 0);
            sh->setSpacing(0);
            // ---- Elysium: Home is a page title over separate floating cards (macOS layout) ----
            // One frosted panel with everything inside read flat; the reference keeps the page title on the
            // backdrop and puts each block of content on its own floating card, with a real gap and a shadow.
            auto softShadow = [](QWidget* w, int blur, int dy, int alpha) {
                if (qEnvironmentVariableIsSet("ELYSIUM_NOFX"))
                    return;
                auto* fx = new QGraphicsDropShadowEffect(w);
                fx->setBlurRadius(blur);
                fx->setOffset(0, dy);
                fx->setColor(QColor(0, 0, 0, alpha));
                w->setGraphicsEffect(fx);
            };

            auto* left = new QWidget(split);
            left->setObjectName("homeColumn");
            // kept for the hidden view switch below; the sidebar Home/Instances rows drive the modes now
            auto* gridLink = new QPushButton(left);
            gridLink->hide();
            left->setMinimumWidth(520);
            auto* lvl = new QVBoxLayout(left);
            lvl->setContentsMargins(24, 24, 24, 24);
            lvl->setSpacing(16);

            // page header: serif title, quiet subtitle, actions at the trailing edge
            auto* head = new QHBoxLayout();
            head->setSpacing(8);
            auto* hcol = new QVBoxLayout();
            hcol->setSpacing(4);
            auto* hello = new QLabel(tr("Library"), left);
            hello->setObjectName("pageTitle");
            auto* helloSub = new QLabel(tr("Your instances, mods and packs, all in one place."), left);
            helloSub->setObjectName("pageSub");
            hcol->addWidget(hello);
            hcol->addWidget(helloSub);
            head->addLayout(hcol);
            head->addStretch(1);  // page actions live in the top bar only; one place per action
            lvl->addLayout(head);
            lvl->addSpacing(2);

            // The hero banner is gone: the page is the title plus the instance list. updateHero still
            // writes these widgets, so they exist as hidden children rather than being torn out of it.
            m_splitKicker = new QLabel(left);
            m_heroTitle = new QLabel(left);
            m_cardTitle = new QLabel(left);
            m_cardMeta = new QLabel(left);
            m_heroSub = new QLabel(left);
            m_cardIcon = new QLabel(left);
            m_heroPlay = new QPushButton(left);
            m_heroEdit = new QPushButton(left);
            for (auto* w : { (QWidget*) m_splitKicker, (QWidget*) m_heroTitle, (QWidget*) m_cardTitle, (QWidget*) m_cardMeta,
                             (QWidget*) m_heroSub, (QWidget*) m_cardIcon, (QWidget*) m_heroPlay, (QWidget*) m_heroEdit })
                w->hide();

            // ---- Home A (approved): a continue-playing hero over a library shelf ----
            auto* heroRow = new QHBoxLayout();
            heroRow->setSpacing(16);
            m_heroCover = new CoverArt(left);
            m_heroCover->setObjectName("heroCover");
            m_heroCover->setCornerRadius(18);
            m_heroCover->setScrim(true);
            m_heroCover->setMinimumHeight(296);
            auto* ho = new QVBoxLayout(m_heroCover);
            ho->setContentsMargins(28, 24, 28, 24);
            ho->setSpacing(0);
            ho->addStretch(1);
            m_heroBigEyebrow = new QLabel(tr("CONTINUE PLAYING"), m_heroCover);
            m_heroBigEyebrow->setObjectName("heroEyebrow");
            m_heroBigTitle = new QLabel(m_heroCover);
            m_heroBigTitle->setObjectName("heroName");
            m_heroBigMeta = new QLabel(m_heroCover);
            m_heroBigMeta->setObjectName("heroMeta");
            auto* hb = new QHBoxLayout();
            hb->setSpacing(10);
            m_heroBigPlay = new QPushButton(tr("Play"), m_heroCover);
            m_heroBigPlay->setObjectName("pillLaunch");
            m_heroBigPlay->setAutoDefault(false);
            m_heroBigPlay->setCursor(Qt::PointingHandCursor);
            m_heroBigFolder = new QPushButton(tr("Instances folder"), m_heroCover);
            m_heroBigFolder->setObjectName("ghostPill");
            m_heroBigFolder->setAutoDefault(false);
            m_heroBigFolder->setCursor(Qt::PointingHandCursor);
            connect(m_heroBigPlay, &QPushButton::clicked, ui->actionLaunchInstance, &QAction::trigger);
            connect(m_heroBigFolder, &QPushButton::clicked, ui->actionViewInstanceFolder, &QAction::trigger);
            hb->addWidget(m_heroBigPlay);
            hb->addWidget(m_heroBigFolder);
            hb->addStretch(1);
            ho->addWidget(m_heroBigEyebrow);
            ho->addWidget(m_heroBigTitle);
            ho->addWidget(m_heroBigMeta);
            ho->addSpacing(14);
            g_heroBar = new HeroActivityBar(m_heroCover);
            ho->addWidget(g_heroBar);
            ho->addLayout(hb);
            heroRow->addWidget(m_heroCover, 3);
            auto* tileCol = new QVBoxLayout();
            tileCol->setSpacing(12);
            auto makeTile = [&](const QString& key, QLabel** value, QLabel** sub) {
                auto* tile = new GlassPane(left, 14);
                tile->setObjectName("statTile");
                auto* tv = new QVBoxLayout(tile);
                tv->setContentsMargins(16, 12, 16, 12);
                tv->setSpacing(2);
                auto* k = new QLabel(key, tile);
                k->setObjectName("tileKey");
                auto* v = new QLabel(tile);
                v->setObjectName("tileValue");
                auto* s2 = new QLabel(tile);
                s2->setObjectName("tileSub");
                tv->addStretch(1);
                tv->addWidget(k);
                tv->addWidget(v);
                tv->addWidget(s2);
                tv->addStretch(1);
                tileCol->addWidget(tile, 1);
                *value = v;
                *sub = s2;
            };
            makeTile(tr("INSTANCES"), &m_tileCount, &m_tileCountSub);
            makeTile(tr("LAST PLAYED"), &m_tileLast, &m_tileLastSub);
            makeTile(tr("SELECTED"), &m_tileSelected, &m_tileSelectedSub);
            heroRow->addLayout(tileCol, 1);
            lvl->addLayout(heroRow);
            auto* shelfHead = new QLabel(tr("Your library"), left);
            shelfHead->setObjectName("cardHead");
            lvl->addSpacing(6);
            lvl->addWidget(shelfHead);
            auto* shelfWrap = new QWidget(left);
            shelfWrap->setObjectName("shelf");
            shelfWrap->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Minimum);
            m_shelfGrid = new QGridLayout(shelfWrap);
            m_shelfGrid->setContentsMargins(0, 0, 0, 0);
            m_shelfGrid->setHorizontalSpacing(14);
            m_shelfGrid->setVerticalSpacing(14);
            lvl->addWidget(shelfWrap);
            lvl->addStretch(1);
            // The library page scrolls when the window is shorter than the page, so the last row of cards is
            // always reachable instead of being sliced at the window edge.
            auto* leftScroll = new QScrollArea(split);
            leftScroll->setObjectName("homeScroll");
            leftScroll->setFrameShape(QFrame::NoFrame);
            leftScroll->setWidgetResizable(true);
            leftScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            leftScroll->setFocusPolicy(Qt::NoFocus);
            leftScroll->setStyleSheet("QScrollArea{background:transparent;border:none;} QScrollArea > QWidget > QWidget{background:transparent;}");
            leftScroll->viewport()->setAutoFillBackground(false);
            leftScroll->setWidget(left);
            // A page that all but fits carries no scrollbar: the wheel still moves it, but a few pixels of
            // range do not earn a line down the page edge. A real overflow gets the bar.
            leftScroll->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            connect(leftScroll->verticalScrollBar(), &QScrollBar::rangeChanged, leftScroll, [leftScroll](int, int max) {
                leftScroll->setVerticalScrollBarPolicy(max > 24 ? Qt::ScrollBarAsNeeded : Qt::ScrollBarAlwaysOff);
            });
            sh->addWidget(leftScroll, 5);

            auto* sea = new QWidget(split);
            sea->setObjectName("seaPane");
            connect(APPLICATION, &Application::globalSettingsApplied, split, [split] { split->setMotionEnabled(!APPLICATION->settings()->get("ReduceMotion").toBool()); });
            auto* sv = new QVBoxLayout(sea);
            sv->setContentsMargins(24, 24, 24, 24);
            sv->setSpacing(12);
            sv->addStretch(1);
            m_thumbHost = new GlassPane(sea, 24, true);
            m_thumbLayout = new QHBoxLayout(m_thumbHost);
            m_thumbLayout->setContentsMargins(8, 8, 8, 8);
            m_thumbLayout->setSpacing(8);
            auto* thumbRow = new QHBoxLayout();
            thumbRow->addStretch(1);
            thumbRow->addWidget(m_thumbHost);
            sv->addLayout(thumbRow);
            auto* card = new GlassPane(sea, Tokens::radiusLg);
            card->setObjectName("glassCard");
            auto* gl = new QHBoxLayout(card);
            gl->setContentsMargins(14, 14, 20, 14);
            gl->setSpacing(16);
            auto* seaIcon = new QLabel(card);  // the hidden sea pane keeps its own copy; the visible hero owns the members
            seaIcon->setObjectName("cardArt");
            seaIcon->setFixedSize(112, 112);
            seaIcon->setAlignment(Qt::AlignCenter);
            gl->addWidget(seaIcon);
            auto* gcol = new QVBoxLayout();
            gcol->setSpacing(4);
            auto* seaTitle = new QLabel(card);
            seaTitle->setObjectName("cardTitle");
            seaTitle->setWordWrap(true);
            auto* seaMeta = new QLabel(card);
            seaMeta->setObjectName("monoLabel");
            seaMeta->setWordWrap(true);
            auto* cardLaunch = new QPushButton(tr("Launch"), card);
            cardLaunch->setObjectName("pillLaunch");
            cardLaunch->setAutoDefault(false);
            connect(cardLaunch, &QPushButton::clicked, ui->actionLaunchInstance, &QAction::trigger);
            gcol->addWidget(seaTitle);
            gcol->addWidget(seaMeta);
            gcol->addSpacing(4);
            gcol->addWidget(cardLaunch, 0, Qt::AlignLeft);
            gl->addLayout(gcol, 1);
            card->setMaximumWidth(460);
            if (!qEnvironmentVariableIsSet("ELYSIUM_NOFX")) {
                auto* cs = new QGraphicsDropShadowEffect(card);
                cs->setBlurRadius(40);
                cs->setOffset(0, 12);
                cs->setColor(QColor(0, 20, 30, 90));
                card->setGraphicsEffect(cs);
            }
            auto* cardRow = new QHBoxLayout();
            cardRow->addStretch(1);
            cardRow->addWidget(card);
            sv->addLayout(cardRow);
            m_dotHost = new QWidget(sea);
            m_dotLayout = new QHBoxLayout(m_dotHost);
            m_dotLayout->setContentsMargins(0, 0, 0, 0);
            m_dotLayout->setSpacing(6);
            sv->addWidget(m_dotHost, 0, Qt::AlignLeft);
            sh->addWidget(sea, 6);
            sea->hide();  // Home is one frosted panel now; the sea pane only kept the widgets the hero code updates
            split->setBare(true);  // no panel behind the page: the cards are the surface
            auto* splitWrap = new QWidget(this);
            auto* swl = new QVBoxLayout(splitWrap);
            swl->setContentsMargins(0, 0, 0, 0);
            swl->addWidget(split);
            ui->horizontalLayout->addWidget(splitWrap, 1);
            // ---- Elysium: persistent sidebar ----
            m_sidebar = new Sidebar(ui->centralWidget);
            QWidget::setTabOrder(view, m_sidebar);  // grid first, then the rail
            ui->horizontalLayout->insertWidget(0, m_sidebar);
            // The sidebar is the only navigation now: the old icon rail stays hidden from the first
            // paint, not just after the first page switch, which is how it leaked into a fresh run.
            ui->mainToolBar->setVisible(false);
            // Anything else that tries to show it (restored window state, the toolbar's view toggle) is undone.
            connect(ui->mainToolBar, &QToolBar::visibilityChanged, this, [this](bool v) {
                if (v)
                    QTimer::singleShot(0, this, [this] { ui->mainToolBar->setVisible(false); });
            });
            connect(m_sidebar, &Sidebar::accountMenuRequested, this, [this] { ui->accountsMenu->exec(QCursor::pos()); });
            // ---- Elysium: in-stack instance content pages (mods, packs, shaders, worlds) ----
            ContentHost* contentHost = nullptr;
            QLabel* winTitle = nullptr;
            // ---- Elysium: compact top bar (search chip, contextual actions, account) ----
            {
                auto* top = new QToolBar(tr("Top bar"), this);
                top->setObjectName("topBar");
                top->setMovable(false);
                top->setFloatable(false);
                top->setContextMenuPolicy(Qt::PreventContextMenu);
                // QSS `spacing` on a QToolBar does not reach QToolBarLayout, so the item spacing is
                // set here: vern asked for exactly 6px between neighbouring capsules.
                if (auto* tbLayout = top->layout())
                    tbLayout->setSpacing(6);
                
                // the search pill keeps a real gutter from the sidebar edge
                auto* lead = new QWidget(top);
                lead->setFixedWidth(4);
                m_topLead = lead;
                top->addWidget(lead);
                auto* chip = new QPushButton(top);
                chip->setObjectName("topSearch");
                chip->setProperty("compact", true);
                chip->setAutoDefault(false);
                chip->setCursor(Qt::PointingHandCursor);
                chip->setFixedSize(34, 34);
                chip->setToolTip(tr("Search or run a command (Ctrl+K)"));
                connect(chip, &QPushButton::clicked, this, &MainWindow::openCommandBar);
                m_topSearch = chip;
                top->addWidget(chip);
                // The toolbar's own margins and item spacing differ between styles and displays, and the
                // first layout pass is not the final one, so the gutter is settled from measured positions.
                auto* gapTimer = new QTimer(this);
                connect(gapTimer, &QTimer::timeout, this, [this, gapTimer] {
                    if (!m_topLead || !m_sidebar || !m_topSearch) {
                        gapTimer->stop();
                        return;
                    }
                    const int railRight = m_sidebar->mapTo(this, QPoint(m_sidebar->width(), 0)).x();
                    const int tileLeft = m_topSearch->mapTo(this, QPoint(0, 0)).x();
                    const int gap = tileLeft - railRight;
                    if (qEnvironmentVariableIsSet("ELYSIUM_DEBUG_GEOMETRY")) {
                        qInfo() << "elysium geometry: railRight" << railRight << "tileLeft" << tileLeft << "gap" << gap << "lead" << m_topLead->width()
                                << "windowWidth" << width() << "dpr" << devicePixelRatioF();
                    }
                    // With the rail showing, the search sits 6px off it; with no rail it would hug the window
                    // edge, so it gets a real inset instead.
                    const int wantGap = m_sidebar->isVisible() && m_sidebar->width() > 40 ? 14 : 26;
                    if (qAbs(gap - wantGap) > 1)
                        m_topLead->setFixedWidth(qMax(0, m_topLead->width() + (wantGap - gap)));
                });
                gapTimer->start(40);
                QTimer::singleShot(7000, gapTimer, &QTimer::stop);
                auto* sp = new QWidget(top);
                sp->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
                top->addWidget(sp);
                // No toolbar title: the page names itself in the content, and vern asked for the
                // label gone. The widget stays for the navigation code that sets its text.
                winTitle = new QLabel(top);
                winTitle->setObjectName("windowTitle");
                winTitle->hide();
                auto topBtn = [top](const QString& text, const QString& name) {
                    auto* b = new QPushButton(text, top);
                    b->setObjectName(name);
                    b->setAutoDefault(false);
                    b->setCursor(Qt::PointingHandCursor);
                    top->addWidget(b);
                    return b;
                };
                connect(topBtn(tr("Add instance"), "topAction"), &QPushButton::clicked, this, [this] { ui->actionAddInstance->trigger(); });
                connect(topBtn(tr("Sync modpack"), "topAction"), &QPushButton::clicked, this, [this] { ui->actionSyncModpack->trigger(); });
                // content column: top bar over the pages, so the sidebar runs the full window height
                auto* column = new QWidget(ui->centralWidget);
                auto* cv = new QVBoxLayout(column);
                // vern: the top row sits 2px lower than it did
                cv->setContentsMargins(0, 10, 0, 0);
                cv->setSpacing(0);
                cv->addWidget(top);
                auto* pages = new QWidget(column);
                auto* pl = new QHBoxLayout(pages);
                pl->setContentsMargins(0, 0, 0, 0);
                pl->setSpacing(0);
                cv->addWidget(pages, 1);
                contentHost = new ContentHost(pages);
                contentHost->hide();
                pl->insertWidget(0, contentHost, 1);
                for (int i = ui->horizontalLayout->count() - 1; i >= 0; --i) {
                    auto* w = ui->horizontalLayout->itemAt(i)->widget();
                    if (!w || w == m_sidebar || w == column)
                        continue;
                    const int st = ui->horizontalLayout->stretch(i);
                    ui->horizontalLayout->removeWidget(w);
                    pl->insertWidget(0, w, st);
                }
                ui->horizontalLayout->addWidget(column, 1);
            }
            // view switch: hero (default) or grid
            auto* gridBack = new QPushButton(tr("Hero view"), library);
            gridBack->setObjectName("heroGhostSmall");
            gridBack->setAutoDefault(false);
            gridBack->hide();  // the sidebar Home row switches back
            top->addWidget(gridBack, 0, Qt::AlignVCenter);
            connect(contentHost->editButton(), &QPushButton::clicked, this, [this] { ui->actionEditInstance->trigger(); });
            auto applyMode = [this, library, wrap, splitWrap, contentHost](bool hero) {
                m_heroMode = hero;
                contentHost->hide();
                splitWrap->setVisible(hero);
                library->parentWidget()->setVisible(!hero);
                wrap->setVisible(false);  // the right detail panel is gone; the card context menu and double-click cover it
                ui->mainToolBar->setVisible(false);  // only the sidebar and top bar remain
                updateEmptyState();
            };
            // show an instance content page in the main window; false when no instance is selected
            auto showContent = [this, library, wrap, splitWrap, contentHost](const QString& kind) {
                if (!m_selectedInstance && kind != "downloads")
                    return false;
                splitWrap->hide();
                library->parentWidget()->hide();
                wrap->hide();
                contentHost->showPage(m_selectedInstance, kind);
                contentHost->show();
                ui->mainToolBar->setVisible(false);
                return true;
            };
            connect(gridLink, &QPushButton::clicked, this, [this, applyMode] { applyMode(false); m_sidebar->setCurrent("instances"); });
            connect(gridBack, &QPushButton::clicked, this, [this, applyMode] { applyMode(true); m_sidebar->setCurrent("home"); });
            connect(m_sidebar, &Sidebar::navigate, this, [this, applyMode, showContent, winTitle](const QString& id) {
                static const QMap<QString, QString> windowTitles = { { "home", tr("Home") },
                                                                     { "instances", tr("Instances") },
                                                                     { "mods", tr("Mods") },
                                                                     { "resourcepacks", tr("Resource Packs") },
                                                                     { "shaders", tr("Shader Packs") },
                                                                     { "worlds", tr("Worlds") },
                                                                     { "downloads", tr("Downloads") } };
                if (windowTitles.contains(id))
                    winTitle->setText(windowTitles.value(id));
                if (id == "home") {
                    applyMode(true);
                    m_sidebar->setCurrent("home");
                } else if (id == "instances") {
                    applyMode(false);
                    m_sidebar->setCurrent("instances");
                } else if (id == "settings") {
                    ui->actionSettings->trigger();
                    m_sidebar->setCurrent(m_heroMode ? "home" : "instances");
                } else if (id == "about") {
                    ui->actionAbout->trigger();
                    m_sidebar->setCurrent(m_heroMode ? "home" : "instances");
                } else if (id == "mods" || id == "resourcepacks" || id == "shaders" || id == "worlds" || id == "downloads") {
                    // the content pages live in the main window now; with no instance selected, fall back to the picker
                    if (showContent(id)) {
                        m_sidebar->setCurrent(id);
                    } else {
                        applyMode(false);
                        m_sidebar->setCurrent("instances");
                    }
                }
            });
            const bool startGrid = qEnvironmentVariableIsSet("ELYSIUM_GRID");
            QTimer::singleShot(0, this, [this, applyMode, startGrid] {
                applyMode(!startGrid);
                m_sidebar->setCurrent(startGrid ? "instances" : "home");
            });
            ui->instanceToolBar->hide();
            ui->instanceToolBar->toggleViewAction()->setEnabled(false);
        }
        updateHero();
        applyRailSide();
        updateEmptyState();
        {
            setAcceptDrops(true);
            m_dropOverlay = new QWidget(this);
            m_dropOverlay->setObjectName("dropOverlay");
            m_dropOverlay->setAttribute(Qt::WA_TransparentForMouseEvents, true);
            m_dropOverlay->hide();
            auto* ol = new QVBoxLayout(m_dropOverlay);
            ol->setContentsMargins(32, 32, 32, 32);
            auto* card = new QFrame(m_dropOverlay);
            card->setObjectName("dropCard");
            card->setMaximumWidth(460);
            auto* cv = new QVBoxLayout(card);
            cv->setContentsMargins(24, 24, 24, 24);
            cv->setSpacing(8);
            auto* kick = new QLabel(tr("DROP TO IMPORT"), card);
            kick->setObjectName("monoAccent");
            cv->addWidget(kick);
            auto* big = new QLabel(tr("Drop a modpack here"), card);
            big->setObjectName("dropTitle");
            cv->addWidget(big);
            auto* hint = new QLabel(tr("A .zip or .mrpack from CurseForge, Modrinth or an exported instance. The import wizard opens with the file already picked."), card);
            hint->setObjectName("confirmBody");
            hint->setWordWrap(true);
            cv->addWidget(hint);
            ol->addStretch(1);
            ol->addWidget(card, 0, Qt::AlignHCenter);
            ol->addStretch(1);
        }
        {
            auto* barKey = new QShortcut(QKeySequence(QStringLiteral("Ctrl+K")), this);
            connect(barKey, &QShortcut::activated, this, &MainWindow::openCommandBar);
        }
        connect(APPLICATION->settings(), &SettingsObject::SettingChanged, this, [this](const Setting& s, QVariant) {
            if (s.id() == "RailSide")
                applyRailSide();
        });
    }
    // The cat background
    {
        // set the cat action priority here so you can still see the action in qt designer
        ui->actionCAT->setPriority(QAction::LowPriority);
        m_catSeparator = ui->mainToolBar->insertSeparator(ui->actionCAT);
        updateCatState();
        connect(ui->actionCAT, &QAction::toggled, this, &MainWindow::onCatToggled);
        connect(APPLICATION, &Application::currentCatChanged, this, &MainWindow::onCatChanged);
    }

    // Togglable status bar
    {
        bool statusBarVisible = APPLICATION->settings()->get("StatusBarVisible").toBool();
        ui->actionToggleStatusBar->setChecked(statusBarVisible);
        connect(ui->actionToggleStatusBar, &QAction::toggled, this, &MainWindow::setStatusBarVisibility);
        setStatusBarVisibility(statusBarVisible);
    }

    // Lock toolbars
    {
        bool toolbarsLocked = APPLICATION->settings()->get("ToolbarsLocked").toBool();
        ui->actionLockToolbars->setChecked(toolbarsLocked);
        connect(ui->actionLockToolbars, &QAction::toggled, this, &MainWindow::lockToolbars);
        lockToolbars(toolbarsLocked);
    }
    // start instance when double-clicked
    connect(view, &InstanceView::activated, this, &MainWindow::instanceActivated);

    // track the selection -- update the instance toolbar
    connect(view->selectionModel(), &QItemSelectionModel::currentChanged, this, &MainWindow::instanceChanged);

    // track icon changes and update the toolbar!
    connect(APPLICATION->icons(), &IconList::iconUpdated, this, &MainWindow::iconUpdated);

    // handle newly added instances
    connect(APPLICATION->instances(), &InstanceList::instanceSelectRequest, this, &MainWindow::instanceSelectRequest);

    // When the global settings page closes, we want to know about it and update our state
    connect(APPLICATION, &Application::globalSettingsApplied, this, &MainWindow::globalSettingsClosed);

    m_statusLeft = new QLabel(tr("No instance selected"), this);
    m_statusCenter = new QLabel(tr("Total playtime: 0s"), this);
    statusBar()->addPermanentWidget(m_statusLeft, 1);
    statusBar()->addPermanentWidget(m_statusCenter, 0);

    // Add "manage accounts" button, right align
    QWidget* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    ui->mainToolBar->insertWidget(ui->actionAccountsButton, spacer);

    // Use undocumented property... https://stackoverflow.com/questions/7121718/create-a-scrollbar-in-a-submenu-qt
    ui->accountsMenu->setStyleSheet("QMenu { menu-scrollable: 1; }");

    repopulateAccountsMenu();
    connect(ui->actionNoDefaultAccount, &QAction::triggered, this, &MainWindow::changeActiveAccount);

    // Update the menu when the active account changes.
    // Shouldn't have to use lambdas here like this, but if I don't, the compiler throws a fit.
    // Template hell sucks...
    connect(APPLICATION->accounts(), &AccountList::defaultAccountChanged, this, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listActivityChanged, this, [this] { defaultAccountChanged(); });
    connect(APPLICATION->accounts(), &AccountList::listChanged, this, [this] { defaultAccountChanged(); });

    // Show initial account
    defaultAccountChanged();

    // TODO: refresh accounts here?
    // auto accounts = APPLICATION->accounts();

    // load the news
    {
        m_newsChecker->reloadNews();
        updateNewsLabel();
    }

    if (APPLICATION->updaterEnabled()) {
        bool updatesAllowed = APPLICATION->updatesAreAllowed();
        updatesAllowedChanged(updatesAllowed);

        connect(ui->actionCheckUpdate, &QAction::triggered, this, &MainWindow::checkForUpdates);

        // set up the updater object.
        auto updater = APPLICATION->updater();

        if (updater) {
            connect(updater, &ExternalUpdater::canCheckForUpdatesChanged, this, &MainWindow::updatesAllowedChanged);
        }
    }

    connect(ui->actionUndoTrashInstance, &QAction::triggered, this, &MainWindow::undoTrashInstance);

    setSelectedInstanceById(APPLICATION->settings()->get("SelectedInstance").toString());

    // removing this looks stupid
    view->setFocus();

    retranslateUi();
}

// macOS always has a native menu bar, so these fixes are not applicable
// Other systems may or may not have a native menu bar (most do not - it seems like only Ubuntu Unity does)
#ifndef Q_OS_MACOS
void MainWindow::keyReleaseEvent(QKeyEvent* event)
{
    // Tapping Alt does nothing: it used to flip the legacy menu bar on and off, which showed up as a stray strip.
    if (event->key() == Qt::Key_Alt)
        event->accept();
    else
        QMainWindow::keyReleaseEvent(event);
}
#endif

void MainWindow::retranslateUi()
{
    if (m_selectedInstance) {
        m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
    } else {
        m_statusLeft->setText(tr("No instance selected"));
        m_nameLabel->setText(tr("No Instance Selected"));
    }

    ui->retranslateUi(this);

    MinecraftAccountPtr defaultAccount = APPLICATION->accounts()->defaultAccount();
    if (defaultAccount) {
        auto profileLabel = profileInUseFilter(defaultAccount->displayName(), defaultAccount->isInUse());
        ui->actionAccountsButton->setText(profileLabel);
    }

    m_changeIconButton->setToolTip(ui->actionChangeInstIcon->toolTip());

    // replace the %1 with the launcher display name in some actions
    if (helpMenuButton->toolTip().contains("%1"))
        helpMenuButton->setToolTip(helpMenuButton->toolTip().arg(BuildConfig.LAUNCHER_DISPLAYNAME));

    for (auto action : ui->helpMenu->actions()) {
        if (action->text().contains("%1"))
            action->setText(action->text().arg(BuildConfig.LAUNCHER_DISPLAYNAME));
        if (action->toolTip().contains("%1"))
            action->setToolTip(action->toolTip().arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    }

    // Elysium: no status bar and no news bar.
    statusBar()->hide();
    ui->newsToolBar->hide();
    ui->actionToggleStatusBar->setVisible(false);
    ui->newsToolBar->toggleViewAction()->setVisible(false);

    // Developer aid: ELYSIUM_BENCH=<n> renders the window n times, 12 s after start, and prints the mean and
    // worst frame cost to stderr. It measures paint cost (shadows, translucency, stylesheet) with no
    // compositor in the way, so before/after numbers are comparable.
    if (qEnvironmentVariableIsSet("ELYSIUM_BENCH")) {
        QTimer::singleShot(12000, this, [this] {
            const int n = qMax(5, qEnvironmentVariable("ELYSIUM_BENCH").toInt());
            QElapsedTimer t;
            double worst = 0, total = 0;
            for (int i = 0; i < n; ++i) {
                t.start();
                update();
                QPixmap pm = grab();
                const double ms = t.nsecsElapsed() / 1e6;
                total += ms;
                worst = qMax(worst, ms);
                Q_UNUSED(pm);
            }
            fprintf(stderr, "ELYSIUM_BENCH frames=%d mean_ms=%.2f worst_ms=%.2f\n", n, total / n, worst);
            QApplication::quit();
        });
    }
    // Developer aid: ELYSIUM_SCREENSHOT=<prefix> grabs the window once per theme in ELYSIUM_THEMES
    // (comma separated ids; default: current theme), grabs the Sync Modpack dialog, then quits.
    if (qEnvironmentVariableIsSet("ELYSIUM_SCREENSHOT")) {
        QTimer::singleShot(4000, this, [this] {
            const QString prefix = qEnvironmentVariable("ELYSIUM_SCREENSHOT");
            QStringList themes = qEnvironmentVariable("ELYSIUM_THEMES").split(',', Qt::SkipEmptyParts);
            if (themes.isEmpty())
                themes << APPLICATION->settings()->get("ApplicationTheme").toString();
            if (qEnvironmentVariableIsSet("ELYSIUM_DROPZONE"))
                updateDropOverlay(true);
            if (qEnvironmentVariableIsSet("ELYSIUM_SEARCH") && m_librarySearch) {
                m_librarySearch->setText(qEnvironmentVariable("ELYSIUM_SEARCH"));
                QApplication::processEvents();
            }
            if (qEnvironmentVariableIsSet("ELYSIUM_SELECT_FIRST") && proxymodel->rowCount() > 0)
                view->setCurrentIndex(proxymodel->index(0, 0));
            if (qEnvironmentVariableIsSet("ELYSIUM_HOVER") && proxymodel->rowCount() > 2) {
                // hover the third card and grab frames of the hover-in animation
                QRect r = view->visualRect(proxymodel->index(2, 0));
                { QMouseEvent mv(QEvent::MouseMove, QPointF(r.center()), QPointF(view->viewport()->mapToGlobal(r.center())), Qt::NoButton, Qt::NoButton, Qt::NoModifier); QApplication::sendEvent(view->viewport(), &mv); }
                for (int i = 0; i < 5; ++i) {
                    QEventLoop loop;
                    QTimer::singleShot(i == 0 ? 30 : 60, &loop, &QEventLoop::quit);
                    loop.exec();
                    grab().save(prefix + QString("-hover%1.png").arg(i));
                }
            }
            if (const int nFrames = qEnvironmentVariableIntValue("ELYSIUM_FRAMES")) {
                for (int i = 0; i < nFrames; ++i) {
                    QEventLoop loop;
                    QTimer::singleShot(2500, &loop, &QEventLoop::quit);
                    loop.exec();
                    grab().save(prefix + QString("-frame%1.png").arg(i));
                }
            }
            if (qEnvironmentVariableIsSet("ELYSIUM_BACKDROPS")) {
                const QString saved = APPLICATION->settings()->get("BackdropKind").toString();
                for (const auto& kind : qEnvironmentVariable("ELYSIUM_BACKDROPS").split(',', Qt::SkipEmptyParts)) {
                    APPLICATION->settings()->set("BackdropKind", kind);
                    QApplication::processEvents();
                    QEventLoop loop;
                    QTimer::singleShot(700, &loop, &QEventLoop::quit);
                    loop.exec();
                    grab().save(prefix + "-bd-" + kind + ".png");
                }
                APPLICATION->settings()->set("BackdropKind", saved);
                QApplication::processEvents();
            }
            for (const auto& id : themes) {
                APPLICATION->settings()->set("ApplicationTheme", id);
                APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                QApplication::processEvents();
                grab().save(prefix + "-main-" + id + ".png");
            }
            {
                // Appearance / Customize page, once with the theme accent and once with a custom one.
                QDialog ad(this);
                ad.setWindowTitle(tr("Appearance"));
                auto* al = new QVBoxLayout(&ad);
                auto* aw = new AppearanceWidget(false, &ad);
                aw->loadThemeSettings();
                al->addWidget(aw);
                ad.resize(820, 940);
                ad.show();
                QApplication::processEvents();
                ad.grab().save(prefix + "-customize.png");
                APPLICATION->settings()->set("AccentColor", QString("#f06fa8"));
                APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                QApplication::processEvents();
                ad.grab().save(prefix + "-customize-accent.png");
                if (auto* stack = ToastStack::of(&ad)) {
                    stack->toast(tr("Accent set to #f06fa8"), tr("Undo"), [] {});
                    QApplication::processEvents();
                    QTimer::singleShot(120, &ad, [] {});
                    QEventLoop loop;
                    QTimer::singleShot(300, &loop, &QEventLoop::quit);
                    loop.exec();
                    ad.grab().save(prefix + "-toast.png");
                }
                if (qEnvironmentVariableIsSet("ELYSIUM_UNDOTEST")) {
                    // Click-test: real chip click, then the toast's Undo button.
                    APPLICATION->settings()->set("AccentColor", QString());
                    APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                    QPushButton* chip = nullptr;
                    for (auto* b : ad.findChildren<QPushButton*>())
                        if (b->property("accentValue").isValid() && !b->property("accentValue").toString().isEmpty()) {
                            chip = b;
                            break;
                        }
                    qInfo() << "UNDOTEST chip found:" << (chip != nullptr);
                    if (chip) {
                        const QString v = chip->property("accentValue").toString();
                        chip->click();
                        QApplication::processEvents();
                        qInfo() << "UNDOTEST after chip:" << APPLICATION->settings()->get("AccentColor").toString() << "expected" << v;
                        QPushButton* undo = nullptr;
                        for (auto* b : ad.findChildren<QPushButton*>("toastAction"))
                            undo = b;
                        qInfo() << "UNDOTEST undo button found:" << (undo != nullptr);
                        if (undo) {
                            undo->click();
                            QApplication::processEvents();
                            qInfo() << "UNDOTEST after undo:" << APPLICATION->settings()->get("AccentColor").toString().isEmpty() << "(true = restored)";
                        }
                    }
                }
                APPLICATION->settings()->set("AccentColor", QString());
                APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                ad.hide();
            }
            if (qEnvironmentVariableIsSet("ELYSIUM_DROPTEST")) {
                // Click-test: synthetic drag enter and drop of a local file; the Add Instance dialog must open with it filled in.
                QFile("/tmp/elydrop.zip").open(QIODevice::WriteOnly);
                QMimeData mime;
                mime.setUrls({ QUrl::fromLocalFile("/tmp/elydrop.zip") });
                QDragEnterEvent enter(QPoint(100, 100), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
                QApplication::sendEvent(this, &enter);
                qInfo() << "DROPTEST enter accepted:" << enter.isAccepted() << "overlay visible:" << (m_dropOverlay && m_dropOverlay->isVisible());
                QTimer::singleShot(900, this, [this, prefix] {
                    for (auto* w : QApplication::topLevelWidgets()) {
                        if (!w->isVisible())
                            continue;
                        if (auto* page = w->findChild<ImportPage*>()) {
                            auto* le = page->findChild<QLineEdit*>("modpackEdit");
                            qInfo() << "DROPTEST import field:" << (le ? le->text() : QString("<no edit>"));
                            w->grab().save(prefix + "-droptest.png");
                            if (auto* d = qobject_cast<QDialog*>(w))
                                d->reject();
                            return;
                        }
                    }
                    qInfo() << "DROPTEST no import page found";
                    if (auto* m = QApplication::activeModalWidget())
                        if (auto* d = qobject_cast<QDialog*>(m))
                            d->reject();
                });
                QDropEvent drop(QPoint(100, 100), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier);
                QApplication::sendEvent(this, &drop);
                qInfo() << "DROPTEST after drop, overlay visible:" << (m_dropOverlay && m_dropOverlay->isVisible());
            }
            if (qEnvironmentVariableIsSet("ELYSIUM_CMDTEST")) {
                // Click-test the command bar with real key events.
                QStringList ran;
                QList<CommandBar::Entry> cmds;
                for (const QString& n : { QString("Add instance"), QString("Settings"), QString("Templates"), QString("Sync modpack") })
                    cmds.append({ n, tr("test"), [&ran, n] { ran << n; } });
                CommandBar cb(this, cmds);
                cb.show();
                QApplication::processEvents();
                auto* le = cb.findChild<QLineEdit*>();
                auto key = [le](int k, const QString& t = QString()) {
                    QKeyEvent press(QEvent::KeyPress, k, Qt::NoModifier, t);
                    QApplication::sendEvent(le, &press);
                    QApplication::processEvents();
                };
                key(Qt::Key_Down);
                key(Qt::Key_Down);
                key(Qt::Key_Up);
                key(Qt::Key_Return);
                qInfo() << "CMDTEST arrows ran:" << ran;
                CommandBar cb2(this, cmds);
                cb2.show();
                auto* le2 = cb2.findChild<QLineEdit*>();
                le2->setText("temp");
                QApplication::processEvents();
                cb2.grab().save(prefix + "-cmd-filtered.png");
                QKeyEvent ret(QEvent::KeyPress, Qt::Key_Return, Qt::NoModifier);
                QApplication::sendEvent(le2, &ret);
                QApplication::processEvents();
                qInfo() << "CMDTEST filter ran:" << ran << "dialog visible:" << cb2.isVisible();
                CommandBar cb3(this, cmds);
                cb3.show();
                cb3.findChild<QLineEdit*>()->setText("zzz");
                QApplication::processEvents();
                qInfo() << "CMDTEST nomatch list visible:" << cb3.findChild<QListWidget*>()->isVisible();
                cb3.hide();
            }
            if (qEnvironmentVariableIsSet("ELYSIUM_TEMPLATES") && m_selectedInstance) {
                // Click-test: drive save, apply and delete, auto-answering the modal prompts.
                TemplatesDialog td(this, m_selectedInstance->id());
                td.show();
                QApplication::processEvents();
                td.grab().save(prefix + "-templates-empty.png");
                QTimer poll;
                poll.setInterval(50);
                connect(&poll, &QTimer::timeout, &td, [&td] {
                    auto* m = QApplication::activeModalWidget();
                    if (!m || m == &td)
                        return;
                    if (auto* in = qobject_cast<QInputDialog*>(m)) {
                        in->setTextValue("Test template");
                        in->accept();
                    } else {
                        m->grab().save(QDir::homePath() + "/shots/modal-" + QString::number(QDateTime::currentMSecsSinceEpoch()) + ".png");
                        if (auto* d = qobject_cast<QDialog*>(m))
                            d->accept();
                    }
                });
                poll.start();
                QMetaObject::invokeMethod(&td, "saveTemplate", Qt::DirectConnection);
                QApplication::processEvents();
                td.grab().save(prefix + "-templates-saved.png");
                if (auto* combo = td.findChild<QComboBox*>()) {
                    combo->setCurrentIndex((combo->currentIndex() + 1) % combo->count());
                    qInfo() << "TEMPLATE-TEST applying to" << combo->currentText();
                }
                QMetaObject::invokeMethod(&td, "applyTemplate", Qt::DirectConnection);
                QApplication::processEvents();
                td.grab().save(prefix + "-templates-applied.png");
                QMetaObject::invokeMethod(&td, "deleteTemplate", Qt::DirectConnection);
                QApplication::processEvents();
                td.grab().save(prefix + "-templates-deleted.png");
                poll.stop();
                td.hide();
            }
            SyncModpackDialog dlg(this, QString());
            dlg.show();
            QApplication::processEvents();
            dlg.grab().save(prefix + "-sync.png");
            dlg.hide();
            {
                QList<CommandBar::Entry> cmds;
                for (const auto& a : { ui->actionAddInstance, ui->actionLaunchInstance, ui->actionSyncModpack, ui->actionSettings })
                    cmds.append({ a->text().remove('&'), tr("main window"), [a] { a->trigger(); } });
                CommandBar cb(this, cmds);
                cb.show();
                QApplication::processEvents();
                cb.grab().save(prefix + "-commandbar.png");
                cb.hide();
            }
            {
                ConfirmDialog cfd(this, tr("Remove 14 file(s) from the target?"),
                                  tr("They are moved into the target's backup folder, so this can be undone from there."), tr("Sync and remove"));
                cfd.show();
                QApplication::processEvents();
                cfd.grab().save(prefix + "-confirm.png");
                cfd.hide();
            }
            {
                CrashAnalysisDialog cd(CrashAnalyzer::analyzeAll({ "Caused by: java.lang.NoClassDefFoundError: com/example/coolmod/Thing\nMod 'Sodium Extra' requires mod sodium, which is missing!\njava.lang.OutOfMemoryError: Java heap space" }), { "latest.log" }, this);
                cd.show();
                QApplication::processEvents();
                cd.grab().save(prefix + "-crash.png");
                cd.hide();
            }
            if (auto* mi = m_selectedInstance) {
                HealthDialog hd(mi, this);
                hd.show();
                QApplication::processEvents();
                hd.grab().save(prefix + "-health.png");
                hd.hide();
            }
            if (m_selectedInstance) {
                CompareDialog cdl(m_selectedInstance, this);
                cdl.show();
                QApplication::processEvents();
                cdl.grab().save(prefix + "-compare.png");
                cdl.hide();
            }
            if (m_selectedInstance) {
                StorageDialog sd(m_selectedInstance->name(), m_selectedInstance->gameRoot(), this);
                sd.show();
                QApplication::processEvents();
                sd.grab().save(prefix + "-storage.png");
                sd.hide();
            }
            // Developer aid: ELYSIUM_SYNC_TEST=1 performs a real sync (plan+apply)
            // between the first two instances and prints the result to stderr.
            if (qEnvironmentVariableIsSet("ELYSIUM_SYNC_TEST") && APPLICATION->instances()->count() >= 2) {
                using namespace ModpackSync;
                const QString src = APPLICATION->instances()->at(0)->gameRoot();
                const QString dst = APPLICATION->instances()->at(1)->gameRoot();
                Categories cats = allCategories();
                ModpackSync::Plan p = ModpackSync::plan(src, dst, cats, ModpackSync::Mode::AddAndUpdate);
                ModpackSync::Result r = ModpackSync::apply(src, dst, p);
                fprintf(stderr, "ELYSIUM_SYNC_TEST: %s -> %s | plan add=%d upd=%d del=%d bytes=%lld | result added=%d updated=%d removed=%d failed=%d\n",
                        src.toUtf8().constData(), dst.toUtf8().constData(), p.count(ActionKind::Add), p.count(ActionKind::Update),
                        p.count(ActionKind::Remove), (long long)p.bytesToCopy(), r.added, r.updated, r.removed, r.failed);
                for (const auto& e : r.errors)
                    fprintf(stderr, "ELYSIUM_SYNC_TEST error: %s\n", e.toUtf8().constData());
                // Edge cases: (1) changed source file -> update + backup, (2) extra target file + Mirror -> remove + backup,
                // (3) second run -> already in sync.
                {
                    QFile f(src + "/options.txt");
                    if (f.open(QIODevice::WriteOnly | QIODevice::Append)) { f.write("\nfov:90.0\n"); f.close(); }
                    QFile x(dst + "/mods/extra-only-in-target.jar");
                    if (x.open(QIODevice::WriteOnly)) { x.write("extra"); x.close(); }
                    struct Case { const char* name; ModpackSync::Mode m; };
                    const Case cases[] = { { "addonly", ModpackSync::Mode::AddOnly }, { "mirror", ModpackSync::Mode::Mirror }, { "again", ModpackSync::Mode::Mirror } };
                    for (const auto& c : cases) {
                        auto p2 = ModpackSync::plan(src, dst, cats, c.m);
                        auto r2 = ModpackSync::apply(src, dst, p2);
                        fprintf(stderr, "ELYSIUM_SYNC_EDGE %s: plan add=%d upd=%d del=%d | result added=%d updated=%d removed=%d failed=%d\n", c.name,
                                p2.count(ActionKind::Add), p2.count(ActionKind::Update), p2.count(ActionKind::Remove), r2.added, r2.updated, r2.removed, r2.failed);
                    }
                    fprintf(stderr, "ELYSIUM_SYNC_EDGE backup dir exists=%d extra-still-in-mods=%d\n", int(QDir(dst + "/.elysium-sync-backup").exists()),
                            int(QFile::exists(dst + "/mods/extra-only-in-target.jar")));
                }
            }
            // New instance dialog and About dialog
            {
                NewInstanceDialog nid(QString(), QString(), {}, this);
                nid.resize(900, 640);
                nid.show();
                QApplication::processEvents();
                nid.grab().save(prefix + "-newinstance.png");
                nid.hide();
                AboutDialog about(this);
                about.show();
                QApplication::processEvents();
                about.grab().save(prefix + "-about.png");
                about.hide();
            }
            // Settings dialog
            if (APPLICATION->globalSettingsProvider()) {
                PageDialog settings(APPLICATION->globalSettingsProvider(), "global-settings", this);
                settings.resize(960, 640);
                settings.show();
                QApplication::processEvents();
                settings.grab().save(prefix + "-settings.png");
                settings.close();
            }
            // Instance window for the first instance
            BaseInstance* firstInst = APPLICATION->instances()->count() > 0 ? APPLICATION->instances()->at(0) : nullptr;
            if (firstInst) {
                auto inst = dynamic_cast<MinecraftInstance*>(firstInst);
                if (inst) {
                    InstanceWindow iw(inst, this);
                    iw.resize(960, 640);
                    iw.show();
                    QApplication::processEvents();
                    iw.grab().save(prefix + "-instance.png");
                    { QFile qf("/tmp/qss.txt"); if (qf.open(QIODevice::WriteOnly)) qf.write(qApp->styleSheet().toUtf8()); }
                    if (qEnvironmentVariableIsSet("ELYSIUM_ALL_PAGES")) {
                        const QStringList pages = { "version", "mods", "resourcepacks", "shaderpacks", "notes", "worlds", "servers", "screenshots", "settings", "logs" };
                        for (const auto& pg : pages) {
                            iw.selectPage(pg);
                            QApplication::processEvents();
                            // let the selection pill glide settle before grabbing
                            { QEventLoop settle; QTimer::singleShot(320, &settle, &QEventLoop::quit); settle.exec(); }
                            iw.grab().save(prefix + "-page-" + pg + ".png");
                        }
                    }
                }
            }
            QApplication::quit();
        });
    }
}

MainWindow::~MainWindow() {}

void MainWindow::paintEvent(QPaintEvent* event)
{
    static const bool perf = qEnvironmentVariableIsSet("ELYSIUM_PERF");
    static int count = 0;
    QElapsedTimer perfT;
    if (perf)
        perfT.start();
    struct PerfLog {
        bool on;
        QElapsedTimer& t;
        int& n;
        const QRegion& r;
        MainWindow* w;
        ~PerfLog()
        {
            if (on) {
                const QRect br = r.boundingRect();
                // Which child sits under the repainted patch: the size alone does not say what is busy.
                const QWidget* hit = w->childAt(br.center());
                QString who = hit ? hit->metaObject()->className() : QString("-");
                for (const QWidget* p2 = hit; p2 && p2 != w; p2 = p2->parentWidget())
                    who += "|" + QString(p2->metaObject()->className()) + (p2->objectName().isEmpty() ? QString() : "#" + p2->objectName());
                fprintf(stderr, "PERF MainWindow paint #%d %.2f ms rect=%d,%d %dx%d child=%s\n", ++n, t.nsecsElapsed() / 1e6, br.x(), br.y(),
                        br.width(), br.height(), qPrintable(who));
            }
        }
    } perfLog{perf, perfT, count, event->region(), this};
    QMainWindow::paintEvent(event);
    // A translucent top level window has no system background, and once Qt marks the window
    // translucent the style sheet's QMainWindow background is not painted at all: the page came out
    // fully see-through, with light text sitting straight on whatever was behind the window. Paint
    // the window base here instead, at the alpha the user picked, so the desktop shows through by
    // exactly that amount and by nothing more.
    ElysiumTheme::paintWindowBase(this);
}

QMenu* MainWindow::createPopupMenu()
{
    QMenu* filteredMenu = QMainWindow::createPopupMenu();
    filteredMenu->removeAction(ui->mainToolBar->toggleViewAction());

    filteredMenu->addAction(ui->actionToggleStatusBar);
    filteredMenu->addAction(ui->actionLockToolbars);

    return filteredMenu;
}
void MainWindow::setStatusBarVisibility(bool state)
{
    statusBar()->setVisible(state);
    APPLICATION->settings()->set("StatusBarVisible", state);
}
void MainWindow::lockToolbars(bool state)
{
    ui->mainToolBar->setMovable(!state);
    ui->instanceToolBar->setMovable(!state);
    ui->newsToolBar->setMovable(!state);
    APPLICATION->settings()->set("ToolbarsLocked", state);
}

void MainWindow::konamiTriggered()
{
    QString gradient =
        " stop:0 rgba(125, 0, 0, 255), stop:0.166 rgba(125, 125, 0, 255), stop:0.333 rgba(0, 125, 0, 255), stop:0.5 rgba(0, 125, 125, "
        "255), stop:0.666 rgba(0, 0, 125, 255), stop:0.833 rgba(125, 0, 125, 255), stop:1 rgba(125, 0, 0, 255));";
    QString stylesheet = "background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0," + gradient;
    if (ui->mainToolBar->styleSheet() == stylesheet) {
        ui->mainToolBar->setStyleSheet("");
        ui->instanceToolBar->setStyleSheet("");
        ui->centralWidget->setStyleSheet("");
        ui->newsToolBar->setStyleSheet("");
        ui->statusBar->setStyleSheet("");
        qDebug() << "Super Secret Mode DEACTIVATED!";
    } else {
        ui->mainToolBar->setStyleSheet(stylesheet);
        ui->instanceToolBar->setStyleSheet("background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1," + gradient);
        ui->centralWidget->setStyleSheet("background-color: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:1," + gradient);
        ui->newsToolBar->setStyleSheet(stylesheet);
        ui->statusBar->setStyleSheet(stylesheet);
        qDebug() << "Super Secret Mode ACTIVATED!";
    }
}

// TEMP DEBUG: dump the widget chain under a point so we can name the blue panel.

void MainWindow::showInstanceContextMenu(const QPoint& pos)
{
    auto* menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    QList<QAction*> actions;

    auto* actionSep = new QAction("", menu);
    actionSep->setSeparator(true);

    bool onInstance = view->indexAt(pos).isValid();
    if (onInstance) {
        // reuse the file menu actions
        actions = ui->fileMenu->actions();

        // remove the add instance action, launcher settings action and close action
        actions.removeFirst();
        actions.removeLast();
        actions.removeLast();

        actions.prepend(ui->actionChangeInstIcon);
        actions.prepend(ui->actionRenameInstance);

        // HIG menus group by what the actions do, with a separator between groups.
        {
            auto insertSepAfter = [&](QAction* after) {
                const int at = actions.indexOf(after);
                if (at < 0)
                    return;
                auto* sep = new QAction(menu);
                sep->setSeparator(true);
                actions.insert(at + 1, sep);
            };
            insertSepAfter(ui->actionChangeInstIcon);
            insertSepAfter(ui->actionChangeInstGroup);
        }

        // Elysium: the right-hand detail card that used to hold these is gone (the page is sidebar
        // and top bar only), so the three instance tools live in this menu instead of nowhere.
        {
            auto insertBeforeDelete = [&](QAction* act) {
                const int at = actions.indexOf(ui->actionDeleteInstance);
                if (at >= 0)
                    actions.insert(at, act);
                else
                    actions.append(act);
            };
            auto* toolsSep = new QAction(menu);
            toolsSep->setSeparator(true);
            insertBeforeDelete(toolsSep);
            auto* storageAct = new QAction(tr("Storage..."), menu);
            connect(storageAct, &QAction::triggered, this, [this] {
                if (!m_selectedInstance)
                    return;
                SheetOverlay::present(new StorageDialog(m_selectedInstance->name(), m_selectedInstance->gameRoot(), this), ui->centralWidget);
            });
            insertBeforeDelete(storageAct);
            auto* healthAct = new QAction(tr("Health Check..."), menu);
            connect(healthAct, &QAction::triggered, this, [this] {
                if (!m_selectedInstance)
                    return;
                SheetOverlay::present(new HealthDialog(m_selectedInstance, this), ui->centralWidget);
            });
            insertBeforeDelete(healthAct);
            auto* compareAct = new QAction(tr("Compare Mods..."), menu);
            connect(compareAct, &QAction::triggered, this, [this] {
                if (!m_selectedInstance)
                    return;
                SheetOverlay::present(new CompareDialog(m_selectedInstance, this), ui->centralWidget);
            });
            insertBeforeDelete(compareAct);
            // The destructive action sits on its own, never in a group with a harmless one.
            {
                const int at = actions.indexOf(ui->actionDeleteInstance);
                if (at >= 0) {
                    auto* sep = new QAction(menu);
                    sep->setSeparator(true);
                    actions.insert(at, sep);
                }
            }
        }

        // add header
        actions.prepend(actionSep);
        auto* actionVoid = new QAction(m_selectedInstance->name(), menu);
        actionVoid->setEnabled(false);
        actions.prepend(actionVoid);
    } else {
        auto group = view->groupNameAt(pos);

        auto* actionVoid = new QAction(group.isNull() ? BuildConfig.LAUNCHER_DISPLAYNAME : group, menu);
        actionVoid->setEnabled(false);

        auto* actionCreateInstance = new QAction(tr("&Create instance"), menu);
        actionCreateInstance->setToolTip(ui->actionAddInstance->toolTip());
        if (!group.isNull()) {
            QVariantMap instanceActionData;
            instanceActionData["group"] = group;
            actionCreateInstance->setData(instanceActionData);
        }

        connect(actionCreateInstance, &QAction::triggered, this, &MainWindow::on_actionAddInstance_triggered);

        actions.prepend(actionSep);
        actions.prepend(actionVoid);
        actions.append(actionCreateInstance);
        if (!group.isNull()) {
            auto* actionDeleteGroup = new QAction(tr("&Delete group"), menu);
            connect(actionDeleteGroup, &QAction::triggered, this, [this, group] { deleteGroup(group); });
            actions.append(actionDeleteGroup);

            auto* actionRenameGroup = new QAction(tr("&Rename group"), menu);
            connect(actionRenameGroup, &QAction::triggered, this, [this, group] { renameGroup(group); });
            actions.append(actionRenameGroup);

            QAction* actionChangeGroupIcon = new QAction(tr("Change group &icon"), this);
            connect(actionChangeGroupIcon, &QAction::triggered, this, [this, group] { setGroupIcon(group); });
            actions.append(actionChangeGroupIcon);

            if (!APPLICATION->instances()->getGroupIconKey(group).isEmpty()) {
                QAction* actionRemoveGroupIcon = new QAction(tr("Delete &group icon"), this);
                connect(actionRemoveGroupIcon, &QAction::triggered, this, [this, group] { removeGroupIcon(group); });
                actions.append(actionRemoveGroupIcon);
            }
        }
    }
    menu->addActions(actions);
    menu->popup(view->mapToGlobal(pos));
}

void MainWindow::updateDropOverlay(bool visible)
{
    if (!m_dropOverlay)
        return;
    if (visible) {
        m_dropOverlay->setGeometry(rect());
        m_dropOverlay->raise();
        m_dropOverlay->show();
    } else {
        m_dropOverlay->hide();
    }
}

void MainWindow::dragEnterEvent(QDragEnterEvent* event)
{
    if (!event->mimeData()->hasUrls())
        return;
    for (const QUrl& url : event->mimeData()->urls()) {
        if (url.isLocalFile()) {
            event->acceptProposedAction();
            updateDropOverlay(true);
            return;
        }
    }
}

void MainWindow::dragLeaveEvent(QDragLeaveEvent* event)
{
    updateDropOverlay(false);
    QMainWindow::dragLeaveEvent(event);
}

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    if (m_dropOverlay && m_dropOverlay->isVisible())
        m_dropOverlay->setGeometry(rect());
    updateTopSearch();
}

void MainWindow::updateTopSearch()
{
    if (!m_topSearch)
        return;
    // always a small rounded-square magnifier button: no label at any window width
    // ink from the theme's own brightness, never the stylesheet palette: on a translucent
    // window ButtonText can come through dark on dark and the magnifier disappears
    // The theme id is the reliable brightness signal: the widget palette can still carry the
    // pre-theme window colour, which made the magnifier white on the white light-theme tile.
    const QString themeId = APPLICATION->settings()->get("ApplicationTheme").toString();
    const bool dark = !themeId.endsWith("-light");
    QColor ink = dark ? QColor(255, 255, 255) : QColor(0, 0, 0);
    ink.setAlpha(255);
    m_topSearch->setIcon(elysiumSearchGlyph(ink));
    m_topSearch->setIconSize(QSize(18, 18));
    m_topSearch->setText(QString());
    m_topSearch->setFixedSize(34, 34);
    if (m_sidebar) {
        const QPoint tile = m_topSearch->mapTo(this, QPoint(0, 0));
        const int gap = tile.x() - (m_sidebar->mapTo(this, QPoint(0, 0)).x() + m_sidebar->width());
        qInfo() << "elysium search tile gap" << gap << "y" << tile.y() << "h" << m_topSearch->height();
    }
}

void MainWindow::dropEvent(QDropEvent* event)
{
    updateDropOverlay(false);
    for (const QUrl& url : event->mimeData()->urls()) {
        if (!url.isLocalFile())
            continue;
        event->acceptProposedAction();
        importDroppedFile(url.toLocalFile());
        return;
    }
}

void MainWindow::importDroppedFile(const QString& path)
{
    // Open Add Instance on its Import page with the dropped file filled in (the dialog does both).
    addInstance(QUrl::fromLocalFile(path).toString());
}

void MainWindow::openCommandBar()
{
    QList<CommandBar::Entry> entries;
    auto add = [&entries](QAction* action, const QString& title, const QString& hint) {
        if (!action)
            return;
        entries.append({ title, hint, [action] { action->trigger(); } });
    };
    add(ui->actionAddInstance, tr("Add instance"), tr("Create a new Minecraft instance"));
    add(ui->actionLaunchInstance, tr("Launch instance"), tr("Start the selected instance"));
    add(ui->actionEditInstance, tr("Edit instance"), tr("Open the selected instance's settings"));
    add(ui->actionSyncModpack, tr("Sync modpack"), tr("Copy mods and config between instances"));
    entries.append({ tr("Templates"), tr("Save a setup and apply it to other instances"), [this] { SheetOverlay::present(new TemplatesDialog(this, m_selectedInstance ? m_selectedInstance->id() : QString()), ui->centralWidget); } });
    add(ui->actionManageAccounts, tr("Manage accounts"), tr("Sign in or switch accounts"));
    add(ui->actionSettings, tr("Settings"), tr("Launcher settings and appearance"));
    add(ui->actionFoldersButton, tr("Open folders"), tr("Data, instances and logs"));
    add(ui->actionChangeTheme, tr("Change theme"), tr("Pick another Elysium theme"));
    add(ui->actionAbout, tr("About Elysium"), tr("Version, credits and licences"));

    CommandBar::open(this, entries);
}

void MainWindow::applyRailSide()
{
    const bool right = APPLICATION->settings()->get("RailSide").toString() == "right";
    const auto area = right ? Qt::RightToolBarArea : Qt::LeftToolBarArea;
    if (toolBarArea(ui->mainToolBar) != area)
        addToolBar(area, ui->mainToolBar);
    if (auto* split = findChild<QWidget*>("splitFrame")) {
        if (auto* box = qobject_cast<QBoxLayout*>(split->layout()))
            box->setDirection(right ? QBoxLayout::RightToLeft : QBoxLayout::LeftToRight);
    }
}

void MainWindow::updateMainToolBar()
{
    ui->menuBar->setVisible(false);
    // The old icon rail is replaced by the sidebar and must stay hidden. This function ran after every
    // Settings apply and set it visible again: that was the dark slab that showed up over the sidebar.
    ui->mainToolBar->setVisible(false);
}

void MainWindow::updateLaunchButton()
{
    QMenu* launchMenu = ui->actionLaunchInstance->menu();
    if (launchMenu)
        launchMenu->clear();
    else
        launchMenu = new QMenu(this);
    if (m_selectedInstance)
        m_selectedInstance->populateLaunchMenu(launchMenu);
    ui->actionLaunchInstance->setMenu(launchMenu);
}

void MainWindow::updateThemeMenu()
{
    auto* themeMenu = ui->actionChangeTheme->menu();

    if (themeMenu) {
        themeMenu->deleteLater();
    }
    themeMenu = new QMenu(this);

    auto themes = APPLICATION->themeManager()->getValidApplicationThemes();

    auto currentThemeID = APPLICATION->settings()->get("ApplicationTheme").toString();
    for (auto* theme : themes) {
        auto* themeAction = new QAction(theme->name(), themeMenu);

        themeAction->setCheckable(true);
        themeAction->setChecked(currentThemeID == theme->id());
        themeAction->setData(theme->id());

        connect(themeAction, &QAction::triggered, APPLICATION, [id = theme->id(), themeMenu]() {
            APPLICATION->themeManager()->setApplicationTheme(id);
            APPLICATION->settings()->set("ApplicationTheme", id);
            for (auto* a : themeMenu->actions()) {
                a->setChecked(a->data().toString() == id);
            }
        });
        themeMenu->addAction(themeAction);
    }

    ui->actionChangeTheme->setMenu(themeMenu);
}

void MainWindow::repopulateAccountsMenu()
{
    ui->accountsMenu->clear();

    // NOTE: this is done so the accounts button text is not set to the accounts menu title
    QMenu* accountsButtonMenu = ui->actionAccountsButton->menu();
    if (accountsButtonMenu) {
        accountsButtonMenu->deleteLater();
    }
    accountsButtonMenu = new QMenu(this);
    ui->actionAccountsButton->setMenu(accountsButtonMenu);

    auto* accounts = APPLICATION->accounts();
    auto defaultAccount = accounts->defaultAccount();

    bool canChangeSkin = defaultAccount && (defaultAccount->accountType() == AccountType::MSA) && !defaultAccount->isActive();
    ui->actionManageSkins->setEnabled(canChangeSkin);

    QString activeProfileId = "";
    if (defaultAccount) {
        // this can be called before accountMenuButton exists
        if (ui->actionAccountsButton) {
            auto profileLabel = profileInUseFilter(defaultAccount->displayName(), defaultAccount->isInUse());
            ui->actionAccountsButton->setText(profileLabel);
        }
    }

    auto* accountsGroup = new QActionGroup(accountsButtonMenu);

    if (accounts->count() <= 0) {
        ui->actionNoAccountsAdded->setEnabled(false);
        ui->accountsMenu->addAction(ui->actionNoAccountsAdded);
    } else {
        // TODO: Nicer way to iterate?
        for (int i = 0; i < accounts->count(); i++) {
            auto account = accounts->at(i);
            auto profileLabel = profileInUseFilter(account->displayName(), account->isInUse());
            auto* action = new QAction(profileLabel, accountsGroup);
            action->setData(i);
            action->setCheckable(true);
            if (defaultAccount == account) {
                action->setChecked(true);
            }

            auto face = account->getFace();
            if (!face.isNull()) {
                action->setIcon(face);
            } else {
                action->setIcon(QIcon::fromTheme("noaccount"));
            }

            const int highestNumberKey = 9;
            if (i < highestNumberKey) {
                action->setShortcut(QKeySequence(tr("Ctrl+%1").arg(i + 1)));
            }

            ui->accountsMenu->addAction(action);
            connect(action, &QAction::triggered, this, &MainWindow::changeActiveAccount);
        }
    }

    ui->accountsMenu->addSeparator();

    ui->actionNoDefaultAccount->setData(-1);
    ui->actionNoDefaultAccount->setChecked(!defaultAccount);
    ui->actionNoDefaultAccount->setActionGroup(accountsGroup);

    ui->accountsMenu->addAction(ui->actionNoDefaultAccount);

    ui->accountsMenu->addSeparator();
    ui->accountsMenu->addAction(ui->actionManageSkins);
    ui->accountsMenu->addAction(ui->actionManageAccounts);

    accountsButtonMenu->addActions(ui->accountsMenu->actions());
}

void MainWindow::updatesAllowedChanged(bool allowed)
{
    if (!APPLICATION->updaterEnabled()) {
        return;
    }
    ui->actionCheckUpdate->setEnabled(allowed);
}

/*
 * Assumes the sender is a QAction
 */
void MainWindow::changeActiveAccount()
{
    QAction* sAction = (QAction*)sender();

    // Profile's associated Mojang username
    if (sAction->data().typeId() != QMetaType::Int)
        return;

    QVariant action_data = sAction->data();
    bool valid = false;
    int index = action_data.toInt(&valid);
    if (!valid) {
        index = -1;
    }
    auto accounts = APPLICATION->accounts();
    accounts->setDefaultAccount(index == -1 ? nullptr : accounts->at(index));
    defaultAccountChanged();
}

void MainWindow::defaultAccountChanged()
{
    repopulateAccountsMenu();

    MinecraftAccountPtr account = APPLICATION->accounts()->defaultAccount();
    if (m_sidebar) {
        if (account && account->profileName() != "")
            m_sidebar->setAccount(account->profileName(), account->getFace(64, 64));
        else
            m_sidebar->setAccount(QString(), QPixmap());
    }

    // FIXME: this needs adjustment for MSA
    if (account && account->profileName() != "") {
        auto profileLabel = profileInUseFilter(account->displayName(), account->isInUse());
        ui->actionAccountsButton->setText(profileLabel);
        auto face = account->getFace();
        if (face.isNull()) {
            ui->actionAccountsButton->setIcon(QIcon::fromTheme("noaccount"));
        } else {
            ui->actionAccountsButton->setIcon(face);
        }
        return;
    }

    // Set the icon to the "no account" icon.
    ui->actionAccountsButton->setIcon(QIcon::fromTheme("noaccount"));
    ui->actionAccountsButton->setText(tr("Accounts"));
}

bool MainWindow::eventFilter(QObject* obj, QEvent* ev)
{
    if (obj == view) {
        if (ev->type() == QEvent::KeyPress) {
            secretEventFilter->input(ev);
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(ev);
            switch (keyEvent->key()) {
                    /*
                case Qt::Key_Enter:
                case Qt::Key_Return:
                    activateInstance(m_selectedInstance);
                    return true;
                    */
                case Qt::Key_Delete:
                    on_actionDeleteInstance_triggered();
                    return true;
                case Qt::Key_F5:
                    refreshInstances();
                    return true;
                case Qt::Key_F2:
                    on_actionRenameInstance_triggered();
                    return true;
                default:
                    break;
            }
        }
    }
    return QMainWindow::eventFilter(obj, ev);
}

void MainWindow::updateNewsLabel()
{
    if (m_newsChecker->isLoadingNews()) {
        newsLabel->setText(tr("Loading news..."));
        newsLabel->setEnabled(false);
        ui->actionMoreNews->setVisible(false);
    } else {
        QList<NewsEntryPtr> entries = m_newsChecker->getNewsEntries();
        if (entries.length() > 0) {
            newsLabel->setText(entries[0]->title);
            newsLabel->setEnabled(true);
            ui->actionMoreNews->setVisible(true);
        } else {
            newsLabel->setText(tr("No news available."));
            newsLabel->setEnabled(false);
            ui->actionMoreNews->setVisible(false);
        }
    }
}

void MainWindow::onCatToggled(bool state)
{
    setCatBackground(state);
    APPLICATION->settings()->set("TheCat", state);
}

void MainWindow::setCatBackground(bool enabled)
{
    view->setPaintCat(enabled);
    view->viewport()->repaint();
}

void MainWindow::updateCatState()
{
    SettingsObject* settings = APPLICATION->settings();
    const bool catEnabled = settings->get("EnableCat").toBool();
    bool catVisible = settings->get("TheCat").toBool();
    if (!catEnabled && catVisible) {
        settings->set("TheCat", false);
        catVisible = false;
    }

    ui->actionCAT->setVisible(catEnabled);
    m_catSeparator->setVisible(catEnabled);
    ui->actionCAT->setChecked(catVisible);
    setCatBackground(catVisible);
}

void MainWindow::runModalTask(Task* task)
{
    connect(task, &Task::failed, this,
            [this](QString reason) { CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show(); });
    connect(task, &Task::succeeded, this, [this, task]() {
        QStringList warnings = task->warnings();
        if (warnings.count()) {
            CustomMessageBox::selectable(this, tr("Warnings"), warnings.join('\n'), QMessageBox::Warning)->show();
        }
    });
    ProgressDialog loadDialog(this);
    loadDialog.showSkipButton();
    loadDialog.execWithTask(task);
}

void MainWindow::instanceFromInstanceTask(InstanceTask* rawTask)
{
    unique_qobject_ptr<Task> task(APPLICATION->instances()->wrapInstanceTask(rawTask));
    runModalTask(task.get());
}

void MainWindow::on_actionCopyInstance_triggered()
{
    if (!m_selectedInstance)
        return;

    // Elysium: the copy dialog is a sheet inside the window, so it returns at once and the copy
    // itself runs from the accepted handler.
    auto* copyInstDlg = new CopyInstanceDialog(m_selectedInstance, this);
    connect(copyInstDlg, &QDialog::accepted, this, [this, copyInstDlg] {
        auto copyTask = new InstanceCopyTask(m_selectedInstance, copyInstDlg->getChosenOptions());
        copyTask->setName(copyInstDlg->instName());
        copyTask->setGroup(copyInstDlg->instGroup());
        copyTask->setIcon(copyInstDlg->iconKey());
        unique_qobject_ptr<Task> task(APPLICATION->instances()->wrapInstanceTask(copyTask));
        runModalTask(task.get());
    });
    SheetOverlay::present(copyInstDlg, ui->centralWidget);
}

void MainWindow::addInstance(const QString& url, const QMap<QString, QString>& extra_info)
{
    QString groupName;
    do {
        QObject* obj = sender();
        if (!obj)
            break;
        QAction* action = qobject_cast<QAction*>(obj);
        if (!action)
            break;
        auto map = action->data().toMap();
        if (!map.contains("group"))
            break;
        groupName = map["group"].toString();
    } while (0);

    if (groupName.isEmpty()) {
        groupName = APPLICATION->settings()->get("LastUsedGroupForNewInstance").toString();
    }

    auto* newInstDlg = new NewInstanceDialog(groupName, url, extra_info, this);
    if (!SheetOverlay::run(newInstDlg, ui->centralWidget))
        return;

    APPLICATION->settings()->set("LastUsedGroupForNewInstance", newInstDlg->instGroup());
    APPLICATION->settings()->set("LastUsedInstDirForNewInstance", newInstDlg->instDir());

    InstanceTask* creationTask = newInstDlg->extractTask();
    if (creationTask) {
        instanceFromInstanceTask(creationTask);
    }
}

void MainWindow::on_actionAddInstance_triggered()
{
    addInstance();
}

void MainWindow::on_actionSyncModpack_triggered()
{
    // Elysium: the sync sheet belongs to the window, not to the desktop
    SheetOverlay::present(new SyncModpackDialog(this, m_selectedInstance ? m_selectedInstance->id() : QString()), ui->centralWidget);
}

void MainWindow::processURLs(QList<QUrl> urls)
{
    // NOTE: This loop only processes one dropped file!
    for (auto& url : urls) {
        if (url.isEmpty() || url.toString().trimmed().isEmpty())
            continue;

        qDebug() << "Processing" << url;

        // The isLocalFile() check below doesn't work as intended without an explicit scheme.
        if (url.scheme().isEmpty())
            url.setScheme("file");

        ModPlatform::IndexedVersion version;
        QMap<QString, QString> extra_info;
        QUrl local_url;
        if (!url.isLocalFile()) {  // download the remote resource and identify
            if (url.scheme().compare("modrinth", Qt::CaseInsensitive) == 0) {
                const auto packId = ModrinthAPI::getModpackIdFromUrl(url);
                if (!packId.isEmpty()) {
                    extra_info.insert("pack_id", packId);
                    addInstance(url.toString(), extra_info);
                } else {
                    CustomMessageBox::selectable(
                        this, tr("Error"),
                        tr("Unsupported Modrinth link.\n\nElysium Launcher currently only supports modpack links such as "
                           "modrinth://modpack/fabulously-optimized."),
                        QMessageBox::Critical)
                        ->show();
                }
                continue;
            }

            const bool isExternalURLImport = (url.host().toLower() == "import") || (url.path().startsWith("/import", Qt::CaseInsensitive));

            QUrl dl_url;
            if (url.scheme() == "curseforge" || (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME && url.host() == "install")) {
                // need to find the download link for the modpack / resource
                // format of url curseforge://install?addonId=IDHERE&fileId=IDHERE
                // format of url binaryname://install?platform=curseforge&addonId=IDHERE&fileId=IDHERE
                QUrlQuery query(url);

                // check if this is a binaryname:// url
                if (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME) {
                    // check this is an curseforge platform request
                    if (query.queryItemValue("platform").toLower() != "curseforge") {
                        qDebug() << "Invalid mod distribution platform:" << query.queryItemValue("platform");
                        continue;
                    }
                }

                if (query.allQueryItemValues("addonId").isEmpty() || query.allQueryItemValues("fileId").isEmpty()) {
                    qDebug() << "Invalid curseforge link:" << url;
                    continue;
                }

                auto addonId = query.allQueryItemValues("addonId")[0];
                auto fileId = query.allQueryItemValues("fileId")[0];

                extra_info.insert("pack_id", addonId);
                extra_info.insert("pack_version_id", fileId);

                auto [job, array] = FlameAPI::getFile(addonId, fileId);

                connect(job.get(), &Task::failed, this, [this](const QString& reason) {
                    CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show();
                });
                connect(job.get(), &Task::succeeded, this, [this, array, addonId, fileId, &dl_url, &version] {
                    qDebug() << "Returned CFURL Json:\n" << array->toStdString().c_str();
                    auto doc = Json::requireDocument(*array);
                    if (!doc) {
                        CustomMessageBox::selectable(this, tr("Error"), doc.error(), QMessageBox::Critical)->show();
                        return;
                    }
                    auto data = doc->object()["data"].toObject();
                    // No way to find out if it's a mod or a modpack before here
                    // And also we need to check if it ends with .zip, instead of any better way
                    auto versionRes = FlameMod::loadIndexedPackVersion(data);
                    if (!versionRes) {
                        CustomMessageBox::selectable(this, tr("Error"), versionRes.error(), QMessageBox::Critical)->show();
                        return;
                    }
                    version = versionRes.value();
                    auto fileName = version.fileName;

                    // Have to use ensureString then use QUrl to get proper url encoding
                    dl_url = QUrl(version.downloadUrl);
                    if (!dl_url.isValid()) {
                        CustomMessageBox::selectable(
                            this, tr("Error"),
                            tr("The modpack, mod, or resource %1 is blocked for third-parties! Please download it manually.").arg(fileName),
                            QMessageBox::Critical)
                            ->show();
                        return;
                    }
                });

                {  // drop stack
                    ProgressDialog dlUrlDialod(this);
                    dlUrlDialod.showSkipButton();
                    dlUrlDialod.execWithTask(job.get());
                }

            } else if (url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME && !isExternalURLImport) {
                QVariantMap receivedData;
                const QUrlQuery query(url.query());
                const auto items = query.queryItems();
                for (auto it = items.begin(), end = items.end(); it != end; ++it)
                    receivedData.insert(it->first, it->second);
                emit APPLICATION->oauthReplyRecieved(receivedData);
                continue;
            } else if ((url.scheme() == "prismlauncher" || url.scheme() == BuildConfig.LAUNCHER_APP_BINARY_NAME) && isExternalURLImport) {
                // PrismLauncher URL protocol modpack import
                // works for any prism fork
                // preferred import format: prismlauncher://import?url=ENCODED
                const auto host = url.host().toLower();
                const auto path = url.path();

                QString encodedTarget;

                {
                    QUrlQuery query(url);
                    const auto values = query.allQueryItemValues("url");
                    if (!values.isEmpty()) {
                        encodedTarget = values.first();
                    }
                }

                // alternative import format: prismlauncher://import/ENCODED
                if (encodedTarget.isEmpty()) {
                    QString p = path;

                    if (p.startsWith("/import/", Qt::CaseInsensitive)) {
                        p = p.mid(QString("/import/").size());
                    } else if (host == "import" && p.startsWith("/")) {
                        p = p.mid(1);
                    }

                    if (!p.isEmpty() && p != "/import") {
                        encodedTarget = p;
                    }
                }

                if (encodedTarget.isEmpty()) {
                    CustomMessageBox::selectable(this, tr("Error"), tr("Invalid import link: missing 'url' parameter."),
                                                 QMessageBox::Critical)
                        ->show();
                    continue;
                }

                const QString decodedStr = QUrl::fromPercentEncoding(encodedTarget.toUtf8()).trimmed();

                QUrl target = QUrl::fromUserInput(decodedStr);

                // Validate: only allow http(s)
                if (!target.isValid() || (target.scheme() != "https" && target.scheme() != "http")) {
                    CustomMessageBox::selectable(this, tr("Error"), tr("Invalid import link: URL must be http(s)."), QMessageBox::Critical)
                        ->show();
                    continue;
                }

                const auto res = QMessageBox::question(
                    this, tr("Install modpack"),
                    tr("Do you want to download and import a modpack from:\n%1\n\nURL:\n%2").arg(target.host(), target.toString()),
                    QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
                if (res != QMessageBox::Yes) {
                    continue;
                }

                dl_url = target;
            } else {
                dl_url = url;
            }

            if (!dl_url.isValid()) {
                continue;  // no valid url to download this resource
            }

            const QString path = dl_url.host() + '/' + dl_url.path();
            auto entry = APPLICATION->metacache()->resolveEntry("general", path);
            entry->setStale(true);
            auto dl_job = unique_qobject_ptr<NetJob>(new NetJob(tr("Modpack download"), APPLICATION->network()));
            dl_job->addNetAction(Net::ApiRequest::makeCached(dl_url, entry));
            auto archivePath = entry->getFullPath();

            bool dl_success = false;
            connect(dl_job.get(), &Task::failed, this,
                    [this](QString reason) { CustomMessageBox::selectable(this, tr("Error"), reason, QMessageBox::Critical)->show(); });
            connect(dl_job.get(), &Task::succeeded, this, [&dl_success] { dl_success = true; });

            {  // drop stack
                ProgressDialog dlUrlDialod(this);
                dlUrlDialod.showSkipButton();
                dlUrlDialod.execWithTask(dl_job.get());
            }

            if (!dl_success) {
                continue;  // no local file to identify
            }
            local_url = QUrl::fromLocalFile(archivePath);

        } else {
            local_url = url;
        }

        auto localFileName = QDir::toNativeSeparators(local_url.toLocalFile());
        QFileInfo localFileInfo(localFileName);

        if (localFileName.isEmpty() || !localFileInfo.exists()) {
            qDebug() << "Ignoring invalid path" << localFileName;
            continue;
        }

        auto type = ResourceUtils::identify(localFileInfo);

        if (ModPlatform::ResourceTypeUtils::g_VALID_RESOURCES.count(type) == 0) {  // probably instance/modpack
            addInstance(localFileName, extra_info);
            continue;
        }

        if (APPLICATION->instances()->count() <= 0) {
            CustomMessageBox::selectable(this, tr("No instance!"),
                                         tr("No instance available to add the resource to.\nPlease create a new instance before "
                                            "attempting to install this resource again."),
                                         QMessageBox::Critical)
                ->show();
            continue;
        }
        ImportResourceDialog dlg(localFileName, type, this);

        if (dlg.exec() != QDialog::Accepted)
            continue;

        qDebug() << "Adding resource" << localFileName << "to" << dlg.selectedInstanceKey;

        auto inst = APPLICATION->instances()->getInstanceById(dlg.selectedInstanceKey);
        auto minecraftInst = inst;

        switch (type) {
            case ModPlatform::ResourceType::ResourcePack:
                minecraftInst->resourcePackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::TexturePack:
                minecraftInst->texturePackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::DataPack:
                qWarning() << "Importing of Data Packs not supported at this time. Ignoring" << localFileName;
                break;
            case ModPlatform::ResourceType::Mod:
                minecraftInst->loaderModList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::ShaderPack:
                minecraftInst->shaderPackList()->installResourceWithFlameMetadata(localFileName, version);
                break;
            case ModPlatform::ResourceType::World:
                minecraftInst->worldList()->installWorld(localFileInfo);
                break;
            case ModPlatform::ResourceType::Unknown:
            default:
                qDebug() << "Can't Identify" << localFileName << "Ignoring it.";
                break;
        }
    }
}

void MainWindow::on_actionREDDIT_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.SUBREDDIT_URL));
}

void MainWindow::on_actionDISCORD_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.DISCORD_URL));
}

void MainWindow::on_actionMATRIX_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.MATRIX_URL));
}

void MainWindow::on_actionChangeInstIcon_triggered()
{
    if (!m_selectedInstance)
        return;

    IconPickerDialog dlg(this);
    dlg.execWithSelection(m_selectedInstance->iconKey());
    if (dlg.result() == QDialog::Accepted) {
        m_selectedInstance->setIconKey(dlg.selectedIconKey);
        auto icon = APPLICATION->icons()->getIcon(dlg.selectedIconKey);
        ui->actionChangeInstIcon->setIcon(icon);
        m_changeIconButton->setIcon(icon);
    }
}

void MainWindow::iconUpdated(QString icon)
{
    if (icon == m_currentInstIcon) {
        updateInstanceToolIcon(icon);
    }
}

void MainWindow::updateInstanceToolIcon(QString new_icon)
{
    m_currentInstIcon = new_icon;
    auto icon = APPLICATION->icons()->getIcon(m_currentInstIcon);
    ui->actionChangeInstIcon->setIcon(icon);
    m_changeIconButton->setIcon(icon);
}

void MainWindow::setSelectedInstanceById(const QString& id)
{
    if (id.isNull())
        return;
    const QModelIndex index = APPLICATION->instances()->getInstanceIndexById(id);
    if (index.isValid()) {
        QModelIndex selectionIndex = proxymodel->mapFromSource(index);
        view->selectionModel()->setCurrentIndex(selectionIndex, QItemSelectionModel::ClearAndSelect);
        updateStatusCenter();
    }
}

void MainWindow::on_actionChangeInstGroup_triggered()
{
    if (!m_selectedInstance)
        return;

    InstanceId instId = m_selectedInstance->id();
    QString src(APPLICATION->instances()->getInstanceGroup(instId));

    QStringList groups = APPLICATION->instances()->getGroups();
    groups.prepend("");
    int index = groups.indexOf(src);
    bool ok = false;
    QString dst = SheetOverlay::inputItem(ui->centralWidget, tr("Group name"), tr("Enter a new group name."), groups, index, &ok);
    dst = dst.simplified();

    if (ok) {
        APPLICATION->instances()->setInstanceGroup(instId, dst);
    }
}

void MainWindow::deleteGroup(QString group)
{
    Q_ASSERT(!group.isEmpty());

    if (ConfirmDialog::ask(this, tr("Delete group '%1'?").arg(group), tr("The instances stay; only the group is removed."),
                           tr("Delete")))
        APPLICATION->instances()->deleteGroup(group);
}

void MainWindow::setGroupIcon(QString group)
{
    Q_ASSERT(!group.isEmpty());

    InstanceList* instances = APPLICATION->instances();

    IconPickerDialog dlg(this);
    dlg.execWithSelection(instances->getGroupIconKey(group));

    if (dlg.result() == QDialog::Accepted) {
        instances->setGroupIconKey(group, dlg.selectedIconKey);
        view->updateGeometries();
        view->viewport()->update();
    }
}

void MainWindow::removeGroupIcon(QString group)
{
    Q_ASSERT(!group.isEmpty());

    InstanceList* instances = APPLICATION->instances();
    instances->setGroupIconKey(group, "");
    view->updateGeometries();
    view->viewport()->update();
}

void MainWindow::renameGroup(QString group)
{
    Q_ASSERT(!group.isEmpty());

    QString name = QInputDialog::getText(this, tr("Rename group"), tr("Enter a new group name."), QLineEdit::Normal, group);
    name = name.simplified();
    if (name.isNull() || name == group)
        return;

    const bool empty = name.isEmpty();
    const bool duplicate = APPLICATION->instances()->getGroups().contains(name, Qt::CaseInsensitive) && group.toLower() != name.toLower();

    if (empty || duplicate) {
        QMessageBox::warning(this, tr("Cannot rename group"), empty ? tr("Cannot set empty name.") : tr("Group already exists. :/"));
        return;
    }

    APPLICATION->instances()->renameGroup(group, name);
}

void MainWindow::undoTrashInstance()
{
    if (!APPLICATION->instances()->undoTrashInstance())
        QMessageBox::warning(
            this, tr("Failed to undo trashing instance"),
            tr("Some instances and shortcuts could not be restored.\nPlease check your trashbin to manually restore them."));
    ui->actionUndoTrashInstance->setEnabled(APPLICATION->instances()->trashedSomething());
}

void MainWindow::on_actionViewLauncherRootFolder_triggered()
{
    DesktopServices::openPath(".");
}

void MainWindow::on_actionViewInstanceFolder_triggered()
{
    QString str = APPLICATION->settings()->get("InstanceDir").toString();
    DesktopServices::openPath(str);
}

void MainWindow::on_actionViewCentralModsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("CentralModsDir").toString(), true);
}

void MainWindow::on_actionViewSkinsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("SkinsDir").toString(), true);
}

void MainWindow::on_actionViewIconThemeFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getIconThemesFolder().path(), true);
}

void MainWindow::on_actionViewWidgetThemeFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getApplicationThemesFolder().path(), true);
}

void MainWindow::on_actionViewCatPackFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->themeManager()->getCatPacksFolder().path(), true);
}

void MainWindow::on_actionViewIconsFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->icons()->getDirectory(), true);
}

void MainWindow::on_actionViewLogsFolder_triggered()
{
    DesktopServices::openPath("logs", true);
}

void MainWindow::on_actionViewJavaFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->javaPath(), true);
}

void MainWindow::on_actionViewTemplateFolder_triggered()
{
    DesktopServices::openPath(APPLICATION->settings()->get("TemplateDir").toString(), true);
}

void MainWindow::refreshInstances()
{
    APPLICATION->instances()->loadList();
}

void MainWindow::checkForUpdates()
{
    if (APPLICATION->updaterEnabled()) {
        APPLICATION->triggerUpdateCheck();
    } else {
        qWarning() << "Updater not set up. Cannot check for updates.";
    }
}

void MainWindow::on_actionSettings_triggered()
{
    APPLICATION->ShowGlobalSettings(this, "global-settings");
}

void MainWindow::globalSettingsClosed()
{
    proxymodel->invalidate();
    proxymodel->sort(0);
    updateMainToolBar();
    updateLaunchButton();
    updateThemeMenu();
    updateStatusCenter();
    updateCatState();
    // This needs to be done to prevent UI elements disappearing in the event the config is changed
    // but Prism Launcher exits abnormally, causing the window state to never be saved:
    APPLICATION->settings()->set("MainWindowState", QString::fromUtf8(saveState().toBase64()));
    update();
}

void MainWindow::on_actionEditInstance_triggered()
{
    if (!m_selectedInstance)
        return;

    if (m_selectedInstance->canEdit()) {
        APPLICATION->showInstanceWindow(m_selectedInstance);
    } else {
        CustomMessageBox::selectable(this, tr("Instance not editable"),
                                     tr("This instance is not editable. It may be broken, invalid, or too old. Check logs for details."),
                                     QMessageBox::Critical)
            ->show();
    }
}

void MainWindow::on_actionManageSkins_triggered()
{
    auto account = APPLICATION->accounts()->defaultAccount();

    if (account && (account->accountType() == AccountType::MSA) && !account->isActive()) {
        SheetOverlay::present(new SkinManageDialog(this, account), ui->centralWidget);
    }
}

void MainWindow::on_actionManageAccounts_triggered()
{
    APPLICATION->ShowGlobalSettings(this, "accounts");
}

void MainWindow::on_actionReportBug_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.BUG_TRACKER_URL));
}

void MainWindow::on_actionClearMetadata_triggered()
{
    // This if contains side effects!
    if (!APPLICATION->metacache()->evictAll()) {
        CustomMessageBox::selectable(this, tr("Error"),
                                     tr("Metadata cache clear Failed!\nTo clear the metadata cache manually, press Folders -> Launcher "
                                        "Data, and after closing the launcher delete the folder named \"meta\"\n"),
                                     QMessageBox::Warning)
            ->show();
    }

    APPLICATION->metacache()->SaveNow();
}

#ifdef Q_OS_MACOS
void MainWindow::on_actionAddToPATH_triggered()
{
    auto binaryPath = APPLICATION->applicationFilePath();
    auto targetPath = QString("/usr/local/bin/%1").arg(BuildConfig.LAUNCHER_APP_BINARY_NAME);
    qDebug() << "Symlinking" << binaryPath << "to" << targetPath;

    QStringList args;
    args << "-e";
    args << QString("do shell script \"mkdir -p /usr/local/bin && ln -sf '%1' '%2'\" with administrator privileges")
                .arg(binaryPath, targetPath);
    auto outcome = QProcess::execute("/usr/bin/osascript", args);
    if (!outcome) {
        QMessageBox::information(this, tr("Successfully added %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME),
                                 tr("%1 was successfully added to your PATH. You can now start it by running `%2`.")
                                     .arg(BuildConfig.LAUNCHER_DISPLAYNAME, BuildConfig.LAUNCHER_APP_BINARY_NAME));
    } else {
        QMessageBox::critical(this, tr("Failed to add %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME),
                              tr("An error occurred while trying to add %1 to PATH").arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    }
}
#endif

void MainWindow::on_actionOpenWiki_triggered()
{
    DesktopServices::openUrl(QUrl(BuildConfig.WIKI_URL));
}

void MainWindow::on_actionMoreNews_triggered()
{
    auto entries = m_newsChecker->getNewsEntries();
    NewsDialog news_dialog(entries, this);
    news_dialog.exec();
}

void MainWindow::newsButtonClicked()
{
    auto entries = m_newsChecker->getNewsEntries();
    NewsDialog news_dialog(entries, this);
    news_dialog.toggleArticleList();
    news_dialog.exec();
}

void MainWindow::onCatChanged(int)
{
    setCatBackground(APPLICATION->settings()->get("TheCat").toBool());
}

void MainWindow::on_actionAbout_triggered()
{
    // Elysium: About is a sheet like every other dialog, not a window of its own.
    SheetOverlay::present(new AboutDialog(this), ui->centralWidget);
}

void MainWindow::on_actionDeleteInstance_triggered()
{
    if (!m_selectedInstance) {
        return;
    }

    if (m_selectedInstance->isRunning()) {
        CustomMessageBox::selectable(this, tr("Cannot Delete Running Instance"),
                                     tr("The selected instance is currently running and cannot be deleted. Please stop the instance before "
                                        "attempting to delete it."),
                                     QMessageBox::Warning, QMessageBox::Ok)
            ->exec();
        return;
    }
    auto id = m_selectedInstance->id();

    QString shortcutStr;
    auto shortcuts = m_selectedInstance->shortcuts();
    if (!shortcuts.isEmpty())
        shortcutStr = tr(" and its %n registered shortcut(s)", "", shortcuts.size());
    if (!ConfirmDialog::ask(ui->centralWidget, tr("Remove %1?").arg(m_selectedInstance->name()),
                            tr("Its worlds, mods and settings are deleted. The instance goes to your %1 if possible; if that fails, "
                               "this cannot be undone.%2")
                                .arg(GuiUtil::trashName(), shortcutStr),
                            tr("Remove")))
        return;

    if (!checkLinkedInstances(id, this, tr("Deleting")))
        return;

    if (APPLICATION->instances()->trashInstance(id)) {
        ui->actionUndoTrashInstance->setEnabled(APPLICATION->instances()->trashedSomething());
    } else {
        APPLICATION->instances()->deleteInstance(id);
    }
    APPLICATION->settings()->set("SelectedInstance", QString());
    selectionBad();
}

void MainWindow::on_actionExportInstanceZip_triggered()
{
    if (m_selectedInstance) {
        // Elysium: a sheet inside the window, not a separate frame over it.
        SheetOverlay::present(new ExportInstanceDialog(m_selectedInstance, this), ui->centralWidget);
    }
}

void MainWindow::on_actionExportInstanceMrPack_triggered()
{
    if (m_selectedInstance) {
        SheetOverlay::present(new ExportPackDialog(m_selectedInstance, this), ui->centralWidget);
    }
}

void MainWindow::on_actionExportInstanceFlamePack_triggered()
{
    if (m_selectedInstance) {
        if (auto cmp = m_selectedInstance->getPackProfile()->getComponent("net.minecraft");
            cmp && cmp->getVersionFile() && cmp->getVersionFile()->type == "snapshot") {
            QMessageBox msgBox(this);
            msgBox.setText("Snapshots are currently not supported by CurseForge modpacks.");
            msgBox.exec();
            return;
        }
        SheetOverlay::present(new ExportPackDialog(m_selectedInstance, this, ModPlatform::ResourceProvider::FLAME), ui->centralWidget);
    }
}

void MainWindow::on_actionRenameInstance_triggered()
{
    if (m_selectedInstance) {
        view->edit(view->currentIndex());
    }
}

void MainWindow::on_actionViewSelectedInstFolder_triggered()
{
    if (m_selectedInstance) {
        QString str = m_selectedInstance->instanceRoot();
        DesktopServices::openPath(QFileInfo(str));
    }
}

void MainWindow::closeEvent(QCloseEvent* event)
{
    // Save the window state and geometry.
    APPLICATION->settings()->set("MainWindowState", QString::fromUtf8(saveState().toBase64()));
    APPLICATION->settings()->set("MainWindowGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    event->accept();
    emit isClosing();
}

void MainWindow::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslateUi();
    }
    // The search glyph is baked into a pixmap, so it has to be redrawn when the theme swaps:
    // otherwise it keeps the ink from whichever palette was live when the window was built.
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange) {
        updateTopSearch();
    }
    QMainWindow::changeEvent(event);
}

void MainWindow::instanceActivated(QModelIndex index)
{
    if (!index.isValid())
        return;
    activateInstanceById(index.data(InstanceList::InstanceIDRole).toString());
}

void MainWindow::activateInstanceById(const QString& id)
{
    MinecraftInstance* inst = APPLICATION->instances()->getInstanceById(id);
    if (!inst)
        return;

    if (APPLICATION->settings()->get("EditInstanceOnDoubleClick").toBool()) {
        if (inst->canEdit()) {
            APPLICATION->showInstanceWindow(inst);
        } else {
            CustomMessageBox::selectable(
                this, tr("Instance not editable"),
                tr("This instance is not editable. It may be broken, invalid, or too old. Check logs for details."), QMessageBox::Critical)
                ->show();
        }
        return;
    }
    APPLICATION->launch(inst);
}

void MainWindow::on_actionLaunchInstance_triggered()
{
    if (m_selectedInstance && !m_selectedInstance->isRunning()) {
        APPLICATION->launch(m_selectedInstance);
    }
}

void MainWindow::on_actionKillInstance_triggered()
{
    if (m_selectedInstance && m_selectedInstance->isRunning()) {
        APPLICATION->kill(m_selectedInstance);
    }
}

void MainWindow::on_actionCreateInstanceShortcut_triggered()
{
    if (!m_selectedInstance)
        return;

    auto* shortcutDlg = new CreateShortcutDialog(m_selectedInstance, this);
    if (!SheetOverlay::run(shortcutDlg, ui->centralWidget))
        return;
    shortcutDlg->createShortcut();
}

void MainWindow::taskEnd()
{
    QObject* sender = QObject::sender();
    if (sender == m_versionLoadTask)
        m_versionLoadTask = NULL;

    sender->deleteLater();
}

void MainWindow::startTask(Task* task)
{
    connect(task, &Task::succeeded, this, &MainWindow::taskEnd);
    connect(task, &Task::failed, this, &MainWindow::taskEnd);
    task->start();
}

void MainWindow::instanceChanged(const QModelIndex& current, [[maybe_unused]] const QModelIndex& previous)
{
    if (!current.isValid()) {
        APPLICATION->settings()->set("SelectedInstance", QString());
        selectionBad();
        return;
    }
    if (m_selectedInstance) {
        disconnect(m_selectedInstance, &BaseInstance::runningStatusChanged, this, &MainWindow::refreshCurrentInstance);
        disconnect(m_selectedInstance, &BaseInstance::profilerChanged, this, &MainWindow::refreshCurrentInstance);
    }
    QString id = current.data(InstanceList::InstanceIDRole).toString();
    m_selectedInstance = APPLICATION->instances()->getInstanceById(id);
    if (m_sidebar)
        m_sidebar->setInstanceActionsEnabled(m_selectedInstance != nullptr);
    if (m_selectedInstance) {
        ui->instanceToolBar->setEnabled(true);
        setInstanceActionsEnabled(true);
        ui->actionLaunchInstance->setEnabled(m_selectedInstance->canLaunch());

        ui->actionKillInstance->setEnabled(m_selectedInstance->isRunning());
        ui->actionExportInstance->setEnabled(m_selectedInstance->canExport());
        m_nameLabel->setText(m_selectedInstance->name());
        updateHero();
        m_statusLeft->setText(m_selectedInstance->getStatusbarDescription());
        updateStatusCenter();
        updateInstanceToolIcon(m_selectedInstance->iconKey());

        updateLaunchButton();

        APPLICATION->settings()->set("SelectedInstance", m_selectedInstance->id());

        connect(m_selectedInstance, &BaseInstance::runningStatusChanged, this, &MainWindow::refreshCurrentInstance);
        connect(m_selectedInstance, &BaseInstance::profilerChanged, this, &MainWindow::refreshCurrentInstance);
    } else {
        APPLICATION->settings()->set("SelectedInstance", QString());
        selectionBad();
        return;
    }
}

void MainWindow::instanceSelectRequest(QString id)
{
    setSelectedInstanceById(id);
}

void MainWindow::instanceDataChanged(const QModelIndex& topLeft, const QModelIndex& bottomRight)
{
    auto current = view->selectionModel()->currentIndex();
    QItemSelection test(topLeft, bottomRight);
    if (test.contains(current)) {
        instanceChanged(current, current);
    }
}

void MainWindow::updateEmptyState()
{
    if (!m_emptyState || !proxymodel)
        return;
    const int total = proxymodel->sourceModel() ? proxymodel->sourceModel()->rowCount() : 0;
    const bool firstRun = total == 0;
    const bool noMatch = !firstRun && proxymodel->rowCount() == 0;
    const bool empty = firstRun || noMatch;
    m_emptyState->setVisible(empty);
    if (m_noMatchCard) {
        m_noMatchCard->setVisible(noMatch);
        if (noMatch) {
            // keep the first-run card hidden while a search matches nothing
            for (auto* card : m_emptyState->findChildren<QFrame*>("emptyCard"))
                if (card != m_noMatchCard)
                    card->hide();
        } else {
            for (auto* card : m_emptyState->findChildren<QFrame*>("emptyCard"))
                card->show();
        }
    }
    if (view)
        view->setVisible(!empty);
    // Nothing to show on the right when there is no instance to select (the hero has its own card).
    if (m_detailWrap)
        m_detailWrap->setVisible(false);  // no right detail panel: sidebar and top bar only
}

void MainWindow::chooseCoverForInstance(const QString& id)
{
    auto* inst = APPLICATION->instances()->getInstanceById(id);
    if (!inst)
        return;
    const QString file = QFileDialog::getOpenFileName(this, tr("Choose a cover image"), QString(),
                                                      tr("Images (*.png *.jpg *.jpeg *.webp *.bmp)"));
    if (file.isEmpty())
        return;
    const QFileInfo src(file);
    const QString dir = inst->instanceRoot() + QStringLiteral("/.elysium");
    QDir().mkpath(dir);
    const QString dest = dir + QStringLiteral("/cover.") + src.suffix().toLower();
    for (const QString& ext : { QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("webp"), QStringLiteral("bmp") }) {
        const QString old = dir + QStringLiteral("/cover.") + ext;
        if (old != dest && QFile::exists(old))
            QFile::remove(old);
    }
    if (!QFile::exists(dest) && !QFile::copy(file, dest))
        return;
    m_shelfSig.clear();  // force the shelf to rebuild with the new art
    updateHero();
}

namespace {
/// A custom cover lives beside the instance, so it needs no settings key and survives a settings rewrite.
QString coverForInstance(BaseInstance* inst)
{
    if (!inst)
        return QString();
    const QString dir = inst->instanceRoot() + QStringLiteral("/.elysium");
    for (const QString& ext : { QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("webp"), QStringLiteral("bmp") }) {
        const QString path = dir + QStringLiteral("/cover.") + ext;
        if (QFile::exists(path))
            return path;
    }
    return QString();
}

/// The loader family drives the cover tint; unknown packs fall back to the neutral vanilla sand.
QString loaderTag(BaseInstance* inst)
{
    auto* mi = dynamic_cast<MinecraftInstance*>(inst);
    if (!mi)
        return QString();
    auto pp = mi->getPackProfile();
    if (!pp)
        return QString();
    const auto loaders = pp->getModLoaders();
    if (!loaders.has_value())
        return QString();
    const auto v = *loaders;
    if (v & ModPlatform::NeoForge)
        return QStringLiteral("neoforge");
    if (v & ModPlatform::Forge)
        return QStringLiteral("forge");
    if (v & ModPlatform::Quilt)
        return QStringLiteral("quilt");
    if (v & ModPlatform::Fabric)
        return QStringLiteral("fabric");
    return QString();
}
}  // namespace

void MainWindow::updateHero()
{
    if (!m_heroTitle)
        return;
    // crossfade the instance-specific text/card when the selection changes
    {
        const QString curId = m_selectedInstance ? m_selectedInstance->id() : QString();
        static QString lastId;
        if (curId != lastId && !lastId.isEmpty() && !APPLICATION->settings()->get("ReduceMotion").toBool()) {
            QList<QWidget*> ws = { m_heroTitle, m_splitKicker, m_heroSub, m_cardTitle, m_cardMeta, m_cardIcon };
            auto* anim = new QVariantAnimation(this);
            anim->setStartValue(0.0);
            anim->setEndValue(1.0);
            anim->setDuration(320);
            anim->setEasingCurve(QEasingCurve::OutCubic);
            for (auto* w : ws) {
                if (!w) continue;
                auto* ef = new QGraphicsOpacityEffect(w);
                ef->setOpacity(0.0);
                w->setGraphicsEffect(ef);
                connect(anim, &QVariantAnimation::valueChanged, ef, [ef](const QVariant& v) { ef->setOpacity(v.toDouble()); });
            }
            connect(anim, &QVariantAnimation::finished, this, [ws, anim] {
                for (auto* w : ws) if (w) w->setGraphicsEffect(nullptr);
                anim->deleteLater();
            });
            anim->start();
        }
        lastId = curId;
    }
    if (m_libraryCount)
        { int n = proxymodel ? proxymodel->rowCount() : 0; m_libraryCount->setText((n == 1 ? tr("1 instance") : tr("%1 instances").arg(n)).toUpper()); }
    if (m_recentCount) {
        const int n = proxymodel ? proxymodel->rowCount() : 0;
        m_recentCount->setText((n == 1 ? tr("1 instance") : tr("%1 instances").arg(n)).toUpper());
    }
    if (m_thumbLayout) {
        while (auto* it = m_thumbLayout->takeAt(0)) {
            if (auto* w = it->widget())
                w->deleteLater();
            delete it;
        }
        const int rows = proxymodel ? qMin(proxymodel->rowCount(), 5) : 0;
        for (int i = 0; i < rows; ++i) {
            const QModelIndex idx = proxymodel->index(i, 0);
            const QString id = idx.data(InstanceList::InstanceIDRole).toString();
            auto* tb = new QToolButton(m_thumbHost);
            tb->setObjectName("thumb");
            tb->setIcon(idx.data(Qt::DecorationRole).value<QIcon>());
            tb->setIconSize({ 44, 44 });
            tb->setFixedSize(64, 64);
            tb->setCheckable(true);
            tb->setChecked(m_selectedInstance && m_selectedInstance->id() == id);
            tb->setCursor(Qt::PointingHandCursor);
            tb->setToolTip(idx.data().toString());
            connect(tb, &QToolButton::clicked, this, [this, id] { setSelectedInstanceById(id); });
            m_thumbLayout->addWidget(tb);
        }
    }
    if (m_dotLayout) {
        while (auto* it = m_dotLayout->takeAt(0)) {
            if (auto* w = it->widget())
                w->deleteLater();
            delete it;
        }
        const int rows = proxymodel ? qMin(proxymodel->rowCount(), 8) : 0;
        for (int i = 0; i < rows; ++i) {
            const QModelIndex idx = proxymodel->index(i, 0);
            const bool cur = m_selectedInstance && m_selectedInstance->id() == idx.data(InstanceList::InstanceIDRole).toString();
            auto* d = new QPushButton(m_dotHost);
            d->setObjectName(cur ? "dotActive" : "dot");
            d->setFixedSize(cur ? 22 : 8, 8);
            d->setFlat(true);
            d->setCursor(Qt::PointingHandCursor);
            d->setToolTip(idx.data(Qt::DisplayRole).toString());
            const QString iid = idx.data(InstanceList::InstanceIDRole).toString();
            connect(d, &QPushButton::clicked, this, [this, iid] { setSelectedInstanceById(iid); });
            m_dotLayout->addWidget(d);
        }
    }
    if (m_homeRecent) {
        auto* il = APPLICATION->instances();
        QList<MinecraftInstance*> order;
        for (int i = 0; i < il->count(); i++)
            order.append(il->at(i));
        std::stable_sort(order.begin(), order.end(), [](MinecraftInstance* a, MinecraftInstance* b) { return a->lastLaunch() > b->lastLaunch(); });
        QString sig;
        for (int i = 0; i < qMin(5, int(order.size())); i++)
            sig += order[i]->id() + (order[i] == m_selectedInstance ? "*" : "") + ";";
        if (sig != m_homeSig) {
            m_homeSig = sig;
            while (auto* it = m_homeRecent->takeAt(0)) {
                if (it->widget())
                    it->widget()->deleteLater();
                delete it;
            }
            auto* host = m_homeRecent->parentWidget();
            for (int i = 0; i < qMin(5, int(order.size())); i++) {
                auto* inst = order[i];
                const QString iid = inst->id();
                auto* row = new ElysiumDoubleClickRow(host);
                row->onDoubleClick = [this, iid] {
                    setSelectedInstanceById(iid);
                    activateInstanceById(iid);
                };
                row->setObjectName(inst == m_selectedInstance ? "homeRowActive" : "homeRow");
                row->setAutoDefault(false);
                row->setFixedHeight(48);
                row->setCursor(Qt::PointingHandCursor);
                auto* rl = new QHBoxLayout(row);
                rl->setContentsMargins(10, 6, 10, 6);
                auto* ic = new QLabel(row);
                ic->setPixmap(APPLICATION->icons()->getIcon(inst->iconKey()).pixmap(28, 28));
                ic->setAttribute(Qt::WA_TransparentForMouseEvents);
                auto* nm = new QLabel(inst->name(), row);
                nm->setObjectName("homeRowName");
                nm->setAttribute(Qt::WA_TransparentForMouseEvents);
                auto pp = inst->getPackProfile();
                const QString mcv = pp ? pp->getComponentVersion("net.minecraft") : QString();
                auto* ver = new QLabel(mcv.toUpper(), row);
                ver->setObjectName("monoLabel");
                ver->setAttribute(Qt::WA_TransparentForMouseEvents);
                auto* play = new QPushButton(tr("Play"), row);
                play->setObjectName("pillLaunch");
                play->setAutoDefault(false);
                rl->addWidget(ic);
                rl->addWidget(nm, 1);
                rl->addWidget(ver);
                rl->addWidget(play);
                connect(row, &QPushButton::clicked, this, [this, iid] { setSelectedInstanceById(iid); });
                connect(play, &QPushButton::clicked, this, [this, iid] {
                    setSelectedInstanceById(iid);
                    ui->actionLaunchInstance->trigger();
                });
                m_homeRecent->addWidget(row);
            }
        }
    }
    if (m_shelfGrid) {
        auto* il = APPLICATION->instances();
        QList<MinecraftInstance*> order;
        for (int i = 0; i < il->count(); i++)
            order.append(il->at(i));
        std::stable_sort(order.begin(), order.end(), [](MinecraftInstance* a, MinecraftInstance* b) { return a->lastLaunch() > b->lastLaunch(); });
        QString sig;
        for (int i = 0; i < qMin(8, int(order.size())); i++)
            sig += order[i]->id() + (order[i] == m_selectedInstance ? "*" : "") + ";";
        if (sig != m_shelfSig) {
            m_shelfSig = sig;
            while (auto* it = m_shelfGrid->takeAt(0)) {
                if (it->widget())
                    it->widget()->deleteLater();
                delete it;
            }
            auto* host = m_shelfGrid->parentWidget();
            for (int i = 0; i < qMin(8, int(order.size())); i++) {
                auto* inst = order[i];
                const QString iid = inst->id();
                auto* card = new ElysiumDoubleClickRow(host);
                card->onDoubleClick = [this, iid] {
                    setSelectedInstanceById(iid);
                    activateInstanceById(iid);
                };
                card->setObjectName(inst == m_selectedInstance ? "shelfCardActive" : "shelfCard");
                card->setFixedHeight(196);
                card->setAutoDefault(false);
                card->setCursor(Qt::PointingHandCursor);
                auto* cl = new QVBoxLayout(card);
                cl->setContentsMargins(0, 0, 0, 0);
                cl->setSpacing(0);
                auto* art = new CoverArt(card);
                art->setAttribute(Qt::WA_TransparentForMouseEvents);
                art->setFixedHeight(128);
                art->setCornerRadius(13);
                art->setSeed(inst->name(), loaderTag(inst));
                art->setCustomImage(coverForInstance(inst));
                cl->addWidget(art);
                auto* body = new QWidget(card);
                body->setAttribute(Qt::WA_TransparentForMouseEvents);
                auto* bl = new QVBoxLayout(body);
                bl->setContentsMargins(12, 10, 12, 12);
                bl->setSpacing(2);
                auto* nm = new QLabel(body);
                nm->setObjectName("shelfName");
                nm->setAttribute(Qt::WA_TransparentForMouseEvents);
                // a card is 250 wide with 12px of padding: elide rather than clip a long pack name
                nm->setText(QFontMetrics(nm->font()).elidedText(inst->name(), Qt::ElideRight, 190));
                nm->setToolTip(inst->name());
                auto pp = inst->getPackProfile();
                const QString mcv = pp ? pp->getComponentVersion("net.minecraft") : QString();
                auto* mt = new QLabel(mcv.isEmpty() ? tr("No version") : mcv, body);
                mt->setObjectName("shelfMeta");
                mt->setAttribute(Qt::WA_TransparentForMouseEvents);
                bl->addWidget(nm);
                bl->addWidget(mt);
                cl->addWidget(body);
                connect(card, &QPushButton::clicked, this, [this, iid] { setSelectedInstanceById(iid); });
                card->setContextMenuPolicy(Qt::CustomContextMenu);
                connect(card, &QWidget::customContextMenuRequested, this, [this, iid, card](const QPoint& pos) {
                    QMenu menu(this);
                    auto* pick = menu.addAction(tr("Choose cover image\u2026"));
                    auto* reset = menu.addAction(tr("Use generated cover"));
                    auto* chosen = menu.exec(card->mapToGlobal(pos));
                    if (chosen == pick) {
                        chooseCoverForInstance(iid);
                    } else if (chosen == reset) {
                        auto* inst = APPLICATION->instances()->getInstanceById(iid);
                        if (inst) {
                            const QString dir = inst->instanceRoot() + QStringLiteral("/.elysium");
                            for (const QString& ext : { QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("webp"), QStringLiteral("bmp") })
                                QFile::remove(dir + QStringLiteral("/cover.") + ext);
                            m_shelfSig.clear();
                            updateHero();
                        }
                    }
                });
                m_shelfGrid->addWidget(card, i / 4, i % 4);
            }
            const int shown = qMin(8, int(order.size()));
            const int rows = qMax(1, (shown + 3) / 4);
            host->setFixedHeight(rows * 196 + (rows - 1) * 14);
        }
        if (m_tileCount)
            m_tileCount->setText(QString::number(il->count()));
        if (m_tileCountSub)
            m_tileCountSub->setText(tr("in your library"));
        if (m_tileLast) {
            if (!order.isEmpty() && order.first()->lastLaunch() > 0) {
                m_tileLast->setText(QDateTime::fromSecsSinceEpoch(order.first()->lastLaunch()).toString("d MMM"));
                if (m_tileLastSub)
                    m_tileLastSub->setText(order.first()->name());
            } else {
                m_tileLast->setText(QStringLiteral("\u2014"));
                if (m_tileLastSub)
                    m_tileLastSub->setText(tr("nothing played yet"));
            }
        }
        if (m_tileSelected) {
            auto* sel = m_selectedInstance ? m_selectedInstance : (order.isEmpty() ? nullptr : order.first());
            if (sel) {
                auto pp = sel->getPackProfile();
                const QString mcv = pp ? pp->getComponentVersion("net.minecraft") : QString();
                m_tileSelected->setText(mcv.isEmpty() ? tr("Ready") : mcv);
                if (m_tileSelectedSub)
                    m_tileSelectedSub->setText(sel->name());
                if (m_heroCover) {
                    m_heroCover->setSeed(sel->name(), loaderTag(sel));
                    m_heroCover->setCustomImage(coverForInstance(sel));
                }
                if (m_heroBigTitle)
                    m_heroBigTitle->setText(sel->name());
                if (m_heroBigMeta) {
                    QStringList bits;
                    if (!mcv.isEmpty())
                        bits << mcv;
                    const qint64 last = sel->lastLaunch();
                    bits << (last > 0 ? tr("played %1").arg(QDateTime::fromSecsSinceEpoch(last).toString("d MMM, HH:mm")) : tr("not played yet"));
                    m_heroBigMeta->setText(bits.join(QStringLiteral(" \u00b7 ")));
                }
                if (m_heroBigPlay)
                    m_heroBigPlay->setEnabled(sel->canLaunch());
                if (g_heroBar)
                    g_heroBar->setInstance(sel->id());
            }
        }
    }
    if (m_dashCount) {
        auto* il = APPLICATION->instances();
        m_dashCount->setText(QString::number(il->count()));
        qint64 best = 0;
        QString bestName;
        for (int i = 0; i < il->count(); i++) {
            auto inst = il->at(i);
            if (inst && inst->lastLaunch() > best) {
                best = inst->lastLaunch();
                bestName = inst->name();
            }
        }
        m_dashLast->setText(best ? QDateTime::fromMSecsSinceEpoch(best).date().toString("MMM d") : QStringLiteral("-"));
        m_dashLastCap->setText(bestName.left(18).toUpper());
        const QStorageInfo si(APPLICATION->dataRoot());
        m_dashDisk->setText(QString::number(si.bytesAvailable() / 1073741824.0, 'f', 0) + " GB");
    }
    if (m_statRam && m_selectedInstance) {
        m_statRam->setText(QString::number(m_selectedInstance->settings()->get("MaxMemAlloc").toInt() / 1024.0, 'f', 1) + " GB");
        auto pp = m_selectedInstance->getPackProfile();
        const QString mcv = pp ? pp->getComponentVersion("net.minecraft") : QString();
        m_statMc->setText(mcv.isEmpty() ? QString() : ("MINECRAFT " + mcv));
    }
    if (m_selectedInstance) {
        {
            QString n = m_selectedInstance->name().toHtmlEscaped();
            const int sp = n.lastIndexOf(' ');
            const QString serif = QString("font-family:'" + ElysiumTheme::displayFont() + "','Georgia','DejaVu Serif',serif;");
            m_heroTitle->setText(sp > 0 ? n.left(sp) + QStringLiteral(" <i style=\"") + serif + QStringLiteral("\">") + n.mid(sp + 1) + QStringLiteral("</i>")
                                        : QStringLiteral("<i style=\"") + serif + QStringLiteral("\">") + n + QStringLiteral("</i>"));
        }
        m_heroSub->setText(m_selectedInstance->getStatusbarDescription());
        // the hero card's kicker, name and icon: set here rather than with the stat tiles, which only exist on the old dashboard
        if (m_splitKicker) {
            auto pp = m_selectedInstance->getPackProfile();
            const QString mcv = pp ? pp->getComponentVersion("net.minecraft") : QString();
            const int row = proxymodel ? proxymodel->mapFromSource(APPLICATION->instances()->index(APPLICATION->instances()->getInstIndex(m_selectedInstance))).row() : 0;
            m_splitKicker->setText(QString("INSTANCE %1 \u00b7 %2").arg(qMax(1, row + 1), 2, 10, QChar('0')).arg(mcv.isEmpty() ? QString("READY") : mcv));
        }
        if (m_cardTitle)
            m_cardTitle->setText(m_selectedInstance->name());
        if (m_cardMeta)
            m_cardMeta->setText(m_selectedInstance->getStatusbarDescription().toUpper());
        if (m_cardIcon) {
            // rounded app-icon chip, the way a native title row shows an app
            QPixmap raw = APPLICATION->icons()->getIcon(m_selectedInstance->iconKey()).pixmap(76, 76);
            if (!raw.isNull()) {
                QPixmap rounded(raw.size());
                rounded.fill(Qt::transparent);
                QPainter rp(&rounded);
                rp.setRenderHint(QPainter::Antialiasing, true);
                QPainterPath clip;
                clip.addRoundedRect(QRectF(0.5, 0.5, raw.width() - 1.0, raw.height() - 1.0), 18, 18);
                rp.setClipPath(clip);
                rp.drawPixmap(0, 0, raw);
                rp.end();
                m_cardIcon->setPixmap(rounded);
            }
        }
        m_heroPlay->setEnabled(m_selectedInstance->canLaunch());
        m_heroPlay->setText(m_selectedInstance->isRunning() ? tr("Running") : tr("Play"));
        m_heroEdit->setEnabled(true);
        if (m_pillVersion) {
            auto pp = m_selectedInstance->getPackProfile();
            const QString mc = pp ? pp->getComponentVersion("net.minecraft") : QString();
            QString loader = tr("Vanilla");
            if (pp) {
                if (!pp->getComponentVersion("net.fabricmc.fabric-loader").isEmpty()) loader = "Fabric";
                else if (!pp->getComponentVersion("org.quiltmc.quilt-loader").isEmpty()) loader = "Quilt";
                else if (!pp->getComponentVersion("net.neoforged").isEmpty()) loader = "NeoForge";
                else if (!pp->getComponentVersion("net.minecraftforge").isEmpty()) loader = "Forge";
            }
            m_pillVersion->setText(mc.isEmpty() ? tr("N/A") : mc);
            m_pillLoader->setText(loader.toUpper());
            m_pillVersion->show();
            m_pillLoader->show();
        }
    } else {
        if (m_pillVersion) { m_pillVersion->hide(); m_pillLoader->hide(); }
        if (m_splitKicker)
            m_splitKicker->setText(tr("GET STARTED"));
        if (m_cardMeta)
            m_cardMeta->setText(tr("NO INSTANCE SELECTED"));
        m_heroTitle->setText(tr("Pick an instance"));
        m_heroSub->setText(tr("Select a card below, or add a new instance from the left."));
        m_heroPlay->setEnabled(false);
        m_heroPlay->setText(tr("Play"));
        m_heroEdit->setEnabled(false);
    }
}

void MainWindow::selectionBad()
{
    // start by reseting everything...
    m_selectedInstance = nullptr;
    if (m_sidebar)
        m_sidebar->setInstanceActionsEnabled(false);
    m_statusLeft->setText(tr("No instance selected"));
    updateHero();

    statusBar()->clearMessage();
    ui->instanceToolBar->setEnabled(false);
    setInstanceActionsEnabled(false);
    updateLaunchButton();
    m_nameLabel->setText(tr("No Instance Selected"));
    updateInstanceToolIcon("default");

    // ...and then see if we can enable the previously selected instance
    setSelectedInstanceById(APPLICATION->settings()->get("SelectedInstance").toString());
}

void MainWindow::checkInstancePathForProblems()
{
    QString instanceFolder = APPLICATION->settings()->get("InstanceDir").toString();
    if (FS::checkProblemticPathJava(QDir(instanceFolder))) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder contains \'!\' and this is known to cause Java problems!"));
        warning.setInformativeText(tr("You have now two options: <br/>"
                                      " - change the instance folder in the settings <br/>"
                                      " - move this installation of %1 to a different folder")
                                       .arg(BuildConfig.LAUNCHER_DISPLAYNAME));
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
    auto tempFolderText =
        tr("This is a problem: <br/>"
           " - The launcher will likely be deleted without warning by the operating system <br/>"
           " - close the launcher now and extract it to a real location, not a temporary folder");
    QString pathfoldername = QDir(instanceFolder).absolutePath();
    if (pathfoldername.contains("Rar$", Qt::CaseInsensitive)) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder contains \'Rar$\' - that means you haven't extracted the launcher archive!"));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    } else if (pathfoldername.startsWith(QDir::tempPath()) || pathfoldername.contains("/TempState/")) {
        QMessageBox warning(this);
        warning.setText(tr("Your instance folder is in a temporary folder: \'%1\'!").arg(QDir::tempPath()));
        warning.setInformativeText(tempFolderText);
        warning.setDefaultButton(QMessageBox::Ok);
        warning.exec();
    }
}

void MainWindow::updateStatusCenter()
{
    m_statusCenter->setVisible(APPLICATION->settings()->get("ShowGlobalGameTime").toBool());

    int64_t timePlayed = APPLICATION->instances()->getTotalPlayTime();
    if (timePlayed > 0) {
        m_statusCenter->setText(
            tr("Total playtime: %1")
                .arg(Time::prettifyDuration(timePlayed, APPLICATION->settings()->get("ShowGameTimeWithoutDays").toBool())));
    }
}
// "Instance actions" are actions that require an instance to be selected (i.e. "new instance" is not here)
// Actions that also require other conditions (e.g. a running instance) won't be changed.
void MainWindow::setInstanceActionsEnabled(bool enabled)
{
    ui->actionEditInstance->setEnabled(enabled);
    ui->actionChangeInstGroup->setEnabled(enabled);
    ui->actionViewSelectedInstFolder->setEnabled(enabled);
    ui->actionExportInstance->setEnabled(enabled);
    ui->actionDeleteInstance->setEnabled(enabled);
    ui->actionCopyInstance->setEnabled(enabled);
    ui->actionCreateInstanceShortcut->setEnabled(enabled);
}

void MainWindow::refreshCurrentInstance()
{
    auto current = view->selectionModel()->currentIndex();
    instanceChanged(current, current);
}

void MainWindow::updateInstanceToolBarOrientation(Qt::Orientation orientation)
{
    ui->instanceToolBar->removeAction(ui->actionRenameInstance);
    ui->instanceToolBar->removeAction(ui->actionChangeInstIcon);

    if (orientation == Qt::Vertical) {
        m_instanceInfoWidget->setVisible(true);
    } else {
        m_instanceInfoWidget->setVisible(false);
        ui->instanceToolBar->insertActionBefore(m_instanceToolBarTopSeparator, ui->actionRenameInstance);
        ui->instanceToolBar->insertActionBefore(m_instanceToolBarTopSeparator, ui->actionChangeInstIcon);
    }
    // HACK: sync size (no, I don't know why this works)
    ui->instanceToolBar->resize(0, 0);
}

void MainWindow::handleInstanceRename(const QString& before, const QString& after)
{
    const auto newRoot = askToUpdateInstanceDirName(m_selectedInstance, before, after, this);
    if (newRoot.isEmpty()) {
        return;
    }

    auto oldID = m_selectedInstance->id();
    auto newID = QFileInfo(newRoot).fileName();
    QString origGroup(APPLICATION->instances()->getInstanceGroup(oldID));
    bool syncGroup = origGroup != GroupId() && oldID != newID;
    if (syncGroup) {
        APPLICATION->instances()->setInstanceGroup(oldID, GroupId());
    }

    refreshInstances();
    setSelectedInstanceById(newID);

    if (syncGroup) {
        APPLICATION->instances()->setInstanceGroup(newID, origGroup);
    }
}
