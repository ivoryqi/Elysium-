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
#include "CommandBar.h"

#include <QFrame>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTimer>
#include <QFile>
#include <QApplication>
#include <QVBoxLayout>

CommandBar::CommandBar(QWidget* parent, QList<Entry> entries) : QDialog(parent), m_entries(std::move(entries))
{
    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    // the card is translucent: without this the dialog paints an opaque window behind it
    setAttribute(Qt::WA_TranslucentBackground, true);
    setModal(true);
    setMinimumWidth(620);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);

    auto* card = new QFrame(this);
    card->setObjectName("commandCard");
    root->addWidget(card);

    auto* v = new QVBoxLayout(card);
    v->setContentsMargins(18, 16, 18, 14);
    v->setSpacing(10);

    auto* kicker = new QLabel(tr("COMMAND BAR"), card);
    kicker->setObjectName("monoAccent");
    v->addWidget(kicker);

    m_query = new QLineEdit(card);
    m_query->setObjectName("commandQuery");
    m_query->setPlaceholderText(tr("Type a command..."));
    m_query->installEventFilter(this);
    v->addWidget(m_query);

    m_list = new QListWidget(card);
    m_list->setObjectName("commandList");
    m_list->setFrameShape(QFrame::NoFrame);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerItem);
    // no visible scrollbar: the list still scrolls with the wheel and the arrow keys
    m_list->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    v->addWidget(m_list);

    connect(m_query, &QLineEdit::textChanged, this, [this] { refilter(); });
    connect(m_list, &QListWidget::itemActivated, this, [this] { runCurrent(); });
    connect(m_list, &QListWidget::itemClicked, this, [this] { runCurrent(); });

    // The app sheet's #command* rules did not reach this dialog (card unpainted, list boxed by the
    // generic field rule), so the dialog carries its own copy of exactly those rules.
    {
        QString local;
        for (const QString& line : qApp->styleSheet().split(QLatin1Char('\n'))) {
            if (line.startsWith(QLatin1String("QFrame#commandCard")) || line.startsWith(QLatin1String("QLineEdit#commandQuery")) ||
                line.startsWith(QLatin1String("QListWidget#commandList")) || line.startsWith(QLatin1String("QLabel#monoAccent")))
                local += line + QLatin1Char('\n');
        }
        // setStyleSheet(local);
    }
    refilter();
}

void CommandBar::open(QWidget* parent, const QList<Entry>& entries)
{
    CommandBar bar(parent, entries);
    if (parent) {
        const QPoint center = parent->mapToGlobal(parent->rect().center());
        bar.adjustSize();
        bar.move(center.x() - bar.width() / 2, parent->mapToGlobal(QPoint(0, 0)).y() + qMax(40, parent->height() / 6));
    }
    bar.exec();
}

void CommandBar::refilter()
{
    const QString q = m_query->text().trimmed();
    m_list->clear();
    for (int i = 0; i < m_entries.size(); ++i) {
        const auto& e = m_entries[i];
        if (!q.isEmpty() && !e.title.contains(q, Qt::CaseInsensitive))
            continue;
        auto* item = new QListWidgetItem(m_list);
        item->setText(e.hint.isEmpty() ? e.title : QString("%1  -  %2").arg(e.title, e.hint));
        item->setData(Qt::UserRole, i);
        if (!m_list->currentItem())
            m_list->setCurrentItem(item);
    }
    m_list->setVisible(m_list->count() > 0);
    // Height from the real row height, so the list ends on a row edge and never shows half a row.
    const int rowH = m_list->count() > 0 ? m_list->sizeHintForRow(0) : 34;
    m_list->setFixedHeight(qMin(6, qMax(1, m_list->count())) * rowH + 2 * m_list->frameWidth() + 12);
    adjustSize();
}

void CommandBar::runCurrent()
{
    auto* item = m_list->currentItem();
    if (!item)
        return;
    const int idx = item->data(Qt::UserRole).toInt();
    if (idx < 0 || idx >= m_entries.size())
        return;
    auto run = m_entries[idx].run;
    accept();
    if (run)
        run();
}

bool CommandBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_query && event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Down || key->key() == Qt::Key_Up) {
            const int count = m_list->count();
            if (count > 0) {
                int row = m_list->currentRow() + (key->key() == Qt::Key_Down ? 1 : -1);
                row = (row + count) % count;
                m_list->setCurrentRow(row);
            }
            return true;
        }
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
            runCurrent();
            return true;
        }
    }
    return QDialog::eventFilter(watched, event);
}
