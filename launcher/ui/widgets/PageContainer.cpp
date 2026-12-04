#include <QElapsedTimer>
// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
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

#include "PageContainer.h"
#include "BuildConfig.h"
#include "PageContainer_p.h"

#include <QDialogButtonBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPushButton>
#include <QSortFilterProxyModel>
#include <QStackedLayout>
#include <QStyledItemDelegate>
#include <QUrl>
#include <utility>

#include "settings/SettingsObject.h"

#include "ui/widgets/IconLabel.h"
#include "ui/widgets/SettingsTabs.h"
#include "ui/widgets/PageTransition.h"

#include "Application.h"
#include "DesktopServices.h"

class PageEntryFilterModel : public QSortFilterProxyModel {
   public:
    explicit PageEntryFilterModel(QObject* parent = nullptr) : QSortFilterProxyModel(parent) {}

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override
    {
        const QString pattern = filterRegularExpression().pattern();
        auto* const model = static_cast<PageModel*>(sourceModel());
        auto* const page = model->pages().at(sourceRow);
        if (!page->shouldDisplay()) {
            return false;
        }
        // Regular contents check, then check page-filter.
        return QSortFilterProxyModel::filterAcceptsRow(sourceRow, sourceParent);
    }
};

PageContainer::PageContainer(BasePageProvider* pageProvider, QString defaultId, QWidget* parent)
    : QWidget(parent), m_proxyModel(new PageEntryFilterModel(this)), m_model(new PageModel(this))
{
    createUI();
    useSidebarStyle(true);
    m_containerTitle = pageProvider->dialogTitle();

    int counter = 0;
    auto pages = pageProvider->getPages();
    for (auto* page : pages) {
        auto* widget = dynamic_cast<QWidget*>(page);
        widget->setParent(this);
        page->stackIndex = m_pageStack->addWidget(widget);
        // A page must not set the window minimum height (Settings alone forced 842px, cutting Kill/Close off on 720p).
        widget->setSizePolicy(widget->sizePolicy().horizontalPolicy(), QSizePolicy::Ignored);
        page->listIndex = counter;
        page->setParentContainer(this);
        counter++;
    }
    m_model->setPages(pages);

    m_proxyModel->setSourceModel(m_model);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    m_pageList->setIconSize(QSize(pageIconSize, pageIconSize));
    m_pageList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pageList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_pageList->setSizeAdjustPolicy(QAbstractScrollArea::AdjustIgnored);
    m_pageList->setModel(m_proxyModel);
    connect(m_pageList->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &PageContainer::currentChanged);
    m_pageStack->setStackingMode(QStackedLayout::StackOne);
    m_pageList->setFocus();
    selectPage(std::move(defaultId));
}

bool PageContainer::selectPage(QString pageId)
{
    // now find what we want to have selected...
    auto* page = m_model->findPageEntryById(pageId);
    QModelIndex index;
    if (page) {
        index = m_proxyModel->mapFromSource(m_model->index(page->listIndex));
    }
    if (!index.isValid()) {
        index = m_proxyModel->index(0, 0);
    }
    if (index.isValid()) {
        m_pageList->setCurrentIndex(index);
        return true;
    }
    return false;
}

BasePage* PageContainer::getPage(QString pageId)
{
    return m_model->findPageEntryById(pageId);
}

BasePage* PageContainer::selectedPage() const
{
    return m_currentPage;
}

const QList<BasePage*>& PageContainer::getPages() const
{
    return m_model->pages();
}

void PageContainer::refreshContainer()
{
    m_proxyModel->invalidate();
    syncTabsFromModel();
    if (!m_currentPage->shouldDisplay()) {
        auto index = m_proxyModel->index(0, 0);
        if (index.isValid()) {
            m_pageList->setCurrentIndex(index);
        } else {
            // FIXME: unhandled corner case: what to do when there's no page to select?
        }
    }
}

void PageContainer::createUI()
{
    m_pageStack = new QStackedLayout;
    m_pageList = new PageView;
    m_pageList->setObjectName("pageSidebar");
    m_header = new QLabel();
    m_header->setObjectName("pageHeader");

    QFont headerLabelFont = m_header->font();
    headerLabelFont.setBold(true);
    const int pointSize = headerLabelFont.pointSize();
    if (pointSize > 0) {
        headerLabelFont.setPointSize(pointSize + 6);
    }
    m_header->setFont(headerLabelFont);

    auto* headerHLayout = new QHBoxLayout;
    headerHLayout->addWidget(m_header);
    headerHLayout->setContentsMargins(4, 4, 0, 4);
    m_headerLayout = headerHLayout;

    m_pageStack->setContentsMargins(0, 0, 0, 0);
    m_pageStack->addWidget(new QWidget(this));

    m_layout = new QGridLayout;
    m_layout->addLayout(headerHLayout, 0, 1, 1, 1);
    m_layout->addWidget(m_pageList, 0, 0, 3, 1);
    m_layout->addLayout(m_pageStack, 1, 1, 1, 1);
    m_layout->setColumnStretch(1, 4);

    m_tabs = new SettingsTabs(this);
    m_tabs->hide();
    connect(m_tabs, &SettingsTabs::activated, this, [this](int row) {
        const QModelIndex index = m_proxyModel->index(row, 0);
        if (index.isValid())
            m_pageList->setCurrentIndex(index);
    });
    // Elysium: roomier page layout (sidebar + content cards)
    m_layout->setContentsMargins(16, 12, 16, 12);
    m_layout->setHorizontalSpacing(18);
    m_layout->setVerticalSpacing(8);
    setLayout(m_layout);
}

void PageContainer::setSidebarHeader(QWidget* widget)
{
    if (!widget)
        return;
    widget->setParent(this);
    m_layout->removeWidget(m_pageList);
    m_layout->addWidget(widget, 0, 0, 1, 1);
    m_layout->addWidget(m_pageList, 1, 0, 2, 1);
}

void PageContainer::retranslate()
{
    if (m_currentPage) {
        m_header->setText(m_currentPage->displayName());
    }

    for (auto* page : m_model->pages()) {
        page->retranslate();
    }
}

void PageContainer::addButtons(QWidget* buttons)
{
    m_buttonsWidget = buttons;
    if (m_topTabs)
        m_layout->addWidget(buttons, 3, 0, 1, 2);
    else
        m_layout->addWidget(buttons, 2, 1, 1, 2);
}

void PageContainer::addButtons(QLayout* buttons)
{
    m_buttonsLayout = buttons;
    if (m_topTabs)
        m_layout->addLayout(buttons, 3, 0, 1, 2);
    else
        m_layout->addLayout(buttons, 2, 1, 1, 2);
}

void PageContainer::setTopTabs(bool topTabs)
{
    if (m_topTabs == topTabs)
        return;
    m_topTabs = topTabs;

    if (topTabs) {
        m_pageList->hide();
        m_tabs->show();

        // Tabs on the top row, page title under them, content full width, buttons at the bottom.
        m_layout->removeWidget(m_pageList);
        m_layout->removeItem(m_headerLayout);
        m_layout->removeWidget(m_tabs);
        // Title first, tab strip under it, then the page: the order the settings sheet mockup uses.
        m_layout->addLayout(m_headerLayout, 0, 0, 1, 2);
        m_layout->addWidget(m_tabs, 1, 0, 1, 2, Qt::AlignLeft);
        m_layout->removeItem(m_pageStack);
        m_layout->addLayout(m_pageStack, 2, 0, 1, 2);
        m_layout->setColumnStretch(0, 0);
        m_layout->setColumnStretch(1, 1);
        m_layout->setContentsMargins(16, 12, 16, 12);
        m_layout->setVerticalSpacing(10);
        if (m_buttonsWidget) {
            m_layout->removeWidget(m_buttonsWidget);
            m_layout->addWidget(m_buttonsWidget, 3, 0, 1, 2);
        }
        if (m_buttonsLayout) {
            m_layout->removeItem(m_buttonsLayout);
            m_layout->addLayout(m_buttonsLayout, 3, 0, 1, 2);
        }
        m_headerLayout->setContentsMargins(2, 0, 2, 0);
        // In the sheet the page name is on the tab that is selected, so the title row names the
        // whole sheet instead of repeating the tab.
        m_header->setObjectName("sheetTitle");
        m_header->setText(m_containerTitle);
        m_header->style()->unpolish(m_header);
        m_header->style()->polish(m_header);
        rebuildTabs();
        m_tabs->setFocus();
    } else {
        m_pageList->show();
        m_tabs->hide();
        m_layout->removeWidget(m_tabs);
        m_layout->removeItem(m_headerLayout);
        m_layout->addItem(m_headerLayout, 0, 1, 1, 1);
        m_layout->removeItem(m_pageStack);
        m_layout->addLayout(m_pageStack, 1, 1, 1, 1);
        m_layout->addWidget(m_pageList, 0, 0, 3, 1);
        m_layout->setColumnStretch(0, 0);
        m_layout->setColumnStretch(1, 4);
        if (m_buttonsWidget) {
            m_layout->removeWidget(m_buttonsWidget);
            m_layout->addWidget(m_buttonsWidget, 2, 1, 1, 2);
        }
        if (m_buttonsLayout) {
            m_layout->removeItem(m_buttonsLayout);
            m_layout->addLayout(m_buttonsLayout, 2, 1, 1, 2);
        }
    }
}

void PageContainer::rebuildTabs()
{
    if (!m_tabs || !m_proxyModel)
        return;
    QStringList labels;
    for (int row = 0; row < m_proxyModel->rowCount(); ++row)
        labels << m_proxyModel->index(row, 0).data(Qt::DisplayRole).toString();
    m_tabs->setLabels(labels);
    m_tabs->setCurrent(m_pageList->currentIndex().row(), false);
}

void PageContainer::syncTabsFromModel()
{
    if (m_topTabs)
        rebuildTabs();
}

void PageContainer::useSidebarStyle(bool sidebar)
{
    m_pageList->setProperty("_kde_side_panel_view", sidebar);
}

void PageContainer::showPage(int row)
{
    QElapsedTimer perfT;
    perfT.start();
    struct PerfLog {
        QElapsedTimer& t;
        ~PerfLog()
        {
            if (qEnvironmentVariableIsSet("ELYSIUM_PERF"))
                fprintf(stderr, "PERF settings showPage %.1f ms\n", t.nsecsElapsed() / 1e6);
        }
    } perfLog{perfT};
    if (m_currentPage) {
        m_currentPage->closed();
    }
    if (row != -1) {
        m_currentPage = m_model->pages().at(row);
    } else {
        m_currentPage = nullptr;
    }
    if (m_currentPage) {
        PageFx::animateStackSwitch(m_pageStack, m_currentPage->stackIndex);
        if (!m_topTabs)
            m_header->setText(m_currentPage->displayName());
        m_currentPage->opened();
    } else {
        PageFx::animateStackSwitch(m_pageStack, 0);
        m_header->setText(m_topTabs ? m_containerTitle : QString());
    }
}

void PageContainer::help()
{
    if (m_currentPage) {
        QString pageId = m_currentPage->helpPage();
        if (pageId.isEmpty()) {
            return;
        }
        DesktopServices::openUrl(QUrl(BuildConfig.HELP_URL.arg(pageId)));
    }
}

void PageContainer::currentChanged(const QModelIndex& current)
{
    int selectedIndex = current.isValid() ? m_proxyModel->mapToSource(current).row() : -1;

    Q_ASSERT(selectedIndex < m_model->pages().size() && selectedIndex >= 0);

    auto* selected = m_model->pages().at(selectedIndex);
    auto* previous = m_currentPage;

    emit selectedPageChanged(previous, selected);

    showPage(selectedIndex);
    if (m_topTabs && m_tabs)
        m_tabs->setCurrent(current.row());
}

bool PageContainer::prepareToClose()
{
    if (!saveAll()) {
        return false;
    }
    if (m_currentPage) {
        m_currentPage->closed();
    }
    return true;
}

bool PageContainer::saveAll()
{
    for (auto* page : m_model->pages()) {
        if (!page->apply()) {
            return false;
        }
    }
    return true;
}

void PageContainer::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslate();
    }
    QWidget::changeEvent(event);
}
