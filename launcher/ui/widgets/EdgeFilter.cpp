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
#include "EdgeFilter.h"

#include <QAbstractButton>
#include <QEvent>
#include <QPainter>
#include <QPalette>
#include <QWidget>

namespace {

/// A transparent child that sits exactly over its parent and strokes the parent's rounded
/// edge after the parent has painted, so fill and edge always share one radius. It never
/// intercepts input.
class EdgeOverlay : public QWidget {
   public:
    explicit EdgeOverlay(QWidget* host) : QWidget(host)
    {
        setObjectName("elysiumEdgeOverlay");
        setAttribute(Qt::WA_TransparentForMouseEvents, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setAutoFillBackground(false);
        setGeometry(host->rect());
        show();
        raise();
    }

   protected:
    void paintEvent(QPaintEvent*) override
    {
        auto* host = parentWidget();
        const qreal radius = host->property("elysiumRadius").toDouble();
        QColor edge = host->property("elysiumEdge").value<QColor>();
        if (radius <= 0.0 || !edge.isValid())
            return;

        qreal strength = 1.0;
        if (auto* b = qobject_cast<QAbstractButton*>(host)) {
            if (b->isChecked())
                strength = 1.8;
            if (b->isDown())
                strength = 2.2;
        }
        if (host->hasFocus())
            strength = qMax(strength, 2.6);  // doubles as the visible focus ring
        if (host->underMouse())
            strength = qMax(strength, 1.3);
        edge.setAlpha(qMin(255, int(edge.alpha() * strength)));
        if (!host->isEnabled())
            edge.setAlpha(edge.alpha() / 2);
        if (edge.alpha() == 0)
            return;

        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(edge, 1));
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
    }
};

}  // namespace

EdgeFilter::EdgeFilter(QObject* parent) : QObject(parent) {}

void EdgeFilter::apply(QWidget* w, qreal radius, const QColor& edge)
{
    if (!w)
        return;
    w->setProperty("elysiumRadius", radius);
    w->setProperty("elysiumEdge", edge);
    static EdgeFilter* filter = new EdgeFilter(qApp);
    w->installEventFilter(filter);
    new EdgeOverlay(w);
}

bool EdgeFilter::eventFilter(QObject* obj, QEvent* ev)
{
    auto* w = qobject_cast<QWidget*>(obj);
    if (!w)
        return false;
    // Keep the overlay stacked over the host's rect and repaint it whenever the visual
    // state the stroke depends on could have changed.
    QWidget* overlay = w->findChild<QWidget*>("elysiumEdgeOverlay", Qt::FindDirectChildrenOnly);
    switch (ev->type()) {
        case QEvent::Resize:
            if (overlay)
                overlay->setGeometry(w->rect());
            break;
        case QEvent::HoverEnter:
        case QEvent::HoverLeave:
        case QEvent::FocusIn:
        case QEvent::FocusOut:
        case QEvent::EnabledChange:
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
            if (overlay) {
                overlay->raise();
                overlay->update();
            }
            break;
        default:
            break;
    }
    if (auto* b = qobject_cast<QAbstractButton*>(w); b && overlay && ev->type() == QEvent::Paint)
        overlay->update();  // checked state flips during the host's own repaint cycle
    return false;
}
