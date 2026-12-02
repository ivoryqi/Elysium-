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

#include <QCheckBox>

class QVariantAnimation;

/// A checkbox whose box fills with accent ink from the left when checked, with the tick drawn on top.
class InkCheckBox : public QCheckBox {
    Q_OBJECT
   public:
    explicit InkCheckBox(const QString& text, QWidget* parent = nullptr);

   protected:
    void paintEvent(QPaintEvent* event) override;
    void nextCheckState() override;

   private:
    void animateTo(double target);

    double m_fill = 0.0;
    QVariantAnimation* m_anim = nullptr;
};
