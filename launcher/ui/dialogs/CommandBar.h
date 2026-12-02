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
#pragma once

#include <QDialog>
#include <QList>
#include <QString>
#include <functional>

class QLineEdit;
class QListWidget;

/// Ctrl+K command bar: type to filter, arrows to move, Enter to run.
class CommandBar : public QDialog {
    Q_OBJECT
   public:
    struct Entry {
        QString title;
        QString hint;
        std::function<void()> run;
    };

    CommandBar(QWidget* parent, QList<Entry> entries);
    static void open(QWidget* parent, const QList<Entry>& entries);

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    void refilter();
    void runCurrent();

    QLineEdit* m_query = nullptr;
    QListWidget* m_list = nullptr;
    QList<Entry> m_entries;
};
