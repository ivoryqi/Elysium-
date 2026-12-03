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
#include "CompareDialog.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDir>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QVBoxLayout>

#include "Application.h"
#include "BaseInstance.h"
#include "InstanceList.h"
#include "features/InstanceCompare.h"
#include "ui/themes/ElysiumTheme.h"

static QStringList modsOf(BaseInstance* inst)
{
    QStringList out;
    const QDir d(QDir(inst->gameRoot()).filePath("mods"));
    for (const auto& fi : d.entryInfoList({ "*.jar" }, QDir::Files))
        out << fi.fileName();
    return out;
}

CompareDialog::CompareDialog(BaseInstance* current, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(tr("Compare mods"));
    elysiumFitDialog(this, QSize(640, 560));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(24, 22, 24, 18);
    root->setSpacing(12);
    auto* head = new QLabel(tr("Compare %1").arg("<i style=\"font-family:'" + ElysiumTheme::displayFont() + "'; font-weight:400;\">" + tr("mods") + "</i>"), this);
    head->setObjectName("libraryTitle");
    head->setTextFormat(Qt::RichText);
    root->addWidget(head);
    auto* row = new QHBoxLayout();
    row->addWidget(new QLabel(current->name() + "  vs", this));
    auto* other = new QComboBox(this);
    auto* list = APPLICATION->instances();
    for (int i = 0; i < list->count(); ++i) {
        auto* inst = list->at(i);
        if (inst != current)
            other->addItem(inst->name(), inst->id());
    }
    row->addWidget(other, 1);
    root->addLayout(row);

    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto* body = new QWidget();
    auto* bl = new QVBoxLayout(body);
    bl->setContentsMargins(0, 0, 6, 0);
    bl->setSpacing(10);
    scroll->setWidget(body);
    root->addWidget(scroll, 1);

    auto fill = [=] {
        while (auto* it = bl->takeAt(0)) {
            if (auto* w = it->widget())
                w->deleteLater();
            delete it;
        }
        if (other->count() == 0) {
            bl->addWidget(new QLabel(tr("There is no other instance to compare with."), body));
            return;
        }
        auto inst = list->getInstanceById(other->currentData().toString());
        if (!inst)
            return;
        const auto r = InstanceCompare::compare(modsOf(current), modsOf(inst));
        auto section = [&](const QString& title, const QStringList& lines) {
            if (lines.isEmpty())
                return;
            auto* card = new QFrame(body);
            card->setObjectName("glassCard");
            auto* cl = new QVBoxLayout(card);
            cl->setContentsMargins(18, 12, 18, 12);
            cl->setSpacing(3);
            auto* t = new QLabel(title, card);
            t->setObjectName("monoAccent");
            cl->addWidget(t);
            for (const auto& l : lines) {
                auto* x = new QLabel(l, card);
                x->setTextInteractionFlags(Qt::TextSelectableByMouse);
                cl->addWidget(x);
            }
            bl->addWidget(card);
        };
        auto* summary = new QLabel(tr("%1 identical").arg(r.same), body);
        summary->setObjectName("monoLabel");
        bl->addWidget(summary);
        section(tr("ONLY IN %1").arg(current->name().toUpper()), r.onlyLeft);
        section(tr("ONLY IN %1").arg(inst->name().toUpper()), r.onlyRight);
        QStringList diffs;
        for (const auto& c : r.versionDiffers)
            diffs << QString("%1:  %2  \u2192  %3").arg(c.mod, c.left, c.right);
        section(tr("DIFFERENT VERSION"), diffs);
        if (r.onlyLeft.isEmpty() && r.onlyRight.isEmpty() && r.versionDiffers.isEmpty())
            bl->addWidget(new QLabel(tr("The mod folders match."), body));
        bl->addStretch(1);
    };
    connect(other, &QComboBox::currentIndexChanged, this, fill);
    fill();
    auto* box = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    root->addWidget(box);
}
