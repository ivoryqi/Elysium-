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
#include "ToastStack.h"

#include <QFrame>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include "Application.h"
#include "settings/SettingsObject.h"

Toast::Toast(const QString& text, const QString& actionText, std::function<void()> action, int lifetimeMs, QWidget* parent)
    : QWidget(parent)
{
    auto* lay = new QHBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    auto* card = new QFrame(this);
    card->setObjectName("toast");
    m_card = card;
    auto* row = new QHBoxLayout(card);
    row->setContentsMargins(16, 10, 10, 10);
    row->setSpacing(12);
    auto* label = new QLabel(text, card);
    label->setObjectName("toastText");
    label->setWordWrap(false);
    row->addWidget(label, 1);
    if (!actionText.isEmpty()) {
        auto* act = new QPushButton(actionText, card);
        act->setObjectName("toastAction");
        act->setCursor(Qt::PointingHandCursor);
        row->addWidget(act);
        connect(act, &QPushButton::clicked, this, [this, action] {
            if (action)
                action();
            dismiss();
        });
    }
    auto* close = new QPushButton(QString::fromUtf8("\u00d7"), card);
    close->setObjectName("toastClose");
    close->setCursor(Qt::PointingHandCursor);
    row->addWidget(close);
    connect(close, &QPushButton::clicked, this, &Toast::dismiss);
    lay->addWidget(card);

    // Slide/fade in, then fade out when the lifetime runs out. Reduce Motion skips the animation.
    const bool motion = !(APPLICATION && APPLICATION->settings() && APPLICATION->settings()->get("ReduceMotion").toBool());
    if (motion) {
        auto* fx = new QGraphicsOpacityEffect(card);
        card->setGraphicsEffect(fx);
        auto* anim = new QPropertyAnimation(fx, "opacity", this);
        anim->setDuration(160);
        anim->setStartValue(0.0);
        anim->setEndValue(1.0);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }
    m_life = new QTimer(this);
    m_life->setSingleShot(true);
    m_life->setInterval(lifetimeMs);
    connect(m_life, &QTimer::timeout, this, &Toast::dismiss);
    m_life->start();
}

void Toast::dismiss()
{
    if (m_life)
        m_life->stop();
    emit dismissed(this);
}

ToastStack::ToastStack(QWidget* window) : QWidget(window)
{
    setObjectName("toastStack");
    setAttribute(Qt::WA_TransparentForMouseEvents, false);
    setAttribute(Qt::WA_NoSystemBackground, true);
    m_column = new QVBoxLayout(this);
    m_column->setContentsMargins(0, 0, 0, 0);
    m_column->setSpacing(8);
    m_column->addStretch(1);
    m_column->setAlignment(Qt::AlignHCenter);
    raise();
}

ToastStack* ToastStack::of(QWidget* context)
{
    QWidget* window = context ? context->window() : nullptr;
    if (!window)
        return nullptr;
    if (auto* existing = window->findChild<ToastStack*>("toastStack"))
        return existing;
    auto* stack = new ToastStack(window);
    stack->resize(window->size());
    stack->show();
    return stack;
}

void ToastStack::toast(const QString& text, const QString& actionText, std::function<void()> action)
{
    auto* t = new Toast(text, actionText, std::move(action), actionText.isEmpty() ? 3200 : 6500, this);
    t->setMaximumWidth(qMin(560, width() - 48));
    connect(t, &Toast::dismissed, this, [this](Toast* gone) {
        m_toasts.removeAll(gone);
        gone->deleteLater();
        relayout();
    });
    m_toasts.append(t);
    m_column->addWidget(t, 0, Qt::AlignHCenter);
    relayout();
    raise();
}

void ToastStack::resizeEvent(QResizeEvent* event)
{
    QWidget::resizeEvent(event);
    relayout();
}

void ToastStack::relayout()
{
    for (auto* t : m_toasts) {
        t->setMaximumWidth(qMin(560, qMax(240, width() - 48)));
        t->adjustSize();
    }
    // Sit above the bottom edge, centered.
    setGeometry(QRect(0, 0, parentWidget() ? parentWidget()->width() : width(), parentWidget() ? parentWidget()->height() : height()));
    m_column->setContentsMargins(24, 24, 24, 28);
}
