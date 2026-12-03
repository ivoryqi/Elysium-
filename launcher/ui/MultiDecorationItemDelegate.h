#pragma once

#include <QIcon>
#include <QList>
#include <QObject>
#include <QSize>
#include <QStyledItemDelegate>

class QModelIndex;
class QPainter;
class QStyleOptionViewItem;

/// Item delegate allowing DecorationRole to be provided as a QList<MultiDecorationItemDelegate::Icon>.
class MultiDecorationItemDelegate : public QStyledItemDelegate {
    Q_OBJECT
   public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void initStyleOption(QStyleOptionViewItem* option, const QModelIndex& index) const override;

    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

    /// Elysium: the enable/disable box of a checkable row, drawn in its own lane.
    void drawCheckBox(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const;

    struct Icon {
        QIcon icon;
        QSize size;
    };
};

Q_DECLARE_METATYPE(QList<MultiDecorationItemDelegate::Icon>);
