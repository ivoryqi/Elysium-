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
#include "TemplatesDialog.h"

#include <QComboBox>
#include <QDir>
#include <QDirIterator>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QVBoxLayout>

#include "Application.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "sync/ModpackSync.h"
#include "ui/widgets/ConfirmDialog.h"
#include "ui/widgets/ToastStack.h"

using namespace ModpackSync;

TemplatesDialog::TemplatesDialog(QWidget* parent, const QString& preselectInstanceId) : QDialog(parent)
{
    setWindowTitle(tr("Templates"));
    elysiumFitDialog(this, QSize(640, 460));
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(22, 20, 22, 18);
    root->setSpacing(14);
    auto* sub = new QLabel(tr("Save an instance's mods, packs, options and configs as a template, then apply it to any instance. "
                              "Applying only adds and updates files. Replaced files are backed up first."));
    sub->setWordWrap(true);
    root->addWidget(sub);

    auto* body = new QHBoxLayout;
    m_list = new QListWidget;
    body->addWidget(m_list, 1);
    body->setSpacing(16);
    auto* side = new QVBoxLayout;
    side->setSpacing(8);
    m_detail = new QLabel;
    m_detail->setWordWrap(true);
    m_detail->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    side->addWidget(m_detail, 1);
    side->addWidget(new QLabel(tr("Instance")));
    m_instance = new QComboBox;
    auto* list = APPLICATION->instances();
    for (int i = 0; i < list->count(); ++i) {
        auto* inst = list->at(i);
        m_instance->addItem(inst->name(), inst->id());
        if (inst->id() == preselectInstanceId)
            m_instance->setCurrentIndex(i);
    }
    side->addWidget(m_instance);
    m_save = new QPushButton(tr("Save instance as template..."));
    m_apply = new QPushButton(tr("Apply template to instance"));
    m_delete = new QPushButton(tr("Delete template"));
    side->addWidget(m_save);
    side->addWidget(m_apply);
    side->addWidget(m_delete);
    body->addLayout(side, 1);
    root->addLayout(body, 1);

    auto* close = new QPushButton(tr("Close"));
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    auto* foot = new QHBoxLayout;
    foot->addStretch();
    foot->addWidget(close);
    root->addLayout(foot);

    connect(m_save, &QPushButton::clicked, this, &TemplatesDialog::saveTemplate);
    connect(m_apply, &QPushButton::clicked, this, &TemplatesDialog::applyTemplate);
    connect(m_delete, &QPushButton::clicked, this, &TemplatesDialog::deleteTemplate);
    connect(m_list, &QListWidget::currentRowChanged, this, &TemplatesDialog::selectionChanged);
    reload();
}

QString TemplatesDialog::currentTemplate() const
{
    auto* it = m_list->currentItem();
    return it ? it->data(Qt::UserRole).toString() : QString();
}

void TemplatesDialog::reload()
{
    const QString keep = currentTemplate();
    m_list->clear();
    for (const auto& name : listSnapshots(APPLICATION->dataRoot())) {
        auto* it = new QListWidgetItem(name);
        it->setData(Qt::UserRole, name);
        m_list->addItem(it);
        if (name == keep)
            m_list->setCurrentItem(it);
    }
    if (!m_list->currentItem() && m_list->count())
        m_list->setCurrentRow(0);
    selectionChanged();
}

void TemplatesDialog::selectionChanged()
{
    const QString name = currentTemplate();
    const bool has = !name.isEmpty();
    const bool inst = m_instance->count() > 0;
    m_apply->setEnabled(has && inst);
    m_delete->setEnabled(has);
    m_save->setEnabled(inst);
    if (!has) {
        m_detail->setText(tr("No templates yet. Pick an instance and save it as your first template."));
        return;
    }
    const QString root = QDir(snapshotsFolder(APPLICATION->dataRoot())).filePath(name);
    QFile f(QDir(root).filePath("snapshot.json"));
    QString created;
    if (f.open(QIODevice::ReadOnly))
        created = QJsonDocument::fromJson(f.readAll()).object().value("created").toString();
    int files = 0;
    qint64 bytes = 0;
    QDirIterator it(root, QDir::Files, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        if (it.fileName() == "snapshot.json")
            continue;
        files++;
        bytes += it.fileInfo().size();
    }
    m_detail->setText(tr("<span style='font-size:17px'>%1</span><br><br>%2 files, %3<br>Created %4").arg(name).arg(files).arg(QLocale().formattedDataSize(bytes)).arg(created.isEmpty() ? tr("unknown") : created.left(10)));
}

void TemplatesDialog::saveTemplate()
{
    auto* mc = APPLICATION->instances()->getInstanceById(m_instance->currentData().toString());
    if (!mc)
        return;
    bool ok = false;
    QString name = QInputDialog::getText(this, tr("New template"), tr("Template name:"), QLineEdit::Normal, mc->name(), &ok).trimmed();
    if (!ok || name.isEmpty())
        return;
    name.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
    const QString dest = QDir(snapshotsFolder(APPLICATION->dataRoot())).filePath(name);
    if (QDir(dest).exists() && !ConfirmDialog::ask(this, tr("Replace template \"%1\"?").arg(name), tr("Files in it that this instance also has are updated. Nothing is deleted."), tr("Replace")))
        return;
    const auto p = plan(mc->gameRoot(), dest, allCategories(), Mode::AddAndUpdate);
    const auto r = apply(mc->gameRoot(), dest, p);
    writeSnapshotManifest(dest, name, allCategories());
    const QString msg = r.ok() ? tr("Saved template %1 (%2 files).").arg(name).arg(r.added + r.updated) : tr("Saved with %1 failed file(s).").arg(r.failed);
    if (auto* stack = ToastStack::of(this))
        stack->toast(msg);
    else
        QMessageBox::information(this, tr("Templates"), msg);
    reload();
}

void TemplatesDialog::applyTemplate()
{
    const QString name = currentTemplate();
    auto* mc = APPLICATION->instances()->getInstanceById(m_instance->currentData().toString());
    if (name.isEmpty() || !mc)
        return;
    const QString src = QDir(snapshotsFolder(APPLICATION->dataRoot())).filePath(name);
    const auto p = plan(src, mc->gameRoot(), allCategories(), Mode::AddAndUpdate);
    if (p.isEmpty()) {
        QMessageBox::information(this, tr("Templates"), tr("%1 already has everything in this template.").arg(mc->name()));
        return;
    }
    if (!ConfirmDialog::ask(this, tr("Apply \"%1\" to %2?").arg(name, mc->name()),
                            tr("%1 file(s) will be added and %2 updated. Replaced files are backed up in the instance first.").arg(p.count(ActionKind::Add)).arg(p.count(ActionKind::Update)),
                            tr("Apply")))
        return;
    const auto r = apply(src, mc->gameRoot(), p);
    QString msg = tr("Applied: %1 added, %2 updated.").arg(r.added).arg(r.updated);
    if (!r.ok())
        msg += " " + tr("%1 failed.").arg(r.failed);
    if (auto* stack = ToastStack::of(this))
        stack->toast(msg);
    else
        QMessageBox::information(this, tr("Templates"), msg);
}

void TemplatesDialog::deleteTemplate()
{
    const QString name = currentTemplate();
    if (name.isEmpty())
        return;
    if (!ConfirmDialog::ask(this, tr("Delete template \"%1\"?").arg(name), tr("Instances are not touched."), tr("Delete")))
        return;
    QDir(QDir(snapshotsFolder(APPLICATION->dataRoot())).filePath(name)).removeRecursively();
    reload();
}
