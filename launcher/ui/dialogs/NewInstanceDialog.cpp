// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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
#include "NewInstanceDialog.h"

#include "ui/widgets/EdgeFilter.h"

#include <Application.h>
#include <Json.h>
#include <tasks/Task.h>

#include "InstanceList.h"
#include "icons/IconList.h"

#include "IconPickerDialog.h"
#include "VersionSelectDialog.h"
#include "ui/dialogs/CustomMessageBox.h"

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QDirListing>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPushButton>
#include <QStackedLayout>
#include <QStyle>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>
#include <utility>

#include "ui/pages/modplatform/CustomPage.h"
#include "ui/pages/modplatform/ImportPage.h"
#include "ui/pages/modplatform/atlauncher/AtlPage.h"
#include "ui/pages/modplatform/flame/FlamePage.h"
#include "ui/pages/modplatform/ftb/FtbPage.h"
#include "ui/pages/modplatform/import_ftb/ImportFTBPage.h"
#include "ui/pages/modplatform/legacy_ftb/Page.h"
#include "ui/pages/modplatform/modrinth/ModrinthPage.h"
#include "ui/pages/modplatform/technic/TechnicPage.h"
#include "ui/widgets/PageContainer.h"

namespace {
// Mockup B: four numbered steps down the left rail - Source, Name, Version, Review.
const int kStepCount = 4;
}  // namespace

namespace {

/// A source row. It paints itself instead of leaning on the stylesheet: Qt's QSS renderer paints a
/// button's state backgrounds for it (and the native face behind :checked), so a QSS fill on a row
/// either vanished or came out as an opaque slab. Here the selected row is a neutral translucent
/// fill with a hairline, drawn over the panel, which reads at a glance without borrowing the
/// primary action's white fill.
class SourceRowButton : public QPushButton {
   public:
    SourceRowButton(const QIcon& icon, const QString& text, QWidget* parent) : QPushButton(icon, text, parent)
    {
        setIconSize(QSize(18, 18));
    }

   protected:
    void enterEvent(QEnterEvent* ev) override
    {
        QPushButton::enterEvent(ev);
        update();
    }
    void leaveEvent(QEvent* ev) override
    {
        QPushButton::leaveEvent(ev);
        update();
    }
    void checkStateSet() override
    {
        QPushButton::checkStateSet();
        update();
    }

    void paintEvent(QPaintEvent*) override
    {
        // The sheet's own palette Window is not the theme's: ask the application palette, or a dark
        // theme row would pick the light-theme wash and come out darker than the panel.
        const bool dark = QApplication::palette().color(QPalette::Window).lightnessF() < 0.5;
        const bool checked = isChecked();
        const bool hot = underMouse() && !checked && isEnabled();
        // The wash floats inside the panel: inset from the panel's edge and rounded on all four
        // corners, so a selected row is never an edge-to-edge square slab.
        const qreal rad = 8.0;

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);

        if (checked || hot) {
            const QRectF r = QRectF(rect()).adjusted(4.5, 2.5, -4.5, -2.5);
            QPainterPath path;
            path.addRoundedRect(r, rad, rad);

            if (checked) {
                p.setPen(QPen(dark ? QColor(255, 255, 255, 78) : QColor(0, 0, 0, 56), 1));
                p.setBrush(dark ? QColor(255, 255, 255, 40) : QColor(0, 0, 0, 22));
            } else {
                p.setPen(Qt::NoPen);
                p.setBrush(dark ? QColor(255, 255, 255, 14) : QColor(0, 0, 0, 8));
            }
            p.drawPath(path);
        }

        // hairline between rows, the way a Settings section splits its rows
        if (!property("first").toBool()) {
            p.setPen(QPen(dark ? QColor(255, 255, 255, 18) : QColor(0, 0, 0, 20), 1));
            p.drawLine(QPointF(0.5, 0.5), QPointF(width() - 0.5, 0.5));
        }

        // Icon and label are left-aligned in one fixed icon column. A picker is scanned straight
        // down, so a centred group (which zigzags with the label's width) is the one thing it
        // cannot be. The inset matches the row's 16px padding.
        QFont f = font();
        f.setWeight(checked ? QFont::DemiBold : QFont::Normal);
        p.setFont(f);
        const qreal gap = 10.0;
        const int iw = icon().isNull() ? 0 : iconSize().width();
        const int cy = height() / 2;
        qreal x = 16.0;
        if (iw > 0) {
            const QRect ir(int(x), cy - iconSize().height() / 2, iw, iconSize().height());
            icon().paint(&p, ir, Qt::AlignCenter, isEnabled() ? QIcon::Normal : QIcon::Disabled);
            x += iw + gap;
        }
        const QColor ink = !isEnabled() ? palette().color(QPalette::PlaceholderText) : palette().color(QPalette::WindowText);
        p.setPen(ink);
        p.drawText(QRectF(x, 0, width() - x - 16.0, height()), Qt::AlignLeft | Qt::AlignVCenter, text());
    }
};

}  // namespace

NewInstanceDialog::NewInstanceDialog(const QString& initialGroup,
                                     const QString& url,
                                     const QMap<QString, QString>& extraInfo,
                                     QWidget* parent)
    : QDialog(parent), m_instIconKey("default")
{
    setWindowTitle(tr("New Instance"));
    setWindowIcon(QIcon::fromTheme("new"));
    setModal(true);
    // One glass card floating over the dimmed window, like the mockup: the overlay keeps the
    // scroll card transparent and this dialog paints the card itself.
    setProperty("floatSheet", true);
    setProperty("wizCard", true);
    setProperty("sheetDim", 110);

    // ---- fields (shared across steps) ----
    m_iconButton = new QToolButton(this);
    m_iconButton->setIconSize(QSize(48, 48));
    m_iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
    connect(m_iconButton, &QToolButton::clicked, this, &NewInstanceDialog::iconClicked);

    m_instNameTextBox = new QLineEdit(this);
    m_instNameTextBox->setObjectName("bigField");
    EdgeFilter::apply(m_instNameTextBox, 12, QColor(255, 255, 255, 54));
    m_instNameTextBox->setMaxLength(128);
    m_instNameTextBox->installEventFilter(this);
    // PgUp/PgDn step nav must win over children that eat those keys (the version list pages
    // itself with them), so catch them application-wide while this dialog is active.
    qApp->installEventFilter(this);
    connect(m_instNameTextBox, &QLineEdit::textChanged, this, &NewInstanceDialog::nameEdited);

    m_groupBox = new QComboBox(this);
    m_groupBox->setEditable(true);
    QStringList groups = APPLICATION->instances()->getGroups();
    groups.prepend("");
    auto index = groups.indexOf(initialGroup);
    if (index == -1) {
        index = 1;
        groups.insert(index, initialGroup);
    }
    m_groupBox->addItems(groups);
    m_groupBox->setCurrentIndex(index);
    m_groupBox->lineEdit()->setPlaceholderText(tr("No group"));
    m_groupBox->setMinimumWidth(220);

    m_instDirBox = new QComboBox(this);
    m_instDirBox->setMinimumWidth(220);
    refreshInstDirBox();
    auto lastUsedDir = APPLICATION->settings()->get("LastUsedInstDirForNewInstance").toString();
    int lastUsedIdx = m_instDirBox->findData(lastUsedDir);
    m_instDirBox->setCurrentIndex(lastUsedIdx >= 0 ? lastUsedIdx : 0);

    // ---- rail ----
    auto* rail = new QWidget(this);
    rail->setObjectName("wizRail");
    rail->setFixedWidth(216);
    auto* railLayout = new QVBoxLayout(rail);
    railLayout->setContentsMargins(24, 28, 18, 24);
    railLayout->setSpacing(0);
    auto* railTitle = new QLabel(tr("New instance"), rail);
    railTitle->setObjectName("sheetTitle");
    railLayout->addWidget(railTitle);
    railLayout->addSpacing(20);

    const QString stepNames[kStepCount] = { tr("Source"), tr("Name"), tr("Version"), tr("Review") };
    for (int i = 0; i < kStepCount; ++i) {
        auto* row = new QWidget(rail);
        row->setObjectName("wizStep");
        row->setFocusPolicy(Qt::StrongFocus);
        EdgeFilter::apply(row, 8, QColor(255, 255, 255, 0));  // keyboard-only focus ring
        row->setProperty("stepIndex", i);
        row->setCursor(Qt::PointingHandCursor);
        row->setFixedHeight(36);
        auto* rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(0, 0, 0, 0);
        rowLayout->setSpacing(10);
        auto* num = new QLabel(QString::number(i + 1), row);
        num->setObjectName("wizStepNum");
        num->setAlignment(Qt::AlignCenter);
        auto* text = new QLabel(stepNames[i], row);
        text->setObjectName("wizStepText");
        rowLayout->addWidget(num);
        rowLayout->addWidget(text);
        rowLayout->addStretch(1);
        row->installEventFilter(this);
        m_stepRows.append(row);
        railLayout->addWidget(row);
    }
    railLayout->addStretch(1);

    // ---- body ----
    auto* body = new QWidget(this);
    body->setObjectName("wizBody");
    auto* bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(34, 28, 36, 24);
    bodyLayout->setSpacing(6);

    m_stepCap = new QLabel(body);
    m_stepCap->setObjectName("monoLabel");
    m_stepTitle = new QLabel(body);
    m_stepTitle->setObjectName("sheetTitle");
    bodyLayout->addWidget(m_stepCap);
    bodyLayout->addWidget(m_stepTitle);
    bodyLayout->addSpacing(12);

    m_stepStack = new QStackedLayout;
    m_stepStack->setContentsMargins(0, 0, 0, 0);
    bodyLayout->addLayout(m_stepStack, 1);
    bodyLayout->addSpacing(10);

    auto* buttonRow = new QHBoxLayout;
    buttonRow->setContentsMargins(0, 0, 0, 0);
    buttonRow->setSpacing(8);
    m_backButton = new QPushButton(tr("Back"), body);
    m_backButton->setObjectName("ghostPill");
    EdgeFilter::apply(m_backButton, 17, QColor(255, 255, 255, 56));
    m_backButton->setAutoDefault(false);
    connect(m_backButton, &QPushButton::clicked, this, [this] { goToStep(m_step - 1); });
    m_nextButton = new QPushButton(tr("Next"), body);
    m_nextButton->setObjectName("primaryPill");
    EdgeFilter::apply(m_nextButton, 15, QColor(255, 255, 255, 24));
    m_nextButton->setDefault(true);
    m_nextButton->setAutoDefault(true);
    connect(m_nextButton, &QPushButton::clicked, this, &NewInstanceDialog::stepForward);
    buttonRow->addWidget(m_backButton);
    buttonRow->addStretch(1);
    buttonRow->addWidget(m_nextButton);
    bodyLayout->addLayout(buttonRow);

    auto* rootLayout = new QHBoxLayout(this);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);
    rootLayout->addWidget(rail);
    rootLayout->addWidget(body, 1);

    // ---- the provider pages live on the Version step ----
    m_container = new PageContainer(this, {}, this);
    m_container->setSizePolicy(QSizePolicy::Policy::Preferred, QSizePolicy::Policy::Expanding);
    m_container->layout()->setContentsMargins(0, 0, 0, 0);
    m_container->hidePageList();
    if (auto* header = m_container->findChild<QLabel*>("pageHeader"))
        header->hide();
    connect(m_container, &PageContainer::selectedPageChanged, this, &NewInstanceDialog::selectedPageChanged);
    connect(m_container, &PageContainer::selectedPageChanged, this, [this](BasePage*, BasePage*) { updateNav(); });

    // Step 1: Source - one row per provider.
    auto* sourcePage = new QWidget(this);
    auto* sourceLayout = new QVBoxLayout(sourcePage);
    sourceLayout->setContentsMargins(0, 4, 0, 0);
    sourceLayout->setSpacing(0);
    // One rounded panel of hairline-split rows, the way Settings draws a section.
    auto* sourcePanel = new QWidget(sourcePage);
    sourcePanel->setObjectName("sourcePanel");
    EdgeFilter::apply(sourcePanel, 14, QColor(255, 255, 255, 23));
    auto* panelLayout = new QVBoxLayout(sourcePanel);
    panelLayout->setContentsMargins(0, 0, 0, 0);
    panelLayout->setSpacing(0);
    QList<BasePage*> visiblePages;
    for (auto* page : m_container->getPages())
        if (page->shouldDisplay())
            visiblePages.append(page);
    for (int i = 0; i < visiblePages.size(); ++i) {
        auto* page = visiblePages.at(i);
        auto* button = new SourceRowButton(page->icon(), page->displayName(), sourcePanel);
        button->setObjectName("srcRow");
        // Qt promotes a focused push button to the dialog's default button, and the primary fill
        // follows :default, so a source row went opaque white the moment it was clicked. A row is
        // never the default action: keep the promotion off and let Enter keep going to Next.
        button->setAutoDefault(false);
        EdgeFilter::apply(button, 8, QColor(255, 255, 255, 0));
        button->setProperty("first", i == 0);
        button->setProperty("last", i == visiblePages.size() - 1);
        button->setIconSize(QSize(18, 18));
        button->setCheckable(true);
        button->setAutoExclusive(true);
        button->setCursor(Qt::PointingHandCursor);
        const QString pageId = page->id();
        connect(button, &QPushButton::clicked, this, [this, pageId] {
            m_container->selectPage(pageId);
            updateNav();
        });
        m_sourceButtons.insert(pageId, button);
        panelLayout->addWidget(button);
    }
    sourceLayout->addWidget(sourcePanel);
    sourceLayout->addStretch(1);
    m_stepStack->addWidget(sourcePage);

    // Step 2: Name - one big glass field and a hint, like the mockup.
    auto* namePage = new QWidget(this);
    auto* nameLayout = new QVBoxLayout(namePage);
    nameLayout->setContentsMargins(0, 4, 0, 0);
    nameLayout->setSpacing(10);
    nameLayout->addWidget(m_instNameTextBox);
    auto* nameHint = new QLabel(tr("Shown on the card. You can rename it later."), namePage);
    nameHint->setObjectName("rowSub");
    nameLayout->addWidget(nameHint);
    nameLayout->addStretch(1);
    m_stepStack->addWidget(namePage);

    // Step 3: Version - the selected provider's own page.
    m_stepStack->addWidget(m_container);

    // Step 4: Review - a summary plus the secondary options.
    auto* reviewPage = new QWidget(this);
    auto* reviewLayout = new QVBoxLayout(reviewPage);
    reviewLayout->setContentsMargins(0, 4, 0, 0);
    reviewLayout->setSpacing(0);
    m_reviewSource = new QLabel(reviewPage);
    m_reviewSource->setObjectName("reviewValue");
    m_reviewName = new QLabel(reviewPage);
    m_reviewName->setObjectName("reviewValue");
    m_reviewVersion = new QLabel(reviewPage);
    m_reviewVersion->setObjectName("reviewValue");
    reviewLayout->addWidget(makeReviewRow(tr("Source"), m_reviewSource, true));
    reviewLayout->addWidget(makeReviewRow(tr("Name"), m_reviewName, false));
    reviewLayout->addWidget(makeReviewRow(tr("Version"), m_reviewVersion, false));
    reviewLayout->addSpacing(14);
    reviewLayout->addWidget(makeReviewRow(tr("Group"), m_groupBox, true));
    reviewLayout->addWidget(makeReviewRow(tr("Location"), m_instDirBox, false));
    reviewLayout->addWidget(makeReviewRow(tr("Icon"), m_iconButton, false));

    m_copyTemplateDirCheckbox = new QCheckBox(reviewPage);
    // The box, not a box with room for a label it does not have: at its natural width the indicator sits
    // at the left of the widget, which left it a few pixels inside the right edge every other row shares.
    m_copyTemplateDirCheckbox->setFixedWidth(20);
    QString templateDir = APPLICATION->settings()->get("TemplateDir").toString();
    if (templateDir.isEmpty() || !QDir(templateDir).exists()) {
        m_copyTemplateDirCheckbox->setChecked(false);
        m_copyTemplateDirCheckbox->setEnabled(false);
        m_copyTemplateDirCheckbox->setToolTip(tr("Template directory does not exist."));
    } else {
        m_copyTemplateDirCheckbox->setChecked(true);
        m_copyTemplateDirCheckbox->setEnabled(true);
    }
    reviewLayout->addWidget(makeReviewRow(tr("Use instance template"), m_copyTemplateDirCheckbox, false));
    reviewLayout->addStretch(1);
    m_stepStack->addWidget(reviewPage);

    // Preselect the first source so the rail starts in a valid state.
    if (auto* selected = m_container->selectedPage()) {
        if (auto* button = m_sourceButtons.value(selected->id()))
            button->setChecked(true);
    }

    if (!url.isEmpty()) {
        QUrl actualUrl(url);
        const auto packId = extraInfo.value("pack_id");
        if (actualUrl.scheme().compare("modrinth", Qt::CaseInsensitive) == 0 && !packId.isEmpty()) {
            auto* page = dynamic_cast<ModrinthPage*>(m_container->getPage("modrinth"));
            if (page) {
                m_searchTerm = "#" + packId;
                page->setSearchTerm(m_searchTerm);
                m_container->selectPage(page->id());
                if (auto* button = m_sourceButtons.value(page->id()))
                    button->setChecked(true);
                goToStep(2);
            }
        } else {
            m_container->selectPage("import");
            if (auto* button = m_sourceButtons.value(QStringLiteral("import")))
                button->setChecked(true);
            m_importPage->setUrl(url);
            m_importPage->setExtraInfo(extraInfo);
            goToStep(2);
        }
    }

    setMinimumSize(880, 560);
    // The sheet sizes the card from what the dialog reports when it opens, and a stacked container
    // reports its tallest page. Stating it here keeps that true for the paths that open the wizard on
    // a later step (an import lands on step 3): the card must never come out shorter than step 1 needs.
    setProperty("sheetMinHeight", qMax(680, minimumSizeHint().height()));
    goToStep(m_step);
}

QList<BasePage*> NewInstanceDialog::getPages()
{
    QList<BasePage*> pages;

    m_importPage = new ImportPage(this);

    pages.append(new CustomPage(this));
    pages.append(m_importPage);
    pages.append(new AtlPage(this));
    if (APPLICATION->capabilities() & Application::SupportsFlame) {
        pages.append(new FlamePage(this));
    }
    pages.append(new FtbPage(this));
    pages.append(new LegacyFTB::Page(this));
    pages.append(new FTBImportAPP::ImportFTBPage(this));
    pages.append(new ModrinthPage(this));
    pages.append(new TechnicPage(this));

    return pages;
}

QString NewInstanceDialog::dialogTitle()
{
    return tr("New Instance");
}

QWidget* NewInstanceDialog::makeReviewRow(const QString& label, QWidget* field, bool first)
{
    auto* row = new QWidget(this);
    row->setObjectName("settingsRow");
    row->setProperty("first", first);
    // One height for every review row. Left to their own devices the rows take the height of whatever
    // sits in them - a value label, a pop-up, an icon button - so the page reads as three different
    // rhythms with no header explaining why.
    row->setFixedHeight(44);
    auto* layout = new QHBoxLayout(row);
    layout->setContentsMargins(2, 0, 2, 0);
    layout->setSpacing(12);
    auto* text = new QLabel(label, row);
    text->setObjectName("rowLabel");
    layout->addWidget(text);
    layout->addStretch(1);
    layout->addWidget(field, 0, Qt::AlignVCenter | Qt::AlignRight);
    return row;
}

void NewInstanceDialog::goToStep(int step)
{
    m_step = qBound(0, step, kStepCount - 1);
    if (m_stepStack)
        m_stepStack->setCurrentIndex(m_step);
    if (m_step == 1 && m_instNameTextBox)
        m_instNameTextBox->setFocus();
    updateNav();
}

void NewInstanceDialog::stepForward()
{
    if (m_step >= kStepCount - 1) {
        accept();
        return;
    }
    goToStep(m_step + 1);
}

void NewInstanceDialog::updateNav()
{
    if (!m_nextButton || !m_backButton || !m_stepCap)
        return;

    const QString stepTitles[kStepCount] = { tr("Choose a source"), tr("Name it"), tr("Pick a version"), tr("Review") };
    m_stepCap->setText(tr("STEP %1 OF %2").arg(m_step + 1).arg(kStepCount));
    m_stepTitle->setText(stepTitles[m_step]);

    for (int i = 0; i < m_stepRows.size(); ++i) {
        auto* row = m_stepRows.at(i);
        row->setProperty("active", i == m_step);
        row->style()->unpolish(row);
        row->style()->polish(row);
        // QSS selectors target the row's children, and unpolish does not cascade.
        for (auto* child : row->findChildren<QWidget*>()) {
            child->style()->unpolish(child);
            child->style()->polish(child);
        }
    }

    m_backButton->setEnabled(m_step > 0);

    bool canContinue = false;
    switch (m_step) {
        case 0:
            canContinue = m_container && m_container->selectedPage() != nullptr;
            break;
        case 1:
            canContinue = !instName().isEmpty();
            break;
        case 2:
            canContinue = m_creationTask != nullptr;
            break;
        case 3:
            canContinue = m_creationTask && !instName().isEmpty();
            break;
    }
    m_nextButton->setText(m_step == kStepCount - 1 ? tr("Create") : tr("Next"));
    m_nextButton->setEnabled(canContinue);
    // The pill's own style is keyed on :default and :disabled. Qt's auto-default bookkeeping moves the
    // default when focus enters a field, so step 2 (the name field) drew Next as the muted secondary
    // pill while it was live. State the default with the enable, and repolish: the style cache kept the
    // disabled rule after the button was enabled again.
    m_nextButton->setDefault(canContinue);
    m_nextButton->setAutoDefault(canContinue);
    m_nextButton->style()->unpolish(m_nextButton);
    m_nextButton->style()->polish(m_nextButton);
    m_nextButton->update();

    if (m_step == kStepCount - 1)
        refreshReview();
}

void NewInstanceDialog::refreshReview()
{
    if (!m_reviewSource)
        return;
    auto* page = m_container ? m_container->selectedPage() : nullptr;
    m_reviewSource->setText(page ? page->displayName() : QStringLiteral("-"));
    m_reviewName->setText(instName().isEmpty() ? QStringLiteral("-") : instName());
    QString version = m_suggestedName.trimmed();
    if (!m_importVersion.isEmpty())
        version = version.isEmpty() ? m_importVersion : QStringLiteral("%1 (%2)").arg(version, m_importVersion);
    m_reviewVersion->setText(version.isEmpty() ? QStringLiteral("-") : version);
}

void NewInstanceDialog::reject()
{
    // This is just so that the pages get the close() call and can react to it, if needed.
    m_container->prepareToClose();

    QDialog::reject();
}

void NewInstanceDialog::accept()
{
    auto chosenDir = instDir();
    if (!QDir(chosenDir).exists()) {
        CustomMessageBox::selectable(
            this, tr("Directory unavailable"),
            tr("The instance directory \"%1\" is no longer accessible. Please choose another location.").arg(chosenDir),
            QMessageBox::Warning)
            ->exec();
        refreshInstDirBox();
        return;
    }

    APPLICATION->settings()->set("LastUsedInstDirForNewInstance", chosenDir);
    importIconNow();

    // This is just so that the pages get the close() call and can react to it, if needed.
    m_container->prepareToClose();

    QDialog::accept();
}

void NewInstanceDialog::refreshInstDirBox()
{
    QString previouslySelected = m_instDirBox->currentData().toString();
    m_instDirBox->clear();

    auto addAccessibleDir = [this](const QString& dir, const QString& label) {
        if (dir.isEmpty())
            return;
        QString canonical = QDir(dir).canonicalPath();
        if (canonical.isEmpty())
            return;
        m_instDirBox->addItem(label.isEmpty() ? canonical : label, canonical);
    };

    auto instDir = APPLICATION->settings()->get("InstanceDir").toString();
    addAccessibleDir(instDir, tr("Default (%1)").arg(instDir));
    const auto instDirs = Json::toStringList(APPLICATION->settings()->get("AdditionalInstanceDirs").toString());
    for (const auto& dir : instDirs) {
        addAccessibleDir(dir, {});
    }

    int idx = m_instDirBox->findData(previouslySelected);
    m_instDirBox->setCurrentIndex(idx >= 0 ? idx : 0);
}

void NewInstanceDialog::setSuggestedPack(const QString& name, InstanceTask* task)
{
    m_creationTask.reset(task);

    m_suggestedName = name;

    if (!m_nameFieldEditedByUser) {
        m_instNameTextBox->blockSignals(true);
        m_instNameTextBox->setText(name);
        updateDialogState();
        m_instNameTextBox->blockSignals(false);
        m_nameFieldSelectedOnce = false;
    }
    m_importVersion.clear();

    if (!task) {
        m_iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        m_importIcon = false;
    }

    updateDialogState();
}

void NewInstanceDialog::setSuggestedPack(const QString& name, QString version, InstanceTask* task)
{
    m_creationTask.reset(task);

    m_suggestedName = name;

    if (!m_nameFieldEditedByUser) {
        m_instNameTextBox->blockSignals(true);
        m_instNameTextBox->setText(name);
        updateDialogState();
        m_instNameTextBox->blockSignals(false);
        m_nameFieldSelectedOnce = false;
    }
    m_importVersion = std::move(version);

    if (!task) {
        m_iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        m_importIcon = false;
    }

    updateDialogState();
}

void NewInstanceDialog::setSuggestedIconFromFile(const QString& path, const QString& name)
{
    m_importIcon = true;
    m_importIconPath = path;
    m_importIconName = name;

    // Hmm, for some reason they can be to small
    m_iconButton->setIcon(QIcon(QPixmap::fromImage(WebpFallback::load(path))));
}

void NewInstanceDialog::setSuggestedIcon(const QString& key)
{
    m_importIcon = false;

    if (key == "default") {
        m_iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        return;
    }

    auto icon = APPLICATION->icons()->getIcon(key);

    m_iconButton->setIcon(icon);
}

InstanceTask* NewInstanceDialog::extractTask()
{
    InstanceTask* extracted = m_creationTask.release();

    extracted->setName(m_instNameTextBox->text().trimmed());
    extracted->setOriginalName(m_suggestedName.trimmed(), m_importVersion);

    extracted->setGroup(instGroup());
    extracted->setIcon(iconKey());
    extracted->setTargetDir(instDir());
    extracted->setCopyTemplateDir(copyTemplateDir());
    return extracted;
}

void NewInstanceDialog::updateDialogState()
{
    updateNav();
}

QString NewInstanceDialog::instName() const
{
    auto result = m_instNameTextBox->text().trimmed();
    if (!result.isEmpty()) {
        return result;
    }
    result = m_suggestedName.trimmed();
    if (!result.isEmpty()) {
        return result;
    }
    return QString();
}

bool NewInstanceDialog::copyTemplateDir() const
{
    return m_copyTemplateDirCheckbox->isChecked();
}

QString NewInstanceDialog::instGroup() const
{
    return m_groupBox->currentText();
}
QString NewInstanceDialog::iconKey() const
{
    return m_instIconKey;
}

QString NewInstanceDialog::instDir() const
{
    return m_instDirBox->currentData().toString();
}

void NewInstanceDialog::iconClicked()
{
    importIconNow();  // so the user can switch back
    IconPickerDialog dlg(this);
    dlg.execWithSelection(m_instIconKey);

    if (dlg.result() == QDialog::Accepted) {
        m_instIconKey = dlg.selectedIconKey;
        m_iconButton->setIcon(APPLICATION->icons()->getIcon(m_instIconKey));
        m_importIcon = false;
    }
}

void NewInstanceDialog::nameEdited([[maybe_unused]] const QString& text)
{
    m_nameFieldEditedByUser = true;
    updateDialogState();
}

void NewInstanceDialog::importIconNow()
{
    if (m_importIcon) {
        APPLICATION->icons()->installIcon(m_importIconPath, m_importIconName);
        m_instIconKey = m_importIconName.mid(0, m_importIconName.lastIndexOf('.'));
        m_importIcon = false;
    }
}

bool NewInstanceDialog::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_instNameTextBox && event->type() == QEvent::FocusIn && !m_nameFieldSelectedOnce) {
        m_nameFieldSelectedOnce = true;
        QTimer::singleShot(0, m_instNameTextBox, &QLineEdit::selectAll);
    }
    if (event->type() == QEvent::KeyPress && isActiveWindow()) {
        auto* ke = static_cast<QKeyEvent*>(event);
        if (ke->key() == Qt::Key_PageUp && m_step > 0) {
            goToStep(m_step - 1);
            return true;
        }
        if (ke->key() == Qt::Key_PageDown && m_step < 3) {
            stepForward();
            return true;
        }
    }
    if (event->type() == QEvent::MouseButtonRelease
        || (event->type() == QEvent::KeyPress
            && (static_cast<QKeyEvent*>(event)->key() == Qt::Key_Return || static_cast<QKeyEvent*>(event)->key() == Qt::Key_Enter
                || static_cast<QKeyEvent*>(event)->key() == Qt::Key_Space))) {
        auto* row = qobject_cast<QWidget*>(watched);
        if (row && row->objectName() == QStringLiteral("wizStep")) {
            const int target = row->property("stepIndex").toInt();
            // Steps only read one way: back to revisit, never forward past the flow.
            if (target < m_step)
                goToStep(target);
        }
    }
    return QDialog::eventFilter(watched, event);
}

void NewInstanceDialog::selectedPageChanged(BasePage* previous, BasePage* selected)
{
    auto* prevPage = dynamic_cast<ModpackProviderBasePage*>(previous);
    if (prevPage) {
        m_searchTerm = prevPage->getSerachTerm();
    }

    auto* nextPage = dynamic_cast<ModpackProviderBasePage*>(selected);
    if (nextPage) {
        nextPage->setSearchTerm(m_searchTerm);
    }
}
