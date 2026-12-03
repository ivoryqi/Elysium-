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

#include "DialogFit.h"
#include "HealthDialog.h"

#include <QDialogButtonBox>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QStorageInfo>
#include <QVBoxLayout>

#include "HardwareInfo.h"
#include "features/HealthCheck.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
#include "settings/SettingsObject.h"
#include "ui/themes/ElysiumTheme.h"

static HealthCheck::Inputs gather(MinecraftInstance* inst)
{
    HealthCheck::Inputs in;
    auto* pp = inst->getPackProfile();
    in.mcVersion = pp ? pp->getComponentVersion("net.minecraft") : QString();
    if (pp) {
        if (!pp->getComponentVersion("net.neoforged").isEmpty()) in.loader = "neoforge";
        else if (!pp->getComponentVersion("net.minecraftforge").isEmpty()) in.loader = "forge";
        else if (!pp->getComponentVersion("net.fabricmc.fabric-loader").isEmpty()) in.loader = "fabric";
        else if (!pp->getComponentVersion("org.quiltmc.quilt-loader").isEmpty()) in.loader = "quilt";
    }
    const QString jv = inst->settings()->get("JavaVersion").toString();
    const auto m = QRegularExpression("^(\\d+)(?:\\.(\\d+))?").match(jv);
    if (m.hasMatch()) {
        const int a = m.captured(1).toInt();
        in.javaMajor = (a == 1) ? m.captured(2).toInt() : a;
    }
    in.maxMemMiB = inst->settings()->get("MaxMemAlloc").toInt();
    in.systemRamMiB = qint64(HardwareInfo::totalRamMiB());
    QStorageInfo si(inst->gameRoot());
    if (si.isValid())
        in.freeDiskBytes = si.bytesAvailable();
    const QDir mods(QDir(inst->gameRoot()).filePath("mods"));
    for (const auto& fi : mods.entryInfoList({ "*.jar", "*.jar.disabled" }, QDir::Files))
        in.mods.append({ fi.fileName(), fi.size(), fi.fileName().endsWith(".disabled") });
    return in;
}

HealthDialog::HealthDialog(MinecraftInstance* inst, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Health check"));
    elysiumFitDialog(this, QSize(600, 520));
    const auto checks = HealthCheck::run(gather(inst));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 18);
    root->setSpacing(12);
    auto* head = new QLabel(tr("Instance %1").arg("<i style=\"font-family:'" + ElysiumTheme::displayFont() + "'; font-weight:400;\">" + tr("health") + "</i>"), this);
    head->setObjectName("libraryTitle");
    head->setTextFormat(Qt::RichText);
    root->addWidget(head);
    auto* sub = new QLabel(inst->name().toUpper(), this);
    sub->setObjectName("monoLabel");
    root->addWidget(sub);
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* body = new QWidget();
    auto* bl = new QVBoxLayout(body);
    bl->setContentsMargins(0, 0, 6, 0);
    bl->setSpacing(10);
    if (checks.isEmpty())
        bl->addWidget(new QLabel(tr("Nothing to check yet. Add mods or set a Java version first."), body));
    for (const auto& c : checks) {
        auto* card = new QFrame(body);
        card->setObjectName("glassCard");
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(18, 12, 18, 12);
        cl->setSpacing(4);
        QString tag = "OK";
        if (c.level == HealthCheck::Level::Info) tag = "NOTE";
        if (c.level == HealthCheck::Level::Warning) tag = "CHECK";
        if (c.level == HealthCheck::Level::Problem) tag = "FIX";
        auto* t = new QLabel(tag, card);
        t->setObjectName(c.level == HealthCheck::Level::Ok ? "monoLabel" : "monoAccent");
        auto* title = new QLabel(c.title, card);
        title->setObjectName("cardTitle");
        title->setWordWrap(true);
        auto* d = new QLabel(c.detail, card);
        d->setWordWrap(true);
        cl->addWidget(t);
        cl->addWidget(title);
        cl->addWidget(d);
        bl->addWidget(card);
    }
    bl->addStretch(1);
    scroll->setWidget(body);
    root->addWidget(scroll, 1);
    auto* box = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(box);
}
