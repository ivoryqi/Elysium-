// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#include "DownloadsPage.h"

#include <QDateTime>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

#include "Application.h"

QString DownloadsPage::folder()
{
    const QString path = APPLICATION->dataRoot() + "/downloads";
    QDir().mkpath(path);
    return path;
}

DownloadsPage::DownloadsPage(QWidget* parent) : QWidget(parent)
{
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(8);

    auto* head = new QHBoxLayout();
    head->setSpacing(8);
    m_count = new QLabel(this);
    m_count->setObjectName("monoLabel");
    head->addWidget(m_count);
    head->addStretch(1);
    auto* open = new QPushButton(tr("Open folder"), this);
    open->setAutoDefault(false);
    open->setCursor(Qt::PointingHandCursor);
    connect(open, &QPushButton::clicked, this, [] { QDesktopServices::openUrl(QUrl::fromLocalFile(folder())); });
    auto* refreshBtn = new QPushButton(tr("Refresh"), this);
    refreshBtn->setAutoDefault(false);
    refreshBtn->setCursor(Qt::PointingHandCursor);
    connect(refreshBtn, &QPushButton::clicked, this, [this] { this->refresh(); });
    head->addWidget(refreshBtn);
    head->addWidget(open);
    root->addLayout(head);

    // Elysium: the files sit in one frosted list card, the way the instance pages hold their tables,
    // instead of floating rows over the wallpaper.
    auto* card = new QWidget(this);
    card->setObjectName("downloadList");
    card->setAttribute(Qt::WA_StyledBackground, true);
    auto* cardLayout = new QVBoxLayout(card);
    cardLayout->setContentsMargins(10, 10, 10, 10);
    cardLayout->setSpacing(4);

    m_rows = new QVBoxLayout();
    m_rows->setSpacing(4);
    cardLayout->addLayout(m_rows);

    m_empty = new QLabel(tr("Nothing downloaded yet. Files the launcher fetches land here."), card);
    m_empty->setObjectName("pageSub");
    m_empty->setWordWrap(true);
    m_empty->setAlignment(Qt::AlignCenter);
    m_empty->setMinimumHeight(120);
    cardLayout->addWidget(m_empty);

    // A short list leaves the card mostly empty; a quiet line under the rows fills that space
    // without pretending there is more to show.
    m_hint = new QLabel(tr("Files stay in this folder until you remove them."), card);
    m_hint->setObjectName("downloadHint");
    m_hint->setWordWrap(true);
    m_hint->setAlignment(Qt::AlignCenter);
    m_hint->setMinimumHeight(120);
    cardLayout->addWidget(m_hint);
    cardLayout->addStretch(0);

    root->addWidget(card, 1);

    refresh();
}

void DownloadsPage::refresh()
{
    while (auto* it = m_rows->takeAt(0)) {
        if (it->widget())
            it->widget()->deleteLater();
        delete it;
    }

    const QFileInfoList files = QDir(folder()).entryInfoList(QDir::Files | QDir::NoDotAndDotDot, QDir::Time);
    m_count->setText(files.isEmpty() ? tr("NO FILES") : tr("%1 FILES").arg(files.size()));
    m_empty->setVisible(files.isEmpty());
    m_hint->setVisible(!files.isEmpty() && files.size() < 6);

    for (const auto& fi : files) {
        auto* row = new QWidget(this);
        row->setObjectName("downloadRow");
        row->setAttribute(Qt::WA_StyledBackground, true);
        row->setFixedHeight(46);
        auto* rl = new QHBoxLayout(row);
        rl->setContentsMargins(12, 0, 10, 0);
        rl->setSpacing(10);

        auto* name = new QLabel(fi.fileName(), row);
        name->setObjectName("downloadName");
        auto* size = new QLabel(QString::number(fi.size() / 1024.0 / 1024.0, 'f', 1) + " MB", row);
        size->setObjectName("monoLabel");
        auto* when = new QLabel(fi.lastModified().toString("d MMM yyyy"), row);
        when->setObjectName("monoLabel");
        auto* open = new QPushButton(tr("Open"), row);
        open->setAutoDefault(false);
        open->setCursor(Qt::PointingHandCursor);
        const QString path = fi.absoluteFilePath();
        connect(open, &QPushButton::clicked, row, [path] { QDesktopServices::openUrl(QUrl::fromLocalFile(path)); });

        rl->addWidget(name, 1);
        rl->addWidget(size);
        rl->addSpacing(8);
        rl->addWidget(when);
        rl->addWidget(open);
        m_rows->addWidget(row);
    }
}
