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
#include "ui/themes/ElysiumTheme.h"
#include "CrashAnalysisDialog.h"

#include <QApplication>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

CrashAnalysisDialog::CrashAnalysisDialog(const QList<CrashAnalyzer::Finding>& findings, const QStringList& sources, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("What went wrong"));
    elysiumFitDialog(this, QSize(640, 560));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 18);
    root->setSpacing(12);
    auto* head = new QLabel(tr("What went %1").arg("<i style=\"font-family:'" + ElysiumTheme::displayFont() + "'; font-weight:400;\">" + tr("wrong") + "</i>"), this);
    head->setObjectName("libraryTitle");
    head->setTextFormat(Qt::RichText);
    root->addWidget(head);
    auto* sub = new QLabel(sources.isEmpty() ? tr("No log files found for this instance.") : tr("Checked: %1").arg(sources.join(", ")), this);
    sub->setObjectName("monoLabel");
    sub->setWordWrap(true);
    root->addWidget(sub);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* body = new QWidget();
    auto* bl = new QVBoxLayout(body);
    bl->setContentsMargins(0, 0, 6, 0);
    bl->setSpacing(12);
    if (findings.isEmpty()) {
        auto* ok = new QLabel(tr("No known problems found in these logs. If the game still fails, copy the log and ask for help."), body);
        ok->setWordWrap(true);
        bl->addWidget(ok);
    }
    for (const auto& f : findings) {
        auto* card = new QFrame(body);
        card->setObjectName("glassCard");
        auto* cl = new QVBoxLayout(card);
        cl->setContentsMargins(18, 14, 18, 14);
        cl->setSpacing(6);
        auto* t = new QLabel(f.title, card);
        t->setObjectName("cardTitle");
        t->setWordWrap(true);
        cl->addWidget(t);
        if (!f.suspect.isEmpty()) {
            auto* s = new QLabel(tr("SUSPECT  %1").arg(f.suspect), card);
            s->setObjectName("monoAccent");
            s->setWordWrap(true);
            cl->addWidget(s);
        }
        auto* c = new QLabel(f.cause, card);
        c->setWordWrap(true);
        cl->addWidget(c);
        auto* fx = new QLabel(tr("<b>Try this:</b> %1").arg(f.fix.toHtmlEscaped()), card);
        fx->setTextFormat(Qt::RichText);
        fx->setWordWrap(true);
        cl->addWidget(fx);
        if (!f.evidence.isEmpty()) {
            auto* e = new QLabel(f.evidence, card);
            e->setObjectName("monoLabel");
            e->setWordWrap(true);
            e->setTextInteractionFlags(Qt::TextSelectableByMouse);
            cl->addWidget(e);
        }
        bl->addWidget(card);
    }
    bl->addStretch(1);
    scroll->setWidget(body);
    root->addWidget(scroll, 1);

    auto* box = new QDialogButtonBox(this);
    auto* copy = box->addButton(tr("Copy summary"), QDialogButtonBox::ActionRole);
    box->addButton(QDialogButtonBox::Close);
    connect(copy, &QPushButton::clicked, this, [findings] { QApplication::clipboard()->setText(CrashAnalyzer::toPlainText(findings)); });
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(box);
}
