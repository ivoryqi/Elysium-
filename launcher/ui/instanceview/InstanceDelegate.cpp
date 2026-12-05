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
#include "ui/ActivityTracker.h"
#include <QVariantAnimation>
#include <QEasingCurve>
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

    // ---- Elysium card styles (ELYSIUM_CARD=1..7, or Ctrl+Alt+C to cycle). Simple, one idea each. ----
    const int style = cardStyle();
    const QPalette app = QApplication::palette();
    const auto grp = cg == QPalette::Disabled ? QPalette::Disabled : QPalette::Active;
    const bool dk = app.color(grp, QPalette::Window).lightness() < 128;
    const double ps = ElysiumTheme::panelScale();
    const QColor fg = app.color(grp, QPalette::Text);
    QColor muted = fg;
    muted.setAlpha(150);
    const QColor accent = app.color(grp, QPalette::Highlight);
    const QSize nom = cardCell() - QSize(16, 16);
    QRectF card(opt.rect.left() + 8, opt.rect.top() + 8, nom.width(), nom.height());
    const bool floatUp = style != 5 && style != 3;
    card.translate(0, floatUp ? -6.0 * t : 0.0);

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

    auto instance = (BaseInstance*)index.data(InstanceList::InstancePointerRole).value<void*>();
    QStringList bits;
    bool running = false;
    if (auto* mc = dynamic_cast<MinecraftInstance*>(instance)) {
        running = mc->isRunning();
        if (auto pp = mc->getPackProfile()) {
            const QString v = pp->getComponentVersion("net.minecraft");
            if (!v.isEmpty())
                bits << v;
            static const QList<QPair<QString, QString>> loaders = { { "net.fabricmc.fabric-loader", "Fabric" }, { "org.quiltmc.quilt-loader", "Quilt" },
                                                                    { "net.neoforged", "NeoForge" }, { "net.minecraftforge", "Forge" } };
            for (const auto& l : loaders)
                if (!pp->getComponentVersion(l.first).isEmpty()) {
                    bits << l.second;
                    break;
                }
        }
    }
    const bool crashed = instance && (instance->hasCrashed() || instance->hasVersionBroken());
    if (bits.isEmpty())
        bits << (instance && instance->lastLaunch() ? QStringLiteral("Played ") + QDateTime::fromMSecsSinceEpoch(instance->lastLaunch()).date().toString("MMM d") : QStringLiteral("Not played yet"));
    const QString meta = bits.join(QStringLiteral("  ·  "));
    const QString name = index.data().toString();
    QIcon::Mode mode = (opt.state & QStyle::State_Enabled) ? QIcon::Normal : QIcon::Disabled;
    QIcon::State istate = opt.state & QStyle::State_Open ? QIcon::On : QIcon::Off;
    const QColor dotColor = running ? QColor(110, 220, 150) : crashed ? QColor(240, 120, 110) : QColor(255, 255, 255, 90);

    auto font = [&](const char* fam, double pt, int w, double ls = 0) {
        QFont f = opt.font;
        f.setFamily(fam);
        f.setWeight(QFont::Weight(w));
        f.setPointSizeF(pt);
        if (ls != 0)
            f.setLetterSpacing(QFont::AbsoluteSpacing, ls);
        return f;
    };
    // Instance icons are user content: they keep their own artwork and colour on the frosted plate.
    auto drawIcon = [&](QPointF c, double size) {
        painter->drawPixmap(QRectF(c.x() - size / 2, c.y() - size / 2, size, size).toRect(), opt.icon.pixmap(QSize(int(size), int(size)) * 2, mode, istate));
    };
    auto text = [&](const QRectF& r, const QString& s, const QFont& f, const QColor& c, Qt::Alignment al) {
        painter->setFont(f);
        painter->setPen(c);
        painter->drawText(r, al | Qt::AlignVCenter, QFontMetrics(f).elidedText(s, Qt::ElideRight, int(r.width())));
    };
    auto glass = [&](const QRectF& r, double rad, double idle, double hover) {
        painter->setPen(Qt::NoPen);
        for (int i = 10; i >= 1; --i) {
            painter->setBrush(QColor(0, 0, 0, int((3 + 7 * t) / (1 + i * 0.3))));
            const double sp = i * (1 + 0.6 * t);
            painter->drawRoundedRect(r.adjusted(-sp * 0.3, sp * 0.4, sp * 0.3, sp * 0.8 + 2 + 4 * t), rad + sp * 0.3, rad + sp * 0.3);
        }
        const double a = (idle + (hover - idle) * t) * (dk ? 1.0 : 3.6) * ps;
        // Selection is a soft frost lift, not a coloured ring: brighter glass and a hairline highlight.
        const int lift = selected ? (dk ? 26 : 60) : 0;
        painter->setBrush(QColor(255, 255, 255, qBound(0, int(a) + lift, 255)));
        painter->setPen(selected ? QPen(QColor(255, 255, 255, dk ? 120 : 240), 1)
                                 : QPen(QColor(255, 255, 255, dk ? int(40 + 50 * t) : 210), 1));
        painter->drawRoundedRect(r, rad, rad);
    };
    auto tintTile = [&](const QRectF& r, double rad, int a1, int a2) {
        QLinearGradient g(r.topLeft(), r.bottomRight());
        QColor c1 = tint; c1.setAlpha(a1);
        QColor c2 = tint.darker(dk ? 260 : 140); c2.setAlpha(a2);
        g.setColorAt(0, c1);
        g.setColorAt(1, c2);
        painter->setPen(QPen(QColor(255, 255, 255, dk ? 46 : 200), 1));
        painter->setBrush(g);
        painter->drawRoundedRect(r, rad, rad);
    };
    auto ring = [&](const QRectF& r, double rad, double a) {
        if (!selected && a < 0.02)
            return;
        painter->setBrush(Qt::NoBrush);
        QColor c = accent;
        c.setAlpha(selected ? 255 : int(255 * a));
        painter->setPen(QPen(c, selected ? 2.0 : 1.5));
        painter->drawRoundedRect(r, rad, rad);
    };
    auto playDot = [&](QPointF c, double d, double a) {
        QColor ac = accent;
        ac.setAlpha(int(235 * a));
        painter->setPen(Qt::NoPen);
        painter->setBrush(ac);
        painter->drawEllipse(c, d / 2, d / 2);
        QPainterPath tri;
        tri.moveTo(c.x() - d * 0.12, c.y() - d * 0.24);
        tri.lineTo(c.x() - d * 0.12, c.y() + d * 0.24);
        tri.lineTo(c.x() + d * 0.26, c.y());
        tri.closeSubpath();
        painter->setBrush(QColor(255, 255, 255, int(245 * a)));
        painter->drawPath(tri);
    };
    // Elysium: the status dot becomes a plain progress ring while the instance is busy
    // (installing, updating, fetching libraries) and morphs back when it is done. No percent, no check.
    const QString instKey = instance ? instance->id() : QString();
    QWidget* hostView = const_cast<QWidget*>(option.widget);
    auto dot = [&](QPointF c) {
        struct Morph {
            double v = 0, spin = 0, target = 0;
            QVariantAnimation* a = nullptr;
            QVariantAnimation* spinner = nullptr;
        };
        static QHash<QString, Morph> morphs;
        static bool wired = false;
        const double prog = ActivityTracker::instance().progressFor(instKey);
        const double target = prog > -2.0 ? 1.0 : 0.0;
        Morph& m = morphs[instKey];
        const bool calm = qApp->property("elysiumReduceMotion").toBool();
        if (!wired && hostView) {
            wired = true;
            QObject::connect(&ActivityTracker::instance(), &ActivityTracker::changed, hostView, [hostView] { hostView->update(); });
        }
        if (m.target != target) {
            m.target = target;
            if (m.a)
                m.a->stop();
            if (calm || !hostView) {
                m.v = target;
            } else {
                if (!m.a) {
                    m.a = new QVariantAnimation(hostView);
                    m.a->setDuration(320);
                }
                const QString key = instKey;
                m.a->disconnect();
                m.a->setEasingCurve(target > m.v ? QEasingCurve::OutBack : QEasingCurve::OutCubic);
                m.a->setStartValue(m.v);
                m.a->setEndValue(target);
                QObject::connect(m.a, &QVariantAnimation::valueChanged, hostView, [key, hostView](const QVariant& v) {
                    morphs[key].v = v.toDouble();
                    hostView->update();
                });
                m.a->start();
            }
        }
        // indeterminate spin only while there is something to spin for
        if (target > 0.5 && prog < 0 && !calm && hostView) {
            if (!m.spinner) {
                m.spinner = new QVariantAnimation(hostView);
                m.spinner->setDuration(1100);
                m.spinner->setLoopCount(-1);
                m.spinner->setStartValue(0.0);
                m.spinner->setEndValue(360.0);
                const QString key = instKey;
                QObject::connect(m.spinner, &QVariantAnimation::valueChanged, hostView, [key, hostView](const QVariant& v) {
                    morphs[key].spin = v.toDouble();
                    hostView->update();
                });
            }
            if (m.spinner->state() != QAbstractAnimation::Running)
                m.spinner->start();
        } else if (m.spinner && m.spinner->state() == QAbstractAnimation::Running) {
            m.spinner->stop();
        }
        const double v = qBound(0.0, m.v, 1.0);
        painter->setPen(Qt::NoPen);
        painter->setBrush(dotColor);
        if (v < 0.999)
            painter->drawEllipse(c, 4 * (1 - v), 4 * (1 - v));
        if (v > 0.01) {
            const double r = 4 + 4.5 * v;
            QColor track = dotColor;
            track.setAlpha(int(70 * v));
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(track, 2.2));
            painter->drawEllipse(c, r, r);
            QColor arc = dotColor;
            arc.setAlpha(int(255 * v));
            painter->setPen(QPen(arc, 2.2, Qt::SolidLine, Qt::RoundCap));
            const QRectF box(c.x() - r, c.y() - r, 2 * r, 2 * r);
            const int span = prog >= 0 ? int(qMax(0.04, prog) * 360 * 16) : 100 * 16;
            const int start = prog >= 0 ? 90 * 16 : int(-m.spin * 16 + 90 * 16);
            painter->drawArc(box, start, -span);
        }
    };

    switch (style) {
        default:
        case 1: {  // Tile: no card until you hover. Icon, name, meta.
            const double rad = 26;
            glass(card, rad, 6, 24);
            drawIcon(QPointF(card.center().x(), card.top() + 78 - 4 * t), 84 * (1 + 0.08 * t));
            text(QRectF(card.left() + 12, card.top() + 128, card.width() - 24, 26), name, font("Manrope", 11.5, QFont::ExtraBold), fg, Qt::AlignHCenter);
            text(QRectF(card.left() + 12, card.top() + 154, card.width() - 24, 20), meta, font("Manrope", 8.5, QFont::Medium), muted, Qt::AlignHCenter);
            dot(QPointF(card.right() - 20, card.top() + 20));
            break;
        }
        case 2: {  // Poster: tall, tinted art on top, name and meta below.
            const double rad = 26;
            glass(card, rad, 24, 40);
            const QRectF art(card.left() + 6, card.top() + 6, card.width() - 12, 184);
            tintTile(art, rad - 6, int(120 * ps + 40 * t), int(70 * ps));
            drawIcon(art.center() + QPointF(0, -6 * t), 92 * (1 + 0.08 * t));
            text(QRectF(card.left() + 18, art.bottom() + 14, card.width() - 36, 28), name, font("Manrope", 12, QFont::ExtraBold), fg, Qt::AlignLeft);
            text(QRectF(card.left() + 18, art.bottom() + 42, card.width() - 36, 20), meta, font("Manrope", 8.5, QFont::Medium), muted, Qt::AlignLeft);
            dot(QPointF(art.right() - 16, art.top() + 16));
            break;
        }
        case 3: {  // Row: one wide line. Play button replaces the status dot on hover.
            const double rad = 22;
            glass(card, rad, 16, 34);
            const QRectF tile(card.left() + 10, card.top() + 10, card.height() - 20, card.height() - 20);
            tintTile(tile, 14, int(110 * ps), int(60 * ps));
            drawIcon(tile.center(), tile.width() * 0.62);
            text(QRectF(tile.right() + 16, card.top() + 12, card.width() - tile.width() - 90, 26), name, font("Manrope", 12, QFont::ExtraBold), fg, Qt::AlignLeft);
            text(QRectF(tile.right() + 16, card.top() + 38, card.width() - tile.width() - 90, 20), meta, font("Manrope", 8.5, QFont::Medium), muted, Qt::AlignLeft);
            if (t > 0.03)
                playDot(QPointF(card.right() - 36, card.center().y()), 32, t);
            else
                dot(QPointF(card.right() - 36, card.center().y()));
            break;
        }
        case 4: {  // Glass: icon top-left, name bottom-left, bloom from the icon on hover.
            const double rad = 26;
            glass(card, rad, 16, 30);
            painter->save();
            QPainterPath cp;
            cp.addRoundedRect(card, rad, rad);
            painter->setClipPath(cp);
            QRadialGradient bl(card.topLeft() + QPointF(56, 56), 150);
            QColor b = tint;
            b.setAlpha(int(30 + 90 * t));
            bl.setColorAt(0, b);
            b.setAlpha(0);
            bl.setColorAt(1, b);
            painter->fillRect(card, bl);
            painter->restore();
            drawIcon(card.topLeft() + QPointF(54, 54 - 3 * t), 60 * (1 + 0.1 * t));
            dot(QPointF(card.right() - 22, card.top() + 22));
            text(QRectF(card.left() + 22, card.bottom() - 62, card.width() - 44, 28), name, font("Manrope", 13, QFont::ExtraBold), fg, Qt::AlignLeft);
            text(QRectF(card.left() + 22, card.bottom() - 36, card.width() - 44, 20), meta, font("Manrope", 8.5, QFont::Medium), muted, Qt::AlignLeft);
            break;
        }
        case 5: {  // Icon only: a rounded app-icon tile with the name under it, like a launchpad.
            const QRectF tile(card.left() + 8, card.top() + 4, card.width() - 16, card.width() - 16);
            const double s = 1.0 + 0.06 * t;
            const QRectF ts(tile.center().x() - tile.width() * s / 2, tile.center().y() - tile.height() * s / 2, tile.width() * s, tile.height() * s);
            painter->setPen(Qt::NoPen);
            painter->setBrush(QColor(0, 0, 0, int(40 + 40 * t)));
            painter->drawRoundedRect(ts.adjusted(6, 10, -6, 12 + 4 * t), 30, 30);
            tintTile(ts, 30, int(130 * ps + 40 * t), int(80 * ps));
            drawIcon(ts.center(), ts.width() * 0.6);
            ring(ts.adjusted(-4, -4, 4, 4), 34, t);
            text(QRectF(card.left(), card.bottom() - 34, card.width(), 22), name, font("Manrope", 10.5, QFont::Bold), fg, Qt::AlignHCenter);
            if (running)
                dot(QPointF(ts.right() - 14, ts.top() + 14));
            break;
        }
        case 6: {  // Banner: wide, tint washes in from the left, serif name.
            const double rad = 28;
            glass(card, rad, 14, 26);
            painter->save();
            QPainterPath cp;
            cp.addRoundedRect(card, rad, rad);
            painter->setClipPath(cp);
            QLinearGradient w(card.topLeft(), card.topRight());
            // macOS tinting is quiet: a desaturated wash at low alpha, not a coloured slab.
            QColor c1 = tint;
            c1.setHsv(c1.hue(), int(c1.saturation() * 0.28), qMin(255, int(c1.value() * 1.06)));
            c1.setAlpha(int((dk ? 26 : 24) * ps + 14 * t));
            w.setColorAt(0, c1);
            c1.setAlpha(0);
            w.setColorAt(0.75, c1);
            painter->fillRect(card, w);
            if (!dk) {
                // Light theme: the wash stays on the left, but the name and meta line sit on a
                // quiet white bed so they never lose contrast to the tint.
                QLinearGradient scrim(QPointF(card.left() + card.width() * 0.26, 0), QPointF(card.left() + card.width() * 0.58, 0));
                scrim.setColorAt(0, QColor(255, 255, 255, 0));
                scrim.setColorAt(1, QColor(255, 255, 255, 205));
                painter->fillRect(card, scrim);
            }
            painter->restore();
            {  // icon tile: a rounded app-icon plate in the instance tint, with gloss, rim and a drop shadow
                const double sc = 1.0 + 0.06 * t;
                const double sz = 84 * sc;
                const QRectF tile(card.left() + 18 + (84 - sz) / 2, card.center().y() - sz / 2 - 2 * t, sz, sz);
                painter->setPen(Qt::NoPen);
                for (int i = 6; i >= 1; --i) {
                    painter->setBrush(QColor(0, 0, 0, int((8 + 10 * t) / (1 + i * 0.3))));
                    painter->drawRoundedRect(tile.adjusted(-i * 0.6, i * 1.1, i * 0.6, i * 1.4), 24 + i * 0.6, 24 + i * 0.6);
                }
                QLinearGradient tg(tile.topLeft(), tile.bottomRight());
                // A frosted plate, not a coloured app tile.
                QColor t1(255, 255, 255, dk ? 30 : 232);
                QColor t2(255, 255, 255, dk ? 16 : 176);
                tg.setColorAt(0, t1);
                tg.setColorAt(1, t2);
                painter->setBrush(tg);
                painter->drawRoundedRect(tile, 24, 24);
                painter->save();
                QPainterPath tp;
                tp.addRoundedRect(tile, 24, 24);
                painter->setClipPath(tp);
                QLinearGradient gl(tile.topLeft(), QPointF(tile.left(), tile.center().y()));
                gl.setColorAt(0, QColor(255, 255, 255, 80));
                gl.setColorAt(1, QColor(255, 255, 255, 0));
                painter->fillRect(tile, gl);
                painter->restore();
                painter->setBrush(Qt::NoBrush);
                painter->setPen(QPen(QColor(255, 255, 255, dk ? 90 : 220), 1.2));
                painter->drawRoundedRect(tile.adjusted(0.6, 0.6, -0.6, -0.6), 23.4, 23.4);
                // icon sits on a soft shadow so it reads on any tint
                const double isz = sz * 0.62;
                drawIcon(tile.center() + QPointF(0, -2 - 3 * t), isz);
            }
            text(QRectF(card.left() + 124, card.top() + 26, card.width() - 160, 34), name, font(qPrintable(ElysiumTheme::displayFont()), 22, QFont::Normal), fg, Qt::AlignLeft);
            text(QRectF(card.left() + 124, card.top() + 64, card.width() - 160, 22), meta, font("Manrope", 8.5, QFont::Medium), muted, Qt::AlignLeft);
            if (running || crashed)
                dot(QPointF(card.right() - 26, card.center().y()));
            break;
        }
        case 7: {  // Medallion: round disc, centered serif name. Ring grows on hover.
            const double rad = 30;
            if (t > 0.02)
                glass(card, rad, 0, 20);
            const QPointF c(card.center().x(), card.top() + 98 - 3 * t);
            const double d = 128 * (1 + 0.05 * t);
            QRadialGradient g(c - QPointF(0, d * 0.2), d * 0.7);
            QColor c1 = tint;
            c1.setAlpha(int(170 * ps + 40 * t));
            QColor c2 = tint.darker(dk ? 260 : 140);
            c2.setAlpha(int(90 * ps));
            g.setColorAt(0, c1);
            g.setColorAt(1, c2);
            painter->setPen(QPen(QColor(255, 255, 255, dk ? 60 : 210), 1));
            painter->setBrush(g);
            painter->drawEllipse(c, d / 2, d / 2);
            painter->setBrush(Qt::NoBrush);
            QColor rc = accent;
            rc.setAlpha(selected ? 255 : int(255 * t));
            painter->setPen(QPen(rc, 1.5));
            painter->drawEllipse(c, d / 2 + 7 + 3 * t, d / 2 + 7 + 3 * t);
            drawIcon(c, d * 0.56);
            text(QRectF(card.left() + 8, card.top() + 176, card.width() - 16, 32), name, font(qPrintable(ElysiumTheme::displayFont()), 17, QFont::Normal), fg, Qt::AlignHCenter);
            text(QRectF(card.left() + 8, card.top() + 206, card.width() - 16, 20), meta, font("Manrope", 8.5, QFont::Medium), muted, Qt::AlignHCenter);
            if (running)
                dot(QPointF(c.x() + d * 0.36, c.y() - d * 0.36));
            break;
        }
    }

    painter->restore();
}

static int s_cardStyle = 0;
int ListViewDelegate::cardStyle()
{
    if (s_cardStyle == 0) {
        bool ok = false;
        const int e = qEnvironmentVariable("ELYSIUM_CARD").toInt(&ok);
        s_cardStyle = ok && e >= 1 && e <= 7 ? e : 6;
    }
    return s_cardStyle;
}
void ListViewDelegate::setCardStyle(int s)
{
    s_cardStyle = ((s - 1) % 7 + 7) % 7 + 1;
}
QSize ListViewDelegate::cardCell()
{
    static const QSize sizes[] = { {}, { 224, 190 }, { 232, 300 }, { 396, 84 }, { 276, 168 }, { 152, 188 }, { 372, 124 }, { 204, 236 } };
    return sizes[cardStyle()] + QSize(16, 16);
}

QSize ListViewDelegate::sizeHint([[maybe_unused]] const QStyleOptionViewItem& option, [[maybe_unused]] const QModelIndex& index) const
{
    return cardCell();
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
