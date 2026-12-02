// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */

#include "InstanceDelegate.h"
#include "ui/themes/ElysiumTokens.h"
#include <QRadialGradient>
#include <QLinearGradient>
#include <QPainterPath>
#include <QHash>
#include "ui/themes/ElysiumTheme.h"
#include <QApplication>
#include <QDebug>
#include <QPainter>
#include <QTextLayout>
#include <QTextOption>
#include <QtMath>

#include <QIcon>
#include <QTextEdit>
#include "BaseInstance.h"
#include "InstanceList.h"
#include "Application.h"
#include "settings/SettingsObject.h"

// Origin: Qt
static void viewItemTextLayout(QTextLayout& textLayout, int lineWidth, qreal& height, qreal& widthUsed)
{
    height = 0;
    widthUsed = 0;
    textLayout.beginLayout();
    QString str = textLayout.text();
    while (true) {
        QTextLine line = textLayout.createLine();
        if (!line.isValid())
            break;
        if (line.textLength() == 0)
            break;
        line.setLineWidth(lineWidth);
        line.setPosition(QPointF(0, height));
        height += line.height();
        widthUsed = qMax(widthUsed, line.naturalTextWidth());
    }
    textLayout.endLayout();
}

ListViewDelegate::ListViewDelegate(QObject* parent) : QStyledItemDelegate(parent)
{
    m_timer = new QTimer(this);
    m_timer->setInterval(16);
    connect(m_timer, &QTimer::timeout, this, &ListViewDelegate::stepAnimation);
}

void ListViewDelegate::stepAnimation()
{
    bool moving = false;
    for (auto it = m_level.begin(); it != m_level.end(); ++it) {
        const double target = m_target.value(it.key(), 0.0);
        double diff = target - it.value();
        if (qAbs(diff) < 0.01) {
            it.value() = target;
            continue;
        }
        it.value() += diff * 0.22;  // exponential ease
        moving = true;
    }
    emit animationTick();
    if (!moving)
        m_timer->stop();
}

void drawSelectionRect(QPainter* painter, const QStyleOptionViewItem& option, const QRect& rect)
{
    if ((option.state & QStyle::State_Selected))
        painter->fillRect(rect, option.palette.brush(QPalette::Highlight));
    else {
        QColor backgroundColor = option.palette.color(QPalette::Window);
        backgroundColor.setAlpha(160);
        painter->fillRect(rect, QBrush(backgroundColor));
    }
}

void drawBadges(QPainter* painter, const QStyleOptionViewItem& option, BaseInstance* instance, QIcon::Mode mode, QIcon::State state)
{
    QList<QString> pixmaps;
    if (instance->isRunning()) {
        pixmaps.append("status-running");
    } else if (instance->hasCrashed() || instance->hasVersionBroken()) {
        pixmaps.append("status-bad");
    }

    static const int itemSide = 24;
    static const int spacing = 1;
    const int itemsPerRow = qMax(1, qFloor(double(option.rect.width() + spacing) / double(itemSide + spacing)));
    const int rows = qCeil((double)pixmaps.size() / (double)itemsPerRow);
    QListIterator<QString> it(pixmaps);
    painter->translate(option.rect.topLeft());
    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < itemsPerRow; ++x) {
            if (!it.hasNext()) {
                return;
            }
            // FIXME: inject this.
            auto icon = QIcon::fromTheme(it.next());
            // opt.icon.paint(painter, iconbox, Qt::AlignCenter, mode, state);
            const QPixmap pixmap;
            // itemSide
            QRect badgeRect(option.rect.width() - x * itemSide + qMax(x - 1, 0) * spacing - itemSide,
                            y * itemSide + qMax(y - 1, 0) * spacing, itemSide, itemSide);
            icon.paint(painter, badgeRect, Qt::AlignCenter, mode, state);
        }
    }
    painter->translate(-option.rect.topLeft());
}

static QSize viewItemTextSize(const QStyleOptionViewItem* option)
{
    QStyle* style = option->widget ? option->widget->style() : QApplication::style();
    QTextOption textOption;
    textOption.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    QTextLayout textLayout;
    textLayout.setTextOption(textOption);
    textLayout.setFont(option->font);
    textLayout.setText(option->text);
    const int textMargin = style->pixelMetric(QStyle::PM_FocusFrameHMargin, option, option->widget) + 1;
    QRect bounds(0, 0, 100 - 2 * textMargin, 600);
    qreal height = 0, widthUsed = 0;
    viewItemTextLayout(textLayout, bounds.width(), height, widthUsed);
    const QSize size(qCeil(widthUsed), qCeil(height));
    return QSize(size.width() + 2 * textMargin, size.height());
}

// Elysium: instances are drawn as rounded cards (icon on top, name below).
static const int kCardIcon = 96;
static const int kArtH = 132;
static const int kCardHeight = 214;

void ListViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QStyleOptionViewItem opt = option;
    initStyleOption(&opt, index);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    const bool selected = opt.state & QStyle::State_Selected;
    const bool hovered = opt.state & QStyle::State_MouseOver;
    QPalette::ColorGroup cg = opt.state & QStyle::State_Enabled ? QPalette::Normal : QPalette::Disabled;
    if (cg == QPalette::Normal && !(opt.state & QStyle::State_Active))
        cg = QPalette::Inactive;

    // hover animation level (0..1); jumps straight to the target when motion is reduced
    const QString key = index.data(InstanceList::InstanceIDRole).toString();
    const double target = (hovered || selected) ? 1.0 : 0.0;
    double t = m_level.value(key, 0.0);
    if (m_target.value(key, 0.0) != target)
        m_target[key] = target;
    if (APPLICATION->settings()->get("ReduceMotion").toBool()) {
        t = target;
        m_level[key] = t;
    } else if (qAbs(t - target) > 0.01) {
        m_level[key] = t;
        if (!m_timer->isActive())
            m_timer->start();
    }
    const double lift = -9.0 * t * (hovered ? 1.0 : 0.5);

    // card: soft shadow, flat surface, artwork plate on top
    QRectF card = QRectF(opt.rect).adjusted(8, 8, -8, -8);
    card.translate(0, lift);
    const QPalette app = QApplication::palette();
    const auto grp = cg == QPalette::Disabled ? QPalette::Disabled : QPalette::Active;
    // layered contact + ambient shadow: tight and dark underneath, wide and soft further out, both grow on hover
    for (int i = 14; i >= 1; --i) {
        painter->setPen(Qt::NoPen);
        const double spread = i * (1.0 + 0.5 * t);
        painter->setBrush(QColor(0, 0, 0, int((7 + 9 * t) / (1 + i * 0.28))));
        painter->drawRoundedRect(card.adjusted(-spread * 0.6, -spread * 0.2 + spread, spread * 0.6, spread + spread * 0.5 + 3 + 4 * t), Tokens::radiusMd + spread * 0.6, Tokens::radiusMd + spread * 0.6);
    }
    QColor textColor = app.color(grp, QPalette::Text);
    const bool darkApp = app.color(grp, QPalette::Window).lightness() < 128;
    const double ps = ElysiumTheme::panelScale();

    // personality: each card takes a tint from its own icon
    static QHash<QString, QColor> tints;
    QColor tint = tints.value(key);
    if (!tint.isValid()) {
        const QImage img = opt.icon.pixmap(32, 32).toImage().convertToFormat(QImage::Format_ARGB32);
        double r = 0, g = 0, b = 0, n = 0;
        for (int y = 0; y < img.height(); y++)
            for (int x = 0; x < img.width(); x++) {
                const QColor c = img.pixelColor(x, y);
                if (c.alpha() < 128)
                    continue;
                const double w = 0.2 + c.hsvSaturationF();
                r += c.red() * w; g += c.green() * w; b += c.blue() * w; n += w;
            }
        tint = n > 0 ? QColor(int(r / n), int(g / n), int(b / n)) : QColor(120, 160, 190);
        tint = QColor::fromHsvF(tint.hsvHueF() < 0 ? 0.55 : tint.hsvHueF(), qMin(0.75, tint.hsvSaturationF() * 1.1 + 0.1), 0.85);
        tints.insert(key, tint);
    }

    // frosted glass body: lighter at the top, a bright top edge, a hairline border
    QLinearGradient body(card.topLeft(), card.bottomLeft());
    body.setColorAt(0, QColor(255, 255, 255, int((darkApp ? 46 : 150) * ps)));
    body.setColorAt(1, QColor(darkApp ? 20 : 255, darkApp ? 26 : 255, darkApp ? 34 : 255, int((darkApp ? 120 : 90) * ps)));
    painter->setPen(QPen(QColor(255, 255, 255, darkApp ? int(30 + 40 * t) : 200), 1));
    painter->setBrush(body);
    painter->drawRoundedRect(card, Tokens::radiusMd, Tokens::radiusMd);
    painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 70 : 220), 1));
    painter->drawLine(QPointF(card.left() + Tokens::radiusMd, card.top() + 0.5), QPointF(card.right() - Tokens::radiusMd, card.top() + 0.5));

    // volume: a diagonal specular sheen from the top-left and a darker lower edge, like a thick pane of glass
    {
        painter->save();
        QPainterPath cp;
        cp.addRoundedRect(card, Tokens::radiusMd, Tokens::radiusMd);
        painter->setClipPath(cp);
        QLinearGradient sheen(card.topLeft(), QPointF(card.left() + card.width() * 0.8, card.top() + card.height() * 0.55));
        sheen.setColorAt(0, QColor(255, 255, 255, int((darkApp ? 52 : 120) + 40 * t)));
        sheen.setColorAt(1, QColor(255, 255, 255, 0));
        painter->fillRect(card, sheen);
        QLinearGradient low(QPointF(0, card.bottom() - 46), card.bottomLeft());
        low.setColorAt(0, QColor(0, 0, 0, 0));
        low.setColorAt(1, QColor(0, 0, 0, darkApp ? 70 : 28));
        painter->fillRect(card, low);
        painter->restore();
        // inner rim: a faint second outline just inside the edge
        painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 18 + int(24 * t) : 90), 1));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(card.adjusted(2, 2, -2, -2), Tokens::radiusMd - 2, Tokens::radiusMd - 2);
    }

    // artwork area: tinted glow behind the icon
    QRectF artRect(card.left() + 8, card.top() + 8, card.width() - 16, kArtH);
    painter->save();
    QPainterPath artClip;
    artClip.addRoundedRect(artRect, 12, 12);
    painter->setClipPath(artClip);
    QColor top = tint; top.setAlpha(int((darkApp ? 90 : 110) * ps + 40 * t));
    QColor bot = tint.darker(darkApp ? 260 : 150); bot.setAlpha(int((darkApp ? 70 : 50) * ps));
    QLinearGradient ag(artRect.topLeft(), artRect.bottomRight());
    ag.setColorAt(0, top);
    ag.setColorAt(1, bot);
    painter->fillRect(artRect, ag);
    QRadialGradient glow(artRect.center(), artRect.width() * 0.55);
    QColor gc = tint.lighter(140); gc.setAlpha(int(110 + 60 * t));
    glow.setColorAt(0, gc);
    gc.setAlpha(0);
    glow.setColorAt(1, gc);
    painter->fillRect(artRect, glow);
    painter->restore();
    painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 28 : 120), 1));
    painter->setBrush(Qt::NoBrush);
    painter->drawRoundedRect(artRect, 12, 12);
    if (selected) {
        QColor sel = tint.lighter(130);
        painter->setPen(QPen(sel, 2.0));
        painter->setBrush(Qt::NoBrush);
        painter->drawRoundedRect(card.adjusted(1, 1, -1, -1), Tokens::radiusMd - 1, Tokens::radiusMd - 1);
    }

    // icon
    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled))
        mode = QIcon::Disabled;
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;
    QRect iconbox(artRect.left(), artRect.top() + (kArtH - kCardIcon) / 2, artRect.width(), kCardIcon);
    {
        const double sc = 1.0 + 0.07 * t;
        const QPointF c = iconbox.center();
        painter->setPen(Qt::NoPen);
        for (int i = 5; i >= 1; --i) {
            painter->setBrush(QColor(0, 0, 0, 16 + int(8 * t)));
            painter->drawEllipse(QPointF(c.x(), c.y() + kCardIcon * 0.42 + 4 * t), kCardIcon * 0.34 * sc + i * 3, 5 + i * 1.6);
        }
        const QSizeF isz(kCardIcon * sc, kCardIcon * sc);
        QRect scaled(int(c.x() - isz.width() / 2), int(c.y() - isz.height() / 2 - 4 * t), int(isz.width()), int(isz.height()));
        opt.icon.paint(painter, scaled, Qt::AlignCenter, mode, state);
    }

    // name (up to two lines, elided)
    QRect textRect = opt.rect.adjusted(20, 8 + kArtH + 16, -20, -14).translated(0, int(lift));
    QFont f = opt.font;
    f.setFamily("Manrope");
    f.setWeight(QFont::DemiBold);
    f.setPointSizeF(10.5);
    painter->setFont(f);
    painter->setPen(textColor);
    QFontMetrics fm(f);
    const QString text = index.data().toString();
    QString line1 = fm.elidedText(text, Qt::ElideRight, textRect.width());
    QString line2;
    if (fm.horizontalAdvance(text) > textRect.width()) {
        // wrap once at the width and elide the rest on the second line
        int cut = 0;
        while (cut < text.size() && fm.horizontalAdvance(text.left(cut + 1)) <= textRect.width())
            cut++;
        line1 = text.left(cut);
        line2 = fm.elidedText(text.mid(cut), Qt::ElideRight, textRect.width());
    }
    painter->drawText(QRect(textRect.left(), textRect.top(), textRect.width(), fm.height()), Qt::AlignLeft | Qt::AlignTop, line1);
    if (!line2.isEmpty())
        painter->drawText(QRect(textRect.left(), textRect.top() + fm.height(), textRect.width(), fm.height()), Qt::AlignLeft | Qt::AlignTop, line2);

    // FIXME: this really has no business of being here. Make generic.
    auto instance = (BaseInstance*)index.data(InstanceList::InstancePointerRole).value<void*>();
    if (instance) {
        drawBadges(painter, opt, instance, mode, state);
    }

    painter->restore();
}

QSize ListViewDelegate::sizeHint([[maybe_unused]] const QStyleOptionViewItem& option, [[maybe_unused]] const QModelIndex& index) const
{
    return QSize(190, kCardHeight);
}

class NoReturnTextEdit : public QTextEdit {
    Q_OBJECT
   public:
    explicit NoReturnTextEdit(QWidget* parent) : QTextEdit(parent)
    {
        setTextInteractionFlags(Qt::TextEditorInteraction);
        setHorizontalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
        setVerticalScrollBarPolicy(Qt::ScrollBarPolicy::ScrollBarAlwaysOff);
    }
    bool event(QEvent* event) override
    {
        auto eventType = event->type();
        if (eventType == QEvent::KeyPress || eventType == QEvent::KeyRelease) {
            QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);
            auto key = keyEvent->key();
            if ((key == Qt::Key_Return || key == Qt::Key_Enter) && eventType == QEvent::KeyPress) {
                emit editingDone();
                return true;
            }
            if (key == Qt::Key_Tab) {
                return true;
            }
        }
        return QTextEdit::event(event);
    }
   signals:
    void editingDone();
};

void ListViewDelegate::updateEditorGeometry(QWidget* editor,
                                            const QStyleOptionViewItem& option,
                                            [[maybe_unused]] const QModelIndex& index) const
{
    const int iconSize = 140;
    QRect textRect = option.rect;
    textRect.adjust(0, iconSize + 5, 0, 0);
    editor->setGeometry(textRect);
}

void ListViewDelegate::setEditorData(QWidget* editor, const QModelIndex& index) const
{
    auto text = index.data(Qt::EditRole).toString();
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    realEditor->setAlignment(Qt::AlignHCenter | Qt::AlignTop);
    realEditor->append(text);
    realEditor->selectAll();
    realEditor->document()->clearUndoRedoStacks();
}

void ListViewDelegate::setModelData(QWidget* editor, QAbstractItemModel* model, const QModelIndex& index) const
{
    QTextEdit* realEditor = qobject_cast<NoReturnTextEdit*>(editor);
    QString text = realEditor->toPlainText();
    const auto before = model->data(index).toString();
    if (model->setData(index, text)) {
        emit textChanged(before, model->data(index).toString());
    }
}

QWidget* ListViewDelegate::createEditor(QWidget* parent,
                                        [[maybe_unused]] const QStyleOptionViewItem& option,
                                        [[maybe_unused]] const QModelIndex& index) const
{
    auto editor = new NoReturnTextEdit(parent);
    connect(editor, &NoReturnTextEdit::editingDone, this, &ListViewDelegate::editingDone);
    return editor;
}

void ListViewDelegate::editingDone()
{
    NoReturnTextEdit* editor = qobject_cast<NoReturnTextEdit*>(sender());
    emit commitData(editor);
    emit closeEditor(editor);
}

#include "InstanceDelegate.moc"
