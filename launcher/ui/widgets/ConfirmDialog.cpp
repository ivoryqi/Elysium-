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
#include "ConfirmDialog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

ConfirmDialog::ConfirmDialog(QWidget* parent, const QString& title, const QString& body, const QString& confirmText, bool destructive)
    : QDialog(parent)
{
    setWindowTitle(title);
    setModal(true);
    setMinimumWidth(430);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    auto* card = new QFrame(this);
    card->setObjectName("confirmCard");
    root->addWidget(card);

    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(24, 22, 24, 20);
    v->setSpacing(10);

    auto* kicker = new QLabel(tr("PLEASE CONFIRM"), card);
    kicker->setObjectName("monoAccent");
    v->addWidget(kicker);

    auto* head = new QLabel(title, card);
    head->setObjectName("confirmTitle");
    head->setWordWrap(true);
    v->addWidget(head);

    auto* text = new QLabel(body, card);
    text->setObjectName("confirmBody");
    text->setWordWrap(true);
    v->addWidget(text);

    v->addSpacing(6);
    auto* row = new QHBoxLayout();
    row->addStretch(1);
    auto* cancel = new QPushButton(tr("Cancel"), card);
    cancel->setObjectName("pillSecondary");
    cancel->setAutoDefault(false);
    row->addWidget(cancel);
    auto* go = new QPushButton(confirmText, card);
    go->setObjectName(destructive ? "dangerPill" : "pillLaunch");
    go->setDefault(true);
    row->addWidget(go);
    v->addLayout(row);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(go, &QPushButton::clicked, this, &QDialog::accept);
}

bool ConfirmDialog::ask(QWidget* parent, const QString& title, const QString& body, const QString& confirmText, bool destructive)
{
    ConfirmDialog dlg(parent, title, body, confirmText, destructive);
    return dlg.exec() == QDialog::Accepted;
}
