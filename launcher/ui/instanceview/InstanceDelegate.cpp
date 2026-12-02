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

    // ---- Elysium card v2: a frosted slab with its own aurora, a floating icon, name and meta underneath ----
    const QPalette app = QApplication::palette();
    const auto grp = cg == QPalette::Disabled ? QPalette::Disabled : QPalette::Active;
    const bool darkApp = app.color(grp, QPalette::Window).lightness() < 128;
    const double ps = ElysiumTheme::panelScale();
    const QColor textColor = app.color(grp, QPalette::Text);
    QRectF card = QRectF(opt.rect).adjusted(9, 9, -9, -9);
    card.translate(0, lift);
    const double rad = Tokens::radiusLg;

    // tint from the icon, plus a second hue so each card has its own two-colour aurora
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
        tint = QColor::fromHsvF(h, qBound(0.35, avg.hsvSaturationF() * 1.1 + 0.1, 0.8), 0.9);
        tints.insert(key, tint);
    }
    const QColor tint2 = QColor::fromHsvF(std::fmod(tint.hsvHueF() + 0.12, 1.0), tint.hsvSaturationF() * 0.9, 0.85);

    // shadows: contact + ambient, both deepen on hover
    painter->setPen(Qt::NoPen);
    for (int i = 12; i >= 1; --i) {
        const double sp = i * (1.0 + 0.6 * t);
        painter->setBrush(QColor(0, 0, 0, int((6 + 8 * t) / (1 + i * 0.25))));
        painter->drawRoundedRect(card.adjusted(-sp * 0.5, sp * 0.6, sp * 0.5, sp * 1.1 + 2 + 5 * t), rad + sp * 0.5, rad + sp * 0.5);
    }
    QPainterPath shape;
    shape.addRoundedRect(card, rad, rad);
    // slab: dark-to-clear frost
    QLinearGradient slab(card.topLeft(), card.bottomRight());
    slab.setColorAt(0, QColor(255, 255, 255, int((darkApp ? 40 : 150) * ps)));
    slab.setColorAt(1, QColor(darkApp ? 12 : 255, darkApp ? 18 : 255, darkApp ? 26 : 255, int((darkApp ? 105 : 80) * ps)));
    painter->setBrush(slab);
    painter->drawPath(shape);
    painter->save();
    painter->setClipPath(shape);
    // aurora: two soft colour blooms
    QRadialGradient a1(card.topLeft() + QPointF(card.width() * 0.25, card.height() * 0.22), card.width() * 0.85);
    QColor c1 = tint; c1.setAlpha(int((darkApp ? 120 : 130) * ps + 45 * t));
    a1.setColorAt(0, c1);
    c1.setAlpha(0);
    a1.setColorAt(1, c1);
    painter->fillPath(shape, a1);
    QRadialGradient a2(card.bottomRight() - QPointF(card.width() * 0.1, card.height() * 0.05), card.width() * 0.7);
    QColor c2 = tint2; c2.setAlpha(int((darkApp ? 70 : 80) * ps + 35 * t));
    a2.setColorAt(0, c2);
    c2.setAlpha(0);
    a2.setColorAt(1, c2);
    painter->fillPath(shape, a2);
    // glass sheen across the top third
    QLinearGradient sheen(card.topLeft(), QPointF(card.left(), card.top() + card.height() * 0.45));
    sheen.setColorAt(0, QColor(255, 255, 255, darkApp ? 46 : 110));
    sheen.setColorAt(1, QColor(255, 255, 255, 0));
    painter->fillPath(shape, sheen);
    painter->restore();
    // edge: bright rim on top, tinted on hover or selection
    QColor edge = (hovered || selected) ? tint.lighter(150) : QColor(255, 255, 255, darkApp ? 52 : 210);
    if (hovered || selected)
        edge.setAlpha(selected ? 230 : 150);
    painter->setPen(QPen(edge, selected ? 1.8 : 1.0));
    painter->setBrush(Qt::NoBrush);
    painter->drawPath(shape);
    painter->setPen(QPen(QColor(255, 255, 255, darkApp ? 80 : 230), 1));
    painter->drawLine(QPointF(card.left() + rad, card.top() + 0.5), QPointF(card.right() - rad, card.top() + 0.5));

    // floating icon with a glow disc and a ground shadow
    QIcon::Mode mode = QIcon::Normal;
    if (!(opt.state & QStyle::State_Enabled))
        mode = QIcon::Disabled;
    QIcon::State state = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;
    const double isz = 76 * (1.0 + 0.08 * t);
    const QPointF ic(card.center().x(), card.top() + 62 - 5 * t);
    QRadialGradient disc(ic, 56);
    QColor dc = tint.lighter(130); dc.setAlpha(int(90 + 50 * t));
    disc.setColorAt(0, dc);
    dc.setAlpha(0);
    disc.setColorAt(1, dc);
    painter->setPen(Qt::NoPen);
    painter->setBrush(disc);
    painter->drawEllipse(ic, 56, 56);
    for (int i = 4; i >= 1; --i) {
        painter->setBrush(QColor(0, 0, 0, 20 + int(8 * t)));
        painter->drawEllipse(QPointF(ic.x(), card.top() + 108 + 3 * t), 26 + i * 4 + 4 * t, 3.5 + i * 1.3);
    }
    opt.icon.paint(painter, QRect(int(ic.x() - isz / 2), int(ic.y() - isz / 2), int(isz), int(isz)), Qt::AlignCenter, mode, state);

    // name
    QFont f = opt.font;
    f.setFamily("Manrope");
    f.setWeight(QFont::ExtraBold);
    f.setPointSizeF(10.5);
    painter->setFont(f);
    painter->setPen(textColor);
    QFontMetrics fm(f);
    const QRect nameRect(int(card.left() + 14), int(card.top() + 126), int(card.width() - 28), fm.height());
    painter->drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter, fm.elidedText(index.data().toString(), Qt::ElideRight, nameRect.width()));

    // meta: version and loader, small caps style
    auto instance = (BaseInstance*)index.data(InstanceList::InstancePointerRole).value<void*>();
    QString meta;
    bool running = false;
    if (auto* mc = dynamic_cast<MinecraftInstance*>(instance)) {
        running = mc->isRunning();
        if (auto pp = mc->getPackProfile()) {
            meta = pp->getComponentVersion("net.minecraft");
            static const QList<QPair<QString, QString>> loaders = { { "net.fabricmc.fabric-loader", "FABRIC" }, { "org.quiltmc.quilt-loader", "QUILT" },
                                                                    { "net.neoforged", "NEOFORGE" }, { "net.minecraftforge", "FORGE" } };
            for (const auto& l : loaders)
                if (!pp->getComponentVersion(l.first).isEmpty()) {
                    meta += "  \u00b7  " + l.second;
                    break;
                }
        }
    }
    QFont mf = f;
    mf.setWeight(QFont::DemiBold);
    mf.setPointSizeF(8);
    mf.setLetterSpacing(QFont::AbsoluteSpacing, 1.2);
    painter->setFont(mf);
    QColor muted = textColor;
    muted.setAlpha(150);
    painter->setPen(muted);
    painter->drawText(QRect(nameRect.left(), nameRect.bottom() + 2, nameRect.width(), 16), Qt::AlignLeft | Qt::AlignVCenter, meta.toUpper());

    // status dot (ready / running / needs attention)
    QColor dot = running ? QColor(110, 220, 150) : QColor(255, 255, 255, 90);
    if (instance && (instance->hasCrashed() || instance->hasVersionBroken()))
        dot = QColor(240, 120, 110);
    painter->setPen(Qt::NoPen);
    painter->setBrush(dot);
    painter->drawEllipse(QPointF(card.right() - 16, card.top() + 16), 3.5, 3.5);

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
