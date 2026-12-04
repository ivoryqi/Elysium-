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

#include "CustomPage.h"

#include "ui/widgets/EdgeFilter.h"
#include "ui/themes/ElysiumTokens.h"
#include "ui/widgets/SlideIndicator.h"
#include "ui/widgets/RowFillDelegate.h"
#include "ui_CustomPage.h"

#include <QTabBar>
#include <QButtonGroup>
#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QRadioButton>
#include <QVBoxLayout>
#include <utility>

#include "Application.h"
#include "Filter.h"
#include "Version.h"
#include "meta/Index.h"
#include "meta/VersionList.h"
#include "minecraft/VanillaInstanceCreationTask.h"
#include "ui/dialogs/NewInstanceDialog.h"

CustomPage::CustomPage(NewInstanceDialog* dialog, QWidget* parent) : QWidget(parent), m_dialog(dialog), m_ui(new Ui::CustomPage)
{
    m_ui->setupUi(this);
    connect(m_ui->versionList, &VersionSelectWidget::selectedVersionChanged, this, &CustomPage::setSelectedVersion);
    filterChanged();
    connect(m_ui->alphaFilter, &QCheckBox::checkStateChanged, this, &CustomPage::filterChanged);
    connect(m_ui->betaFilter, &QCheckBox::checkStateChanged, this, &CustomPage::filterChanged);
    connect(m_ui->snapshotFilter, &QCheckBox::checkStateChanged, this, &CustomPage::filterChanged);
    connect(m_ui->releaseFilter, &QCheckBox::checkStateChanged, this, &CustomPage::filterChanged);
    connect(m_ui->experimentsFilter, &QCheckBox::checkStateChanged, this, &CustomPage::filterChanged);
    connect(m_ui->refreshBtn, &QPushButton::clicked, this, &CustomPage::refresh);

    connect(m_ui->loaderVersionList, &VersionSelectWidget::selectedVersionChanged, this, &CustomPage::setSelectedLoaderVersion);
    connect(m_ui->noneFilter, &QRadioButton::toggled, this, &CustomPage::loaderFilterChanged);
    connect(m_ui->forgeFilter, &QRadioButton::toggled, this, &CustomPage::loaderFilterChanged);
    connect(m_ui->fabricFilter, &QRadioButton::toggled, this, &CustomPage::loaderFilterChanged);
    connect(m_ui->quiltFilter, &QRadioButton::toggled, this, &CustomPage::loaderFilterChanged);
    connect(m_ui->liteLoaderFilter, &QRadioButton::toggled, this, &CustomPage::loaderFilterChanged);
    connect(m_ui->loaderRefreshBtn, &QPushButton::clicked, this, &CustomPage::loaderRefresh);

    restyleForWizard();
}

void CustomPage::restyleForWizard()
{
    auto* v3 = qobject_cast<QVBoxLayout*>(m_ui->content->layout());
    if (!v3)
        return;

    // Filters become a row of pills above the list, with Refresh as a quiet button at the end.
    m_ui->label->hide();
    m_ui->line->hide();
    const QList<QCheckBox*> filters = { m_ui->releaseFilter, m_ui->snapshotFilter, m_ui->betaFilter, m_ui->alphaFilter,
                                        m_ui->experimentsFilter };
    auto* pills = new QHBoxLayout;
    pills->setContentsMargins(0, 0, 0, 0);
    pills->setSpacing(8);
    for (auto* cb : filters) {
        m_ui->verticalLayout->removeWidget(cb);
        cb->setObjectName("filterPill");
        cb->setCursor(Qt::PointingHandCursor);
        pills->addWidget(cb);
    }
    pills->addStretch(1);
    m_ui->verticalLayout->removeWidget(m_ui->refreshBtn);
    m_ui->refreshBtn->setObjectName("ghostPill");
    m_ui->refreshBtn->setCursor(Qt::PointingHandCursor);
    pills->addWidget(m_ui->refreshBtn);

    // The loader radios become one segmented control, like instance sorting in Settings.
    const QList<QRadioButton*> loaders = { m_ui->noneFilter, m_ui->neoForgeFilter, m_ui->forgeFilter,
                                           m_ui->fabricFilter, m_ui->quiltFilter,   m_ui->liteLoaderFilter };
    auto* seg = new QWidget(this);
    seg->setObjectName("segmented");
    auto* segLayout = new QHBoxLayout(seg);
    segLayout->setContentsMargins(0, 0, 0, 0);
    segLayout->setSpacing(2);
    auto* segGroup = new QButtonGroup(seg);
    segGroup->setExclusive(true);
    for (int i = 0; i < loaders.size(); ++i) {
        m_ui->verticalLayout_2->removeWidget(loaders[i]);
        auto* b = new QPushButton(loaders[i]->text().remove('&'), seg);
        b->setObjectName("segBtn");
        b->setAutoDefault(false);
                EdgeFilter::apply(b, 6, QColor(255, 255, 255, 0));
        b->setCheckable(true);
        b->setChecked(loaders[i]->isChecked());
        b->setCursor(Qt::PointingHandCursor);
        segGroup->addButton(b, i);
        segLayout->addWidget(b, 1);
        connect(b, &QPushButton::clicked, seg, [loaders, i] { loaders[i]->setChecked(true); });
        connect(loaders[i], &QRadioButton::toggled, b, [b](bool on) {
            if (on)
                b->setChecked(true);
        });
        loaders[i]->hide();
    }
    SlideIndicator::attach(seg, "segBtn", "segIndicator", Tokens::motionBase);
    m_ui->loaderLabel->hide();
    m_ui->verticalLayout_2->removeWidget(m_ui->loaderRefreshBtn);
    m_ui->loaderRefreshBtn->setObjectName("ghostPill");
    m_ui->loaderRefreshBtn->setCursor(Qt::PointingHandCursor);
    auto* loaderRow = new QHBoxLayout;
    loaderRow->setContentsMargins(0, 0, 0, 0);
    loaderRow->setSpacing(8);
    loaderRow->addWidget(seg, 1);
    loaderRow->addWidget(m_ui->loaderRefreshBtn);

    // Rebuild the page column: pills, the version panel, then the loader section.
    m_ui->minecraftLayout->removeWidget(m_ui->versionList);
    m_ui->loaderLayout->removeWidget(m_ui->loaderVersionList);
    while (auto* item = v3->takeAt(0))
        delete item;  // a layout item that wraps a nested layout IS the layout
    v3->setSpacing(0);
    v3->addLayout(pills);
    v3->addSpacing(8);
    v3->addWidget(m_ui->versionList, 3);
    v3->addSpacing(10);
    auto* loaderCap = new QLabel(tr("MOD LOADER"), this);
    loaderCap->setObjectName("monoLabel");
    v3->addWidget(loaderCap);
    v3->addSpacing(6);
    v3->addLayout(loaderRow);
    v3->addSpacing(6);
    v3->addWidget(m_ui->loaderVersionList, 2);
    // The loader pane spends most of its life empty; keep its floor low so the version
    // list above gets the room.
    m_ui->versionList->setMinimumHeight(200);
    m_ui->loaderVersionList->setMinimumHeight(84);

    // Rounded panels with hairline rows, and no table headers. Rows paint as one continuous
    // surface and the panel edge is a single stroked rounded rect (the sheet border joints
    // leave square stubs at the corners).
    for (auto* vsw : { m_ui->versionList, m_ui->loaderVersionList }) {
        if (auto* view = vsw->view()) {
            view->setHeaderHidden(true);
            view->setRootIsDecorated(false);
            view->setObjectName("verList");
            view->setItemDelegate(new RowFillDelegate(view));
            EdgeFilter::apply(view, 14, QColor(255, 255, 255, 23));
            view->style()->unpolish(view);
            view->style()->polish(view);
        }
        EdgeFilter::apply(vsw->searchField(), 10, QColor(255, 255, 255, 54));
        // Two identical unlabelled "Search" fields sit between two lists; the placeholder is the only
        // thing on screen that says which list each one filters.
        vsw->searchField()->setPlaceholderText(vsw == m_ui->versionList ? tr("Search versions")
                                                                       : tr("Search mod loader versions"));
    }
    for (auto* cb : filters)
        EdgeFilter::apply(cb, 13, QColor(255, 255, 255, 26));
    for (auto* b : { m_ui->refreshBtn, m_ui->loaderRefreshBtn })
        EdgeFilter::apply(b, 17, QColor(255, 255, 255, 56));
}

void CustomPage::openedImpl()
{
    if (!m_initialized) {
        auto vlist = APPLICATION->metadataIndex()->get("net.minecraft");
        m_ui->versionList->initialize(vlist.get());
        m_initialized = true;
    } else {
        suggestCurrent();
    }
}

void CustomPage::refresh()
{
    m_ui->versionList->loadList(true);
}

void CustomPage::loaderRefresh()
{
    if (m_ui->noneFilter->isChecked()) {
        return;
    }
    m_ui->loaderVersionList->loadList(true);
}

void CustomPage::filterChanged()
{
    QStringList out;
    if (m_ui->alphaFilter->isChecked()) {
        out << "(alpha)";
    }
    if (m_ui->betaFilter->isChecked()) {
        out << "(beta)";
    }
    if (m_ui->snapshotFilter->isChecked()) {
        out << "(snapshot)";
    }
    if (m_ui->releaseFilter->isChecked()) {
        out << "(release)";
    }
    if (m_ui->experimentsFilter->isChecked()) {
        out << "(experiment)";
    }
    auto regexp = out.join('|');
    m_ui->versionList->setFilter(BaseVersionList::TypeRole, Filters::regexp(QRegularExpression(regexp)));
}

void CustomPage::loaderFilterChanged()
{
    // With no loader selected there is no list to search, so the field goes away instead of sitting
    // there dead next to an empty-state message.
    m_ui->loaderVersionList->searchField()->setVisible(m_selectedVersion && !m_ui->noneFilter->isChecked());
    QString minecraftVersion;
    if (m_selectedVersion) {
        minecraftVersion = m_selectedVersion->descriptor();
    } else {
        m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "AAA");  // empty list
        m_ui->loaderVersionList->setEmptyString(tr("No Minecraft version is selected."));
        m_ui->loaderVersionList->setEmptyMode(VersionListView::String);
        return;
    }
    if (m_ui->noneFilter->isChecked()) {
        m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "AAA");  // empty list
        m_ui->loaderVersionList->setEmptyString(tr("No mod loader is selected."));
        m_ui->loaderVersionList->setEmptyMode(VersionListView::String);
        return;
    }
    if (m_ui->neoForgeFilter->isChecked()) {
        m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, minecraftVersion);
        m_selectedLoader = "net.neoforged";
    } else if (m_ui->forgeFilter->isChecked()) {
        m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, minecraftVersion);
        m_selectedLoader = "net.minecraftforge";
    } else if (m_ui->fabricFilter->isChecked()) {
        // FIXME: dirty hack because the launcher is unaware of Fabric's dependencies
        if (Version(minecraftVersion) >= Version("1.14")) {  // Fabric/Quilt supported
            m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "");
        } else {                                                                                 // Fabric/Quilt unsupported
            m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "AAA");  // clear list
        }
        m_selectedLoader = "net.fabricmc.fabric-loader";
    } else if (m_ui->quiltFilter->isChecked()) {
        // FIXME: dirty hack because the launcher is unaware of Quilt's dependencies (same as Fabric)
        if (Version(minecraftVersion) >= Version("1.14")) {  // Fabric/Quilt supported
            m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "");
        } else {                                                                                 // Fabric/Quilt unsupported
            m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, "AAA");  // clear list
        }
        m_selectedLoader = "org.quiltmc.quilt-loader";
    } else if (m_ui->liteLoaderFilter->isChecked()) {
        m_ui->loaderVersionList->setExactFilter(BaseVersionList::ParentVersionRole, minecraftVersion);
        m_selectedLoader = "com.mumfrey.liteloader";
    }

    auto vlist = APPLICATION->metadataIndex()->get(m_selectedLoader);
    m_ui->loaderVersionList->initialize(vlist.get());
    m_ui->loaderVersionList->selectRecommended();
    m_ui->loaderVersionList->setEmptyString(tr("No versions are currently available for Minecraft %1").arg(minecraftVersion));
}

CustomPage::~CustomPage()
{
    delete m_ui;
}

bool CustomPage::shouldDisplay() const
{
    return true;
}

void CustomPage::retranslate()
{
    m_ui->retranslateUi(this);
}

BaseVersion::Ptr CustomPage::selectedVersion() const
{
    return m_selectedVersion;
}

BaseVersion::Ptr CustomPage::selectedLoaderVersion() const
{
    return m_selectedLoaderVersion;
}

QString CustomPage::selectedLoader() const
{
    return m_selectedLoader;
}

QString CustomPage::selectedLoaderName() const
{
    if (m_ui->neoForgeFilter->isChecked()) {
        return m_ui->neoForgeFilter->text();
    }
    if (m_ui->forgeFilter->isChecked()) {
        return m_ui->forgeFilter->text();
    }
    if (m_ui->fabricFilter->isChecked()) {
        return m_ui->fabricFilter->text();
    }
    if (m_ui->quiltFilter->isChecked()) {
        return m_ui->quiltFilter->text();
    }
    if (m_ui->liteLoaderFilter->isChecked()) {
        return m_ui->liteLoaderFilter->text();
    }
    return QString();
}

void CustomPage::suggestCurrent()
{
    if (!isOpened) {
        return;
    }

    if (!m_selectedVersion) {
        m_dialog->setSuggestedPack();
        return;
    }

    // There isn't a selected version if the version list is empty
    if (m_ui->loaderVersionList->selectedVersion() == nullptr) {
        m_dialog->setSuggestedPack(m_selectedVersion->descriptor(), new VanillaCreationTask(m_selectedVersion));
    } else {
        QString suggestedName = QString("%1 %2").arg(m_selectedVersion->descriptor(), selectedLoaderName());
        m_dialog->setSuggestedPack(suggestedName, new VanillaCreationTask(m_selectedVersion, m_selectedLoader, m_selectedLoaderVersion));
    }
    m_dialog->setSuggestedIcon("default");
}

void CustomPage::setSelectedVersion(BaseVersion::Ptr version)
{
    m_selectedVersion = std::move(version);
    suggestCurrent();
    loaderFilterChanged();
}

void CustomPage::setSelectedLoaderVersion(BaseVersion::Ptr version)
{
    m_selectedLoaderVersion = std::move(version);
    suggestCurrent();
}
