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
        const QString full = opt.currentText;
        if (opt.fontMetrics.horizontalAdvance(full) > avail) {
            // Close the gap before the ellipsis: trim trailing spaces off the cut text.
            const QString ell = QStringLiteral("\u2026");
            QString cut = opt.fontMetrics.elidedText(full, Qt::ElideRight, qMax(avail, 20));
            if (cut.endsWith(ell)) {
                cut.chop(1);
                while (cut.endsWith(' '))
                    cut.chop(1);
                cut += ell;
            }
            opt.currentText = cut;
        }
        QPainter p(this);
        style()->drawComplexControl(QStyle::CC_ComboBox, &opt, &p, this);
        style()->drawControl(QStyle::CE_ComboBoxLabel, &opt, &p, this);
    }
};
