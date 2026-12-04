#include <QDebug>
#include <algorithm>
#include <QGroupBox>
#include <QMainWindow>
#include <QBoxLayout>
#include <QTimer>
/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "PageDialog.h"
#include "ui/themes/ElysiumMotion.h"
#include "ui/themes/ElysiumTokens.h"
#include "ui/widgets/EdgeFilter.h"
#include "ui/widgets/SlideIndicator.h"
#include "ui/widgets/Sidebar.h"
#include "ui/widgets/InkQss.h"

#include <QDialogButtonBox>
#include <QKeyEvent>
#include <QPushButton>
#include <QVariantAnimation>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QFormLayout>
#include <QLabel>
#include <QScrollArea>
#include "ui/widgets/PageTransition.h"
#include <QScrollBar>
#include <QStackedWidget>
#include <memory>
#include <QRegularExpression>
#include <QLineEdit>
#include <functional>
#include <QStackedLayout>
#include <QTabWidget>
#include <QTabBar>
#include <QButtonGroup>
#include "ui/pages/BasePage.h"

#include "Application.h"
#include "settings/SettingsObject.h"

#include "ui/widgets/PageContainer.h"

#include <QProxyStyle>
#include <QStyleOption>
#include <QPainter>
#include <QCheckBox>
#include <QWheelEvent>
#include <QAbstractSpinBox>
#include <QSlider>
#include <QApplication>
#include <QComboBox>
#include <QRadioButton>
#include <QButtonGroup>
#include <QMap>
#include <QGraphicsOpacityEffect>
#include <QPointer>
#include <QEvent>
namespace {
// In a long scrolling sheet a wheel turn over a pop-up, spin box or slider must scroll the sheet,
// not silently change a setting. Only a control that has focus takes the wheel.
class WheelGuard : public QObject {
  public:
    WheelGuard(QWidget* viewport, QObject* parent) : QObject(parent), m_viewport(viewport) {}
    bool eventFilter(QObject* o, QEvent* e) override
    {
        if (e->type() == QEvent::Wheel) {
            auto* w = qobject_cast<QWidget*>(o);
            if (w && !w->hasFocus()) {
                QApplication::sendEvent(m_viewport, e);
                return true;
            }
        }
        return false;
    }
    QWidget* m_viewport;
};
// A block cut by the fold reads as a stranded heading unless the sheet says there is more below.
// A short fade at the bottom of the viewport does that for every page at once, and it goes away at
// the end of the page where there is nothing left to reach.
class BottomFade : public QWidget {
  public:
    explicit BottomFade(QAbstractScrollArea* area) : QWidget(area->viewport()), m_area(area)
    {
        setAttribute(Qt::WA_TransparentForMouseEvents);
        setAttribute(Qt::WA_NoSystemBackground);
        setAttribute(Qt::WA_TranslucentBackground);
        m_area->viewport()->installEventFilter(this);
        connect(m_area->verticalScrollBar(), &QScrollBar::valueChanged, this, [this] { update(); });
        connect(m_area->verticalScrollBar(), &QScrollBar::rangeChanged, this, [this] { update(); });
        resize(m_area->viewport()->size());
        raise();
    }

  protected:
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        if (watched == m_area->viewport() && event->type() == QEvent::Resize) {
            resize(m_area->viewport()->size());
            raise();
        }
        return QWidget::eventFilter(watched, event);
    }

    void paintEvent(QPaintEvent*) override
    {
        auto* bar = m_area->verticalScrollBar();
        if (bar->value() >= bar->maximum())
            return;  // the end of the page: nothing below to reach
        const int h = qMin(24, height());
        QColor fade = palette().color(QPalette::Window);
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        QLinearGradient g(0, height() - h, 0, height());
        QColor clear = fade;
        clear.setAlpha(0);
        if (!uiIsDark()) fade = QColor(255, 255, 255, 200);
        else fade.setAlpha(150);
        g.setColorAt(0, clear);
        g.setColorAt(1, fade);
        p.fillRect(QRect(0, height() - h, width(), h), g);
    }

  private:
    QAbstractScrollArea* m_area = nullptr;
};

// The sheet's own scroll bar, thin and translucent, that rests faint and comes up while the sheet
// moves or the pointer is on it. It stays Qt's bar, so drag, wheel and keys all work.
class FadingBar : public QObject {
  public:
    explicit FadingBar(QScrollBar* bar) : QObject(bar), m_bar(bar)
    {
        m_fx = new QGraphicsOpacityEffect(bar);
        m_fx->setOpacity(kRest);
        bar->setGraphicsEffect(m_fx);
        bar->installEventFilter(this);
        m_anim.setDuration(240);
        m_anim.setEasingCurve(QEasingCurve::OutCubic);
        connect(&m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) { m_fx->setOpacity(v.toReal()); });
        m_hold.setSingleShot(true);
        m_hold.setInterval(900);
        connect(&m_hold, &QTimer::timeout, this, [this] {
            if (!m_bar->isSliderDown() && !m_bar->underMouse())
                to(kRest);
        });
        connect(bar, &QScrollBar::valueChanged, this, [this] { up(); });
    }

  protected:
    bool eventFilter(QObject*, QEvent* e) override
    {
        if (e->type() == QEvent::Enter)
            to(1.0);
        else if (e->type() == QEvent::Leave || e->type() == QEvent::MouseButtonRelease)
            m_hold.start();
        return false;
    }

  private:
    static constexpr qreal kRest = 0.22;
    void up()
    {
        to(1.0);
        m_hold.start();
    }
    void to(qreal v)
    {
        m_anim.stop();
        m_anim.setStartValue(m_fx->opacity());
        m_anim.setEndValue(v);
        m_anim.start();
    }
    QScrollBar* m_bar;
    QGraphicsOpacityEffect* m_fx;
    QVariantAnimation m_anim;
    QTimer m_hold;
};

// Runs a callback when the user takes the scroll over (wheel, bar drag, key).
class TakeOver : public QObject {
  public:
    TakeOver(QObject* parent, std::function<void()> f) : QObject(parent), m_f(std::move(f)) {}
    bool eventFilter(QObject*, QEvent* e) override
    {
        if (e->type() == QEvent::Wheel || e->type() == QEvent::KeyPress)
            m_f();
        return false;
    }
    std::function<void()> m_f;
};

// Calls back when a widget is resized or relaid out.
class OnLayout : public QObject {
  public:
    OnLayout(QObject* parent, std::function<void()> f) : QObject(parent), m_f(std::move(f)) {}
    bool eventFilter(QObject*, QEvent* e) override
    {
        if (e->type() == QEvent::Resize || e->type() == QEvent::LayoutRequest)
            m_f();
        return false;
    }
    std::function<void()> m_f;
};

// A caption lifted out of a group box outlives the box unless it follows the box's visibility. A
// page hides a box when its feature is unsupported (the global data packs box on a vanilla
// instance), and the label would otherwise sit over nothing.
class CaptionSync : public QObject {
  public:
    CaptionSync(QLabel* cap, QGroupBox* box) : QObject(cap), m_cap(cap), m_box(box) {}
    void sync()
    {
        if (!m_cap || !m_box)
            return;
        const auto* lay = m_box->layout();
        const bool filled = lay && lay->count() > 0;
        m_cap->setVisible(m_box->isVisible() && filled);
        // A disabled panel (Proxy under TYPE None) has to read as one: the caption is a sibling of the
        // box, so the box's disabled palette never reaches it.
        const bool on = m_box->isEnabled();
        setInkStyle(m_cap, on ? "color:rgba(255,255,255,0.58);font-size:11px;font-weight:600;letter-spacing:1px;"
                                  "background:transparent;padding:0;"
                                : "color:rgba(255,255,255,0.45);font-size:11px;font-weight:600;letter-spacing:1px;"
                                  "background:transparent;padding:0;");
    }
    bool eventFilter(QObject*, QEvent* e) override
    {
        if (e->type() == QEvent::Show || e->type() == QEvent::Hide || e->type() == QEvent::EnabledChange)
            QTimer::singleShot(0, this, [this] { sync(); });
        return false;
    }

  private:
    QPointer<QLabel> m_cap;
    QPointer<QGroupBox> m_box;
};
// Draws a check box as a small switch: translucent track, light knob.
class SwitchStyle : public QProxyStyle {
  public:
    SwitchStyle() : QProxyStyle("fusion") {}
    int pixelMetric(PixelMetric m, const QStyleOption* o, const QWidget* w) const override
    {
        // 6px wider and taller than the track: the band is where the keyboard ring lives, so the ring
        // sits outside the control instead of over its own rim. The track keeps its 40x24 and nothing
        // moves, because the row's height comes from its two lines of text.
        if (m == PM_IndicatorWidth) return 46;
        if (m == PM_IndicatorHeight) return 30;
        if (m == PM_CheckBoxLabelSpacing) return 12;
        return QProxyStyle::pixelMetric(m, o, w);
    }
    void drawPrimitive(PrimitiveElement e, const QStyleOption* o, QPainter* p, const QWidget* w) const override
    {
        if (e != PE_IndicatorCheckBox) return QProxyStyle::drawPrimitive(e, o, p, w);
        const bool on = o->state & State_On;
        // knob travel 0..1, animated on toggled; absent property = settled state
        qreal pos = on ? 1.0 : 0.0;
        if (w) {
            const QVariant v = w->property("elysiumSwitchPos");
            if (v.isValid())
                pos = v.toDouble();
        }
        const auto mixc = [pos](const QColor& a, const QColor& b) {
            return QColor(a.red() + int((b.red() - a.red()) * pos), a.green() + int((b.green() - a.green()) * pos),
                          a.blue() + int((b.blue() - a.blue()) * pos), a.alpha() + int((b.alpha() - a.alpha()) * pos));
        };
        QRectF r = QRectF(o->rect).adjusted(4, 4, -4, -4);
        const bool ring = (o->state & State_HasFocus) && (!w || w->property("kbFocus").toBool());
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        // The keyboard ring is a filled pill under the track, not a stroked rectangle: the track is a
        // capsule, and a stroke around it with a corner radius that did not follow the height squared
        // the ring off at the ends. Drawing the capsule first and the track over it leaves an even ring
        // that follows the track's own silhouette, whatever height the sheet gives it.
        if (ring) {
            // A 1px stroked capsule 1px outside the track, not a filled one: the track is translucent
            // (46 alpha when off), so a filled ring shows straight through it and the switch reads as a
            // solid light pill. A stroke only ever covers the rim.
            const QRectF ringRect = QRectF(o->rect).adjusted(0.75, 0.75, -0.75, -0.75);
            p->setBrush(Qt::NoBrush);
            p->setPen(QPen(QColor(255, 255, 255, 205), 1.5));
            p->drawRoundedRect(ringRect, ringRect.height() / 2.0, ringRect.height() / 2.0);
        }
        p->setPen(Qt::NoPen);
        // macOS keeps the knob white in both states and lets the track carry the state, so the knob
        // reads as one object that moved. A knob that turns dark reads as a hole in a bright pill.
        // With a white knob the on track has to be a mid grey, or the knob vanishes into it.
        const bool darkUi = uiIsDark();
        p->setBrush(mixc(darkUi ? QColor(255, 255, 255, 46) : QColor(0, 0, 0, 38), QColor(126, 128, 134, 240)));
        p->drawRoundedRect(r, r.height() / 2, r.height() / 2);
        const qreal d = r.height() - 4;
        const qreal x = r.left() + 2 + (r.width() - d - 4) * pos;
        if (!darkUi) {
            // a white knob on a white card needs its own soft edge
            p->setBrush(QColor(0, 0, 0, 30));
            p->drawEllipse(QRectF(x - 0.5, r.top() + 2, d + 1, d + 1.5));
        }
        p->setBrush(QColor(255, 255, 255));
        p->drawEllipse(QRectF(x, r.top() + 2, d, d));
        p->restore();
    }
};
}

PageDialog::PageDialog(BasePageProvider* pageProvider, QString defaultId, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(pageProvider->dialogTitle());
    // The sheet is one rhythm across nine pages, so its height cannot be whatever the tallest page's
    // hint happens to be: at 608 the viewport was 506 and ordinary pages (General, Services, Java)
    // overflowed by a row. 680 is an ordinary settings window on any screen this ships on, and it
    // buys about 70px of viewport instead of shaving nine pages' worth of row heights.
    setProperty("sheetMinHeight", 680);
    m_container = new PageContainer(pageProvider, std::move(defaultId), this);

    auto* mainLayout = new QVBoxLayout(this);

    auto* focusStealer = new QPushButton(this);
    mainLayout->addWidget(focusStealer);
    focusStealer->setDefault(true);
    focusStealer->hide();

    mainLayout->addWidget(m_container);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    setLayout(mainLayout);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    m_buttons = buttons;
    // The sheet closes with Done, the way a macOS sheet does.
    buttons->button(QDialogButtonBox::Ok)->setText(tr("Done"));
    buttons->button(QDialogButtonBox::Ok)->setDefault(true);
    // The footer pair is wired by hand. Done never turns up in the sheet's tab chain (a dialog's
    // default button is skipped there) while Cancel does, so a keyboard user could reach every setting
    // and then not reach the button that keeps them. These two names also give both buttons the same
    // overlay focus ring the text fields use.
    buttons->button(QDialogButtonBox::Ok)->setObjectName("sheetDone");
    buttons->button(QDialogButtonBox::Cancel)->setObjectName("sheetCancel");
    // The button is polished (and sized) before it has its name, so the auto edge rules cannot see it:
    // give Cancel its hairline by hand, the same ring weight the other pills carry.
    EdgeFilter::apply(buttons->button(QDialogButtonBox::Cancel), 15,
                      palette().color(QPalette::Window).lightnessF() < 0.5 ? QColor(255, 255, 255, 56) : QColor(0, 0, 0, 50));
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    // A dialog's buttons are auto-default, so the one that takes focus is drawn as the default and
    // Cancel turned into the sheet's light pill the moment Tab reached it - focus looked like a
    // promotion to the primary action. Done stays the default; Cancel never adopts it.
    buttons->button(QDialogButtonBox::Cancel)->setAutoDefault(false);
    buttons->button(QDialogButtonBox::Cancel)->setDefault(false);
    // Done is the light pill by property, not by :default. Qt hands "default" to whichever auto-default
    // button holds focus (any push button on a page), so the pill went dark the moment focus landed on
    // one. The property does not move with focus.
    buttons->button(QDialogButtonBox::Ok)->setProperty("primary", true);
    buttons->setContentsMargins(0, 0, 14, 6);  // the page column keeps 14 on the right; the footer shares that edge
    buttons->setCenterButtons(false);
    // The footer sits at the trailing edge of the sheet, the way a macOS sheet puts its buttons.
    auto* footer = new QWidget(this);
    auto* footerLayout = new QHBoxLayout(footer);
    footerLayout->setContentsMargins(0, 0, 0, 0);
    footerLayout->addStretch(1);
    footerLayout->addWidget(buttons);
    m_container->addButtons(footer);

    connect(buttons->button(QDialogButtonBox::Ok), &QPushButton::clicked, this, &PageDialog::accept);
    connect(buttons->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &PageDialog::reject);

    restoreGeometry(QByteArray::fromBase64(APPLICATION->settings()->get("PagedGeometry").toString().toUtf8()));

}

void PageDialog::keyPressEvent(QKeyEvent* event)
{
    // Enter acts on the button that has focus, not always on the default one. Qt only routes Enter to a
    // focused button when that button is auto-default, and Cancel is deliberately not auto-default (a
    // focused auto-default button is drawn as the sheet's light pill, which read as a promotion to the
    // primary action). Without this, tabbing to Cancel and pressing Enter saved the sheet instead of
    // cancelling it, which is the one thing a Cancel button must never do.
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && m_buttons) {
        auto* focused = qobject_cast<QPushButton*>(QApplication::focusWidget());
        if (focused && m_buttons->buttons().contains(focused)) {
            focused->click();
            event->accept();
            return;
        }
    }
    QDialog::keyPressEvent(event);
}

void PageDialog::accept()
{
    if (handleClose())
        QDialog::accept();
}

void PageDialog::closeEvent(QCloseEvent* event)
{
    if (handleClose())
        QDialog::closeEvent(event);
}

bool PageDialog::handleClose()
{
    qDebug() << "Paged dialog close requested";
    if (!m_container->prepareToClose())
        return false;

    qDebug() << "Paged dialog close approved";
    APPLICATION->settings()->set("PagedGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    qDebug() << "Paged dialog geometry saved";

    emit applied();
    return true;
}

void PageDialog::useOneScroll()
{
    auto* grid = qobject_cast<QGridLayout*>(m_container->layout());
    if (!grid)
        return;
    m_container->hidePageList();
    // A settings sheet covers the window: the page behind it is dimmed hard so its headings do not
    // ghost through behind the sheet's own title.
    setProperty("sheetDim", 150);
    setProperty("footerBar", true);
    // The grid gave the content row and the button row the same stretch, so the sheet carried about
    // 60px of dead space under the footer and the content viewport stopped short. The content takes
    // the slack; the footer keeps its natural height at the bottom edge.
    grid->setRowStretch(1, 1);
    grid->setRowStretch(2, 0);
    grid->setRowStretch(3, 0);
    grid->setContentsMargins(0, 0, 0, 0);
    if (auto* title = m_container->findChild<QLabel*>("pageHeader")) {
        title->setObjectName("sheetTitle");
        title->setText(tr("Settings"));
        title->setContentsMargins(22, 0, 0, 0);  // the title sits on the sidebar headers' text edge
        title->style()->unpolish(title);
        title->style()->polish(title);
    }
    // The old stacked area stays empty and hidden.
    if (auto* item = grid->itemAtPosition(1, 1)) {
        if (auto* stack = qobject_cast<QStackedLayout*>(item->layout())) {
            if (stack->count() > 0 && stack->widget(0))
                stack->widget(0)->hide();
        }
        grid->removeItem(item);
    }

    auto* wrap = new QWidget(m_container);
    auto* wl = new QHBoxLayout(wrap);
    wl->setContentsMargins(0, 0, 0, 10);  // the sidebar and the column stop short of the footer bar
    wl->setSpacing(18);

    // One page at a time. Each rail item owns a scroll area that holds only its own page, so the
    // content pane never shows the next section under the current one, and a rail click swaps the
    // page instead of scrolling a shared column to an anchor.
    auto* pages = new QStackedWidget(wrap);
    auto makeScroll = [wrap](QWidget* content) {
        auto* sc = new QScrollArea(wrap);
        sc->setFrameShape(QFrame::NoFrame);
        sc->setWidgetResizable(true);
        sc->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        // Overlay bar: the area's own bar is switched off (it would reserve a gutter beside the cards)
        // and a mirror bar floats over the right edge, so cards and the footer share one edge.
        sc->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        auto* real = sc->verticalScrollBar();
        auto* ov = new QScrollBar(Qt::Vertical, sc);
        auto sync = [real, ov, sc] {
            ov->setRange(real->minimum(), real->maximum());
            ov->setPageStep(real->pageStep());
            ov->setSingleStep(real->singleStep());
            ov->setValue(real->value());
            ov->setVisible(real->maximum() > real->minimum());
            ov->setGeometry(sc->width() - 10, 0, 8, sc->height());
            ov->raise();
        };
        QObject::connect(real, &QScrollBar::rangeChanged, ov, sync);
        QObject::connect(real, &QScrollBar::valueChanged, ov, [ov](int v) { ov->setValue(v); });
        QObject::connect(ov, &QScrollBar::valueChanged, real, &QScrollBar::setValue);
        QTimer::singleShot(0, ov, sync);
        class ResizeSync : public QObject {
           public:
            std::function<void()> f;
            using QObject::QObject;
            bool eventFilter(QObject*, QEvent* e) override { if (e->type() == QEvent::Resize || e->type() == QEvent::Show) f(); return false; }
        };
        auto* rs = new ResizeSync(ov);
        rs->f = sync;
        sc->installEventFilter(rs);
        new FadingBar(ov);
        setInkStyle(ov,
            "QScrollBar:vertical{background:transparent;width:8px;margin:8px 0 8px 0;border:none;}"
            "QScrollBar::handle:vertical{background:rgba(255,255,255,0.34);border-radius:3px;min-height:40px;margin:0 1px 0 1px;}"
            "QScrollBar::handle:vertical:hover{background:rgba(255,255,255,0.5);}"
            "QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical{height:0;background:none;border:none;}"
            "QScrollBar::add-page:vertical,QScrollBar::sub-page:vertical{background:transparent;}");
        // ClickFocus, not the QAbstractScrollArea default: a scroll area is a tab stop by default, and
        // tabbing onto it stopped the keyboard on a control that shows no ring and does nothing until a
        // key is pressed.
        sc->setFocusPolicy(Qt::NoFocus);
        sc->setStyleSheet("QScrollArea{background:transparent;border:none;} QScrollArea > QWidget > QWidget{background:transparent;}");
        sc->viewport()->setAutoFillBackground(false);
        new BottomFade(sc);
        PageFx::smoothWheelScroll(sc);
        sc->setWidget(content);
        return sc;
    };

    auto* index = new QVBoxLayout();
    index->setSpacing(2);
    index->setContentsMargins(0, 0, 0, 0);
    auto* group = new QButtonGroup(wrap);
    group->setExclusive(true);
    QString curGroup;
    QVBoxLayout* groupLayout = nullptr;

    QList<QWidget*> sections;
    QList<QPushButton*> buttons;
    QList<QWidget*> columns;
    QHash<BasePage*, QWidget*> byPage;
    for (BasePage* page : m_container->getPages()) {
        auto* w = dynamic_cast<QWidget*>(page);
        if (!w || !page->shouldDisplay())
            continue;
        auto* column = new QWidget();
        column->setAttribute(Qt::WA_TranslucentBackground);
        auto* cl = new QVBoxLayout(column);
        cl->setContentsMargins(0, 0, 14, 0);
        cl->setSpacing(10);
        auto* head = new QLabel(page->displayName(), column);
        QFont f = head->font();
        f.setPointSize(f.pointSize() + 4);
        f.setWeight(QFont::DemiBold);
        head->setFont(f);
        cl->addSpacing(8);
        cl->addWidget(head);
        w->setParent(column);
        // Nothing behind the panels may paint: no auto-fill palettes, and an embedded QMainWindow
        // page (Accounts) must not paint the window gradient the theme gives top-level windows.
        w->setAutoFillBackground(false);
        for (auto* c : w->findChildren<QWidget*>())
            if (c->autoFillBackground())
                c->setAutoFillBackground(false);
        if (qobject_cast<QMainWindow*>(w))
            w->setStyleSheet(QStringLiteral("QMainWindow{background:transparent;}"));
        // A page that scrolls inside itself must not: the whole sheet scrolls once. Give each inner
        // scroll area the full height of what it holds.
        for (auto* sa : w->findChildren<QScrollArea*>()) {
            if (!sa->widget())
                continue;
            // A scroll area on a tab that is not current has no meaningful hint yet; leave it
            // scrolling on its own rather than capping it at a height read off a hidden widget.
            if (sa->isHidden() || sa->widget()->isHidden())
                continue;
            sa->setWidgetResizable(true);
            sa->setFrameShape(QFrame::NoFrame);
            sa->viewport()->setAutoFillBackground(false);
            sa->setStyleSheet("QScrollArea{background:transparent;border:none;} QScrollArea > QWidget > QWidget{background:transparent;}");
            sa->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            sa->setProperty("elysiumFlattened", true);
        }
        // A tab widget with a single tab is only an extra frame: drop the strip and the pane border.
        for (auto* tw : w->findChildren<QTabWidget*>()) {
            int visibleTabs = 0;
            for (int ti = 0; ti < tw->count(); ++ti)
                if (tw->isTabVisible(ti))
                    ++visibleTabs;
            if (visibleTabs <= 1 && tw->count() > 1)
                tw->tabBar()->hide();  // the other tabs are hidden: a one-tab strip is only a frame
            if (tw->count() > 1 && !tw->tabBar()->isHidden())
                tw->setStyleSheet("QTabWidget::pane{border:none;background:transparent;top:0px;}");
            if (tw->count() == 1 || tw->tabBar()->isHidden()) {
                tw->setAttribute(Qt::WA_StyledBackground, false);
                tw->tabBar()->hide();
                tw->setDocumentMode(true);
                tw->setStyleSheet("QTabWidget::pane{border:none;background:transparent;top:0px;margin:0;padding:0;} QTabBar{height:0px;max-height:0px;border:none;}");
                tw->tabBar()->setFixedHeight(0);
                if (auto* cw = tw->currentWidget(); cw && cw->layout())
                    cw->layout()->setContentsMargins(0, 0, 0, 0);
            }
        }
        // A panel nested inside another becomes its own top-level panel right after it.
        for (auto* gb : w->findChildren<QGroupBox*>()) {
            QGroupBox* outer = nullptr;
            QWidget* p = gb->parentWidget();
            for (; p && p != w; p = p->parentWidget())
                if ((outer = qobject_cast<QGroupBox*>(p)))
                    break;
            if (!outer)
                continue;
            auto* outerParent = outer->parentWidget();
            auto* box = outerParent ? qobject_cast<QBoxLayout*>(outerParent->layout()) : nullptr;
            if (!box)
                continue;  // stays nested; the borderless sub-section style below covers it
            box->insertWidget(box->indexOf(outer) + 1, gb);
        }
        // Group boxes become soft grouped panels: hairline, generous radius, caption above.
        for (auto* gb : w->findChildren<QGroupBox*>()) {
            // The caption becomes a label above the panel instead of the group box's own title. Qt
            // draws a QGroupBox's QSS border in pieces around the title gap, which left a 1px step
            // where the top-left arc met the top edge; with no title the border is one clean path.
            const QString title = gb->title();
            auto* parentLayout = gb->parentWidget() ? qobject_cast<QBoxLayout*>(gb->parentWidget()->layout()) : nullptr;
            const bool moved = !title.isEmpty() && parentLayout && parentLayout->indexOf(gb) >= 0;
            if (moved) {
                // the group box titles carry mnemonics ("Game &Window"); a plain label shows the mark
                auto* cap = new QLabel(QString(title).remove('&').toUpper(), gb->parentWidget());
                cap->setObjectName("groupCaption");
                setInkStyle(cap, "color:rgba(255,255,255,0.58);font-size:11px;font-weight:600;letter-spacing:1px;"
                                   "background:transparent;padding:0;");
                parentLayout->insertWidget(parentLayout->indexOf(gb), cap);
                gb->setTitle(QString());
                // the caption shows only while its panel does
                auto* sync = new CaptionSync(cap, gb);
                gb->installEventFilter(sync);
                sync->sync();
                // The hairline is one path from EdgeFilter rather than a stylesheet border: Qt joins a
                // QSS border's arcs to its straight runs with a 1px step at each corner.
                // Same fill as the settingsPanel cards (panelBg). setInkStyle flips white ink to black on a
                // light surface, which turned this fill into a grey tint; the spaced rgba() form is
                // left alone by that flip, so light gets the white card fill the other panels have.
                const bool dark = uiIsDark(gb);
                setInkStyle(gb, QString("QGroupBox{background:%1;border:none;"
                                        "border-radius:14px;margin-top:0;padding:12px 14px 10px 14px;}"
                                        "QGroupBox:disabled{background:%2;}")
                                    .arg(dark ? "rgba(255,255,255,0.055)" : "rgba(255, 255, 255, 0.62)",
                                         dark ? "rgba(255,255,255,0.024)" : "rgba(255, 255, 255, 0.35)"));
                EdgeFilter::apply(gb, 14, uiIsDark(gb) ? QColor(255, 255, 255, 23) : QColor(0, 0, 0, 26));
            } else {
                // no box layout to hold a caption: keep the group box's own title, title gap and all
                setInkStyle(gb, QString("QGroupBox{background:%1;border:1px solid rgba(255,255,255,0.09);"
                                  "border-radius:14px;margin-top:26px;padding:12px 14px 10px 14px;}").arg(uiIsDark(gb) ? "rgba(255,255,255,0.055)" : "rgba(255, 255, 255, 0.62)") +
                                  "QGroupBox::title{subcontrol-origin:margin;subcontrol-position:top left;left:0px;top:0px;"
                                  "padding:0;color:rgba(255,255,255,0.58);font-size:11px;font-weight:600;letter-spacing:1px;}");
            }
        }
        // A group box inside another panel is a sub-section: caption stays, the second frame goes.
        for (auto* gb : w->findChildren<QGroupBox*>()) {
            bool nested = false;
            for (QWidget* p = gb->parentWidget(); p && p != w; p = p->parentWidget())
                if (qobject_cast<QGroupBox*>(p)) {
                    nested = true;
                    break;
                }
            if (nested)
                setInkStyle(gb, "QGroupBox{background:transparent;border:none;margin-top:26px;padding:0;}"
                                  "QGroupBox::title{subcontrol-origin:margin;subcontrol-position:top left;left:0px;top:0px;"
                                  "padding:0;color:rgba(255,255,255,0.58);font-size:11px;font-weight:600;letter-spacing:1px;}");
        }
        {
            static SwitchStyle* sws = new SwitchStyle;
            for (auto* cb : w->findChildren<QCheckBox*>()) {
                cb->setStyle(sws);
                QObject::connect(cb, &QCheckBox::toggled, cb, [cb](bool on) {
                    auto* cb2 = cb;
                    const QVariant cur = cb2->property("elysiumSwitchPos");
                    const qreal from = cur.isValid() ? cur.toDouble() : (on ? 0.0 : 1.0);
                    auto* a = new QVariantAnimation(cb2);
                    a->setDuration(Motion::dur(Tokens::motionKnob));
                    a->setEasingCurve(Motion::easeSpring());
                    a->setStartValue(from);
                    a->setEndValue(on ? 1.0 : 0.0);
                    QObject::connect(a, &QVariantAnimation::valueChanged, cb2, [cb2](const QVariant& v) {
                        cb2->setProperty("elysiumSwitchPos", v.toDouble());
                        cb2->update();
                    });
                    a->start(QAbstractAnimation::DeleteWhenStopped);
                });
            }
        }
        {
            // A list of radio buttons becomes one pop-up menu that drives the same buttons.
            QMap<QObject*, QList<QRadioButton*>> groups;
            for (auto* rb : w->findChildren<QRadioButton*>())
                groups[rb->group() ? static_cast<QObject*>(rb->group()) : static_cast<QObject*>(rb->parentWidget())].append(rb);
            for (auto it = groups.begin(); it != groups.end(); ++it) {
                const auto rbs = it.value();
                QWidget* par = rbs[0]->parentWidget();
                if (rbs.size() < 2 || !par || !par->layout())
                    continue;
                if (it.key()->objectName() == QStringLiteral("sortingModeGroup")) {
                    // The mockup draws instance sorting as a segmented control, not a pop-up.
                    auto* seg = new QWidget(par);
                    seg->setObjectName("segmented");
                    auto* sl = new QHBoxLayout(seg);
                    sl->setContentsMargins(0, 0, 0, 0);
                    sl->setSpacing(2);
                    auto* segGroup = new QButtonGroup(seg);
                    segGroup->setExclusive(true);
                    for (int i = 0; i < rbs.size(); ++i) {
                        auto* b = new QPushButton(rbs[i]->text().remove('&'), seg);
                        b->setObjectName("segBtn");
                        b->setAutoDefault(false);
                EdgeFilter::apply(b, 6, QColor(255, 255, 255, 0));
                        b->setCheckable(true);
                        b->setChecked(rbs[i]->isChecked());
                        b->setCursor(Qt::PointingHandCursor);
                        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
                        segGroup->addButton(b, i);
                        sl->addWidget(b);
                        QObject::connect(b, &QPushButton::clicked, seg, [rbs, i] { rbs[i]->setChecked(true); });
                        QObject::connect(rbs[i], &QRadioButton::toggled, b, [b](bool on) { if (on) b->setChecked(true); });
                    }
                    SlideIndicator::attach(seg, "segBtn", "segIndicator", Tokens::motionBase);
                    if (!par->layout()->replaceWidget(rbs[0], seg)) {
                        delete seg;
                        continue;
                    }
                    for (auto* rb : rbs)
                        rb->hide();
                    continue;
                }
                auto* combo = new QComboBox(par);
                int cur = 0;
                for (int i = 0; i < rbs.size(); ++i) {
                    combo->addItem(rbs[i]->text().remove('&'));
                    if (rbs[i]->isChecked())
                        cur = i;
                }
                combo->setCurrentIndex(cur);
                if (!par->layout()->replaceWidget(rbs[0], combo)) {
                    delete combo;
                    continue;
                }
                for (int i = 0; i < rbs.size(); ++i) {
                    if (i > 0)
                        rbs[i]->hide();
                    QObject::connect(rbs[i], &QRadioButton::toggled, combo, [combo, i](bool on) { if (on) combo->setCurrentIndex(i); });
                }
                rbs[0]->hide();
                QObject::connect(combo, &QComboBox::activated, combo, [rbs](int i) { rbs[i]->setChecked(true); });
            }
        }
        {
            // Mockup A rows: a panel is a stack of hairline-split rows - label left, control right.
            // Rebuild each styled group box in that shape. Controls keep their identity and
            // connections; only their arrangement changes.
            std::function<void(QLayout*, QList<QList<QWidget*>>&)> harvest = [&](QLayout* src, QList<QList<QWidget*>>& rows) {
                if (qobject_cast<QHBoxLayout*>(src)) {
                    // a horizontal run (button pairs, edit + browse) is one row
                    QList<QWidget*> roww;
                    for (int j = 0; j < src->count(); ++j)
                        if (auto* ww = src->itemAt(j)->widget())
                            roww.append(ww);
                    if (!roww.isEmpty())
                        rows.append(roww);
                    return;
                }
                if (auto* form = qobject_cast<QFormLayout*>(src)) {
                    for (int r = 0; r < form->rowCount(); ++r) {
                        QList<QWidget*> roww;
                        for (auto role : { QFormLayout::LabelRole, QFormLayout::FieldRole, QFormLayout::SpanningRole }) {
                            auto* item = form->itemAt(r, role);
                            if (!item)
                                continue;
                            if (auto* ww = item->widget()) {
                                if (!roww.contains(ww))
                                    roww.append(ww);
                            } else if (auto* sl = item->layout()) {
                                if (role == QFormLayout::FieldRole && qobject_cast<QHBoxLayout*>(sl)) {
                                    // a horizontal run in the field cell (a spinner with its unit
                                    // label) belongs to this row, beside the row's label. Harvesting
                                    // it as a separate row put the run before its label, and the
                                    // lone-label merge below then shifted every label down one row:
                                    // the minimum-memory label landed on the maximum spinner and the
                                    // maximum label on the warn switch.
                                    for (int j = 0; j < sl->count(); ++j)
                                        if (auto* ww = sl->itemAt(j)->widget())
                                            roww.append(ww);
                                } else {
                                    harvest(sl, rows);
                                }
                            }
                        }
                        if (!roww.isEmpty())
                            rows.append(roww);
                    }
                    return;
                }
                if (auto* grid = qobject_cast<QGridLayout*>(src)) {
                    QSet<QLayoutItem*> seen;
                    for (int r = 0; r < grid->rowCount(); ++r) {
                        QList<QWidget*> roww;
                        for (int c = 0; c < grid->columnCount(); ++c) {
                            auto* item = grid->itemAtPosition(r, c);
                            if (!item || seen.contains(item))
                                continue;
                            seen.insert(item);
                            if (auto* ww = item->widget()) {
                                roww.append(ww);
                            } else if (auto* sl = item->layout()) {
                                if (qobject_cast<QHBoxLayout*>(sl)) {
                                    // a horizontal run inside a grid cell (a spinner with its unit
                                    // label) belongs to this row, beside the row's own label.
                                    // Harvesting it as a separate row put the run before its label,
                                    // and the lone-label merge below then shifted every label down
                                    // one row: the minimum-memory label landed on the maximum
                                    // spinner and the maximum label on the warn switch.
                                    for (int j = 0; j < sl->count(); ++j)
                                        if (auto* ww = sl->itemAt(j)->widget())
                                            roww.append(ww);
                                } else {
                                    harvest(sl, rows);
                                }
                            }
                        }
                        if (!roww.isEmpty())
                            rows.append(roww);
                    }
                    return;
                }
                for (int i = 0; i < src->count(); ++i) {
                    auto* item = src->itemAt(i);
                    if (auto* ww = item->widget()) {
                        rows.append({ ww });
                    } else if (auto* sl = item->layout()) {
                        if (qobject_cast<QHBoxLayout*>(sl)) {
                            // a horizontal run (button pairs, edit + browse) is one row
                            QList<QWidget*> roww;
                            for (int j = 0; j < sl->count(); ++j)
                                if (auto* ww = sl->itemAt(j)->widget())
                                    roww.append(ww);
                            if (!roww.isEmpty())
                                rows.append(roww);
                        } else {
                            harvest(sl, rows);
                        }
                    }
                }
            };
            for (auto* gb : w->findChildren<QGroupBox*>()) {
                auto* src = gb->layout();
                if (!src)
                    continue;
                QList<QList<QWidget*>> rows;
                harvest(src, rows);
                // A lone label row belongs to the control row under it: merge them so the
                // control sits right-aligned beside its label, the way the mockup draws
                // Instance Sorting and Instance Renaming.
                for (int i = 0; i + 1 < rows.size(); ++i) {
                    // A short label names the control beside it. A long one is a description and
                    // reads better as its own line above the field, which also lets the field run
                    // the full width instead of being squeezed next to a column of wrapped text.
                    auto* lone = rows[i].size() == 1 ? qobject_cast<QLabel*>(rows[i][0]) : nullptr;
                    const bool shortLabel = lone && lone->text().remove('&').size() <= 28;
                    if (shortLabel && !rows[i + 1].isEmpty() && !qobject_cast<QLabel*>(rows[i + 1][0])) {
                        rows[i + 1].prepend(rows[i][0]);
                        rows.removeAt(i);
                        --i;
                    }
                }
                // A lone action button (Check) under a path row belongs beside that row's Browse.
                for (int i = 1; i < rows.size(); ++i) {
                    auto* lonePb = rows[i].size() == 1 ? qobject_cast<QPushButton*>(rows[i][0]) : nullptr;
                    if (!lonePb || lonePb->isCheckable())
                        continue;
                    bool prevHasEdit = false;
                    for (auto* pw : rows[i - 1])
                        prevHasEdit = prevHasEdit || qobject_cast<QLineEdit*>(pw);
                    if (prevHasEdit) {
                        rows[i - 1].append(lonePb);
                        rows.removeAt(i);
                        --i;
                    }
                }
                // Fields in one panel start at one x: every label of a label-and-field row takes the
                // width of the widest one.
                int labelW = 0;
                auto labelOf = [](const QList<QWidget*>& r) -> QLabel* {
                    if (r.size() < 2)
                        return nullptr;
                    bool edit = false;
                    for (auto* ww : r)
                        edit = edit || qobject_cast<QLineEdit*>(ww);
                    return edit ? qobject_cast<QLabel*>(r[0]) : nullptr;
                };
                for (const auto& r : rows)
                    if (auto* l0 = labelOf(r))
                        labelW = qMax(labelW, l0->fontMetrics().horizontalAdvance(l0->text().remove('&').remove(QRegularExpression(":$"))) + 4);
                if (labelW > 0)
                    for (const auto& r : rows)
                        if (auto* l0 = labelOf(r))
                            l0->setMinimumWidth(labelW);
                while (auto* item = src->takeAt(0))
                    delete item;  // a nested layout IS its item; one delete covers both, widgets survive
                src->setContentsMargins(0, 0, 0, 0);
                auto* holder = new QWidget(gb);
                auto* out = new QVBoxLayout(holder);
                out->setContentsMargins(0, 0, 0, 0);
                out->setSpacing(0);
                bool first = true;
                for (const auto& rowWidgets : rows) {
                    auto* roww = new QWidget(holder);
                    roww->setObjectName("settingsRow");
                    roww->setProperty("first", first);
                    first = false;
                    auto* rl = new QHBoxLayout(roww);
                    rl->setContentsMargins(0, 6, 0, 6);
                    rl->setSpacing(8);
                    bool anyVisible = false;
                    for (auto* ww : rowWidgets)
                        anyVisible = anyVisible || !ww->isHidden();
                    if (!anyVisible)
                        roww->hide();
                    if (rowWidgets.size() == 1 && qobject_cast<QCheckBox*>(rowWidgets[0])) {
                        auto* cb = qobject_cast<QCheckBox*>(rowWidgets[0]);
                        auto* lab = new QLabel(cb->text().remove('&'), roww);
                        lab->setObjectName("rowLabel");
                        cb->setText(QString());
                        rl->addWidget(lab, 1);
                        rl->addWidget(cb);
                    } else {
                        bool hasEdit = false, allButtons = true;
                        for (auto* ww : rowWidgets) {
                            hasEdit = hasEdit || qobject_cast<QLineEdit*>(ww);
                            allButtons = allButtons && qobject_cast<QAbstractButton*>(ww);
                        }
                        for (int i = 0; i < rowWidgets.size(); ++i) {
                            QWidget* ww = rowWidgets[i];
                            // label left, control right; a line edit takes the space between them
                            if (i == 1 && rowWidgets.size() > 1 && qobject_cast<QLabel*>(rowWidgets[0]) && !hasEdit)
                                rl->addStretch(1);
                            rl->addWidget(ww, qobject_cast<QLineEdit*>(ww) ? 1 : 0);
                        }
                        const bool labelFirst = rowWidgets.size() > 1 && qobject_cast<QLabel*>(rowWidgets[0]);
                        if (allButtons && !labelFirst) {
                            // button rows (Detect/Browse) keep natural width, left aligned
                            rl->addStretch(1);
                            for (auto* ww : rowWidgets)
                                if (auto* b = qobject_cast<QAbstractButton*>(ww))
                                    b->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
                        } else if (allButtons) {
                            // a labeled row of buttons (the sorting segmented control) hugs the
                            // right edge at natural width
                            for (auto* ww : rowWidgets)
                                if (auto* b = qobject_cast<QAbstractButton*>(ww))
                                    b->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Fixed);
                        }
                        // mockup labels carry no mnemonic marker and no trailing colon
                        if (rowWidgets.size() > 1)
                            if (auto* lab = qobject_cast<QLabel*>(rowWidgets[0])) {
                                QString t = lab->text().remove('&');
                                if (t.endsWith(':'))
                                    t.chop(1);
                                lab->setText(t);
                            }
                    }
                    {
                        // A row never clips its tallest control: the whole rounded edge must draw.
                        int tallest = 0;
                        for (auto* ww : rowWidgets)
                            if (!ww->isHidden() && !qobject_cast<QLabel*>(ww))  // a wrapped label's hint assumes a narrow column
                                tallest = qMax(tallest, ww->sizeHint().height());
                        if (tallest > 0)
                            roww->setMinimumHeight(tallest + 12);
                    }
                    if (rowWidgets.size() == 1)
                        if (auto* only = qobject_cast<QLabel*>(rowWidgets[0])) {
                            // a description above a field: secondary text, no extra height
                            only->setObjectName("rowSub");
                            only->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
                        }
                    out->addWidget(roww);
                }
                src->addWidget(holder);
                // The panel's old grid kept columns sized for its old arrangement; the rebuilt rows
                // take the whole width.
                if (auto* g = qobject_cast<QGridLayout*>(src))
                    for (int c = 0; c < g->columnCount(); ++c) {
                        g->setColumnStretch(c, c == 0 ? 1 : 0);
                        g->setColumnMinimumWidth(c, 0);
                    }
            }
        }
        if (qEnvironmentVariableIsSet("ELYSIUM_DEBUG_TREE")) {
            std::function<void(QWidget*, int)> dump = [&](QWidget* ww, int d) {
                if (!ww)
                    return;
                qDebug().noquote() << QString(d * 2, ' ') + ww->metaObject()->className() + " #" + ww->objectName() +
                                          " geo=" + QString::number(ww->x()) + "," + QString::number(ww->y()) + " " +
                                          QString::number(ww->width()) + "x" + QString::number(ww->height()) +
                                          " autoFill=" + (ww->autoFillBackground() ? "1" : "0") +
                                          " styled=" + (ww->testAttribute(Qt::WA_StyledBackground) ? "1" : "0") + " hid=" + (ww->isHidden() ? "1" : "0") +
                                          " role=" + QString::number(int(ww->backgroundRole())) +
                                          (ww->styleSheet().isEmpty() ? QString() : " ss=" + ww->styleSheet().left(80));
                for (auto* c : ww->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
                    dump(c, d + 1);
            };
            qDebug() << "=== page tree for" << w->metaObject()->className();
            dump(w, 0);
        }
        // A field in a disabled panel keeps the sheet's field fill unless the sheet says otherwise,
        // because the per-page rules for inputs are more specific than the theme's :disabled one.
        setInkStyle(w, w->styleSheet() + "QLineEdit:disabled, QPlainTextEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled,"
                         "QComboBox:disabled, QAbstractSpinBox:disabled { background: transparent;"
                         " color: rgba(255,255,255,0.52); border: 1px solid rgba(255,255,255,0.22); }"
                         "QRadioButton:disabled, QCheckBox:disabled { color: rgba(255,255,255,0.52); }"
                         // The row labels and a panel's note carry object names that the theme colours
                         // with an ID rule, which outranks the theme's own QLabel:disabled. Without these
                         // a switched-off panel keeps two bright labels and the brightest text on the page.
                         "QLabel#rowLabel:disabled, QLabel#rowSub:disabled, QLabel:disabled {"
                         " color: rgba(255,255,255,0.52); }");
        // A scroll area inside a page is not a control: it took a Tab stop that showed no ring and did
        // nothing until a key was pressed, in the middle of the page's own controls. Only the plain
        // containers: QAbstractScrollArea also matches QPlainTextEdit, QTextEdit and every item view,
        // and NoFocus on those made the Java arguments field impossible to click into - vern's
        // "un-editable" report. Text edits and lists keep their focus.
        for (auto* sa : w->findChildren<QScrollArea*>())
            sa->setFocusPolicy(Qt::NoFocus);
        w->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Minimum);
        if (w->layout())
            w->layout()->activate();
        int ph = qMax(w->minimumSizeHint().height(), w->sizeHint().height());
        for (auto* tw : w->findChildren<QTabWidget*>())
            if (tw->tabBar()->isHidden() && tw->currentWidget() && tw->currentWidget()->layout()) {
                // The hidden strip still counts in the size hint; drop it and pin content to the top.
                ph -= tw->tabBar()->sizeHint().height();
                if (auto* v = qobject_cast<QBoxLayout*>(tw->currentWidget()->layout()))
                    for (int i = 0; i < v->count(); ++i)
                        if (auto* iw = v->itemAt(i)->widget())
                            v->setAlignment(iw, Qt::AlignTop);
            }
        Q_UNUSED(ph);
        // Now that the rows are rebuilt and the captions are in, size each flattened inner scroll
        // area to its real content. Doing this where the area is flattened (before the rebuild)
        // capped it at the .ui's original height: the Java page's arguments panel ended up below
        // the cap with the inner scroll bar switched off, unreachable and uneditable.
        for (auto* sa : w->findChildren<QScrollArea*>()) {
            if (!sa->widget() || !sa->property("elysiumFlattened").toBool())
                continue;
            sa->widget()->adjustSize();
            // minimumSizeHint under-reads a rebuilt page (714 against a 878 sizeHint on the Java
            // page): the natural height is the one the rows actually take.
            const int h = qMax(sa->widget()->minimumSizeHint().height(), sa->widget()->sizeHint().height()) + 4;
            if (qEnvironmentVariableIsSet("ELYSIUM_DEBUG_TREE"))
                fprintf(stderr, "FLATTEN %s content=%s minHint=%d sizeHint=%d geo=%d\n", qPrintable(sa->objectName()),
                        qPrintable(sa->widget()->objectName()), h, sa->widget()->sizeHint().height(), sa->widget()->height());
            sa->setMinimumHeight(h);
            sa->setMaximumHeight(h);
        }
        // A page built from a .ui carries its own scroll area, and the sheet already scrolls. Nested,
        // the page reported a height that was neither its content nor the viewport (Services said 1080
        // for 1161 of content in a 506 viewport), so the sheet's scroll bar and its bottom fade both
        // described pages that had already ended. The page's content moves up into the column and the
        // inner scroll area goes: the sheet's scroll is the only one.
        QWidget* body = w;
        if (auto* inner = w->findChild<QScrollArea*>(QStringLiteral("scrollArea"), Qt::FindDirectChildrenOnly)) {
            if (auto* content = inner->takeWidget()) {
                if (auto* wl2 = w->layout())
                    wl2->removeWidget(inner);
                inner->hide();
                inner->deleteLater();
                content->setParent(column);
                content->setAutoFillBackground(false);
                body = content;
                w->hide();
            }
        }
        // A page with no scroll area of its own is sized to the room left in the sheet, which can be
        // under its panels' minimums; the sheet scrolls, so the page takes its layout's real height.
        if (body == w && w->layout()) {
            w->layout()->activate();
            w->setMinimumHeight(qMax(w->layout()->totalMinimumSize().height(), w->layout()->totalSizeHint().height()));
        }
        cl->addWidget(body);
        // One left edge: the heading, the captions and the cards all start at the column edge, so
        // the page's own .ui margins go.
        if (body->layout()) {
            const QMargins m = body->layout()->contentsMargins();
            body->layout()->setContentsMargins(0, m.top(), 0, m.bottom());
        }
        // The same for every wrapper between a panel and the column (a .ui page nests its panels
        // in a tab, a scroll area and a widget, each with side margins of its own).
        for (auto* gb : body->findChildren<QGroupBox*>()) {
            for (QWidget* p = gb->parentWidget(); p && p != column && !qobject_cast<QGroupBox*>(p); p = p->parentWidget())
                if (p->layout() && !qobject_cast<QScrollArea*>(p)) {
                    const QMargins m = p->layout()->contentsMargins();
                    p->layout()->setContentsMargins(0, m.top(), 0, m.bottom());
                }
        }
        if (body == w)
            w->show();
        page->opened();
        sections.append(head);
        auto* holder = new QWidget();
        holder->setAttribute(Qt::WA_TranslucentBackground);
        auto* hl = new QVBoxLayout(holder);
        hl->setContentsMargins(0, 0, 0, 0);
        hl->setSpacing(0);
        hl->addWidget(column);
        hl->addStretch(1);
        auto* pageScroll = makeScroll(holder);
        pages->addWidget(pageScroll);
        {
            // A wheel turn over a pop-up, spin box or slider scrolls its own page, not the control.
            auto* guard = new WheelGuard(pageScroll->viewport(), w);
            for (auto* c : w->findChildren<QWidget*>())
                if (qobject_cast<QComboBox*>(c) || qobject_cast<QAbstractSpinBox*>(c) || qobject_cast<QSlider*>(c)) {
                    c->setFocusPolicy(Qt::StrongFocus);
                    c->installEventFilter(guard);
                }
        }
        columns.append(pageScroll);
        byPage.insert(page, pageScroll);

        // The same rows as the main sidebar: its QSS names (sidebarSection, sidebarItem), its glyphs,
        // its 16px icon size, grouped under its foldable muted headers.
        const QString pid = page->id();
        QString groupName = tr("More");
        if (pid == "launcher-settings" || pid == "language-settings" || pid == "appearance-settings")
            groupName = tr("Launcher");
        else if (pid == "minecraft-settings" || pid == "java-settings" || pid == "accounts")
            groupName = tr("Game");
        else if (pid == "apis" || pid == "external-tools" || pid == "proxy-settings")
            groupName = tr("Advanced");
        if (groupName != curGroup) {
            curGroup = groupName;
            if (index->count() > 0)
                index->addSpacing(12);
            auto* header = new QPushButton(wrap);
            header->setObjectName("sidebarSection");
            header->setFlat(true);
            header->setCheckable(true);
            header->setChecked(true);
            header->setAutoDefault(false);
            header->setCursor(Qt::PointingHandCursor);
            header->setFocusPolicy(Qt::NoFocus);
            index->addWidget(header);
            auto* sbody = new QWidget(wrap);
            sbody->setObjectName("sidebarSectionBody");
            groupLayout = new QVBoxLayout(sbody);
            groupLayout->setContentsMargins(0, 0, 0, 0);
            groupLayout->setSpacing(2);
            index->addWidget(sbody);
            auto setLabel = [header, groupName](bool open) {
                header->setText(QStringLiteral("%1  %2").arg(groupName, open ? QString::fromUtf8("\u2304") : QString::fromUtf8("\u203A")));
            };
            setLabel(true);
            connect(header, &QPushButton::toggled, header, [header, sbody, setLabel](bool open) {
                sbody->setVisible(open);
                setLabel(open);
            });
        }
        auto* b = new QPushButton(page->displayName(), wrap);
        b->setObjectName("sidebarItem");
        b->setCheckable(true);
        b->setAutoDefault(false);
        b->setCursor(Qt::PointingHandCursor);
        b->setIconSize(QSize(Tokens::iconSm, Tokens::iconSm));
        {
            const QPalette pal = QApplication::palette();
            const bool darkUi = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;
            QColor ic = pal.color(QPalette::Active, QPalette::WindowText);
            ic.setAlpha(darkUi ? 190 : 170);
            b->setIcon(sidebarGlyph(pid, ic));
        }
        // The rail is a page switcher, not part of the page: in the tab chain it put eleven buttons
        // before the first control of the page, so Tab walked the index before it walked the sheet.
        b->setFocusPolicy(Qt::NoFocus);
        group->addButton(b);
        groupLayout->addWidget(b);
        buttons.append(b);
        connect(b, &QPushButton::clicked, pages, [pages, idx = int(buttons.size()) - 1] {
            pages->setCurrentIndex(idx);
        });
    }
    index->addStretch(1);
    auto* idxHost = new QWidget(wrap);
    idxHost->setFixedWidth(206);  // the main sidebar's width and side margins: its rows sit the same distance from the edge
    index->setContentsMargins(12, 4, 12, 4);
    idxHost->setLayout(index);
    SlideIndicator::attach(idxHost, "sidebarItem", "sideIndicator", 220);
    wl->addWidget(idxHost);
    wl->addWidget(pages, 1);

    // The rail pill marks the page on screen. There is no scroll-spy any more: a page that scrolls
    // inside itself cannot hand the pill to the page below it, because there is no page below it.
    auto showPage = [pages, buttons, byPage](BasePage* selected) {
        QWidget* t = byPage.value(selected);
        if (!t)
            return;
        const int idx = pages->indexOf(t);
        if (idx < 0)
            return;
        pages->setCurrentIndex(idx);
        if (auto* b = buttons.value(idx))
            b->setChecked(true);
    };
    connect(m_container, &PageContainer::selectedPageChanged, this, [showPage](BasePage*, BasePage* sel) { showPage(sel); });
    showPage(m_container->selectedPage());

    // The hidden page list left column 0 holding width; the sidebar and column span the whole card.
    grid->setHorizontalSpacing(0);
    grid->setColumnMinimumWidth(0, 0);
    grid->addWidget(wrap, 1, 0, 1, 2);
    grid->setColumnStretch(0, 0);
    grid->setColumnStretch(1, 1);
}
