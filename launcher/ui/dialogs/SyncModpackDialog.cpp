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
#include "SyncModpackDialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDir>
#include <QFormLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QScrollArea>
#include <QTreeWidget>
#include <QVBoxLayout>

#include "Application.h"
#include "InstanceList.h"
#include "minecraft/MinecraftInstance.h"
#include "ui/widgets/ConfirmDialog.h"
#include "ui/widgets/ToastStack.h"

using namespace ModpackSync;

static QString humanSize(qint64 n)
{
    return QLocale().formattedDataSize(n);
}

static QSet<QString> uncheckedPaths(QTreeWidget* tree);

SyncModpackDialog::SyncModpackDialog(QWidget* parent, const QString& preselectSourceInstanceId) : QDialog(parent)
{
    setWindowTitle(tr("Sync Modpack"));
    elysiumFitDialog(this, QSize(900, 680));

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(16, 12, 16, 12);
    root->setSpacing(10);

    auto* head = new QHBoxLayout();
    auto* title = new QLabel(tr("Sync Modpack"), this);
    title->setObjectName("elysiumTitle");
    auto* badge = new QLabel(tr("DEMO"), this);
    badge->setObjectName("elysiumBadge");
    head->addWidget(title);
    head->addWidget(badge);
    head->addStretch();
    root->addLayout(head);

    auto* sub = new QLabel(tr("Make one instance match another, or save your setup as a profile snapshot and apply it later. "
                              "Files are compared by size and SHA-1. Replaced and removed files are moved to a backup folder, not deleted."),
                           this);
    sub->setObjectName("elysiumSubtitle");
    sub->setWordWrap(true);
    root->addWidget(sub);

    // The body scrolls, the action row does not: on a short window the buttons stay visible.
    auto* scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    auto* body = new QWidget(scroll);
    body->setObjectName("sheetBodyInner");
    auto* bodyLayout = new QVBoxLayout(body);
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(10);
    scroll->setWidget(body);
    root->addWidget(scroll, 1);

    // --- where to / from ---
    auto* card = new QGroupBox(tr("From and to"), this);
    auto* form = new QFormLayout(card);
    form->setRowWrapPolicy(QFormLayout::DontWrapRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    // Labels line up on the right edge of their column, the way every other Elysium form does;
    // left-aligned labels next to fixed-width fields read as a different dialog.
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);
    form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    form->setHorizontalSpacing(16);
    form->setVerticalSpacing(12);
    m_source = new QComboBox(card);
    m_target = new QComboBox(card);
    m_mode = new QComboBox(card);
    m_mode->addItem(tr("Add missing and update changed files"), int(Mode::AddAndUpdate));
    m_mode->addItem(tr("Only add missing files"), int(Mode::AddOnly));
    m_mode->addItem(tr("Mirror (also remove files the source does not have)"), int(Mode::Mirror));
    form->addRow(tr("Source"), m_source);
    form->addRow(tr("Target"), m_target);
    form->addRow(tr("Mode"), m_mode);
    bodyLayout->addWidget(card);

    // --- what ---
    auto* what = new QGroupBox(tr("What to sync"), this);
    auto* grid = new QGridLayout(what);
    int i = 0;
    for (auto c : categoryList()) {
        auto* cb = new QCheckBox(categoryName(c), what);
        cb->setChecked(true);
        m_cats.append({ c, cb });
        grid->addWidget(cb, i / 3, i % 3);
        connect(cb, &QCheckBox::toggled, this, [this] { m_planFresh = false; m_syncButton->setEnabled(false); });
        i++;
    }
    bodyLayout->addWidget(what);

    m_warning = new QLabel(this);
    m_warning->setWordWrap(true);
    m_warning->setProperty("muted", true);
    bodyLayout->addWidget(m_warning);

    // --- preview ---
    m_tree = new QTreeWidget(this);
    m_tree->setHeaderLabels({ tr("Action"), tr("Category"), tr("File"), tr("Size") });
    m_tree->setRootIsDecorated(false);
    m_tree->setAlternatingRowColors(true);
    m_tree->setMinimumHeight(64);
    m_tree->header()->setStretchLastSection(false);
    m_tree->header()->setSectionResizeMode(2, QHeaderView::Stretch);
    bodyLayout->addWidget(m_tree, 1);

    m_summary = new QLabel(tr("Press Preview to see what would change. Nothing is copied until you press Sync."), this);
    bodyLayout->addWidget(m_summary);

    auto* limits = new QLabel(tr("Demo limits: local folders only, whole-file copies (options.txt and configs are replaced, not merged), "
                                 "no mod dependency or loader checks, symlinks are skipped."),
                              this);
    limits->setProperty("muted", true);
    limits->setWordWrap(true);
    bodyLayout->addWidget(limits);

    auto* buttons = new QHBoxLayout();
    buttons->addStretch();
    auto* close = new QPushButton(tr("Close"), this);
    m_previewButton = new QPushButton(tr("Preview"), this);
    m_syncButton = new QPushButton(tr("Sync"), this);
    m_syncButton->setProperty("primary", true);
    m_syncButton->setAutoDefault(false);
    m_syncButton->setEnabled(false);
    close->setAutoDefault(false);
    close->setDefault(false);
    m_previewButton->setAutoDefault(false);
    buttons->addWidget(close);
    buttons->addWidget(m_previewButton);
    buttons->addWidget(m_syncButton);
    root->addLayout(buttons);

    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(m_previewButton, &QPushButton::clicked, this, &SyncModpackDialog::preview);
    connect(m_syncButton, &QPushButton::clicked, this, &SyncModpackDialog::runSync);
    connect(m_source, &QComboBox::currentIndexChanged, this, &SyncModpackDialog::endpointsChanged);
    connect(m_target, &QComboBox::currentIndexChanged, this, &SyncModpackDialog::endpointsChanged);
    connect(m_mode, &QComboBox::currentIndexChanged, this, &SyncModpackDialog::endpointsChanged);

    reloadEndpoints(preselectSourceInstanceId);
}

void SyncModpackDialog::reloadEndpoints(const QString& preselectInstanceId)
{
    m_endpoints.clear();
    auto* list = APPLICATION->instances();
    int srcIndex = 0;
    for (int i = 0; i < list->count(); ++i) {
        auto* inst = list->at(i);
        if (inst->id() == preselectInstanceId)
            srcIndex = m_endpoints.size();
        m_endpoints.append({ tr("Instance: %1").arg(inst->name()), inst->gameRoot(), false, false });
    }
    for (const auto& name : listSnapshots(APPLICATION->dataRoot())) {
        m_endpoints.append({ tr("Snapshot: %1").arg(name), QDir(snapshotsFolder(APPLICATION->dataRoot())).filePath(name), true, false });
    }
    QSignalBlocker b1(m_source), b2(m_target);
    m_source->clear();
    m_target->clear();
    for (const auto& e : m_endpoints) {
        m_source->addItem(e.label);
        m_target->addItem(e.label);
    }
    m_target->addItem(tr("New snapshot..."));
    m_source->setCurrentIndex(srcIndex);
    // default target: the first endpoint that is not the source
    int t = 0;
    while (t < m_endpoints.size() && t == srcIndex)
        t++;
    m_target->setCurrentIndex(t < m_target->count() ? t : m_target->count() - 1);
    endpointsChanged();
}

QString SyncModpackDialog::targetRoot(QString* snapshotName) const
{
    const int t = m_target->currentIndex();
    if (t >= 0 && t < m_endpoints.size())
        return m_endpoints[t].root;
    if (snapshotName && !snapshotName->isEmpty())
        return QDir(snapshotsFolder(APPLICATION->dataRoot())).filePath(*snapshotName);
    return {};
}

Categories SyncModpackDialog::categories() const
{
    Categories c;
    for (const auto& p : m_cats)
        if (p.second->isChecked())
            c |= p.first;
    return c;
}

Mode SyncModpackDialog::mode() const
{
    return Mode(m_mode->currentData().toInt());
}

void SyncModpackDialog::endpointsChanged()
{
    m_planFresh = false;
    m_syncButton->setEnabled(false);
    m_tree->clear();
    m_summary->setText(tr("Press Preview to see what would change. Nothing is copied until you press Sync."));
    QString w;
    if (m_source->currentIndex() == m_target->currentIndex())
        w = tr("Source and target are the same.");
    else if (mode() == Mode::Mirror)
        w = tr("Mirror mode removes files from the target that the source does not have (they go to the backup folder).");
    else
        w = tr("Tip: mods only work with the same Minecraft version and loader. Check both instances before syncing mods.");
    m_warning->setText(w);
}

void SyncModpackDialog::preview()
{
    const int s = m_source->currentIndex();
    if (s < 0 || s >= m_endpoints.size())
        return;
    QString tRoot;
    if (m_target->currentIndex() < m_endpoints.size()) {
        tRoot = m_endpoints[m_target->currentIndex()].root;
    } else {
        // New snapshot: nothing exists yet, everything in the source is an add.
        tRoot = QDir(APPLICATION->dataRoot()).filePath("sync-profiles/.new-preview");
    }
    m_plan = plan(m_endpoints[s].root, tRoot, categories(), mode());
    m_tree->clear();
    for (const auto& a : m_plan.actions) {
        const QString kind = a.kind == ActionKind::Add ? tr("Add") : a.kind == ActionKind::Update ? tr("Update") : tr("Remove");
        auto* item = new QTreeWidgetItem({ kind, categoryName(a.category), a.relPath, humanSize(a.size) });
        item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
        item->setCheckState(0, Qt::Checked);
        item->setData(0, Qt::UserRole, a.relPath);
        m_tree->addTopLevelItem(item);
    }
    for (int c = 0; c < 4; ++c)
        if (c != 2)
            m_tree->resizeColumnToContents(c);
    const QString notes = m_plan.notes.join(" ");
    auto refresh = [this, notes]() {
        const Plan kept = withoutPaths(m_plan, uncheckedPaths(m_tree));
        QString text = m_plan.isEmpty() ? tr("Already in sync. Nothing to do.")
                       : kept.isEmpty() ? tr("Every file is unchecked. Nothing will be copied.")
                                        : tr("%1 to add, %2 to update, %3 to remove. About %4 to copy.")
                                              .arg(kept.count(ActionKind::Add))
                                              .arg(kept.count(ActionKind::Update))
                                              .arg(kept.count(ActionKind::Remove))
                                              .arg(humanSize(kept.bytesToCopy()));
        if (!notes.isEmpty())
            text += "  " + notes;
        m_summary->setText(text);
        m_syncButton->setEnabled(!kept.isEmpty());
    };
    disconnect(m_tree, &QTreeWidget::itemChanged, nullptr, nullptr);
    connect(m_tree, &QTreeWidget::itemChanged, this, [refresh](QTreeWidgetItem*, int) { refresh(); });
    refresh();
    m_planFresh = true;
}

static QSet<QString> uncheckedPaths(QTreeWidget* tree)
{
    QSet<QString> out;
    for (int i = 0; i < tree->topLevelItemCount(); ++i) {
        auto* it = tree->topLevelItem(i);
        if (it->checkState(0) != Qt::Checked)
            out.insert(it->data(0, Qt::UserRole).toString());
    }
    return out;
}

void SyncModpackDialog::runSync()
{
    if (!m_planFresh || m_plan.isEmpty())
        return;
    const QSet<QString> skipped = uncheckedPaths(m_tree);
    const int s = m_source->currentIndex();
    QString snapshotName;
    QString tRoot;
    if (m_target->currentIndex() < m_endpoints.size()) {
        tRoot = m_endpoints[m_target->currentIndex()].root;
    } else {
        bool ok = false;
        snapshotName = QInputDialog::getText(this, tr("New snapshot"), tr("Snapshot name:"), QLineEdit::Normal, QString(), &ok).trimmed();
        if (!ok || snapshotName.isEmpty())
            return;
        snapshotName.replace(QRegularExpression("[\\\\/:*?\"<>|]"), "_");
        tRoot = targetRoot(&snapshotName);
        // Re-plan against the real (empty) snapshot folder.
        m_plan = plan(m_endpoints[s].root, tRoot, categories(), mode());
    }
    m_plan = withoutPaths(m_plan, skipped);
    if (m_plan.isEmpty()) {
        QMessageBox::information(this, tr("Sync Modpack"), tr("Every file is unchecked. Nothing to do."));
        return;
    }
    if (mode() == Mode::Mirror || m_plan.count(ActionKind::Remove) > 0) {
        if (!ConfirmDialog::ask(this, tr("Remove %1 file(s) from the target?").arg(m_plan.count(ActionKind::Remove)),
                                tr("They are moved into the target's backup folder, so this can be undone from there."),
                                tr("Sync and remove")))
            return;
    }
    const auto r = apply(m_endpoints[s].root, tRoot, m_plan);
    if (!snapshotName.isEmpty())
        writeSnapshotManifest(tRoot, snapshotName, categories());
    QString msg = tr("Synced: %1 added, %2 updated, %3 removed.").arg(r.added).arg(r.updated).arg(r.removed);
    if (!r.ok())
        msg += " " + tr("%1 failed.").arg(r.failed);
    if (auto* stack = ToastStack::of(this)) {
        stack->toast(msg);
    } else {
        QMessageBox::information(this, tr("Sync Modpack"), msg);
    }
    if (!r.ok() && !r.errors.isEmpty())
        QMessageBox::warning(this, tr("Sync Modpack"), r.errors.join("\n"));
    reloadEndpoints({});
}
