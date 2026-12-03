// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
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
 *  Derived from Prism Launcher (GPL-3.0), see UPSTREAM.md.
 */
#include "PageTransition.h"

#include <QAbstractAnimation>
#include <QGraphicsOpacityEffect>
#include <QLabel>
#include <QParallelAnimationGroup>
#include <QPointer>
#include <QPropertyAnimation>
#include <QScrollArea>
#include <QScrollBar>
#include <QStackedLayout>
#include <QStackedWidget>
#include <QVariantAnimation>
#include <QGuiApplication>
#include <QMenu>
#include <QWheelEvent>

#include "ui/themes/ElysiumMotion.h"
#include "ui/themes/ElysiumTokens.h"

namespace PageFx {

namespace {

// Crossfade between the outgoing grab (fading in place) and the incoming grab (fading in
// while it drifts up 12px). The real incoming page stays hidden under its grab until the
// group finishes, so layout-managed widgets never need position animation themselves.
void crossfade(QWidget* container, const QRect& geo, const QPixmap& oldGrab, const QPixmap& newGrab, QWidget* newPage, int ms)
{
    QLabel* oldL = nullptr;
    if (!oldGrab.isNull()) {
        oldL = new QLabel(container);
        oldL->setAttribute(Qt::WA_TransparentForMouseEvents);
        oldL->setPixmap(oldGrab);
        oldL->setGeometry(geo);
    }
    auto* newL = new QLabel(container);
    newL->setAttribute(Qt::WA_TransparentForMouseEvents);
    newL->setPixmap(newGrab);
    newL->setGeometry(geo.adjusted(0, 12, 0, 12));
    newPage->setVisible(false);
    newL->show();
    if (oldL)
        oldL->show();
    newL->raise();
    if (oldL)
        oldL->raise();

    auto* group = new QParallelAnimationGroup(container);
    if (oldL) {
        auto* eff = new QGraphicsOpacityEffect(oldL);
        oldL->setGraphicsEffect(eff);
        auto* a = new QPropertyAnimation(eff, "opacity");
        a->setDuration(ms);
        a->setStartValue(1.0);
        a->setEndValue(0.0);
        a->setEasingCurve(Motion::easeExit());
        group->addAnimation(a);
    }
    auto* eff = new QGraphicsOpacityEffect(newL);
    newL->setGraphicsEffect(eff);
    auto* fade = new QPropertyAnimation(eff, "opacity");
    fade->setDuration(ms);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(Motion::easeEnter());
    auto* drift = new QPropertyAnimation(newL, "geometry");
    drift->setDuration(ms);
    drift->setStartValue(geo.adjusted(0, 12, 0, 12));
    drift->setEndValue(geo);
    drift->setEasingCurve(Motion::easeEnter());
    group->addAnimation(fade);
    group->addAnimation(drift);

    QPointer<QWidget> page(newPage);
    QObject::connect(group, &QParallelAnimationGroup::finished, container, [oldL, newL, page]() {
        // The stack re-asserts visibility on its current page anyway, so a stale
        // animation finishing after a later switch can only flicker, not corrupt.
        if (page)
            page->setVisible(true);
        newL->deleteLater();
        if (oldL)
            oldL->deleteLater();
    });
    group->start(QAbstractAnimation::DeleteWhenStopped);
}

void animateSwitch(QWidget* container, const QRect& geo, QWidget* oldPage, QWidget* newPage, std::function<void()> commit, int ms)
{
    if (oldPage == newPage || ms <= 0 || !container || !container->isVisible()) {
        commit();
        return;
    }
    const QPixmap oldGrab = oldPage && oldPage->isVisible() ? oldPage->grab() : QPixmap();
    commit();
    newPage->resize(geo.size());
    const QPixmap newGrab = newPage->grab();
    if (newGrab.isNull()) {
        newPage->setVisible(true);
        return;
    }
    crossfade(container, geo, oldGrab, newGrab, newPage, ms);
}

}  // namespace

void animateStackSwitch(QStackedWidget* stack, QWidget* page)
{
    if (!stack || !page) {
        return;
    }
    QWidget* old = stack->currentWidget();
    QWidget* container = stack->parentWidget();
    animateSwitch(container, stack->geometry(), old, page, [stack, page]() { stack->setCurrentWidget(page); },
                  Motion::dur(Tokens::motionBase));
}

void animateStackSwitch(QStackedLayout* stack, int index)
{
    if (!stack || index < 0 || index >= stack->count()) {
        if (stack && index >= 0 && index < stack->count())
            stack->setCurrentIndex(index);
        return;
    }
    QWidget* old = stack->currentWidget();
    QWidget* page = stack->widget(index);
    QWidget* container = stack->parentWidget();
    animateSwitch(container, stack->geometry(), old, page, [stack, index]() { stack->setCurrentIndex(index); },
                  Motion::dur(Tokens::motionBase));
}

namespace {

// Wheel glide: each notch eases the scrollbar toward an accumulating target over
// motionFast. Rapid wheels extend the target instead of restarting from zero, so fast
// scrolling stays continuous. Per-pixel (touchpad) deltas pass through untouched.
class SmoothWheel : public QObject {
   public:
    explicit SmoothWheel(QScrollArea* area) : QObject(area), m_area(area)
    {
        area->viewport()->installEventFilter(this);
        auto* bar = area->verticalScrollBar();
        connect(bar, &QScrollBar::sliderPressed, this, [this]() {
            if (m_anim)
                m_anim->stop();
        });
    }

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (event->type() != QEvent::Wheel || !m_area)
            return false;
        auto* we = static_cast<QWheelEvent*>(event);
        if (!we->pixelDelta().isNull())
            return false;  // touchpad: already smooth
        const int deltaY = we->angleDelta().y();
        if (deltaY == 0)
            return false;  // horizontal wheel
        if (Motion::reduceMotion())
            return false;
        auto* bar = m_area->verticalScrollBar();
        if (bar->maximum() <= bar->minimum())
            return false;

        m_remainder += deltaY;
        const int notches = m_remainder / 120;
        m_remainder -= notches * 120;
        if (notches == 0)
            return true;

        const int from = bar->value();
        const int base = (m_anim && m_anim->state() == QAbstractAnimation::Running) ? m_target : from;
        const int target = qBound(bar->minimum(), base - notches * bar->singleStep() * 3, bar->maximum());
        if (target == from)
            return true;
        m_target = target;
        if (!m_anim) {
            m_anim = new QVariantAnimation(this);
            connect(m_anim, &QVariantAnimation::valueChanged, bar, [bar](const QVariant& v) { bar->setValue(v.toInt()); });
        }
        m_anim->stop();
        m_anim->setDuration(Tokens::motionFast);
        m_anim->setStartValue(from);
        m_anim->setEndValue(target);
        m_anim->setEasingCurve(Motion::easeStandard());
        m_anim->start();
        return true;
    }

   private:
    QPointer<QScrollArea> m_area;
    QPointer<QVariantAnimation> m_anim;
    int m_target = 0;
    int m_remainder = 0;
};

}  // namespace

void smoothWheelScroll(QScrollArea* area)
{
    if (area)
        new SmoothWheel(area);  // owned by the area
}

namespace {

// Menu fade: in through windowOpacity, out through a grab ghost. A QMenu's hide is not
// deferrable (the exec loop unwinds on it), so the menu hides as usual while a frameless
// window showing its last grab fades out where it stood. The ghost needs global window
// placement, so it is xcb-only; on Wayland the out-fade is simply skipped.
class MenuFader : public QObject {
   public:
    using QObject::QObject;

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        auto* menu = qobject_cast<QMenu*>(watched);
        if (!menu || !menu->isWindow() || Motion::reduceMotion())
            return false;
        if (event->type() == QEvent::Show) {
            auto* anim = new QPropertyAnimation(menu, "windowOpacity", menu);
            anim->setDuration(Tokens::motionFast);  // 120 in
            anim->setStartValue(0.0);
            anim->setEndValue(1.0);
            anim->setEasingCurve(Motion::easeEnter());
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        } else if (event->type() == QEvent::Hide && QGuiApplication::platformName() == QLatin1String("xcb")) {
            const QPixmap grab = menu->grab();
            if (grab.isNull())
                return false;
            auto* ghost = new QLabel(nullptr, Qt::Tool | Qt::FramelessWindowHint | Qt::BypassWindowManagerHint |
                                                  Qt::WindowDoesNotAcceptFocus);
            ghost->setAttribute(Qt::WA_TranslucentBackground);
            ghost->setAttribute(Qt::WA_TransparentForMouseEvents);
            ghost->setAttribute(Qt::WA_ShowWithoutActivating);
            ghost->setAttribute(Qt::WA_DeleteOnClose);
            ghost->setPixmap(grab);
            ghost->resize(grab.size() / grab.devicePixelRatio());
            ghost->move(menu->mapToGlobal(QPoint(0, 0)));
            auto* eff = new QGraphicsOpacityEffect(ghost);
            ghost->setGraphicsEffect(eff);
            auto* anim = new QPropertyAnimation(eff, "opacity", ghost);
            anim->setDuration(100);  // out, faster than in
            anim->setStartValue(1.0);
            anim->setEndValue(0.0);
            anim->setEasingCurve(Motion::easeExit());
            QObject::connect(anim, &QPropertyAnimation::finished, ghost, &QLabel::close);
            ghost->show();
            anim->start(QAbstractAnimation::DeleteWhenStopped);
        }
        return false;
    }
};

}  // namespace

void fadeMenus()
{
    if (qApp && !qApp->property("elysiumMenuFader").toBool()) {
        qApp->setProperty("elysiumMenuFader", true);
        qApp->installEventFilter(new MenuFader(qApp));
    }
}

}  // namespace PageFx
