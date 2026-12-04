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
#include "SlideIndicator.h"
#include "InkQss.h"
#include <QGraphicsDropShadowEffect>

#include "ui/themes/ElysiumMotion.h"

#include <QAbstractButton>
#include <QChildEvent>
#include <QPropertyAnimation>
#include <QTimer>

SlideIndicator::SlideIndicator(QWidget* container, const char* buttonName, int durationMs)
    : QWidget(container), m_buttonName(QLatin1String(buttonName)), m_durationMs(durationMs)
{
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAttribute(Qt::WA_StyledBackground, true);
    container->installEventFilter(this);
    for (auto* b : container->findChildren<QAbstractButton*>(m_buttonName))
        connect(b, &QAbstractButton::toggled, this, [this](bool on) {
            if (on)  // defer: the exclusive group has not unchecked the old button yet
                QTimer::singleShot(0, this, [this] { snap(true); });
        });
    hide();
}

void SlideIndicator::attach(QWidget* container, const char* buttonName, const QString& indicatorName, int durationMs)
{
    if (!container)
        return;
    auto* ind = new SlideIndicator(container, buttonName, durationMs);
    ind->setObjectName(indicatorName);
    if (indicatorName == QLatin1String("segIndicator") && !uiIsDark(container)) {
        // On a light card the white thumb is the card colour: a soft shadow lifts it off the track.
        auto* sh = new QGraphicsDropShadowEffect(ind);
        sh->setBlurRadius(6);
        sh->setOffset(0, 1);
        sh->setColor(QColor(0, 0, 0, 60));
        ind->setGraphicsEffect(sh);
    }
    ind->lower();  // the pill paints behind the buttons; their own fill is transparent
    QTimer::singleShot(0, ind, [ind] { ind->snap(false); });  // settle once the layout has run
}

QAbstractButton* SlideIndicator::current() const
{
    for (auto* b : parentWidget()->findChildren<QAbstractButton*>(m_buttonName))
        if (b->isChecked() && b->isVisibleTo(parentWidget()))
            return b;
    return nullptr;
}

void SlideIndicator::snap(bool animate)
{
    // Buttons can appear after attach (the sidebar's sections are built by MainWindow),
    // so hooking is lazy: connect anything not seen yet on every snap.
    for (auto* b : parentWidget()->findChildren<QAbstractButton*>(m_buttonName)) {
        if (m_hooked.contains(b))
            continue;
        m_hooked.insert(b);
        connect(b, &QAbstractButton::toggled, this, [this](bool on) {
            if (on)  // defer: the exclusive group has not unchecked the old button yet
                QTimer::singleShot(0, this, [this] { snap(true); });
        });
    }
    auto* b = current();
    if (!b) {
        hide();
        return;
    }
    // the button can sit in a nested section body; map into container coordinates
    const QRect target = QRect(b->mapTo(parentWidget(), QPoint(0, 0)), b->size());
    show();
    if (m_anim)
        m_anim->stop();
    if (!animate || geometry().isEmpty() || Motion::reduceMotion()) {
        setGeometry(target);
        return;
    }
    if (!m_anim) {
        m_anim = new QPropertyAnimation(this, "geometry", this);
        m_anim->setEasingCurve(Motion::easeSpring());
    }
    m_anim->setDuration(Motion::dur(m_durationMs));
    m_anim->setStartValue(geometry());
    m_anim->setEndValue(target);
    m_anim->start();
}

bool SlideIndicator::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == parentWidget()) {
        switch (event->type()) {
            case QEvent::ChildAdded: {
                auto* ce = static_cast<QChildEvent*>(event);
                if (auto* b = qobject_cast<QAbstractButton*>(ce->child()); b && b->objectName() == m_buttonName)
                    connect(b, &QAbstractButton::toggled, this, [this](bool on) {
                        if (on)
                            QTimer::singleShot(0, this, [this] { snap(true); });
                        });
                QTimer::singleShot(0, this, [this] { snap(false); });
                break;
            }
            case QEvent::Resize:
            case QEvent::Show:
            case QEvent::LayoutRequest:
            case QEvent::ChildRemoved:
                QTimer::singleShot(0, this, [this] { snap(false); });  // track reflow without animating
                break;
            default:
                break;
        }
    }
    return QWidget::eventFilter(watched, event);
}
