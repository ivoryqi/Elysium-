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

#include "InstanceWindow.h"
#include "ui/themes/ElysiumTheme.h"
#include "Application.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollBar>
#include <QMouseEvent>
#include <QPainter>
#include <cstdio>
#include <QTimer>

#include "ui/widgets/PageContainer.h"

#include "InstancePageProvider.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "ui/widgets/CoverArt.h"
#include <QFile>

#include "icons/IconList.h"
#include "themes/ElysiumTokens.h"

void InstanceWindow::paintEvent(QPaintEvent* e)
{
    QMainWindow::paintEvent(e);
    // Same base as the main window, at the alpha the user picked (WindowOpacity). A 0.96 floor used to
    // live here and made this window read as having no transparency at all; vern asked twice.
    ElysiumTheme::paintWindowBase(this, Tokens::instanceWindowFloor);
}

static QPixmap roundedIcon(const QIcon& icon, int size, qreal radius)
{
    QPixmap src = icon.pixmap(QSize(size, size));
    src = src.scaled(size, size, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    QPixmap out(src.size());
    out.fill(Qt::transparent);
    QPainter p(&out);
    p.setRenderHint(QPainter::Antialiasing);
    QPainterPath path;
    path.addRoundedRect(QRectF(out.rect()), radius, radius);
    p.setClipPath(path);
    p.drawPixmap(0, 0, src);
    return out;
}

// Edit Instance shell (mockup B): the sidebar leads with the instance's identity -
// its icon, serif name, loader + game version, and a full-width Play pill - above the
// page list, so the window reads as "this instance" first and a page stack second.
// The launch control is painted, not styled. A QToolButton with MenuButtonPopup was the obvious
// vehicle, but the sheet kills Qt's menu indicator globally (`QToolButton::menu-indicator { image:
// none; width: 0; }`), which is right for every other tool button and leaves this one with no
// chevron, and the id selector for the pill lost to something in the sheet on this window. Drawing
// the pill, its label and its chevron here makes the control's look its own, whatever the sheet does.
class LaunchPill : public QToolButton
{
  public:
    explicit LaunchPill(QWidget* parent) : QToolButton(parent)
    {
        setObjectName("instLaunchPill");
        setPopupMode(QToolButton::MenuButtonPopup);
        setToolButtonStyle(Qt::ToolButtonTextOnly);
        setCursor(Qt::PointingHandCursor);
        setMinimumHeight(32);
        setMinimumWidth(96);
    }

  protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const bool on = isEnabled();
        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        p.setPen(Qt::NoPen);
        // running or unavailable: the fill recedes, so the control reads as a state, not a button
        p.setBrush(on ? QColor(242, 244, 248) : QColor(255, 255, 255, m_hover && on ? 34 : 26));
        p.drawRoundedRect(r, r.height() / 2.0, r.height() / 2.0);
        QFont f = font();
        f.setPixelSize(13);
        f.setWeight(QFont::DemiBold);
        p.setFont(f);
        p.setPen(on ? QColor(17, 19, 24) : QColor(255, 255, 255, 130));
        p.drawText(r.adjusted(20, 0, -28, 0), Qt::AlignVCenter | Qt::AlignLeft, text());
        // chevron: two hairlines, the same weight as the app's other marks. Its outer end sits 20px
        // from the edge, the same inset the label has, so a split pill reads centred.
        const qreal cx = r.right() - 23.5, cy = r.center().y();
        p.setPen(QPen(on ? QColor(17, 19, 24, 170) : QColor(255, 255, 255, 70), 1.5, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(QPointF(cx - 3.5, cy - 2), QPointF(cx, cy + 2));
        p.drawLine(QPointF(cx, cy + 2), QPointF(cx + 3.5, cy - 2));
    }
    void enterEvent(QEnterEvent*) override
    {
        m_hover = true;
        update();
    }
    void leaveEvent(QEvent*) override
    {
        m_hover = false;
        update();
    }
    void mousePressEvent(QMouseEvent* e) override
    {
        if (menu() && e->position().x() > width() - 28) {
            showMenu();
            return;
        }
        QToolButton::mousePressEvent(e);
    }

  private:
    bool m_hover = false;
};

static QWidget* buildSidebarHeader(MinecraftInstance* instance, QWidget* parent)
{
    auto* wrap = new QWidget(parent);
    wrap->setObjectName("instShellHead");
    auto* lay = new QVBoxLayout(wrap);
    lay->setContentsMargins(12, 8, 12, 8);
    lay->setSpacing(6);

    // Cover-style art tile, same generated family as the library shelf (seeded by name + loader),
    // with the small instance glyph overlaid so the two stay associated.
    QString loaderTag;
    if (auto pp = instance->getPackProfile()) {
        const auto loaders = pp->getModLoaders();
        if (loaders.has_value()) {
            const auto v = *loaders;
            if (v & ModPlatform::NeoForge)
                loaderTag = "neoforge";
            else if (v & ModPlatform::Forge)
                loaderTag = "forge";
            else if (v & ModPlatform::Quilt)
                loaderTag = "quilt";
            else if (v & ModPlatform::Fabric)
                loaderTag = "fabric";
        }
    }
    auto* artWrap = new QWidget(wrap);
    artWrap->setFixedSize(56, 56);
    auto* art = new CoverArt(artWrap);
    art->setCornerRadius(14);
    art->setSeed(instance->name(), loaderTag);
    art->setGeometry(0, 0, 56, 56);
    const QString instDir = instance->instanceRoot() + QStringLiteral("/.elysium");
    for (const QString& ext : { QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"), QStringLiteral("webp"), QStringLiteral("bmp") }) {
        const QString path = instDir + QStringLiteral("/cover.") + ext;
        if (QFile::exists(path)) {
            art->setCustomImage(path);
            break;
        }
    }
    auto* glyph = new QLabel(artWrap);
    glyph->setAttribute(Qt::WA_TransparentForMouseEvents);
    glyph->setPixmap(roundedIcon(APPLICATION->icons()->getIcon(instance->iconKey()), 28, 8));
    glyph->setFixedSize(28, 28);
    glyph->move(14, 14);
    lay->addWidget(artWrap, 0, Qt::AlignLeft);

    auto* name = new QLabel(instance->name(), wrap);
    name->setObjectName("instShellName");
    name->setWordWrap(true);
    lay->addWidget(name);

    QString sub;
    if (auto pp = instance->getPackProfile()) {
        const QString mc = pp->getComponentVersion("net.minecraft");
        QString loader = "Vanilla";
        if (!pp->getComponentVersion("net.fabricmc.fabric-loader").isEmpty())
            loader = "Fabric";
        else if (!pp->getComponentVersion("org.quiltmc.quilt-loader").isEmpty())
            loader = "Quilt";
        else if (!pp->getComponentVersion("net.neoforged").isEmpty())
            loader = "NeoForge";
        else if (!pp->getComponentVersion("net.minecraftforge").isEmpty())
            loader = "Forge";
        if (!loader.isEmpty() && !mc.isEmpty())
            sub = QStringLiteral("%1 %2").arg(loader, mc);
        else
            sub = mc;
    }
    if (!sub.isEmpty()) {
        auto* subLabel = new QLabel(sub, wrap);
        subLabel->setObjectName("instShellSub");
        lay->addWidget(subLabel);
    }

    // One launch control for the window, and it sits with the instance it launches. It owns the
    // launch variants behind a chevron; the footer bar used to carry a second one worded "Launch".
    auto* play = new LaunchPill(wrap);
    play->setText(QObject::tr("Play"));
    play->setMenu(new QMenu(play));
    // ELYSIUM_PAGE=instance!force holds the button enabled for a screenshot, so the enabled pill and
    // its chevron can be seen on a machine where this instance cannot launch.
    const QString page = qEnvironmentVariable("ELYSIUM_PAGE");
    const bool force = page.endsWith(QLatin1String("!force"));
    const bool off = page.endsWith(QLatin1String("!off"));
    play->setEnabled(off ? false : (force || instance->canLaunch()));
    if (!instance->canLaunch())
        play->setToolTip(QObject::tr("This instance can't launch yet. Check its Java setting and that an account is set."));
    QObject::connect(play, &QToolButton::clicked, wrap, [instance] { APPLICATION->launch(instance); });
    lay->addSpacing(6);
    lay->addWidget(play);
    lay->addSpacing(4);
    return wrap;
}

InstanceWindow::InstanceWindow(MinecraftInstance* instance, QWidget* parent) : QMainWindow(parent), m_instance(instance)
{
    setAttribute(Qt::WA_DeleteOnClose);
    // Same frosted base as the main window: the compositor blurs what shows through.
    setAttribute(Qt::WA_TranslucentBackground, ElysiumTheme::translucent());

    auto icon = APPLICATION->icons()->getIcon(m_instance->iconKey());
    QString windowTitle = tr("Console window for ") + m_instance->name();

    // Set window properties
    {
        setWindowIcon(icon);
        setWindowTitle(windowTitle);
    }

    // Add page container
    {
        auto provider = std::make_shared<InstancePageProvider>(m_instance);
        m_container = new PageContainer(provider.get(), "console", this);
        m_container->setParentContainer(this);
        auto* header = buildSidebarHeader(m_instance, m_container);
        m_container->setSidebarHeader(header);
        m_launchButton = header->findChild<QToolButton*>(QStringLiteral("instLaunchPill"));
        setCentralWidget(m_container);
        setContentsMargins(0, 0, 0, 0);
    }

    // Add custom buttons to the page container layout.
    {
        auto horizontalLayout = new QHBoxLayout(this);
        horizontalLayout->setObjectName(QStringLiteral("horizontalLayout"));
        horizontalLayout->setContentsMargins(0, 0, 6, 6);

        auto btnHelp = new QPushButton(this);
        btnHelp->setText(tr("Help"));
        btnHelp->hide();  // vern: no Help button anywhere

        auto spacer = new QSpacerItem(40, 20, QSizePolicy::Expanding, QSizePolicy::Minimum);
        horizontalLayout->addSpacerItem(spacer);

        m_restartButton = new QPushButton(this);
        m_restartButton->setText(tr("&Restart"));
        m_restartButton->setToolTip(tr("Restart the running instance"));
        horizontalLayout->addWidget(m_restartButton);
        connect(m_restartButton, &QPushButton::clicked, this, &InstanceWindow::restartInstance);

        m_restartButton->hide();

        m_killButton = new QPushButton(this);
        m_killButton->setText(tr("&Kill"));
        m_killButton->setToolTip(tr("Kill the running instance"));
        m_killButton->setShortcut(QKeySequence(tr("Ctrl+K")));
        horizontalLayout->addWidget(m_killButton);
        connect(m_killButton, &QPushButton::clicked, this, [this] { APPLICATION->kill(m_instance); });

        updateButtons();

        m_closeButton = new QPushButton(this);
        m_closeButton->setText(tr("Close"));
        horizontalLayout->addWidget(m_closeButton);
        connect(m_closeButton, &QPushButton::clicked, this, &QMainWindow::close);

        m_container->addButtons(horizontalLayout);

        connect(m_instance, &BaseInstance::profilerChanged, this, &InstanceWindow::updateButtons);
        connect(APPLICATION, &Application::globalSettingsApplied, this, &InstanceWindow::updateButtons);
    }

    // restore window state
    {
        auto base64State = APPLICATION->settings()->get("ConsoleWindowState").toString().toUtf8();
        restoreState(QByteArray::fromBase64(base64State));
        auto base64Geometry = APPLICATION->settings()->get("ConsoleWindowGeometry").toString().toUtf8();
        restoreGeometry(QByteArray::fromBase64(base64Geometry));
    }

    // set up instance and launch process recognition
    {
        auto launchTask = m_instance->getLaunchTask();
        instanceLaunchTaskChanged(launchTask);
        connect(m_instance, &BaseInstance::launchTaskChanged, this, &InstanceWindow::instanceLaunchTaskChanged);
        connect(m_instance, &BaseInstance::runningStatusChanged, this, &InstanceWindow::runningStateChanged);
    }

    // set up instance destruction detection
    {
        connect(m_instance, &BaseInstance::statusChanged, this, &InstanceWindow::on_instanceStatusChanged);
    }

    // add ourself as the modpack page's instance window
    {
        static_cast<ManagedPackPage*>(m_container->getPage("managed_pack"))->setInstanceWindow(this);
    }

    show();
}

void InstanceWindow::on_instanceStatusChanged(BaseInstance::Status, BaseInstance::Status newStatus)
{
    if (newStatus == BaseInstance::Status::Gone) {
        m_doNotSave = true;
        close();
    }
}

void InstanceWindow::updateButtons()
{
    const bool running = m_instance->isRunning();

    m_restartButton->setVisible(running);

    if (m_launchButton) {
        const QString page = qEnvironmentVariable("ELYSIUM_PAGE");
        const bool force = page.endsWith(QLatin1String("!force"));
        const bool off = page.endsWith(QLatin1String("!off"));
        m_launchButton->setText(running ? tr("Running") : tr("Play"));
        m_launchButton->setToolTip(running ? tr("This instance is running")
                                          : tr("Launch the instance"));
        m_launchButton->setEnabled(off ? false : (force || (!running && m_instance->canLaunch())));
        if (!running && !m_instance->canLaunch())
            m_launchButton->setToolTip(tr("This instance can't launch yet. Check its Java setting and that an account is set."));
        m_launchButton->update();
    }
    m_restartButton->setEnabled(running && !m_restartQueued);
    m_killButton->setEnabled(running);

    QMenu* launchMenu = m_launchButton->menu();
    if (launchMenu)
        launchMenu->clear();
    else
        launchMenu = new QMenu(this);
    m_instance->populateLaunchMenu(launchMenu);
    m_launchButton->setMenu(launchMenu);
}

void InstanceWindow::instanceLaunchTaskChanged(LaunchTask* proc)
{
    m_proc = proc;
}

void InstanceWindow::runningStateChanged(bool running)
{
    updateButtons();
    m_container->refreshContainer();
    if (running) {
        selectPage("log");
    } else if (m_restartQueued) {
        m_restartQueued = false;
        // Wait until the current launch controller has handled the stopped instance before launching again.
        QTimer::singleShot(0, this, [this] {
            APPLICATION->launch(m_instance);
            updateButtons();
        });
    }
}

void InstanceWindow::restartInstance()
{
    if (!m_instance->isRunning()) {
        return;
    }

    m_restartQueued = APPLICATION->kill(m_instance);
    updateButtons();
}

void InstanceWindow::closeEvent(QCloseEvent* event)
{
    bool proceed = true;
    if (!m_doNotSave) {
        proceed &= m_container->prepareToClose();
    }

    if (!proceed) {
        return;
    }

    APPLICATION->settings()->set("ConsoleWindowState", QString::fromUtf8(saveState().toBase64()));
    APPLICATION->settings()->set("ConsoleWindowGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    emit isClosing();
    event->accept();
}

bool InstanceWindow::saveAll()
{
    return m_container->saveAll();
}

QString InstanceWindow::instanceId()
{
    return m_instance->id();
}

bool InstanceWindow::selectPage(QString pageId)
{
    return m_container->selectPage(pageId);
}

void InstanceWindow::refreshContainer()
{
    m_container->refreshContainer();
}

BasePage* InstanceWindow::selectedPage() const
{
    return m_container->selectedPage();
}

bool InstanceWindow::requestClose()
{
    if (m_container->prepareToClose()) {
        close();
        return true;
    }
    return false;
}
