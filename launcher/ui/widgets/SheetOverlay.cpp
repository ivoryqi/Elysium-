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
 */

#include <QFile>
#include <QVariantAnimation>
#include "SheetOverlay.h"
#include "PageTransition.h"
#include "ui/themes/ElysiumMotion.h"
#include "ui/themes/ElysiumTokens.h"
#include "BlurUtil.h"
#include <QApplication>

#include <QEvent>
#include <QEventLoop>
#include <QInputDialog>
#include <QStringList>
#include <algorithm>
#include <QKeyEvent>
#include <QPainter>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QLayout>
#include <QPointer>
#include <QTimer>
#include <QScrollBar>
#include <QTextEdit>
#include <QVBoxLayout>

namespace {
// A macOS alert stacks its buttons full width; a sheet with real content keeps them in a row. The
// rule: an alert is text plus at most two buttons, so anything carrying a form control stays a sheet.
void stackAlertButtons(QDialog* dialog)
{
    auto* box = dialog->findChild<QDialogButtonBox*>();
    if (!box)
        return;
    const auto buttons = box->buttons();
    if (buttons.isEmpty() || buttons.size() > 2)
        return;
    if (!dialog->findChildren<QLineEdit*>().isEmpty() || !dialog->findChildren<QComboBox*>().isEmpty() ||
        !dialog->findChildren<QAbstractItemView*>().isEmpty() || !dialog->findChildren<QTextEdit*>().isEmpty() ||
        !dialog->findChildren<QPlainTextEdit*>().isEmpty() || !dialog->findChildren<QAbstractSpinBox*>().isEmpty())
        return;

    auto* parent = box->parentWidget();
    if (!parent || !parent->layout())
        return;

    auto* stack = new QWidget(parent);
    stack->setObjectName("alertButtonStack");
    auto* column = new QVBoxLayout(stack);
    column->setContentsMargins(0, 0, 0, 0);
    column->setSpacing(8);
    for (auto* abstract : buttons) {
        auto* button = qobject_cast<QPushButton*>(abstract);
        if (!button)
            continue;
        button->setParent(stack);
        button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        button->setMinimumHeight(34);
        button->setMaximumHeight(34);
        // The default button is the primary one, and the light pill is how this theme marks it.
        if (button->isDefault() || box->buttonRole(button) == QDialogButtonBox::AcceptRole)
            button->setProperty("primary", true);
        column->addWidget(button);
    }
    parent->layout()->replaceWidget(box, stack);
    box->hide();
    // The old button row leaves pixels behind when the card is translucent and nothing repaints it.
    parent->update();
    dialog->update();
}
}  // namespace

SheetOverlay::SheetOverlay(QWidget* host) : QWidget(host), m_host(host)
{
    setObjectName("sheetOverlay");
    setGeometry(host->rect());
    setAttribute(Qt::WA_NoMousePropagation, false);
    host->installEventFilter(this);
    // The sheet is not visible yet, so this grab is the window's own content: blur it for the backdrop.
    if (!qApp->property("elysiumNoBlur").toBool())
        m_backdrop = ElysiumBlur::blurredSnapshot(host);
}

namespace {
/// Keeps a dialog's button row (Done / Cancel / OK) glued to the bottom edge of the sheet's visible area.
/// The sheet scrolls the whole dialog, so on a small window or a tall page the buttons used to sit below the fold.
class FooterPin : public QObject {
   public:
    FooterPin(QScrollArea* scroll, QWidget* dialog, QWidget* pin) : QObject(dialog), m_scroll(scroll), m_dialog(dialog), m_pin(pin)
    {
        connect(scroll->verticalScrollBar(), &QScrollBar::valueChanged, this, [this] { place(); });
        scroll->viewport()->installEventFilter(this);
        dialog->installEventFilter(this);
        QTimer::singleShot(0, this, [this] { place(); });
    }
    void place()
    {
        if (!m_pin || !m_dialog || !m_scroll)
            return;
        const QSize hint = m_pin->sizeHint().expandedTo(QSize(0, 34));
        const int w = qMax(hint.width(), 0);
        const int vh = m_scroll->viewport()->height();
        if (m_dialog->property("footerBar").toBool()) {
            // A footer surface across the card's width; the content stops above it.
            const int bh = hint.height() + 16;
            m_pin->setGeometry(1, m_scroll->verticalScrollBar()->value() + vh - bh - 1, m_dialog->width() - 2, bh);
            m_pin->raise();
            return;
        }
        const int y = m_scroll->verticalScrollBar()->value() + vh - hint.height();
        m_pin->setGeometry(m_dialog->width() - w - 14, y, w, hint.height());
        m_pin->raise();
    }

   protected:
    bool eventFilter(QObject* o, QEvent* e) override
    {
        if (e->type() == QEvent::Resize || e->type() == QEvent::LayoutRequest || e->type() == QEvent::Show)
            QTimer::singleShot(0, this, [this] { place(); });
        return QObject::eventFilter(o, e);
    }

   private:
    QPointer<QScrollArea> m_scroll;
    QPointer<QWidget> m_dialog;
    QPointer<QWidget> m_pin;
};
}  // namespace

void SheetOverlay::present(QDialog* dialog, QWidget* host)
{
    if (!dialog || !host)
        return;

    auto* overlay = new SheetOverlay(host);

    // the dialog becomes a child card, not a window of its own
    dialog->setParent(overlay);
    dialog->setWindowFlags(Qt::Widget);
    dialog->setModal(false);
    dialog->setObjectName("sheetBody");
    // a card in the window is not resized by dragging its corner
    dialog->setSizeGripEnabled(false);

    // the card keeps a real width: a sheet that shrinks to its size hint squeezes its own form
    // wide dialogs keep their own width: a card narrower than the dialog's size hint clips its form
    // A dialog that states a minimum size (the mod browser asks for 880x560) keeps it, otherwise the
    // card would squeeze its rail and list into a narrower box than the dialog was built for.
    const int cardWidth = qMin(host->width() - 64, std::max({ 560, dialog->sizeHint().width() + 2, dialog->minimumWidth() }));
    // Height follows the content when the content is short, so a small sheet does not sit in a
    // tall empty box, and is capped by the window so it never runs past the bottom edge.
    // A dialog whose content is a form reports a small size hint and a large minimum size hint; taking
    // both means the card is never shorter than the content it has to show, and the sheet scrolls
    // instead of clipping the last rows and the button row.
    const int contentHeight = std::max({ dialog->sizeHint().height(), dialog->minimumSizeHint().height(), dialog->minimumHeight() });
    int cardHeight = qBound(150, std::min(host->height() - 40, contentHeight + 8), 720);
    // A sheet may ask for more height than its own content reports. The settings sheet is one rhythm
    // across nine pages, and sizing it to the tallest page's hint left a 506px viewport that made
    // ordinary pages overflow by a row; it states the height it needs instead.
    const int minHeight = dialog->property("sheetMinHeight").toInt();
    if (minHeight > 0)
        cardHeight = qMax(cardHeight, qMin(minHeight, qMin(720, host->height() - 40)));
    dialog->setMinimumWidth(cardWidth);
    dialog->setMaximumWidth(cardWidth);

    // When the window is too short for the sheet, the sheet scrolls instead of squeezing its rows
    // on top of each other.
    auto* scroll = new QScrollArea(overlay);
    scroll->setObjectName("sheetScroll");
    scroll->setFocusPolicy(Qt::NoFocus);  // Tab moves between real controls; the sheet scrolls with the wheel
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->viewport()->setAutoFillBackground(false);
    const bool floatSheet = dialog->property("floatSheet").toBool();
    overlay->setProperty("floatSheet", floatSheet);
    overlay->setProperty("sheetDim", dialog->property("sheetDim"));
    overlay->setProperty("compactCard", dialog->property("compactCard"));
    scroll->setProperty("compactCard", dialog->property("compactCard"));
    if (floatSheet)
        scroll->setStyleSheet("QScrollArea#sheetScroll{background:transparent;border:none;}");
    PageFx::smoothWheelScroll(scroll);
    scroll->setMinimumWidth(cardWidth + 2);
    scroll->setMaximumWidth(cardWidth + 2);
    scroll->setMinimumHeight(cardHeight);
    scroll->setMaximumHeight(cardHeight);

    auto* layout = new QVBoxLayout(overlay);
    layout->setContentsMargins(32, 12, 32, 12);
    layout->addStretch(1);
    scroll->setWidget(dialog);
    layout->addWidget(scroll, 0, Qt::AlignHCenter);
    layout->addStretch(1);

    stackAlertButtons(dialog);

    // Pin the button row: take the dialog's button box out of its layout, reserve room for it at the bottom of the
    // dialog, and keep it at the bottom of the visible part of the sheet while the content scrolls underneath.
    if (auto* bb = dialog->findChild<QDialogButtonBox*>(); bb && dialog->layout() && !bb->property("alertStack").toBool()) {
        QWidget* pin = bb;
        if (bb->parentWidget() && bb->parentWidget() != dialog && bb->parentWidget()->parentWidget() != dialog)
            pin = bb->parentWidget();  // PageDialog wraps its buttons in a footer row
        if (pin->parentWidget() && pin->parentWidget()->layout()) {
            const int ph = qMax(pin->sizeHint().height(), 34);
            pin->parentWidget()->layout()->removeWidget(pin);
            pin->setParent(dialog);
            pin->setAutoFillBackground(!floatSheet);
            const bool footerBar = dialog->property("footerBar").toBool();
            if (footerBar) {
                pin->setObjectName("footerBar");
                pin->setAttribute(Qt::WA_StyledBackground, true);
                pin->setStyleSheet("#footerBar{background:rgba(255,255,255,0.045);border-top:1px solid rgba(255,255,255,0.09);"
                                   "border-bottom-left-radius:17px;border-bottom-right-radius:17px;}");
                if (pin->layout())
                    pin->layout()->setContentsMargins(16, 8, 16, 8);
            }
            pin->show();
            QMargins m = dialog->layout()->contentsMargins();
            dialog->layout()->setContentsMargins(m.left() + (footerBar ? 18 : 0), m.top() + (footerBar ? 14 : 0), m.right() + (footerBar ? 18 : 0),
                                                 m.bottom() + ph + (footerBar ? 24 : 6));
            new FooterPin(scroll, dialog, pin);
        }
    }

    overlay->m_dialog = dialog;
    dialog->installEventFilter(overlay);
    QObject::connect(dialog, &QDialog::finished, overlay, [overlay] { overlay->deleteLater(); });

    overlay->show();
    overlay->raise();
    dialog->show();

    if (Motion::reduceMotion()) {
        dialog->setFocus();
    } else {
        overlay->animatePresent(scroll);
    }

    // The sheet is modal by convention, but it lives inside the main window's focus chain,
    // so Tab would otherwise wander through the (covered) background widgets forever. Walk
    // the chain for the dialog's own focusable widgets and wrap it: Tab on the last one
    // returns to the first, and any widget whose natural next leaves the dialog is pinned
    // back to the first as well. Shift+Tab wraps through the same link.
    QWidget* first = nullptr;
    QWidget* last = nullptr;
    QWidget* w = dialog;
    while ((w = w->nextInFocusChain()) != dialog) {
        if (!dialog->isAncestorOf(w))
            continue;
        if (w->focusPolicy() == Qt::NoFocus || !w->isEnabled() || w->isHidden())
            continue;
        if (!first)
            first = w;
        if (last && w->nextInFocusChain() && !dialog->isAncestorOf(w->nextInFocusChain()))
            QWidget::setTabOrder(w, first);  // chain leak back into the background
        last = w;
    }
    if (first && last && first != last)
        QWidget::setTabOrder(last, first);

    // Tab containment: the sheet is modal by convention but lives in the main window's
    // focus chain, so Qt's own traversal leaks into the covered background. Intercept
    // Tab/Backtab application-wide while the sheet is up and walk the chain to the next
    // widget that belongs to the dialog, wrapping around inside it.
    qApp->installEventFilter(overlay);

    // DIAG: focus tracer
    if (qEnvironmentVariableIsSet("ELYSIUM_DEBUG_FOCUS")) {
        QObject::connect(qApp, &QApplication::focusChanged, overlay, [](QWidget*, QWidget* now) {
            QFile f("/tmp/focus.log");
            if (f.open(QIODevice::Append)) {
                f.write(now ? (QString::fromLatin1(now->metaObject()->className()) + "#" + now->objectName() + "\n").toUtf8()
                            : "(null)\n");
            }
        });
    }
}

int SheetOverlay::run(QDialog* dialog, QWidget* host)
{
    if (!dialog || !host)
        return QDialog::Rejected;

    QEventLoop loop;
    QObject::connect(dialog, &QDialog::finished, &loop, &QEventLoop::quit);
    present(dialog, host);
    loop.exec();
    return dialog->result();
}

QString SheetOverlay::inputText(QWidget* host, const QString& title, const QString& label, const QString& text, bool* ok)
{
    auto* dlg = new QInputDialog(host);
    dlg->setWindowTitle(title);
    dlg->setLabelText(label);
    dlg->setTextValue(text);

    QString value;
    bool accepted = false;
    QObject::connect(dlg, &QDialog::accepted, dlg, [&value, &accepted, dlg] {
        accepted = true;
        value = dlg->textValue();
    });

    QEventLoop loop;
    QObject::connect(dlg, &QDialog::finished, &loop, &QEventLoop::quit);
    present(dlg, host);
    loop.exec();

    if (ok)
        *ok = accepted;
    return accepted ? value : QString();
}

QString SheetOverlay::inputItem(QWidget* host, const QString& title, const QString& label, const QStringList& items, int current,
                                bool* ok)
{
    auto* dlg = new QInputDialog(host);
    dlg->setWindowTitle(title);
    dlg->setLabelText(label);
    dlg->setComboBoxEditable(true);
    dlg->setComboBoxItems(items);
    dlg->setTextValue(items.value(current));

    QString value;
    bool accepted = false;
    QObject::connect(dlg, &QDialog::accepted, dlg, [&value, &accepted, dlg] {
        accepted = true;
        value = dlg->textValue();
    });

    QEventLoop loop;
    QObject::connect(dlg, &QDialog::finished, &loop, &QEventLoop::quit);
    present(dlg, host);
    loop.exec();

    if (ok)
        *ok = accepted;
    return accepted ? value : QString();
}

void SheetOverlay::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    int dim = property("sheetDim").toInt();
    if (dim <= 0)
        dim = property("floatSheet").toBool() ? 240 : 96;
    if (!m_backdrop.isNull()) {
        p.drawPixmap(rect(), m_backdrop);
        p.fillRect(rect(), QColor(8, 8, 10, int(dim * m_anim)));
    } else {
        p.fillRect(rect(), QColor(0, 0, 0, int(130 * m_anim)));
    }
    // A soft shadow under the card: stacked rounded rects fading outward, offset down. It is drawn
    // under the live card widget too, so a sheet floats over the dim instead of sitting in it.
    if (auto* sheet = findChild<QScrollArea*>("sheetScroll"); sheet && property("compactCard").toBool()) {
        const QRectF cr = m_cardShot.isNull() ? QRectF(sheet->geometry()) : QRectF(m_cardRect);
        p.setRenderHint(QPainter::Antialiasing, true);
        p.setPen(Qt::NoPen);
        for (int i = 18; i >= 1; --i) {
            const qreal grow = i * 1.7;
            QRectF r = cr.adjusted(-grow, -grow, grow, grow).translated(0, 8 + i * 0.4);
            p.setBrush(QColor(0, 0, 0, int(5.5 * m_anim)));
            p.drawRoundedRect(r, 18 + grow, 18 + grow);
        }
    }
    if (!m_cardShot.isNull()) {
        // the grabbed card fades in and settles from just under full size (or out, on dismiss)
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.setOpacity(m_anim);
        const qreal base = m_dismissing ? 0.97 : 0.96;
        const qreal s = base + (1.0 - base) * m_anim;
        QRectF target = QRectF(m_cardRect);
        const qreal dw = target.width() * (1.0 - s) / 2.0;
        const qreal dh = target.height() * (1.0 - s) / 2.0;
        target.adjust(dw, dh, -dw, -dh);
        p.drawPixmap(target, m_cardShot, QRectF(m_cardShot.rect()));
        p.setOpacity(1.0);
    }
}

void SheetOverlay::animatePresent(QScrollArea* scroll)
{
    // One grab of the card, painted fading in and settling from 0.96 while the real widget
    // stays hidden. Nothing paints between show and hide because no event-loop turn passes.
    layout()->activate();
    m_cardRect = scroll->geometry();
    m_cardShot = scroll->grab();
    scroll->hide();
    m_anim = 0.0;
    auto* a = new QVariantAnimation(this);
    a->setDuration(Motion::dur(Tokens::motionBase));  // 200ms
    a->setEasingCurve(Motion::easeEnter());
    a->setStartValue(0.0);
    a->setEndValue(1.0);
    QPointer<QDialog> dialog = m_dialog;
    connect(a, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_anim = v.toDouble();
        update();
    });
    QPointer<QScrollArea> scrollGuard = scroll;
    connect(a, &QVariantAnimation::finished, this, [this, scrollGuard, dialog] {
        m_cardShot = QPixmap();
        if (scrollGuard)
            scrollGuard->show();
        if (dialog)
            dialog->setFocus();
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);
}

bool SheetOverlay::eventFilter(QObject* watched, QEvent* event)
{
    // Application-level pass: filters installed on qApp are called with the event's receiver,
    // not with qApp. The overlay itself is only installed on m_host, m_dialog and qApp, so any
    // other watched object means this call came through the application filter chain.
    if (watched != m_host && watched != m_dialog && event->type() == QEvent::KeyPress && m_dialog && m_dialog->isVisible()) {
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Tab || key->key() == Qt::Key_Backtab) {
            const bool fwd = key->key() == Qt::Key_Tab;
            QWidget* fw = QApplication::focusWidget();
            const auto reason = fwd ? Qt::TabFocusReason : Qt::BacktabFocusReason;
            if (fw && fw != m_dialog && !m_dialog->isAncestorOf(fw)) {
                m_dialog->setFocus(reason);  // focus escaped to the background; pull it back
                return true;
            }
            // The stops, read off Qt's own chain and restricted to the sheet, with the footer pair as a
            // fixed tail. Done is a dialog's default button and Qt keeps it out of that chain, so a
            // keyboard user could reach every setting and then not the button that keeps them; and the
            // pair has to come last, or the first thing Tab lands on is the footer rather than a setting.
            // One pair, named in one place, rather than a second focus engine.
            QList<QWidget*> stops;
            for (QWidget* w = m_dialog->nextInFocusChain(); w && w != m_dialog && stops.size() < 1000;
                 w = w->nextInFocusChain()) {
                if (!m_dialog->isAncestorOf(w))
                    continue;
                if (!w->isVisible() || !w->isEnabled() || !(w->focusPolicy() & Qt::TabFocus))
                    continue;
                const QString name = w->objectName();
                if (name == QLatin1String("sheetDone") || name == QLatin1String("sheetCancel"))
                    continue;
                stops << w;
            }
            auto* done = m_dialog->findChild<QPushButton*>("sheetDone");
            auto* cancel = m_dialog->findChild<QPushButton*>("sheetCancel");
            const bool atDone = done && fw == done;
            const bool atCancel = cancel && fw == cancel;
            if (stops.isEmpty()) {
                QWidget* fallback = fwd ? static_cast<QWidget*>(cancel) : static_cast<QWidget*>(done);
                if (fallback)
                    fallback->setFocus(reason);
                return true;
            }
            QWidget* target = nullptr;
            if (atDone)
                target = fwd ? stops.first() : cancel;
            else if (atCancel)
                target = fwd ? done : stops.last();
            else {
                const int at = stops.indexOf(fw);
                if (at < 0)
                    target = fwd ? stops.first() : done;
                else if (fwd)
                    target = at + 1 < stops.size() ? stops.at(at + 1) : (cancel ? static_cast<QWidget*>(cancel) : stops.first());
                else
                    target = at > 0 ? stops.at(at - 1) : (done ? static_cast<QWidget*>(done) : stops.last());
            }
            if (target)
                target->setFocus(reason);
            return true;
        }
    }
    if (watched == m_host && event->type() == QEvent::Resize) {
        setGeometry(m_host->rect());
        update();  // the snapshot is stretched to the new size
        return false;
    }
    if (watched == m_dialog) {
        if (event->type() == QEvent::KeyPress) {
            auto* key = static_cast<QKeyEvent*>(event);
            if (key->key() == Qt::Key_Escape) {
                dismiss();
                return true;
            }
        }
        if (event->type() == QEvent::Close) {
            dismiss();
            return false;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void SheetOverlay::dismiss()
{
    if (!m_dialog || m_dismissing)
        return;
    auto* dialog = m_dialog;
    m_dialog = nullptr;  // re-entrancy guard: reject() below emits finished
    auto* scroll = findChild<QScrollArea*>("sheetScroll");
    if (Motion::reduceMotion() || !scroll || !scroll->isVisible()) {
        dialog->reject();
        deleteLater();
        return;
    }
    m_dismissing = true;
    m_cardRect = scroll->geometry();
    m_cardShot = scroll->grab();
    scroll->hide();
    auto* a = new QVariantAnimation(this);
    a->setDuration(Motion::dur(140));  // exits are faster than entries
    a->setEasingCurve(Motion::easeExit());
    a->setStartValue(1.0);
    a->setEndValue(0.0);
    connect(a, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_anim = v.toDouble();
        update();
    });
    connect(a, &QVariantAnimation::finished, this, [this, dialog] {
        dialog->reject();
        deleteLater();
    });
    a->start(QAbstractAnimation::DeleteWhenStopped);
}
