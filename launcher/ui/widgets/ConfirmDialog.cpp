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
#include "ConfirmDialog.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/widgets/SheetOverlay.h"

// Dialogs B: a tinted badge beside a bold question and a quiet consequence line, Cancel as
// a ghost pill, the action as the light primary pill (the badge carries the danger cue,
// not the button). ask() presents it as a sheet over the caller's window.
ConfirmDialog::ConfirmDialog(QWidget* parent, const QString& title, const QString& body, const QString& confirmText, bool destructive)
    : QDialog(parent)
{
    setWindowTitle(title);
    setMinimumWidth(420);
    setMaximumWidth(480);

    auto* root = new QHBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 20);
    root->setSpacing(16);

    auto* badge = new QLabel(destructive ? QStringLiteral("!") : QStringLiteral("?"), this);
    badge->setObjectName(destructive ? QStringLiteral("confirmBadge") : QStringLiteral("confirmBadgeNeutral"));
    badge->setAlignment(Qt::AlignCenter);
    badge->setFixedSize(44, 44);
    root->addWidget(badge, 0, Qt::AlignTop);

    auto* textCol = new QVBoxLayout();
    textCol->setSpacing(6);
    auto* head = new QLabel(title, this);
    head->setObjectName("confirmTitle");
    head->setWordWrap(true);
    textCol->addWidget(head);
    auto* text = new QLabel(body, this);
    text->setObjectName("confirmBody");
    text->setWordWrap(true);
    textCol->addWidget(text);
    textCol->addSpacing(10);

    auto* row = new QHBoxLayout();
    row->setSpacing(10);
    row->addStretch(1);
    auto* cancel = new QPushButton(tr("Cancel"), this);
    cancel->setObjectName("ghostPill");
    cancel->setCursor(Qt::PointingHandCursor);
    cancel->setAutoDefault(false);
    row->addWidget(cancel);
    auto* go = new QPushButton(confirmText, this);
    go->setObjectName("primaryPill");
    go->setCursor(Qt::PointingHandCursor);
    go->setDefault(true);
    // Qt's stylesheet-button sizeHint can be computed from a narrower font than the one
    // painted, which slices the last glyph. Floor the width from the painted (semibold)
    // metrics plus the QSS padding instead.
    QFont goFont = go->font();
    goFont.setWeight(QFont::DemiBold);
    go->setMinimumWidth(QFontMetrics(goFont).horizontalAdvance(confirmText) + 2 * 22 + 12);
    row->addWidget(go);
    textCol->addLayout(row);

    root->addLayout(textCol, 1);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(go, &QPushButton::clicked, this, &QDialog::accept);
}

bool ConfirmDialog::ask(QWidget* parent, const QString& title, const QString& body, const QString& confirmText, bool destructive)
{
    auto* dlg = new ConfirmDialog(parent, title, body, confirmText, destructive);
    QWidget* host = parent ? parent->window() : nullptr;
    if (host)
        return SheetOverlay::run(dlg, host) == QDialog::Accepted;
    return dlg->exec() == QDialog::Accepted;
}
