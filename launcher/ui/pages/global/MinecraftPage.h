// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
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

#pragma once

#include <QDialog>
#include <QLabel>
#include <QScrollArea>
#include <QTabWidget>
#include <QVBoxLayout>
#include <memory>

#include "java/JavaChecker.h"
#include "ui/pages/BasePage.h"
#include "ui/widgets/MinecraftSettingsWidget.h"

class SettingsObject;

class MinecraftPage : public MinecraftSettingsWidget, public BasePage {
    Q_OBJECT

   public:
    explicit MinecraftPage(QWidget* parent = nullptr) : MinecraftSettingsWidget(nullptr, parent)
    {
        // The global settings sheet is one stacked flow, not a tab strip: merge the remaining
        // tabs (General, Tweaks, Custom Commands, Environment Variables) into one column,
        // unwrapping each tab's inner scroll area so the whole sheet scrolls once. Saving reads
        // the controls through m_ui pointers, so it is unaffected. Instance settings keep tabs.
        if (auto* tabs = findChild<QTabWidget*>(QStringLiteral("settingsTabs"))) {
            auto* merged = new QWidget();
            auto* ml = new QVBoxLayout(merged);
            ml->setContentsMargins(0, 0, 0, 0);
            ml->setSpacing(10);
            bool first = true;
            while (tabs->count() > 0) {
                const QString title = tabs->tabText(0);
                QWidget* tab = tabs->widget(0);
                tabs->removeTab(0);
                QWidget* content = tab;
                if (auto* sa = tab->findChild<QScrollArea*>(QString(), Qt::FindDirectChildrenOnly)) {
                    if (QWidget* inner = sa->takeWidget()) {
                        inner->setParent(merged);
                        content = inner;
                        tab->deleteLater();
                    }
                }
                if (content == tab)
                    tab->setParent(merged);
                if (!first) {
                    auto* cap = new QLabel(title.toUpper(), merged);
                    cap->setStyleSheet(
                        "color:rgba(255,255,255,0.58);font-size:11px;font-weight:600;letter-spacing:1px;background:transparent;");
                    ml->addSpacing(8);
                    ml->addWidget(cap);
                }
                ml->addWidget(content);
                first = false;
            }
            QWidget* par = tabs->parentWidget();
            if (par && par->layout()) {
                par->layout()->replaceWidget(tabs, merged);
                tabs->hide();
                tabs->deleteLater();
            }
        }
    }
    ~MinecraftPage() override {}

    QString displayName() const override { return tr("Minecraft"); }
    QIcon icon() const override { return QIcon::fromTheme("minecraft"); }
    QString id() const override { return "minecraft-settings"; }
    QString helpPage() const override { return "Minecraft-settings"; }
    bool apply() override
    {
        saveSettings();
        return true;
    }
};
