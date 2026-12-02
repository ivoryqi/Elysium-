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
#include <cmath>
#include <QDateTime>
#include "ui/themes/ElysiumTheme.h"
#include "minecraft/MinecraftInstance.h"
#include "minecraft/PackProfile.h"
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

    // ---- Elysium card v5: a tall poster card. Concentric rounding (card 30 > art 22 > chips pill), art panel tinted from the icon ----
    const QPalette app = QApplication::palette();
    const auto grp = cg == QPalette::Disabled ? QPalette::Disabled : QPalette::Active;
    const bool darkApp = app.color(grp, QPalette::Window).lightness() < 128;
    const double ps = ElysiumTheme::panelScale();
    const QColor textColor = app.color(grp, QPalette::Text);
    QRectF card = QRectF(opt.rect).adjusted(9, 9, -9, -9);
    card.translate(0, -10.0 * t);
    const double rad = 30.0;
    const double inset = 8.0;
    const double artRad = rad - inset;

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
        QColor avg = n > 0 ? QColor(int(r / n), int(g / n), int(b / n)) : QColor(120, 160, 190);
        const double h = avg.hsvHueF() < 0 ? 0.58 : avg.hsvHueF();
        tint = QColor::fromHsvF(h, qBound(0.3, avg.hsvSaturationF(), 0.75), 0.9);
        tints.insert(key, tint);
    }

    // soft shadow that deepens and spreads on hover
    painter->setPen(Qt::NoPen);
    for (int i = 16; i >= 1; --i) {
        const double sp = i * (1.0 + 0.8 * t);
        painter->setBrush(QColor(0, 0, 0, int((5 + 10 * t) / (1 + i * 0.25))));
        painter->drawRoundedRect(card.adjusted(-sp * 0.4, sp * 0.6, sp * 0.4, sp * 1.1 + 4 + 8 * t), rad + sp * 0.4, rad + sp * 0.4);
    }
    QPainterPath shape;
    shape.addRoundedRect(card, rad, rad);
    QLinearGradient slab(card.topLeft(), card.bottomLeft());
    slab.setColorAt(0, QColor(255, 255, 255, int(((darkApp ? 30 : 150) + 22 * t) * ps)));
    slab.setColorAt(1, QColor(255, 255, 255, int(((darkApp ? 12 : 80) + 14 * t) * ps)));
    painter->setBrush(slab);
    painter->drawPath(shape);

    // art panel
    const QRectF art(card.left() + inset, card.top() + inset, card.width() - 2 * inset, 196);
    QPainterPath artShape;
    artShape.addRoundedRect(art, artRad, artRad);
    painter->save();
    painter->setClipPath(artShape);
    QLinearGradient ag(art.topLeft(), art.bottomRight());
    QColor a1 = tint; a1.setAlpha(int((darkApp ? 150 : 170) * ps + 40 * t));
    QColor a2 = tint.darker(darkApp ? 320 : 150); a2.setAlpha(int((darkApp ? 120 : 90) * ps + 30 * t));
    ag.setColorAt(0, a1);
    ag.setColorAt(1, a2);
    painter->fillRect(art, ag);
    // light pool behind the icon, breathes with hover
    QRadialGradient pool(QPointF(art.center().x(), art.center().y() + 8), 120 + 30 * t);
    pool.setColorAt(0, QColor(255, 255, 255, int(70 + 60 * t)));
    pool.setColorAt(1, QColor(255, 255, 255, 0));
    painter->fillRect(art, pool);
    // top gloss
    QLinearGradient gloss(art.topLeft(), QPointF(art.left(), art.top() + art.height() * 0.5));
    gloss.setColorAt(0, QColor(255, 255, 255, darkApp ? 46 : 90));
    gloss.setColorAt(1, QColor(255, 255, 255, 0));
    painter->fillRect(art, gloss);
    // diagonal sweep while hover eases in
    if (t > 0.01 && t < 0.99) {
        const double x = art.left() - 100 + (art.width() + 200) * t;
        QLinearGradient sw(QPointF(x - 70, art.top()), QPointF(x + 70, art.top() + 60));
        sw.setColorAt(0, QColor(255, 255, 255, 0));
        sw.setColorAt(0.5, QColor(255, 255, 255, darkApp ? 60 : 110));
        sw.setColorAt(1, QColor(255, 255, 255, 0));
        painter->fillRect(art, sw);
    }
    painter->restore();
    painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 50 : 200), 1));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(artShape);

    // icon: floats up and grows on hover, with a ground shadow that shrinks
    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled))
        mode = QIcon::Disabled;
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;
    const double isz = 104 * (1.0 + 0.10 * t);
    const QPointF ic(art.center().x(), art.center().y() - 6 - 8 * t);
    painter->setPen(Qt::NoPen);
    painter->setBrush(QColor(0, 0, 0, int(60 - 25 * t)));
    painter->drawEllipse(QPointF(art.center().x(), art.center().y() + 56), 40 - 8 * t, 7 - 2 * t);
    opt.icon.paint(painter, QRect(int(ic.x() - isz / 2), int(ic.y() - isz / 2), int(isz), int(isz)), Qt::AlignCenter, mode, state);

    auto instance = (BaseInstance*)index.data(InstanceList::InstancePointerRole).value<void*>();
    QStringList chips;
    bool running = false;
    if (auto* mc = dynamic_cast<MinecraftInstance*>(instance)) {
        running = mc->isRunning();
        if (auto pp = mc->getPackProfile()) {
            const QString v = pp->getComponentVersion("net.minecraft");
            if (!v.isEmpty())
                chips << v;
            static const QList<QPair<QString, QString>> loaders = { { "net.fabricmc.fabric-loader", "Fabric" }, { "org.quiltmc.quilt-loader", "Quilt" },
                                                                    { "net.neoforged", "NeoForge" }, { "net.minecraftforge", "Forge" } };
            for (const auto& l : loaders)
                if (!pp->getComponentVersion(l.first).isEmpty()) {
                    chips << l.second;
                    break;
                }
        }
    }
    const bool crashed = instance && (instance->hasCrashed() || instance->hasVersionBroken());
    const QString lastPlayed = instance && instance->lastLaunch() ? QDateTime::fromMSecsSinceEpoch(instance->lastLaunch()).date().toString("MMM d") : QStringLiteral("Not played");

    // status capsule on the art
    QFont cf = opt.font;
    cf.setFamily("Manrope");
    cf.setWeight(QFont::DemiBold);
    cf.setPointSizeF(8);
    painter->setFont(cf);
    QFontMetrics cfm(cf);
    const QString stText = running ? QStringLiteral("Running") : crashed ? QStringLiteral("Crashed") : QStringLiteral("Ready");
    const double sw2 = cfm.horizontalAdvance(stText) + 30;
    const QRectF sr(art.right() - 12 - sw2, art.top() + 12, sw2, 22);
    painter->setPen(QPen(QColor(255, 255, 255, 50), 1));
    painter->setBrush(QColor(0, 0, 0, 70));
    painter->drawRoundedRect(sr, 11, 11);
    painter->setPen(Qt::NoPen);
    painter->setBrush(running ? QColor(110, 220, 150) : crashed ? QColor(240, 120, 110) : QColor(255, 255, 255, 150));
    painter->drawEllipse(QPointF(sr.left() + 12, sr.center().y()), 3.5, 3.5);
    painter->setPen(QColor(255, 255, 255, 230));
    painter->drawText(QRectF(sr.left() + 20, sr.top(), sr.width() - 24, sr.height()), Qt::AlignLeft | Qt::AlignVCenter, stText);

    // name: serif, one line
    QFont f = opt.font;
    f.setFamily("Instrument Serif");
    f.setWeight(QFont::Normal);
    f.setPointSizeF(19);
    painter->setFont(f);
    painter->setPen(textColor);
    QFontMetrics fm(f);
    const double px = card.left() + 20;
    const double pw = card.width() - 40;
    const double ny = art.bottom() + 14 - 2 * t;
    painter->drawText(QRectF(px, ny, pw, 30), Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(index.data().toString(), Qt::ElideRight, int(pw)));

    // chips
    painter->setFont(cf);
    double cx = px;
    const double cy = ny + 36;
    QStringList all = chips;
    all << lastPlayed;
    for (const QString& c : all) {
        const double w = cfm.horizontalAdvance(c) + 20;
        if (cx + w > card.right() - 18)
            break;
        const QRectF cr(cx, cy, w, 22);
        painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 40 : 200), 1));
        painter->setBrush(QColor(255, 255, 255, darkApp ? int(16 + 14 * t) : int(110 + 40 * t)));
        painter->drawRoundedRect(cr, 11, 11);
        painter->setPen(textColor);
        painter->drawText(cr, Qt::AlignCenter, c);
        cx += w + 6;
    }

    // play cue: a circle with a triangle and a line, slides up as hover eases in
    if (t > 0.03) {
        const double py = card.bottom() - 16 - 32 + 10 * (1.0 - t);
        QColor ac = app.color(grp, QPalette::Highlight);
        ac.setAlpha(int(230 * t));
        painter->setPen(Qt::NoPen);
        painter->setBrush(ac);
        painter->drawEllipse(QRectF(px, py, 32, 32));
        QPainterPath tri;
        tri.moveTo(px + 12.5, py + 9.5);
        tri.lineTo(px + 12.5, py + 22.5);
        tri.lineTo(px + 23, py + 16);
        tri.closeSubpath();
        painter->setBrush(QColor(255, 255, 255, int(240 * t)));
        painter->drawPath(tri);
        QFont hf = cf;
        hf.setPointSizeF(8);
        hf.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
        painter->setFont(hf);
        QColor hc = textColor;
        hc.setAlpha(int(170 * t));
        painter->setPen(hc);
        painter->drawText(QRectF(px + 42, py, pw - 42, 32), Qt::AlignLeft | Qt::AlignVCenter, QStringLiteral("DOUBLE-CLICK TO PLAY"));
    }

    // rim: selected gets the accent ring
    QColor edge = selected ? app.color(grp, QPalette::Highlight) : QColor(255, 255, 255, darkApp ? int(46 + 70 * t) : 220);
    painter->setPen(QPen(edge, selected ? 1.8 : 1.0));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(shape);

    painter->restore();
}

QSize ListViewDelegate::sizeHint([[maybe_unused]] const QStyleOptionViewItem& option, [[maybe_unused]] const QModelIndex& index) const
{
    return QSize(252, 366);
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
