// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */
#pragma once

#include <QStringList>
#include <QVariantAnimation>
#include <QVector>
#include <QWidget>

/// A macOS style segmented tab strip: one rounded track holding the page names, with a pill that
/// slides to the selected one. The strip stays on a single row: when the labels do not fit it
/// scrolls itself to keep the selection in view rather than clipping or eliding them.
class SettingsTabs : public QWidget {
    Q_OBJECT

   public:
    explicit SettingsTabs(QWidget* parent = nullptr);

    void setLabels(const QStringList& labels);
    QStringList labels() const { return m_labels; }
    void setCurrent(int index, bool animate = true);
    int current() const { return m_current; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

   signals:
    void activated(int index);

   protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

   private:
    qreal tabWidth(int index) const;
    qreal tabX(int index) const;      // left edge of a tab in widget coordinates
    qreal contentWidth() const;
    int indexAt(const QPoint& p) const;
    void ensureVisible(qreal x, qreal w);
    qreal maxScroll() const;

    QStringList m_labels;
    QVector<qreal> m_widths;
    int m_current = 0;
    int m_hover = -1;
    qreal m_pill = 0.0;    // animated tab index, interpolated while the pill slides
    qreal m_scroll = 0.0;  // horizontal offset when the tabs overflow
    QVariantAnimation* m_anim = nullptr;
};
