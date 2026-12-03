#include <QApplication>
#include <QIcon>
#include <QModelIndex>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QStyleOption>
#include <Qt>

#include "MultiDecorationItemDelegate.h"

namespace {
std::optional<QList<MultiDecorationItemDelegate::Icon>> iconsAt(const QModelIndex& index)
{
    QVariant val = index.data(Qt::DecorationRole);
    if (val.metaType() != QMetaType::fromType<QList<MultiDecorationItemDelegate::Icon>>()) {
        return std::nullopt;
    }
    return val.value<QList<MultiDecorationItemDelegate::Icon>>();
}

int iconSpacing(const QStyleOptionViewItem& opt)
{
    QStyle* style = opt.widget != nullptr ? opt.widget->style() : QApplication::style();
    return (style->pixelMetric(QStyle::PM_FocusFrameHMargin, &opt, opt.widget) + 1) * 2;
}

// Elysium: a checkable cell draws its box at the very left of the cell, and the icons used to be
// painted straight over it - which is why an enabled row's checkbox showed up as a clipped blue
// sliver behind the mod's puzzle icon. Give the check box its own lane before the icons.
int checkLead(const QStyleOptionViewItem& opt, const QModelIndex& index)
{
    // The option the view hands us has not been through initStyleOption, so HasCheckIndicator is
    // not set here; ask the model instead.
    if (!index.data(Qt::CheckStateRole).isValid())
        return 0;
    QStyle* style = opt.widget != nullptr ? opt.widget->style() : QApplication::style();
    return style->pixelMetric(QStyle::PM_IndicatorWidth, &opt, opt.widget) + iconSpacing(opt) + 6;
}
}  // namespace

void MultiDecorationItemDelegate::drawCheckBox(QPainter* painter, const QStyleOptionViewItem& option,
                                               const QModelIndex& index) const
{
    const QVariant state = index.data(Qt::CheckStateRole);
    if (!state.isValid())
        return;

    QStyle* style = option.widget != nullptr ? option.widget->style() : QApplication::style();
    const int w = style->pixelMetric(QStyle::PM_IndicatorWidth, &option, option.widget);
    const int h = style->pixelMetric(QStyle::PM_IndicatorHeight, &option, option.widget);
    const int margin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, &option, option.widget) + 1;
    const QRect box(option.rect.left() + margin, option.rect.center().y() - h / 2, w, h);

    const bool on = state.toInt() == Qt::Checked;
    const bool disabled = !(option.state & QStyle::State_Enabled);
    const QColor accent = option.palette.color(QPalette::Highlight);
    const bool dark = option.palette.color(QPalette::Window).lightness() < 128;

    QColor fill = dark ? QColor(255, 255, 255, 20) : QColor(255, 255, 255, 205);
    QColor edge = dark ? QColor(255, 255, 255, 70) : QColor(0, 0, 0, 60);
    if (on) {
        // A neutral box that lifts slightly when it is on; the accent is spent on the check only.
        fill = dark ? QColor(255, 255, 255, 34) : QColor(255, 255, 255, 235);
        edge = dark ? QColor(255, 255, 255, 95) : QColor(0, 0, 0, 80);
        if (disabled) {
            fill.setAlpha(20);
            edge.setAlpha(60);
        }
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(box).adjusted(0.5, 0.5, -0.5, -0.5);
    painter->setPen(QPen(edge, 1.0));
    painter->setBrush(fill);
    painter->drawRoundedRect(r, 4.0, 4.0);

    if (on) {
        QColor tick = accent;
        tick.setAlpha(disabled ? 110 : 235);
        QPainterPath path;
        path.moveTo(r.left() + 3.6, r.center().y() + 0.3);
        path.lineTo(r.left() + 6.2, r.center().y() + 3.0);
        path.lineTo(r.right() - 3.4, r.center().y() - 3.2);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(tick, 1.7, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter->drawPath(path);
    }
    painter->restore();
}

void MultiDecorationItemDelegate::initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const
{
    QStyledItemDelegate::initStyleOption(option, index);

    const int spacing = iconSpacing(*option);

    // A checkable cell gets its box drawn by us, in its own lane, so the row icon cannot sit on
    // top of it. The stock indicator is suppressed here and the lane is added to the decoration
    // width so the icon and the text both start after it.
    const int lead = checkLead(*option, index);
    if (lead != 0) {
        option->features &= ~QStyleOptionViewItem::HasCheckIndicator;
        option->decorationSize.setWidth(option->decorationSize.width() + lead);
    }

    const auto icons = iconsAt(index);
    if (!icons.has_value()) {
        // leave it as-is (so QIcon etc. can be used)
        return;
    }
    if (icons->isEmpty()) {
        option->features &= ~QStyleOptionViewItem::HasDecoration;
        return;
    }

    int width = lead;
    for (const auto& [icon, size] : icons.value()) {
        if (width != 0) {
            width += spacing;
        }
        width += size.width();
    }

    // HACK: offset the drawing of the text so we can do our own custom drawing
    option->decorationSize = { width, 1 };
}

void MultiDecorationItemDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyledItemDelegate::paint(painter, option, index);

    const int spacing = iconSpacing(option);

    drawCheckBox(painter, option, index);

    const auto icons = iconsAt(index);
    if (!icons.has_value()) {
        return;
    }

    int x = checkLead(option, index);
    for (const auto& [icon, size] : icons.value()) {
        if (x != 0) {
            x += spacing;
        }

        QSize actualSize = icon.actualSize(size);

        const QIcon::Mode mode = (option.state & QStyle::State_Selected) != 0 ? QIcon::Selected : QIcon::Normal;
        const QIcon::State state = (option.state & QStyle::State_Open) != 0 ? QIcon::On : QIcon::Off;

        // NOTE: the icon may be smaller than the size we've requested
        // if so, we'll want to centre it but still use the same amount of space
        int iconX = (size.width() - actualSize.width()) / 2;
        int iconY = (option.rect.height() - actualSize.height()) / 2;

        icon.paint(painter, option.rect.x() + x + iconX, option.rect.y() + iconY, actualSize.width(), actualSize.height(),
                   Qt::AlignLeft | Qt::AlignTop, mode, state);
        x += size.width();
    }
}

QSize MultiDecorationItemDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    const auto sizeHint = index.data(Qt::SizeHintRole).value<QSize>();
    if (sizeHint.isValid()) {
        return sizeHint;
    }

    // HACK: if there's no size hint, always pretend we have a decoration when determining height (so it remains consistent)
    // we shouldn't do this when determining width as there's a little bit of extra padding added before the text which we don't want
    auto opt = option;
    initStyleOption(&opt, index);

    auto altOpt = opt;
    altOpt.features |= QStyleOptionViewItem::HasDecoration;

    const auto* style = opt.widget != nullptr ? opt.widget->style() : QApplication::style();

    int width = style->sizeFromContents(QStyle::CT_ItemViewItem, &opt, {}, opt.widget).width();
    int height = style->sizeFromContents(QStyle::CT_ItemViewItem, &altOpt, {}, opt.widget).height();
    return {width, height};
}
