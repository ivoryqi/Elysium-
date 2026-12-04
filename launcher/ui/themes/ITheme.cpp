// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Tayou <git@tayou.org>
 *  Copyright (C) 2024 TheKodeToad <TheKodeToad@proton.me>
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
#include "ITheme.h"
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDir>
#include <QFocusEvent>
#include <QEvent>
#include <QFontMetrics>
#include <QLineEdit>
#include <QPainter>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QPushButton>
#include <QStyleFactory>
#include "Application.h"
#include "ElysiumMarkStyle.h"
#include "ui/widgets/PageTransition.h"
#include "HintOverrideProxyStyle.h"
#include "rainbow.h"

namespace {
// A stylesheet button's sizeHint can come out of a narrower font than the one painted,
// slicing the last glyph of longer labels. Floor each pill's width from its painted
// weight's metrics plus the QSS padding, so no pill label ever clips.
class PillFitFilter : public QObject {
   public:
    using QObject::QObject;

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() != QEvent::Polish)
            return false;
        auto* b = qobject_cast<QPushButton*>(watched);
        if (!b || b->text().isEmpty())
            return false;
        const QString name = b->objectName();
        QFont f = b->font();
        int pad = 0;
        if (name == QLatin1String("primaryPill")) {
            f.setWeight(QFont::DemiBold);
            pad = 2 * 22;
        } else if (name == QLatin1String("pillLaunch")) {
            f.setWeight(QFont::DemiBold);
            pad = 2 * 20;
        } else if (name == QLatin1String("ghostPill")) {
            pad = 2 * 18;
        } else {
            return false;
        }
        const int need = QFontMetrics(f).horizontalAdvance(b->text()) + pad + 12;
        if (b->minimumWidth() < need)
            b->setMinimumWidth(need);
        return false;
    }
};

// Focus rings are keyboard-only: a ring shows when focus arrived by Tab/Backtab or a
// shortcut, never after a mouse click. The filter tags each widget with a dynamic
// "kbFocus" property that QSS attribute selectors and painted rings (EdgeFilter,
// SwitchStyle) read; unpolish/polish re-evaluates the attribute selectors on change.
/// Inputs inherit border: none from the theme, and a stylesheet border suppresses Qt's own focus
/// rect, so a focused field looked exactly like an unfocused one. Rather than a rule per object
/// name, one overlay child draws the ring for every input class: the field keeps its shape and the
/// ring is the same hairline everywhere.
class InputFocusRing : public QWidget {
   public:
    explicit InputFocusRing(QWidget* target) : QWidget(target)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_NoSystemBackground, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setFocusPolicy(Qt::NoFocus);
        setObjectName("elysiumFocusRing");
        hide();
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const bool dark = QApplication::palette().color(QPalette::Window).lightnessF() < 0.5;
        // The sheet's primary pill is light whatever the window is doing, so it takes the rule's
        // light-mode colour: a white ring on a white pill is not a ring at all.
        const bool onLightPill = parentWidget() && parentWidget()->objectName() == QLatin1String("sheetDone");
        // One ring weight for the whole app: inputs, segmented buttons and switches all use it.
        p.setPen(QPen((dark && !onLightPill) ? QColor(255, 255, 255, 200) : QColor(0, 0, 0, 150), 1));
        p.setBrush(Qt::NoBrush);
        // Short fields are pills, taller ones are the big rounded fields.
        const qreal r = height() <= 34 ? (height() - 1.0) / 2.0 : 10.0;
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), r, r);
    }
};

class KbFocusFilter : public QObject {
   public:
    using QObject::QObject;

    /// The input classes that carry no focus indication of their own.
    static bool isInput(QObject* o)
    {
        // The sheet's footer pair carries no focus indication of its own either: with no ring, the only
        // keyboard feedback in the footer was which button is the light pill, and that is always Done.
        if (auto* b = qobject_cast<QPushButton*>(o))
            return b->objectName() == QLatin1String("sheetDone") || b->objectName() == QLatin1String("sheetCancel");
        return qobject_cast<QLineEdit*>(o) || qobject_cast<QAbstractSpinBox*>(o) || qobject_cast<QComboBox*>(o) ||
               qobject_cast<QPlainTextEdit*>(o) || qobject_cast<QTextEdit*>(o);
    }

    static void syncRing(QWidget* w, bool on)
    {
        if (!w || !isInput(w))
            return;
        auto* ring = w->findChild<QWidget*>("elysiumFocusRing", Qt::FindDirectChildrenOnly);
        if (!on) {
            if (ring)
                ring->hide();
            return;
        }
        if (!ring) {
            ring = new InputFocusRing(w);
            ring->setGeometry(w->rect());
        }
        ring->setGeometry(w->rect());
        ring->raise();
        ring->show();
    }

    // Anything but a pointer or window activation counts as keyboard. Vern drives the launcher with
    // arrows plus Enter, and Qt reports arrow moves inside a widget group as Tab or Other, so an
    // allow-list of Tab/Backtab/Shortcut would leave the ring off on the path he actually uses.
    static bool keyboardReason(Qt::FocusReason r)
    {
        return r != Qt::MouseFocusReason && r != Qt::PopupFocusReason && r != Qt::ActiveWindowFocusReason && r != Qt::NoFocusReason;
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        bool kb;
        if (event->type() == QEvent::FocusIn)
            kb = keyboardReason(static_cast<QFocusEvent*>(event)->reason());
        else if (event->type() == QEvent::FocusOut)
            kb = false;
        else if (event->type() == QEvent::Resize) {
            if (auto* rw = qobject_cast<QWidget*>(watched))
                if (auto* ring = rw->findChild<QWidget*>("elysiumFocusRing", Qt::FindDirectChildrenOnly))
                    ring->setGeometry(rw->rect());
            return false;
        } else
            return false;
        auto* w = qobject_cast<QWidget*>(watched);
        if (!w)
            return false;
        if (w->property("kbFocus").toBool() != kb) {
            w->setProperty("kbFocus", kb);
            w->style()->unpolish(w);
            w->style()->polish(w);
        }
        syncRing(w, kb);
        return false;
    }
};
}  // namespace

void ITheme::apply(bool)
{
    APPLICATION->setStyleSheet(QString());
    QApplication::setStyle(new ElysiumMarkStyle(new HintOverrideProxyStyle(QStyleFactory::create(qtTheme()))));
    PageFx::fadeMenus();
    PageFx::smoothScrollAll();
    if (!qApp->property("elysiumPillFit").toBool()) {
        qApp->setProperty("elysiumPillFit", true);
        qApp->installEventFilter(new PillFitFilter(qApp));
        qApp->installEventFilter(new KbFocusFilter(qApp));
    }
    QApplication::setPalette(colorScheme());
    APPLICATION->setStyleSheet(appStyleSheet());
    QDir::setSearchPaths("theme", searchPaths());
}

QPalette ITheme::fadeInactive(QPalette in, qreal bias, QColor color)
{
    auto blend = [&in, bias, color](QPalette::ColorRole role) {
        QColor from = in.color(QPalette::Active, role);
        QColor blended = Rainbow::mix(from, color, bias);
        in.setColor(QPalette::Disabled, role, blended);
    };
    blend(QPalette::Window);
    blend(QPalette::WindowText);
    blend(QPalette::Base);
    blend(QPalette::AlternateBase);
    blend(QPalette::ToolTipBase);
    blend(QPalette::ToolTipText);
    blend(QPalette::Text);
    blend(QPalette::Button);
    blend(QPalette::ButtonText);
    blend(QPalette::BrightText);
    blend(QPalette::Link);
    blend(QPalette::Highlight);
    blend(QPalette::HighlightedText);
    return in;
}

LogColors ITheme::defaultLogColors(const QPalette& palette)
{
    LogColors result;

    const QColor& bg = palette.color(QPalette::Base);
    const QColor& fg = palette.color(QPalette::Text);

    auto blend = [bg, fg](QColor color) {
        if (Rainbow::luma(fg) > Rainbow::luma(bg)) {
            // for dark color schemes, produce a fitting color first
            color = Rainbow::tint(fg, color, 0.5);
        }
        // adapt contrast
        return Rainbow::mix(fg, color, 1);
    };

    result.background[MessageLevel::Fatal] = Qt::black;

    result.foreground[MessageLevel::Launcher] = blend(QColor("purple"));
    result.foreground[MessageLevel::Debug] = blend(QColor("green"));
    result.foreground[MessageLevel::Warning] = blend(QColor("orange"));
    result.foreground[MessageLevel::Error] = blend(QColor("red"));
    result.foreground[MessageLevel::Fatal] = blend(QColor("red"));

    return result;
}
