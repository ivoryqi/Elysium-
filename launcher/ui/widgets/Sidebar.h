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

#include <QMap>
#include <QWidget>

class QPushButton;
class QVBoxLayout;

class QColor;
class QIcon;
/// The sidebar's outline glyph for a row id (also the settings pages' ids).
QIcon sidebarGlyph(const QString& id, const QColor& colour);

/// Persistent frosted navigation sidebar: serif wordmark, mono-caps section labels, one row per destination.
class Sidebar : public QWidget {
    Q_OBJECT
   public:
    explicit Sidebar(QWidget* parent = nullptr);
    void setCurrent(const QString& id);
    QString current() const { return m_current; }
    /// Rows that act on the selected instance are dimmed while none is selected.
    void setInstanceActionsEnabled(bool enabled);
    /// The account chip shows the player head (a null face falls back to a drawn default head) and the profile name.
    void setAccount(const QString& name, const QPixmap& face);
   signals:
    void navigate(const QString& id);
    /// The account chip at the foot of the rail was clicked: show the account menu.
    void accountMenuRequested();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void changeEvent(QEvent* event) override;

   private:
    void section(const QString& label);
    /// Section rows live in their own container so the header chevron can fold them away.
    QVBoxLayout* m_sectionLayout = nullptr;
    void refreshIcons();
    QPushButton* item(const QString& id, const QString& text, bool needsInstance);
    QVBoxLayout* m_layout;
    QMap<QString, QPushButton*> m_items;
    QList<QPushButton*> m_instanceItems;
    QString m_current;
    class QLabel* m_avatar = nullptr;
    class QLabel* m_userName = nullptr;
    class QLabel* m_userSub = nullptr;
};
