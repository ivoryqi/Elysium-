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

#include <QWidget>
#include <QList>
#include <QString>
#include <functional>

class QVBoxLayout;
class QTimer;

/// One glass card that slides in, offers an optional action (usually Undo), and fades out.
class Toast : public QWidget {
    Q_OBJECT
   public:
    Toast(const QString& text, const QString& actionText, std::function<void()> action, int lifetimeMs, QWidget* parent);

   signals:
    void dismissed(Toast* toast);

   private:
    void dismiss();

    QWidget* m_card = nullptr;
    QTimer* m_life = nullptr;
};

/// Stacks toasts along the bottom of a window. Create one per window and call show().
class ToastStack : public QWidget {
    Q_OBJECT
   public:
    explicit ToastStack(QWidget* window);
    /// Convenience: the stack for this widget's window, created on first use.
    static ToastStack* of(QWidget* context);
    void toast(const QString& text, const QString& actionText = QString(), std::function<void()> action = {});

   protected:
    void resizeEvent(QResizeEvent* event) override;

   private:
    void relayout();

    QVBoxLayout* m_column = nullptr;
    QList<Toast*> m_toasts;
};
