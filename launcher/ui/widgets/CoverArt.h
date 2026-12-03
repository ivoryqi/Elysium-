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

/// Generated cover art for an instance: a layered gradient mesh seeded by the instance name and tinted by its
/// loader, so a cover is stable between launches and a shelf reads as a family. Painted, not an asset.
class CoverArt : public QWidget {
    Q_OBJECT
   public:
    explicit CoverArt(QWidget* parent = nullptr);

    /// Re-seed the art. Same name + loader always paints the same cover.
    void setSeed(const QString& name, const QString& loader);
    void setCornerRadius(int r);
    /// Darken the lower half for text legibility (the hero puts its copy over the art).
    void setScrim(bool on);

   protected:
    void paintEvent(QPaintEvent* event) override;

   private:
    QString m_name;
    QString m_loader;
    int m_radius = 14;
    bool m_scrim = false;
};
