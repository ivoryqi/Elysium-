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
 *
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#include "RowFillDelegate.h"

#include <QAbstractItemView>
#include <QPainter>
#include <QPainterPath>

namespace {
constexpr qreal kRowRadius = 8.0;
constexpr qreal kInsetX = 4.0;    // selection inset from the panel's inner edge
constexpr qreal kInsetY = 1.5;
constexpr qreal kDivInset = 12.0;  // hairline inset from the panel's inner edge
}  // namespace

void RowFillDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    auto* view = qobject_cast<QAbstractItemView*>(parent());
    const int column = index.column();
    const int columns = index.model()->columnCount(index.parent());

    // The full row rect across all columns; each cell paints only its own slice of it
    // (clipped), so together the cells form one continuous rounded surface with no
    // overdraw and no per-cell blocks.
    QRect rowRect = option.rect;
    if (view && columns > 1) {
        const QModelIndex first = index.model()->index(index.row(), 0, index.parent());
        const QModelIndex last = index.model()->index(index.row(), columns - 1, index.parent());
        rowRect = view->visualRect(first) | view->visualRect(last);
    }
    const QRectF fillRect = QRectF(rowRect).adjusted(kInsetX, kInsetY, -kInsetX, -kInsetY);

    const bool selected = option.state & QStyle::State_Selected;
    const bool hovered = option.state & QStyle::State_MouseOver;
    const bool dark = option.palette.color(QPalette::Window).lightnessF() < 0.5;

    if (selected || hovered) {
        QColor fill = dark ? QColor(255, 255, 255, selected ? 44 : 13) : QColor(0, 0, 0, selected ? 26 : 8);
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setClipRect(option.rect);
        painter->setPen(Qt::NoPen);
        painter->setBrush(fill);
        painter->drawRoundedRect(fillRect, kRowRadius, kRowRadius);
        painter->restore();
    }

    // Hairline between rows, inset from both edges, never under the last row.
    if (index.row() < index.model()->rowCount(index.parent()) - 1) {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);
        painter->setPen(QPen(dark ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 28), 1));
        const qreal y = rowRect.bottom() - 0.5;
        qreal x0 = option.rect.left();
        qreal x1 = option.rect.right() + 1;
        if (column == 0)
            x0 += kDivInset;
        if (column == columns - 1)
            x1 -= kDivInset;
        painter->drawLine(QPointF(x0, y), QPointF(x1, y));
        painter->restore();
    }

    QStyleOptionViewItem opt = option;
    opt.state &= ~QStyle::State_Selected;
    opt.state &= ~QStyle::State_MouseOver;
    opt.backgroundBrush = QBrush(Qt::transparent);
    QStyledItemDelegate::paint(painter, opt, index);
}

QSize RowFillDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QSize s = QStyledItemDelegate::sizeHint(option, index);
    return { s.width(), s.height() + 14 };  // the vertical padding the sheet version had
}
