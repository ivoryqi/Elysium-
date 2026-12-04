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
#include "ui/widgets/InkQss.h"
#include "EdgeFilter.h"

#include <QAbstractButton>
#include <QEvent>
#include <QFocusEvent>
#include <QPainter>
#include <QPalette>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QKeySequenceEdit>
#include <QLineEdit>
#include "ui/themes/ElysiumMotion.h"
#include "ui/themes/ElysiumTokens.h"

#include <QListView>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTabBar>
#include <QTabWidget>
#include <QTableView>
#include <QToolButton>
#include <QTextEdit>
#include <QTreeView>
#include <QVariantAnimation>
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

    // Animated hover/focus intensity (0..1). The edge lerps toward its hover/focus look
    // instead of snapping; Reduce Motion jumps straight to the target.
    void setHover(qreal target) { animateTo(m_hover, target); }
    void setFocus(qreal target) { animateTo(m_focus, target); }
    qreal hover() const { return m_hover; }
    qreal focus() const { return m_focus; }

   private:
    void animateTo(qreal& member, qreal target)
    {
        if (qFuzzyCompare(member, target))
            return;
        const int ms = Motion::dur(Tokens::motionFast);
        if (ms == 0) {
            member = target;
            update();
            return;
        }
        auto* a = new QVariantAnimation(this);
        a->setDuration(ms);
        a->setEasingCurve(Motion::easeStandard());
        a->setStartValue(member);
        a->setEndValue(target);
        connect(a, &QVariantAnimation::valueChanged, this, [&member, this](const QVariant& v) {
            member = v.toDouble();
            update();
        });
        a->start(QAbstractAnimation::DeleteWhenStopped);
    }

    qreal m_hover = 0.0;
    qreal m_focus = 0.0;

   public:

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
        strength *= 1.0 + 0.3 * m_hover;  // hover: the edge brightens gently
        if (m_focus > 0.0) {
            // focus ring fades in/out with m_focus (0..1)
            strength = qMax(strength, 1.0 + 1.6 * m_focus);
            if (host->objectName() == "primaryPill") {
                // a light ring is invisible on the white primary pill: blend to dark
                const auto mix = [](int a, int b, qreal f) { return a + int((b - a) * f); };
                edge = QColor(mix(edge.red(), 0, m_focus), mix(edge.green(), 0, m_focus), mix(edge.blue(), 0, m_focus),
                              mix(edge.alpha(), 150, m_focus));
            } else {
                edge.setAlpha(qMax(edge.alpha(), int(110 * m_focus)));
            }
        }
        edge.setAlpha(qMin(255, int(edge.alpha() * strength)));
        if (!host->isEnabled())
            edge.setAlpha(edge.alpha() / 2);
        if (edge.alpha() == 0)
            return;

        QRectF edgeRect = QRectF(rect());
        if (auto* tw = qobject_cast<QTabWidget*>(host)) {
            // A tab widget whose strip is hidden is not a tabbed pane any more (a settings page
            // that carries one tab): outlining it draws a frame around the whole page.
            if (tw->tabBar()->isHidden())
                return;
            // Only the pane gets the edge; the tab bar row stays open.
            if (auto* bar = tw->findChild<QTabBar*>())
                edgeRect.setTop(bar->geometry().bottom() - 1.0);
        }
        const bool dashed = host->property("elysiumDashed").toBool();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(QPen(edge, dashed ? 2 : 1, dashed ? Qt::DashLine : Qt::SolidLine));
        p.setBrush(Qt::NoBrush);
        // Clamp at paint time from the host's current height, not from the radius passed to apply():
        // these widgets resize with their sheet, and a radius captured once is wrong the moment one
        // does. On a pill this is what makes the edge - and the focus ring that shares it - follow
        // the pill's silhouette instead of drawing a rounded rectangle with small corners.
        const qreal edgeRadius = qMin(radius, edgeRect.height() / 2.0);
        p.drawRoundedRect(edgeRect.adjusted(0.5, 0.5, -0.5, -0.5), edgeRadius, edgeRadius);
    }
};

}  // namespace

EdgeFilter::EdgeFilter(QObject* parent) : QObject(parent) {}

EdgeFilter* EdgeFilter::autoFilter()
{
    static EdgeFilter* filter = new EdgeFilter(qApp);
    return filter;
}

void EdgeFilter::apply(QWidget* w, qreal radius, const QColor& edge)
{
    if (!w)
        return;
    w->setProperty("elysiumRadius", radius);
    w->setProperty("elysiumEdge", edge);
    w->installEventFilter(autoFilter());
    if (!w->findChild<QWidget*>("elysiumEdgeOverlay", Qt::FindDirectChildrenOnly))
        new EdgeOverlay(w);
    // The stroke follows the button's checked state, so repaint it when that state changes. It used
    // to be driven from the host's own paint event, and that closed a loop: the overlay is a
    // translucent child, so repainting it repaints the host behind it, whose paint repainted the
    // overlay again. That loop ran at the event loop's maximum rate - about 960 window repaints a
    // second with the launcher sitting still.
    if (auto* b = qobject_cast<QAbstractButton*>(w)) {
        QObject::connect(
            b, &QAbstractButton::toggled, b,
            [w] {
                if (auto* o = w->findChild<QWidget*>("elysiumEdgeOverlay", Qt::FindDirectChildrenOnly))
                    o->update();
            },
            Qt::UniqueConnection);
    }
}

namespace {

bool hasAncestorNamed(QWidget* w, const char* name)
{
    for (auto* p = w->parentWidget(); p; p = p->parentWidget())
        if (p->objectName() == QLatin1String(name))
            return true;
    return false;
}

bool isEdgeExempt(const QString& name)
{
    return name == "librarySearch" || name == "verSearch" || name == "bigField" || name == "commandQuery" || name == "commandList" || name == "verList";
}

/// Give the widget the rounded edge its stylesheet rule implies. Colours mirror the theme
/// tokens (ElysiumTheme.cpp subs()): fieldEdge, glassBorder, pillEdge, frostEdge.
void autoAttach(QWidget* w)
{
    if (w->property("elysiumRadius").isValid())
        return;  // hand-placed edge wins
    const QString name = w->objectName();
    const bool dark = uiIsDark(w);  // app palette: a widget inside a dialog can carry a transparent-black one
    const QColor field = dark ? QColor(255, 255, 255, 54) : QColor(0, 0, 0, 48);
    const QColor glass = dark ? QColor(255, 255, 255, 40) : QColor(255, 255, 255, 230);
    const QColor frost = dark ? QColor(255, 255, 255, 46) : QColor(255, 255, 255, 235);
    const QColor pill = dark ? QColor(255, 255, 255, 30) : QColor(0, 0, 0, 18);

    if (qobject_cast<QLineEdit*>(w)) {
        if (isEdgeExempt(name))
            return;
        if (qobject_cast<QComboBox*>(w->parentWidget()) || qobject_cast<QAbstractSpinBox*>(w->parentWidget()))
            return;  // the composite control carries the edge
        if (hasAncestorNamed(w, "pageCard")) {
            EdgeFilter::apply(w, 16, frost);
            return;
        }
        EdgeFilter::apply(w, 10, field);
        return;
    }
    if (qobject_cast<QComboBox*>(w) || qobject_cast<QAbstractSpinBox*>(w) || qobject_cast<QKeySequenceEdit*>(w)
        || qobject_cast<QPlainTextEdit*>(w) || qobject_cast<QTextEdit*>(w)) {
        EdgeFilter::apply(w, 10, field);
        return;
    }
    if (qobject_cast<QListView*>(w) || qobject_cast<QTreeView*>(w) || qobject_cast<QTableView*>(w)) {
        if (isEdgeExempt(name) || hasAncestorNamed(w, "pageCard"))
            return;  // pageCard lists are borderless
        if (name == "pageSidebar") {
            EdgeFilter::apply(w, 16, glass);
            return;
        }
        EdgeFilter::apply(w, 10, dark ? glass : QColor(0, 0, 0, 0));  // light: the QSS listEdge token already draws the hairline
        return;
    }
    if (name == "dropCard") {
        w->setProperty("elysiumDashed", true);
        EdgeFilter::apply(w, 22, field);
        return;
    }
    if (qobject_cast<QTabWidget*>(w)) {
        if (hasAncestorNamed(w, "pageCard"))
            return;
        EdgeFilter::apply(w, 16, glass);
        return;
    }
    if (qobject_cast<QToolButton*>(w) && hasAncestorNamed(w, "instanceToolBar")) {
        EdgeFilter::apply(w, 10, glass);
        return;
    }
    if (qobject_cast<QPushButton*>(w)) {
        if (name == "primaryPill") {
            EdgeFilter::apply(w, 14, dark ? QColor(255, 255, 255, 24) : QColor(0, 0, 0, 22));
            return;
        }
        if (name == "ghostPill") {
            EdgeFilter::apply(w, 17, dark ? QColor(255, 255, 255, 56) : QColor(0, 0, 0, 50));
            return;
        }
        // quiet actions, and any plain button in the instance window, get the pill edge wherever
        // they sit: the window has no pageCard ancestor, so the ancestor test alone missed it.
        // One treatment for a secondary action: an outlined pill. A plain unnamed push button gets it
        // anywhere (settings sheet, templates sheet, accounts toolbar), enabled or not, so a disabled
        // action reads as a dimmed pill and not as loose text. Flat buttons are links and stay bare.
        auto* pb = qobject_cast<QPushButton*>(w);
        if (name == "quietAction" || hasAncestorNamed(w, "pageCard") || hasAncestorNamed(w, "inspectorDetail") ||
            (name.isEmpty() && !pb->isFlat()))
            EdgeFilter::apply(w, 14, pill);
        return;
    }
}

}  // namespace

bool EdgeFilter::eventFilter(QObject* obj, QEvent* ev)
{
    if (ev->type() == QEvent::Polish) {
        if (auto* w = qobject_cast<QWidget*>(obj))
            autoAttach(w);
        return false;
    }
    auto* w = qobject_cast<QWidget*>(obj);
    if (!w || !w->property("elysiumRadius").isValid())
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
            if (auto* eo = static_cast<EdgeOverlay*>(overlay))
                eo->setHover(ev->type() == QEvent::HoverEnter ? 1.0 : 0.0);
            break;
        case QEvent::FocusIn:
        case QEvent::FocusOut: {
            if (auto* eo = static_cast<EdgeOverlay*>(overlay)) {
                eo->raise();
                // rings are keyboard-only: a mouse click focuses without the ring
                const bool kb = ev->type() == QEvent::FocusIn &&
                                (static_cast<QFocusEvent*>(ev)->reason() == Qt::TabFocusReason ||
                                 static_cast<QFocusEvent*>(ev)->reason() == Qt::BacktabFocusReason ||
                                 static_cast<QFocusEvent*>(ev)->reason() == Qt::ShortcutFocusReason);
                eo->setFocus(kb ? 1.0 : 0.0);
            }
            break;
        }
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
    return false;
}
