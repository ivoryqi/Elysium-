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

#include "ui/widgets/SheetOverlay.h"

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
    setProperty("floatSheet", true);  // the command card is the surface; the sheet adds no second box
    setProperty("sheetDim", 110);     // a command bar keeps the blurred app visible behind it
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
    setFocusProxy(m_query);  // the sheet focuses the dialog; the query field takes it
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

    refilter();
}

void CommandBar::open(QWidget* parent, const QList<Entry>& entries)
{
    if (!parent)
        return;
    // An in-window sheet over the app's blurred snapshot, like the settings sheet: the card sits on
    // a real blurred backdrop instead of a translucent top-level that shows the title through.
    auto* bar = new CommandBar(parent, entries);
    SheetOverlay::run(bar, parent->window());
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
    // The sheet fixed its scroll area to the height of the first, full list. Follow the filtered
    // content so the card shrinks around fewer rows instead of floating them in empty space.
    QTimer::singleShot(0, this, [this] {
        for (QWidget* w = parentWidget(); w; w = w->parentWidget()) {
            if (w->objectName() == QLatin1String("sheetScroll")) {
                const int h = layout()->sizeHint().height() + 2;
                w->setMinimumHeight(h);
                w->setMaximumHeight(h);
                break;
            }
        }
    });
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
