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

    // ---- Elysium card v4: a large frosted tile. Big icon, name, chips, and a hover that lifts, blooms and sweeps ----
    const QPalette app = QApplication::palette();
    const auto grp = cg == QPalette::Disabled ? QPalette::Disabled : QPalette::Active;
    const bool darkApp = app.color(grp, QPalette::Window).lightness() < 128;
    const double ps = ElysiumTheme::panelScale();
    const QColor textColor = app.color(grp, QPalette::Text);
    QRectF card = QRectF(opt.rect).adjusted(8, 8, -8, -8);
    card.translate(0, -8.0 * t);
    const double rad = Tokens::radiusLg;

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

    // shadow grows with hover, so the tile reads as lifting off the glass
    painter->setPen(Qt::NoPen);
    for (int i = 14; i >= 1; --i) {
        const double sp = i * (1.0 + 0.7 * t);
        painter->setBrush(QColor(0, 0, 0, int((5 + 9 * t) / (1 + i * 0.28))));
        painter->drawRoundedRect(card.adjusted(-sp * 0.4, sp * 0.5, sp * 0.4, sp * 1.0 + 2 + 6 * t), rad + sp * 0.4, rad + sp * 0.4);
    }
    QPainterPath shape;
    shape.addRoundedRect(card, rad, rad);
    QLinearGradient slab(card.topLeft(), card.bottomLeft());
    slab.setColorAt(0, QColor(255, 255, 255, int(((darkApp ? 34 : 160) + 26 * t) * ps)));
    slab.setColorAt(1, QColor(255, 255, 255, int(((darkApp ? 14 : 90) + 16 * t) * ps)));
    painter->setBrush(slab);
    painter->drawPath(shape);

    painter->save();
    painter->setClipPath(shape);
    // bloom behind the icon, grows on hover
    const QRectF tileRect(card.left() + 18, card.top() + 18, 84, 84);
    QRadialGradient bloom(tileRect.center(), 120);
    QColor bc = tint; bc.setAlpha(int((darkApp ? 50 : 60) * ps + 80 * t));
    bloom.setColorAt(0, bc);
    bc.setAlpha(0);
    bloom.setColorAt(1, bc);
    painter->fillPath(shape, bloom);
    // sweep: a soft diagonal highlight that crosses the tile as hover eases in
    if (t > 0.01 && t < 0.99) {
        const double x = card.left() - 80 + (card.width() + 160) * t;
        QLinearGradient sw(QPointF(x - 60, card.top()), QPointF(x + 60, card.top() + 40));
        sw.setColorAt(0, QColor(255, 255, 255, 0));
        sw.setColorAt(0.5, QColor(255, 255, 255, darkApp ? 40 : 90));
        sw.setColorAt(1, QColor(255, 255, 255, 0));
        painter->fillRect(card, sw);
    }
    painter->restore();

    QColor edge = selected ? app.color(grp, QPalette::Highlight) : QColor(255, 255, 255, darkApp ? int(46 + 70 * t) : 220);
    painter->setPen(QPen(edge, selected ? 1.8 : 1.0));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(shape);
    painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 60 : 230), 1));
    painter->drawLine(QPointF(card.left() + rad, card.top() + 0.5), QPointF(card.right() - rad, card.top() + 0.5));

    // icon tile
    QLinearGradient tg(tileRect.topLeft(), tileRect.bottomRight());
    QColor t1 = tint; t1.setAlpha(int((darkApp ? 100 : 120) * ps + 40 * t));
    QColor t2 = tint.darker(darkApp ? 230 : 130); t2.setAlpha(int((darkApp ? 70 : 60) * ps));
    tg.setColorAt(0, t1);
    tg.setColorAt(1, t2);
    const double sc = 1.0 + 0.08 * t;
    const QRectF tr(tileRect.center().x() - tileRect.width() * sc / 2, tileRect.center().y() - tileRect.height() * sc / 2, tileRect.width() * sc, tileRect.height() * sc);
    painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 46 : 210), 1));
    painter->setBrush(tg);
    painter->drawRoundedRect(tr, Tokens::radiusMd, Tokens::radiusMd);
    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled))
        mode = QIcon::Disabled;
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;
    const double isz = 54 * sc;
    opt.icon.paint(painter, QRect(int(tr.center().x() - isz / 2), int(tr.center().y() - isz / 2 - 2 * t), int(isz), int(isz)), Qt::AlignCenter, mode, state);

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
    if (instance)
        chips << (instance->lastLaunch() ? QDateTime::fromMSecsSinceEpoch(instance->lastLaunch()).date().toString("MMM d") : QStringLiteral("Not played"));

    // name next to the tile, up to two lines
    const double tx = tileRect.right() + 18;
    const double tw = card.right() - 22 - tx;
    QFont f = opt.font;
    f.setFamily("Manrope");
    f.setWeight(QFont::ExtraBold);
    f.setPointSizeF(12);
    painter->setFont(f);
    painter->setPen(textColor);
    QFontMetrics fm(f);
    const QString name = index.data().toString();
    QString l1 = name, l2;
    if (fm.horizontalAdvance(name) > tw) {
        int cut = 0;
        while (cut < name.size() && fm.horizontalAdvance(name.left(cut + 1)) <= tw)
            cut++;
        const int sp = name.lastIndexOf(' ', cut);
        if (sp > 3)
            cut = sp;
        l1 = name.left(cut).trimmed();
        l2 = fm.elidedText(name.mid(cut).trimmed(), Qt::ElideRight, int(tw));
    }
    const double ny = tileRect.top() + (l2.isEmpty() ? 24 : 10) - 3 * t;
    painter->drawText(QRectF(tx, ny, tw, fm.height()), Qt::AlignLeft | Qt::AlignVCenter, l1);
    if (!l2.isEmpty())
        painter->drawText(QRectF(tx, ny + fm.height(), tw, fm.height()), Qt::AlignLeft | Qt::AlignVCenter, l2);

    // chips row along the bottom
    QFont cf = f;
    cf.setWeight(QFont::DemiBold);
    cf.setPointSizeF(8.5);
    painter->setFont(cf);
    QFontMetrics cfm(cf);
    double cx = card.left() + 18;
    const double cy = card.bottom() - 18 - 22;
    for (const QString& c : chips) {
        const double w = cfm.horizontalAdvance(c) + 20;
        if (cx + w > card.right() - 16)
            break;
        const QRectF cr(cx, cy, w, 22);
        painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 40 : 200), 1));
        painter->setBrush(QColor(255, 255, 255, darkApp ? int(18 + 14 * t) : int(110 + 40 * t)));
        painter->drawRoundedRect(cr, 11, 11);
        painter->setPen(textColor);
        painter->drawText(cr, Qt::AlignCenter, c);
        cx += w + 6;
    }

    // hover hint, fades in
    if (t > 0.05) {
        QFont hf = cf;
        hf.setPointSizeF(7.5);
        hf.setLetterSpacing(QFont::AbsoluteSpacing, 1.0);
        painter->setFont(hf);
        QColor hc = textColor;
        hc.setAlpha(int(150 * t));
        painter->setPen(hc);
        painter->drawText(QRectF(card.left() + 18, card.bottom() - 18 - 22 - 20, card.width() - 36, 14), Qt::AlignRight | Qt::AlignVCenter, QStringLiteral("DOUBLE-CLICK TO PLAY"));
    }

    // status dot
    QColor dot = running ? QColor(110, 220, 150) : QColor(255, 255, 255, 80);
    if (instance && (instance->hasCrashed() || instance->hasVersionBroken()))
        dot = QColor(240, 120, 110);
    painter->setPen(Qt::NoPen);
    painter->setBrush(dot);
    painter->drawEllipse(QPointF(card.right() - 16, card.top() + 18), 4, 4);

    painter->restore();
}

QSize ListViewDelegate::sizeHint([[maybe_unused]] const QStyleOptionViewItem& option, [[maybe_unused]] const QModelIndex& index) const
{
    return QSize(332, 176);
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
