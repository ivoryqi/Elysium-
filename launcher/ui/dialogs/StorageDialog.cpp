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
#include "StorageDialog.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "features/StorageAnalysis.h"
#include "ui/themes/ElysiumTheme.h"

StorageDialog::StorageDialog(const QString& instanceName, const QString& gameRoot, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Storage"));
    elysiumFitDialog(this, QSize(560, 520));
    const auto rep = StorageAnalysis::analyze(gameRoot);
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 18);
    root->setSpacing(12);
    auto* head = new QLabel(tr("Storage %1").arg("<i style=\"font-family:'" + ElysiumTheme::displayFont() + "'; font-weight:400;\">" + tr("used") + "</i>"), this);
    head->setObjectName("libraryTitle");
    head->setTextFormat(Qt::RichText);
    root->addWidget(head);
    auto* sub = new QLabel(tr("%1  /  %2").arg(instanceName.toUpper(), StorageAnalysis::humanSize(rep.total)), this);
    sub->setObjectName("monoLabel");
    root->addWidget(sub);

    auto* card = new QFrame(this);
    card->setObjectName("glassCard");
    auto* cl = new QVBoxLayout(card);
    cl->setContentsMargins(18, 14, 18, 14);
    cl->setSpacing(10);
    if (rep.categories.isEmpty())
        cl->addWidget(new QLabel(tr("This instance has no files yet."), card));
    for (const auto& c : rep.categories) {
        auto* row = new QHBoxLayout();
        auto* name = new QLabel(c.label, card);
        name->setMinimumWidth(150);
        auto* bar = new QProgressBar(card);
        bar->setRange(0, 1000);
        bar->setValue(rep.total ? int(1000.0 * c.bytes / rep.total) : 0);
        bar->setTextVisible(false);
        bar->setFixedHeight(8);
        auto* size = new QLabel(QString("%1  (%2)").arg(StorageAnalysis::humanSize(c.bytes)).arg(c.files), card);
        size->setObjectName("monoLabel");
        size->setMinimumWidth(130);
        size->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
        row->addWidget(name);
        row->addWidget(bar, 1);
        row->addWidget(size);
        cl->addLayout(row);
    }
    root->addWidget(card);

    if (!rep.biggest.isEmpty()) {
        auto* bt = new QLabel(tr("BIGGEST FILES"), this);
        bt->setObjectName("monoAccent");
        root->addWidget(bt);
        for (const auto& f : rep.biggest) {
            auto* row = new QHBoxLayout();
            auto* p = new QLabel(f.relativePath, this);
            p->setTextInteractionFlags(Qt::TextSelectableByMouse);
            auto* s = new QLabel(StorageAnalysis::humanSize(f.bytes), this);
            s->setObjectName("monoLabel");
            row->addWidget(p, 1);
            row->addWidget(s);
            root->addLayout(row);
        }
    }
    root->addStretch(1);
    auto* box = new QDialogButtonBox(this);
    auto* open = box->addButton(tr("Open folder"), QDialogButtonBox::ActionRole);
    box->addButton(QDialogButtonBox::Close);
    connect(open, &QPushButton::clicked, this, [gameRoot] { QDesktopServices::openUrl(QUrl::fromLocalFile(gameRoot)); });
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(box);
}
