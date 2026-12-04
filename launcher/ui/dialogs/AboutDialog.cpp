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

#include "AboutDialog.h"

#include <QButtonGroup>
#include <QFile>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStackedWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

#include "Application.h"
#include "BuildConfig.h"
#include "Markdown.h"
#include "StringUtils.h"
#include "ui/themes/ElysiumTokens.h"
#include "ui/widgets/EdgeFilter.h"
#include "ui/widgets/PageTransition.h"
#include "ui/widgets/SlideIndicator.h"
#include "ui/widgets/ScrollFade.h"

namespace {

QString readDocument(const char* resource, bool markdown)
{
    QFile dataFile(resource);
    if (!dataFile.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open file" << dataFile.fileName() << "for reading:" << dataFile.errorString();
        return {};
    }
    const QByteArray content = dataFile.readAll();
    dataFile.close();
    return markdown ? markdownToHTML(content) : QString::fromUtf8(content);
}

// COPYING.md indents its paragraphs as markdown code blocks, which render as monospaced
// lines that cannot wrap. Drop the leading indent so the licence reads as paragraphs.
QString dedentMarkdown(const char* resource)
{
    QFile dataFile(resource);
    if (!dataFile.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open file" << dataFile.fileName() << "for reading:" << dataFile.errorString();
        return {};
    }
    QStringList lines = QString::fromUtf8(dataFile.readAll()).split('\n');
    dataFile.close();
    for (auto& l : lines) {
        // Indented 4+ means "code block" to markdown, but here it is always licence
        // prose: strip the indent fully so every paragraph wraps.
        if (l.startsWith(QStringLiteral("    ")))
            l = l.trimmed();
    }
    return markdownToHTML(lines.join('\n').toUtf8());
}

// One Credits row: project name on the left, its licence quiet on the right, a hairline
// above every row but the first. The rows say where Elysium comes from; they are not links.
QWidget* creditRow(const QString& name, const QString& license, bool first)
{
    auto* row = new QWidget;
    row->setObjectName("creditRow");
    row->setProperty("first", first);
    auto* lay = new QHBoxLayout(row);
    lay->setContentsMargins(16, 0, 16, 0);
    auto* n = new QLabel(name, row);
    n->setObjectName("rowLabel");
    auto* l = new QLabel(license, row);
    l->setObjectName("rowSub");
    lay->addWidget(n);
    lay->addStretch(1);
    lay->addWidget(l);
    row->setMinimumHeight(44);
    row->setMaximumHeight(44);
    return row;
}

// A page of the right column: a translucent panel holding one widget (rows or text).
QWidget* panelPage(QWidget* inner)
{
    auto* page = new QWidget;
    page->setObjectName("sourcePanel");
    auto* lay = new QVBoxLayout(page);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->setSpacing(0);
    lay->addWidget(inner);
    return page;
}

QTextBrowser* textPage(const QString& html)
{
    auto* text = new QTextBrowser;
    text->setObjectName("sheetText");
    text->setHtml(StringUtils::htmlListPatch(html));
    text->setOpenExternalLinks(true);
    text->setFrameShape(QFrame::NoFrame);
    text->setFocusPolicy(Qt::ClickFocus);
    ScrollFade::style(text);
    return text;
}

}  // namespace

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("About %1").arg(BuildConfig.LAUNCHER_DISPLAYNAME));
    setMinimumSize(700, 440);
    resize(740, 470);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(28, 26, 28, 22);
    root->setSpacing(28);

    // Left column: the app, its version and the update action. Everything else lives in
    // the segmented panel on the right.
    auto* left = new QVBoxLayout();
    left->setSpacing(0);
    auto* icon = new QLabel(this);
    icon->setPixmap(APPLICATION->logo().pixmap(72, 72));
    icon->setFixedSize(72, 72);
    left->addWidget(icon);
    left->addSpacing(14);
    auto* title = new QLabel(BuildConfig.LAUNCHER_DISPLAYNAME, this);
    title->setObjectName("sheetTitle");
    left->addWidget(title);
    auto* version = new QLabel(BuildConfig.printableVersionString(), this);
    version->setObjectName("rowSub");
    left->addWidget(version);
    left->addSpacing(18);
    auto* update = new QPushButton(tr("Check for updates"), this);
    update->setObjectName("ghostPill");
    update->setCursor(Qt::PointingHandCursor);
    update->setAutoDefault(false);
    if (APPLICATION->updaterEnabled()) {
        connect(update, &QPushButton::clicked, APPLICATION, &Application::triggerUpdateCheck);
    } else {
        update->setEnabled(false);
        update->setToolTip(tr("This build has no updater configured."));
    }
    left->addWidget(update, 0, Qt::AlignLeft);
    left->addStretch(1);
    auto* copyright = new QLabel(BuildConfig.LAUNCHER_COPYRIGHT, this);
    copyright->setObjectName("rowSub");
    copyright->setWordWrap(true);
    left->addWidget(copyright);
    auto* leftCol = new QWidget(this);
    leftCol->setLayout(left);
    leftCol->setFixedWidth(190);
    root->addWidget(leftCol);

    // Right column: Credits / Licence / Changes over one panel.
    auto* right = new QVBoxLayout();
    right->setSpacing(12);

    auto* segWrap = new QWidget(this);
    segWrap->setObjectName("segmented");
    auto* segLay = new QHBoxLayout(segWrap);
    segLay->setContentsMargins(0, 0, 0, 0);
    segLay->setSpacing(2);
    auto* segGroup = new QButtonGroup(segWrap);
    segGroup->setExclusive(true);
    const QStringList names = { tr("Credits"), tr("Licence") };  // Changes returns with a hand-written user changelog, see docs/ABOUT-CHANGES.md
    for (int i = 0; i < names.size(); ++i) {
        auto* b = new QPushButton(names.at(i), segWrap);
        b->setObjectName("segBtn");
        EdgeFilter::apply(b, 6, QColor(255, 255, 255, 0));
        b->setMinimumWidth(70);
        b->setCheckable(true);
        b->setAutoDefault(false);
        b->setCursor(Qt::PointingHandCursor);
        segGroup->addButton(b, i);
        segLay->addWidget(b);
    }
    SlideIndicator::attach(segWrap, "segBtn", "segIndicator", Tokens::motionBase);
    right->addWidget(segWrap, 0, Qt::AlignLeft);

    auto* stack = new QStackedWidget(this);
    stack->setObjectName("aboutStack");

    auto* credits = new QWidget;
    auto* creditsLay = new QVBoxLayout(credits);
    creditsLay->setContentsMargins(0, 0, 0, 0);
    creditsLay->setSpacing(0);
    const QList<QPair<QString, QString>> rows = {
        { QStringLiteral("Prism Launcher"), QStringLiteral("GPLv3") },
        { QStringLiteral("PolyMC"), QStringLiteral("GPLv3") },
        { QStringLiteral("MultiMC"), QStringLiteral("Apache 2.0 origin") },
        { QStringLiteral("Qt"), QStringLiteral("LGPLv3") },
    };
    for (int i = 0; i < rows.size(); ++i)
        creditsLay->addWidget(creditRow(rows.at(i).first, rows.at(i).second, i == 0));
    creditsLay->addStretch(1);
    stack->addWidget(panelPage(credits));

    stack->addWidget(panelPage(textPage(dedentMarkdown(":/documents/COPYING.md"))));

    right->addWidget(stack, 1);
    root->addLayout(right, 1);

    segGroup->button(0)->setChecked(true);
    connect(segGroup, &QButtonGroup::idToggled, stack, [stack](int id, bool checked) {
        if (checked)
            PageFx::animateStackSwitch(stack, stack->widget(id));
    });
}

AboutDialog::~AboutDialog() = default;
