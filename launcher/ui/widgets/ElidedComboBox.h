#pragma once
#include <QComboBox>
#include <QPainter>
#include <QStyleOptionComboBox>

// A combo whose closed state ends a too-long label with an ellipsis instead of cutting it mid-word.
// Only the painted caption is shortened; the item text and currentText() are untouched.
class ElidedComboBox : public QComboBox {
    Q_OBJECT
   public:
    using QComboBox::QComboBox;

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QStyleOptionComboBox opt;
        initStyleOption(&opt);
        QRect field = style()->subControlRect(QStyle::CC_ComboBox, &opt, QStyle::SC_ComboBoxEditField, this);
        int avail = field.width() - (opt.currentIcon.isNull() ? 0 : opt.iconSize.width() + 4) - 8;
        opt.currentText = opt.fontMetrics.elidedText(opt.currentText, Qt::ElideRight, qMax(avail, 20));
        QPainter p(this);
        style()->drawComplexControl(QStyle::CC_ComboBox, &opt, &p, this);
        style()->drawControl(QStyle::CE_ComboBoxLabel, &opt, &p, this);
    }
};
