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

#include "ElysiumTheme.h"
#include <QFile>
#include "ElysiumTokens.h"

#include <QGuiApplication>
#include <QObject>
#include <QMenu>
#include <QTimer>
#include <QLabel>
#include <QGridLayout>
#include <QMessageBox>
#include <QKeyEvent>
#include <QShortcut>
#include <QWindow>
#include <QDialog>
#include <QPointer>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include "ui/widgets/SheetOverlay.h"
#include "Application.h"
#include "settings/SettingsObject.h"
#include <QPalette>
#include <QPainter>
#include <QPainterPath>
#include <QWidget>
#include "ui/themes/ThemeManager.h"
#include <QStringList>
#include <cmath>
#include <algorithm>

namespace {
ElysiumPalette make(const char* family,
                    const char* id,
                    bool dark,
                    const char* bg,
                    const char* rail,
                    const char* surface,
                    const char* surfaceHi,
                    const char* border,
                    const char* text,
                    const char* muted,
                    const char* accent,
                    const char* accentText)
{
    ElysiumPalette p;
    p.family = family;
    p.familyId = id;
    p.dark = dark;
    p.bg = QColor(bg);
    p.rail = QColor(rail);
    p.surface = QColor(surface);
    p.surfaceHi = QColor(surfaceHi);
    p.border = QColor(border);
    p.text = QColor(text);
    p.muted = QColor(muted);
    p.accent = QColor(accent);
    p.accentText = QColor(accentText);
    p.danger = dark ? QColor("#ff6b6b") : QColor("#c92a2a");
    return p;
}
}  // namespace

QList<ElysiumPalette> ElysiumTheme::builtinPalettes()
{
    //                  family     id         dark   bg         rail       surface    surfaceHi  border     text       muted      accent     onAccent
    // Active, selected and primary states use a translucent blue over the frost, not an opaque fill.
    // ELYSIUM_ACCENT=white switches the same states to translucent white/graphite for comparison.
    // Frost is a neutral theme: its accent is light graphite on dark and dark graphite on light, the
    // way macOS tints a checkbox in a graphite appearance. ELYSIUM_ACCENT=blue brings back the old
    // blue for comparison, and any other ELYSIUM_ACCENT value keeps whatever AccentColor is set.
    const QString accentEnv = qEnvironmentVariable("ELYSIUM_ACCENT").trimmed().toLower();
    const bool blueAccent = accentEnv == "blue";
    const char* frostDarkAccent = blueAccent ? "#5f0a84ff" : "#f5f4f2";
    const char* frostDarkOnAccent = blueAccent ? "#ffffff" : "#1c1c1a";
    const char* frostLightAccent = blueAccent ? "#660a84ff" : "#3a3a38";
    const char* frostLightOnAccent = "#ffffff";
    return {
        // Frost greys are neutral (R=G=B) or a touch warm. A blue channel of +1 or +2 looks like
        // nothing on one panel and like navy once it is stacked under a translucent wash.
        make("Frost",   "frost",   true,  "#1e1e1d", "#171716", "#242423", "#2c2c2a", "#3a3a38", "#f5f4f2", "#aaa7a1", frostDarkAccent, frostDarkOnAccent),
        make("Frost",   "frost",   false, "#f2f1ef", "#e9e7e4", "#ffffff", "#f5f3f0", "#d9d6d1", "#1d1c1a", "#5c5954", frostLightAccent, frostLightOnAccent),
        make("Ember",   "ember",   true,  "#1b1513", "#140f0e", "#271e1b", "#33271f", "#3d2e27", "#f6ece6", "#a8938a", "#ff7a45", "#1b0d06"),
        make("Ember",   "ember",   false, "#fbf4f0", "#f3e6df", "#ffffff", "#fdeee6", "#ead7cc", "#2b1a12", "#8a6b5c", "#e8590c", "#ffffff"),
        make("Sea",     "sea",     true,  "#0e1a20", "#0a1318", "#15262e", "#1c333d", "#24404c", "#e4f3f7", "#82a4af", "#2bb8d0", "#04181d"),
        make("Sea",     "sea",     false, "#f0f8fa", "#e1f0f4", "#ffffff", "#e6f6fa", "#c7e0e8", "#0f2830", "#5a8794", "#0b8aa3", "#ffffff"),
        make("Blossom", "blossom", true,  "#1c1419", "#150e12", "#291d25", "#36262f", "#42303b", "#f8e9f1", "#b496a6", "#f06fa8", "#240812"),
        make("Blossom", "blossom", false, "#fdf3f8", "#f8e4ee", "#ffffff", "#fde9f3", "#efcfdf", "#32121f", "#98657f", "#d6336c", "#ffffff"),
        make("Forest",  "forest",  true,  "#111a14", "#0c130f", "#1a281f", "#223428", "#2c4233", "#e5f2e8", "#8aa893", "#4fc16f", "#06180c"),
        make("Forest",  "forest",  false, "#f2f8f3", "#e3efe6", "#ffffff", "#e7f5eb", "#cadfce", "#12281a", "#5f8469", "#2b8a3e", "#ffffff"),
        make("Dusk",    "dusk",    true,  "#16152a", "#100f20", "#211f3b", "#2b2950", "#37345e", "#ebe9ff", "#9f9bc9", "#9b8cff", "#150f3a"),
        make("Dusk",    "dusk",    false, "#f5f4fd", "#e9e7f8", "#ffffff", "#eeecfb", "#d4d0ef", "#1d1a40", "#7570a8", "#6741d9", "#ffffff"),
        make("Mono",    "mono",    true,  "#151515", "#0e0e0e", "#202020", "#2b2b2b", "#343434", "#eeeeee", "#9a9a9a", "#e6e6e6", "#101010"),
        make("Mono",    "mono",    false, "#f4f4f4", "#e8e8e8", "#ffffff", "#efefef", "#d6d6d6", "#181818", "#7a7a7a", "#222222", "#ffffff"),
        make("Sunrise", "sunrise", true,  "#1c1710", "#15110b", "#2a2217", "#372d1c", "#443821", "#fbf1dd", "#b3a07e", "#ffb627", "#231600"),
        make("Sunrise", "sunrise", false, "#fffaf0", "#fdf0d6", "#ffffff", "#fff3d9", "#f1dfb8", "#33250a", "#94793d", "#e08a00", "#ffffff"),
        make("Linen",   "linen",   true,  "#1c1a17", "#15130f", "#25221e", "#2e2a25", "#3a352e", "#efe9dd", "#a39b8b", "#cfaa5c", "#1a1408"),
        make("Linen",   "linen",   false, "#f1eee8", "#e9e5dd", "#faf8f4", "#f4f0e8", "#ddd7cb", "#26211b", "#8c8476", "#a8802c", "#ffffff"),
    };
}

namespace {

/// A menu or combo popup can only show rounded frosted corners when its own window is
/// translucent; otherwise Qt fills the corners square. This flips that attribute on every
/// popup as it is shown and leaves geometry and flags alone.
static QWidget* cardHostFor(QWidget* box)
{
    QWidget* host = nullptr;
    if (auto* pw = box->parentWidget() ? box->parentWidget()->window() : nullptr; pw && pw->isVisible() && pw != box)
        host = pw;
    if (!host)
        for (QWidget* tl : QApplication::topLevelWidgets())
            if (tl->isVisible() && tl->inherits("MainWindow")) {
                host = tl;
                break;
            }
    return (host && host->width() > 300) ? host : nullptr;
}

class PopupGlass : public QObject {
   public:
    static void install()
    {
        static bool done = false;
        if (done || !qApp)
            return;
        done = true;
        qApp->installEventFilter(new PopupGlass(qApp));
    }

   protected:
    explicit PopupGlass(QObject* parent) : QObject(parent) {}
    bool eventFilter(QObject* watched, QEvent* event) override
    {
        // Polish runs before the native window exists, which is the only safe moment to change a
        // popup's window flags: the frame is what squares off the corners the stylesheet rounds.
        if (event->type() == QEvent::Polish) {
            // A message that becomes a card inside the launcher must not be application-modal: the
            // modal flag belongs to the (invisible) native box and would block the card's own clicks.
            // Polish runs before the native window exists, the one moment this is a plain attribute.
            if (auto* mb = qobject_cast<QMessageBox*>(watched); mb && mb->isWindow() && cardHostFor(mb))
                mb->setWindowModality(Qt::NonModal);
            if (auto* w = qobject_cast<QWidget*>(watched); w && w->isWindow()) {
                const bool popup = w->inherits("QMenu") || w->inherits("QComboBoxPrivateContainer") || w->windowFlags().testFlag(Qt::Popup);
                if (popup && ElysiumTheme::popupTranslucent()) {
                    w->setWindowFlag(Qt::FramelessWindowHint, true);
                    w->setWindowFlag(Qt::NoDropShadowWindowHint, true);
                    w->setAttribute(Qt::WA_TranslucentBackground, true);
                }
            }
        }
        if (event->type() == QEvent::Show) {
            // Every popup - menu, combo dropdown, tooltip, completer - is its own top-level window.
            // Without a translucent window Qt fills the corners square, so the radius in the sheet
            // is invisible; flipping the attribute is what lets the rounded shape show.
            if (auto* popup = qobject_cast<QWidget*>(watched)) {
                const Qt::WindowFlags f = popup->windowFlags();
                const bool popupWindow = popup->isWindow() && (f.testFlag(Qt::Popup) || f.testFlag(Qt::ToolTip));
                if (popupWindow)
                    popup->setAttribute(Qt::WA_TranslucentBackground, true);
            }
            if (auto* menu = qobject_cast<QMenu*>(watched)) {
                if (ElysiumTheme::popupTranslucent())
                    menu->setAttribute(Qt::WA_TranslucentBackground, true);
                // A platform drop shadow is drawn outside the widget, so it squares off the corners
                // the stylesheet rounds. The menu keeps its own hairline edge instead.
                menu->setWindowFlag(Qt::NoDropShadowWindowHint, true);
            }
            // A message box is a sheet like any other: rounded, and without the stock question-mark
            // pixmap that Qt draws in the platform icon theme.
            else if (auto* box = qobject_cast<QMessageBox*>(watched)) {
                // A sheet is a rounded translucent panel, which a decorated window cannot be: the
                // window manager owns those corners. Drop the frame and go translucent, but only
                // when the compositor is there to blur - otherwise the corners would be holes.
                // Frameless either way: a title strip with minimise and close is the old toolkit's
                // dialog. Without a compositor the sheet stays opaque and takes a rounded mask instead.
                // Once the launcher window is up a message is a card inside it, centred over a dim
                // layer, built by the same SheetOverlay as every other sheet. Before that (startup
                // errors) there is no window to host it, so the frameless native box below stays.
                if (!box->property("elysiumSheet").toBool() && !box->property("elysiumCard").toBool()) {
                    QWidget* host = cardHostFor(box);
                    if (host) {
                        box->setProperty("elysiumCard", true);
                        // The native box keeps running (its exec() loop, its result, its clicked button)
                        // but sits invisible off-screen; a card in the launcher window mirrors its text
                        // and buttons and forwards every click to the matching real button. Hiding or
                        // reparenting the box itself would end the caller's exec() early.
                        box->setWindowOpacity(0.0);
                        box->move(-20000, -20000);
                        QPointer<QMessageBox> guard(box);
                        QTimer::singleShot(0, box, [guard, host] {
                            if (!guard)
                                return;
                            // The window manager may pull an off-screen window back on; it must not catch clicks.
                            if (auto* wh = guard->windowHandle())
                                wh->setFlag(Qt::WindowTransparentForInput, true);
                            auto* card = new QDialog(host);
                            card->setProperty("compactCard", true);
                            auto* col = new QVBoxLayout(card);
                            col->setContentsMargins(24, 22, 24, 18);
                            col->setSpacing(12);
                            auto addText = [&](const QString& t, Qt::TextFormat fmt, bool muted) {
                                if (t.isEmpty())
                                    return;
                                auto* l = new QLabel(t, card);
                                l->setTextFormat(fmt);
                                l->setWordWrap(true);
                                l->setMinimumWidth(340);
                                l->setTextInteractionFlags(Qt::TextSelectableByMouse);
                                l->setOpenExternalLinks(true);
                                if (muted)
                                    l->setStyleSheet("color:rgba(255,255,255,0.62);");
                                col->addWidget(l);
                            };
                            addText(guard->text(), guard->textFormat(), false);
                            addText(guard->informativeText(), guard->textFormat(), true);
                            addText(guard->detailedText(), Qt::PlainText, true);
                            if (auto* realCb = guard->checkBox()) {
                                auto* cb = new QCheckBox(realCb->text(), card);
                                cb->setChecked(realCb->isChecked());
                                QPointer<QCheckBox> rg(realCb);
                                QObject::connect(cb, &QCheckBox::toggled, card, [rg](bool on) {
                                    if (rg)
                                        rg->setChecked(on);
                                });
                                col->addWidget(cb);
                            }
                            auto* row = new QHBoxLayout;
                            row->setSpacing(8);
                            row->addStretch(1);
                            // Leftmost to rightmost: dismissive buttons first, the affirmative default last.
                            auto rank = [guard](QAbstractButton* b) {
                                switch (guard->buttonRole(b)) {
                                    case QMessageBox::HelpRole: return 0;
                                    case QMessageBox::DestructiveRole: return 1;
                                    case QMessageBox::RejectRole: return 2;
                                    case QMessageBox::NoRole: return 3;
                                    case QMessageBox::ActionRole: return 4;
                                    case QMessageBox::ResetRole: return 5;
                                    case QMessageBox::ApplyRole: return 6;
                                    case QMessageBox::AcceptRole: return 7;
                                    case QMessageBox::YesRole: return 8;
                                    default: return 4;
                                }
                            };
                            QList<QAbstractButton*> ordered = guard->buttons();
                            std::stable_sort(ordered.begin(), ordered.end(), [&rank](auto* a, auto* b) { return rank(a) < rank(b); });
                            for (QAbstractButton* real : ordered) {
                                if (!real->isVisible() && real->isHidden())
                                    continue;
                                auto* b = new QPushButton(real->text(), card);
                                b->setEnabled(real->isEnabled());
                                const bool isDef = guard->defaultButton() == real;
                                b->setAutoDefault(false);
                                b->setProperty("cardBtn", true);
                                if (isDef) {
                                    b->setDefault(true);
                                    b->setProperty("primary", true);
                                }
                                QObject::connect(b, &QPushButton::clicked, card, [guard, real] {
                                    if (guard)
                                        real->click();
                                });
                                row->addWidget(b);
                            }
                            col->addLayout(row);
                            // The real box finishing (a click above, or its own Esc handling) takes the card down.
                            QObject::connect(guard, &QDialog::finished, card, &QDialog::accept);
                            // Esc or a click outside on the card's own close: answer the real box as Esc would.
                            QObject::connect(card, &QDialog::rejected, guard, [guard] {
                                if (guard && guard->isVisible()) {
                                    // What the native box does for Esc: the explicit escape button, else the
                                    // single reject/no button, else the only button, else a plain reject.
                                    QAbstractButton* esc = guard->escapeButton();
                                    if (!esc) {
                                        const auto all = guard->buttons();
                                        for (auto* b : all) {
                                            const auto role = guard->buttonRole(b);
                                            if (role == QMessageBox::RejectRole || role == QMessageBox::NoRole) {
                                                esc = b;
                                                break;
                                            }
                                        }
                                        if (!esc && all.size() == 1)
                                            esc = all.first();
                                    }
                                    if (esc)
                                        esc->click();
                                    else
                                        guard->reject();
                                }
                            });
                            auto* escKey = new QShortcut(QKeySequence(Qt::Key_Escape), card);
                            escKey->setContext(Qt::ApplicationShortcut);
                            QObject::connect(escKey, &QShortcut::activated, card, &QDialog::reject);
                            SheetOverlay::present(card, host);
                            // The parked native box is the active X window right after it shows, and keys go
                            // to the active window: hand focus to the launcher so the card gets them.
                            QPointer<QWidget> hostGuard(host);
                            for (int ms : { 0, 120, 350 })
                                QTimer::singleShot(ms, card, [hostGuard, guard, card] {
                                    if (!hostGuard)
                                        return;
                                    if (guard)
                                        guard->lower();
                                    hostGuard->activateWindow();
                                    if (card && card->parentWidget())
                                        card->setFocus();
                                });
                        });
                    }
                }
                if (box->property("elysiumCard").toBool()) {
                    // handled as a card; skip the native-window styling
                } else if (!box->property("elysiumSheet").toBool()) {
                    box->setProperty("elysiumSheet", true);
                    if (ElysiumTheme::translucent())
                        box->setAttribute(Qt::WA_TranslucentBackground, true);
                    box->setWindowFlags(box->windowFlags() | Qt::FramelessWindowHint);
                    QTimer::singleShot(0, box, [box] { box->show(); });
                }
                if (auto* icon = box->findChild<QLabel*>("qt_msgboxex_icon_label")) {
                    // The stock pixmap is wrong for a sheet, but removing the label does not work:
                    // QMessageBox re-adds its icon in showEvent, after this filter, so the column
                    // comes back. Collapse it in place instead - no pixmap, zero size, and no grid
                    // spacing around column 0 - so the text starts at the sheet's own padding.
                    icon->setPixmap(QPixmap());
                    icon->setFixedSize(0, 0);
                    icon->setStyleSheet("min-width:0;max-width:0;min-height:0;max-height:0;padding:0;margin:0;");
                    if (auto* grid = qobject_cast<QGridLayout*>(box->layout())) {
                        grid->setHorizontalSpacing(0);
                        grid->setColumnMinimumWidth(0, 0);
                    }
                }
                // With the icon gone the box has to size itself to the text again, or the sentence
                // is clipped at the width the icon used to take.
                QTimer::singleShot(0, box, [box] {
                    if (box->property("elysiumCard").toBool())
                        return;
                    if (auto* layout = box->layout())
                        layout->activate();
                    box->adjustSize();
                    // Give the text column whatever the buttons left over, so the sentence uses the
                    // sheet instead of wrapping early into a wide empty margin.
                    if (auto* text = box->findChild<QLabel*>("qt_msgbox_label")) {
                        QLayout* lay = box->layout();
                        const int pad = lay ? lay->contentsMargins().left() + lay->contentsMargins().right() : 24;
                        text->setMinimumWidth(qMax(0, box->width() - pad));
                    }
                    if (auto* layout = box->layout())
                        layout->activate();
                    box->adjustSize();
                    if (!ElysiumTheme::translucent()) {
                        QPainterPath path;
                        path.addRoundedRect(QRectF(box->rect()), 16, 16);
                        box->setMask(QRegion(path.toFillPolygon().toPolygon()));
                    }
                });
            }
        }
        return false;
    }
};

}  // namespace

namespace {
// Elysium: in a tinted family a pure white field inside a tinted card reads as a hole. Keep a
// trace of the family tint so text areas and lists sit in the same light as their card.
QString elysiumFieldTint(const QColor& bg)
{
    QColor c;
    c.setRedF(bg.redF() + (1.0 - bg.redF()) * 0.86);
    c.setGreenF(bg.greenF() + (1.0 - bg.greenF()) * 0.86);
    c.setBlueF(bg.blueF() + (1.0 - bg.blueF()) * 0.86);
    return c.name();
}
}  // namespace

ElysiumTheme::ElysiumTheme(ElysiumPalette p) : m_p(std::move(p)) 
{
    PopupGlass::install();
}

QString ElysiumTheme::id()
{
    return m_p.familyId + (m_p.dark ? "-dark" : "-light");
}

QString ElysiumTheme::name()
{
    return m_p.family + " " + (m_p.dark ? QObject::tr("Dark") : QObject::tr("Light"));
}

QString ElysiumTheme::tooltip()
{
    return QObject::tr("%1 theme (%2)").arg(m_p.family, m_p.dark ? QObject::tr("dark") : QObject::tr("light"));
}

QPalette ElysiumTheme::colorScheme()
{
    const ElysiumPalette m_p = withUserAccent(palette());
    QPalette pal;
    pal.setColor(QPalette::Window, m_p.bg);
    pal.setColor(QPalette::WindowText, m_p.text);
    pal.setColor(QPalette::Base, m_p.surface);
    pal.setColor(QPalette::AlternateBase, m_p.surfaceHi);
    pal.setColor(QPalette::ToolTipBase, m_p.surfaceHi);
    pal.setColor(QPalette::ToolTipText, m_p.text);
    pal.setColor(QPalette::Text, m_p.text);
    pal.setColor(QPalette::Button, m_p.surface);
    pal.setColor(QPalette::ButtonText, m_p.text);
    pal.setColor(QPalette::BrightText, m_p.danger);
    // A link is text with an underline, not a colour: the app has no blue left in it.
    pal.setColor(QPalette::Link, m_p.text);
    pal.setColor(QPalette::LinkVisited, m_p.text);
    pal.setColor(QPalette::Highlight, m_p.accent);
    pal.setColor(QPalette::HighlightedText, m_p.accentText);
    pal.setColor(QPalette::PlaceholderText, m_p.muted);
    pal.setColor(QPalette::Mid, m_p.border);
    pal.setColor(QPalette::Dark, m_p.rail);
    return fadeInactive(pal, fadeAmount(), fadeColor());
}

QString ElysiumTheme::appStyleSheet()
{
    return renderStyleSheet(withUserAccent(m_p));
}

QString ElysiumTheme::displayFont()
{
    const QString f = APPLICATION ? APPLICATION->settings()->get("FontDisplay").toString() : QString();
    return displayFontChoices().contains(f) ? f : displayFontChoices().first();
}
QString ElysiumTheme::monoFont()
{
    const QString f = APPLICATION ? APPLICATION->settings()->get("FontMono").toString() : QString();
    return monoFontChoices().contains(f) ? f : monoFontChoices().first();
}

ElysiumPalette ElysiumTheme::withUserAccent(ElysiumPalette p)
{
    if (!APPLICATION || !APPLICATION->settings())
        return p;
    const QColor c(APPLICATION->settings()->get("AccentColor").toString());
    if (!c.isValid())
        return p;
    p.accent = c;
    // Pick readable text for the accent chip: dark ink on light accents, white on dark ones.
    p.accentText = c.lightnessF() > 0.62 ? QColor("#12100e") : QColor("#ffffff");
    return p;
}

bool ElysiumTheme::translucent()
{
    // Escape hatches for people whose compositor cannot blur: ELYSIUM_OPAQUE forces a solid
    // window, ELYSIUM_BLUR=1 asks for the translucent window even when the setting is off.
    if (qEnvironmentVariableIsSet("ELYSIUM_OPAQUE"))
        return false;
    const QString blurEnv = qEnvironmentVariable("ELYSIUM_BLUR").trimmed().toLower();
    const QString platformName = QGuiApplication::platformName();
    if (platformName == "offscreen" || platformName == "minimal")
        return false;
    if (blurEnv == "0" || blurEnv == "off" || blurEnv == "false")
        return false;
    if (blurEnv == "1" || blurEnv == "on" || blurEnv == "true")
        return true;
    if (!APPLICATION || !APPLICATION->settings() || !APPLICATION->settings()->get("WindowTranslucent").toBool())
        return false;
    return true;
}

bool ElysiumTheme::popupTranslucent()
{
    if (qEnvironmentVariableIsSet("ELYSIUM_OPAQUE"))
        return false;
    const QString platformName = QGuiApplication::platformName();
    if (platformName == "offscreen" || platformName == "minimal")
        return false;
    const QString blurEnv = qEnvironmentVariable("ELYSIUM_BLUR").trimmed().toLower();
    if (blurEnv == "0" || blurEnv == "off" || blurEnv == "false")
        return false;
    return true;
}

double ElysiumTheme::windowAlpha()
{
    if (!translucent())
        return 1.0;
    const QByteArray envOp = qgetenv("ELYSIUM_WINDOW_OPACITY");
    const int v = envOp.isEmpty() ? APPLICATION->settings()->get("WindowOpacity").toInt() : envOp.toInt();
    return qBound(Tokens::windowOpacityMin, v, 100) / 100.0;
}

double ElysiumTheme::panelScale()
{
    if (!APPLICATION || !APPLICATION->settings())
        return 1.0;
    return qBound(Tokens::panelOpacityMin, APPLICATION->settings()->get("PanelOpacity").toInt(), 100) / 100.0;
}

int ElysiumTheme::blurStrength()
{
    if (!APPLICATION || !APPLICATION->settings())
        return Tokens::glassBlurDefault;
    return qBound(0, APPLICATION->settings()->get("GlassBlur").toInt(), Tokens::glassBlurMax);
}

double ElysiumTheme::densityScale()
{
    const QString d = APPLICATION && APPLICATION->settings() ? APPLICATION->settings()->get("Density").toString() : QString();
    if (d == "compact")
        return 0.82;
    if (d == "roomy")
        return 1.22;
    return 1.0;
}

QStringList ElysiumTheme::accentPresets()
{
    return { "#ff7a45", "#2bb8d0", "#f06fa8", "#4fc16f", "#9b8cff", "#ffb627", "#cfaa5c", "#6ea8fe" };
}

namespace {
// Elysium: a styled drop-down suppresses the style's own arrow, and resource images do not render
// there, so the chevron is drawn once per ink colour and written out for the stylesheet to load.
QString elysiumChevronAsset(const QColor& ink)
{
    QPixmap pm(24, 16);
    pm.fill(Qt::transparent);
    {
        QPainter pt(&pm);
        pt.setRenderHint(QPainter::Antialiasing, true);
        QColor c = ink;
        c.setAlpha(210);
        pt.setPen(QPen(c, 3.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        pt.setBrush(Qt::NoBrush);
        pt.drawLine(QPointF(7, 6), QPointF(12, 11));
        pt.drawLine(QPointF(12, 11), QPointF(17, 6));
    }
    const QString path = QDir::tempPath() + QStringLiteral("/elysium-chevron-%1-%2.png").arg(ink.name().mid(1)).arg(pm.width());
    if (!QFile::exists(path))
        pm.save(path, "PNG");
    return path;
}
}  // namespace

QString ElysiumTheme::renderStyleSheet(const ElysiumPalette& p)
{
    // One shared sheet. Tokens in @...@ are replaced from the palette.
    static const char* tmpl = R"QSS(
QWidget { font-family: "Manrope", "DejaVu Sans"; }
* { outline: 0; }
QWidget { color: @text@; selection-background-color: @selText@; selection-color: @text@; }
QMainWindow, QDialog, QWizard { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 @winA@, stop:1 @winB@); }
QStackedWidget { background: transparent; }
QScrollArea { background: transparent; border: none; }
QScrollArea > QWidget > QWidget { background: transparent; }
QToolTip { background: @popup@; color: @text@; border: 1px solid @glassBorder@; border-radius: @rSm@; padding: 5px 10px; font-size: 12px; }
QLabel { background: transparent; }
QLabel:disabled { color: @muted@; }

/* ---- Cards / groups ---- */
/* macOS box: a subtle inset rounded rect whose title sits inside the box, not on its edge. */
QGroupBox { background: @frost@; border: 1px solid transparent; border-radius: @rMd@; margin-top: 0px; padding: 26px @groupPadX@ @groupPadBot@ @groupPadX@; }
QGroupBox::title { subcontrol-origin: padding; subcontrol-position: top left; left: 14px; top: 9px; padding: 0; color: @muted@; font-size: 11px; font-weight: 600; letter-spacing: 0.3px; }
QFrame#elysiumCard, QFrame[card="true"] { background: @frost@; border: 1px solid @frostEdge@; border-radius: @rMd@; }

/* ---- Buttons ---- */
/* macOS separates a primary action by filling it, not by outlining everything. A hairline on every button
   made Browse, Remove and OK look like the same rank, so secondary buttons are a flat tint and the accent
   fill is the only thing that reads as primary. */
QPushButton, QToolButton { background: @frost@; border: 1px solid transparent; border-radius: @rSm@; padding: @btnPadY@ @btnPadX@; min-height: @btnMinH@px; }
QPushButton { border-radius: @pill@; }
QPushButton:hover, QToolButton:hover { background: @surfaceHi@; border-color: transparent; }
QPushButton:pressed, QToolButton:pressed { background: @border@; }
QPushButton:disabled, QToolButton:disabled { color: @muted@; background: @frost@; border-color: transparent; }
QPushButton:default, QPushButton[primary="true"] { background: @primaryBg@; color: @primaryText@; border: 1px solid transparent; font-weight: 600; }
QPushButton:default:hover, QPushButton[primary="true"]:hover { background: @primaryBg@; border-color: @frostEdge@; }
QToolButton { padding: 6px 8px; }
QToolButton::menu-indicator { image: none; width: 0; }
QToolButton::menu-button { border: none; background: transparent; width: 18px; }
QToolButton::menu-arrow { image: none; width: 0; }
QToolButton:checked { background: @selBg@; color: @text@; border-color: transparent; }

/* ---- Sidebar rail (main toolbars) ---- */
QToolBar { background: @rail@; border: none; spacing: 4px; padding: 8px; }
QToolBar::separator { background: @border@; width: 1px; height: 1px; margin: 6px 4px; }
QToolBar QToolButton { background: transparent; border: 1px solid transparent; border-radius: @rSm@; padding: 8px 10px; color: @text@; }
QToolBar QToolButton:hover { background: @surfaceHi@; border-color: transparent; }
QToolBar QToolButton:checked, QToolBar QToolButton:pressed { background: @selBg@; color: @text@; }
QToolBar#newInstanceToolBar { background: @rail@; }
QToolBar#mainToolBar { background: @glass@; border: none; border-radius: @rLg@; margin: 20px 4px 20px 16px; padding: 10px 4px; spacing: 6px; }
QToolBar#mainToolBar QToolButton { border-radius: @rLg@; padding: 10px 8px; }
QToolBar#mainToolBar QToolButton:hover { background: @bg@; }
QToolBar#instanceToolBar { background: @bg@; border-left: 1px solid @border@; padding: 12px; spacing: 6px; }
QToolBar#instanceToolBar QToolButton { background: @surface@; border: none; border-radius: @rSm@; padding: 9px 14px; }
QToolBar#instanceToolBar QToolButton:hover { background: @surfaceHi@; }
QToolBar#instanceToolBar QToolButton:disabled { color: @muted@; background: @bg@; }
/* An instance page's action column (Version, Servers, Screenshots, Worlds) is a quiet list of text
   actions: Play in the sidebar header is the only filled control on these pages, so no action in
   the column wears a pill - which one did used to depend on how the page happened to create it. */
QToolBar#toolBar QToolButton, QToolBar#toolBar QPushButton {
    background: transparent; border: 1px solid transparent; border-radius: @rSm@;
    padding: 8px 10px; color: @text@; font-weight: 400;
}
QToolBar#toolBar QToolButton:hover, QToolBar#toolBar QPushButton:hover { background: @surfaceHi@; }
QToolBar#toolBar QToolButton:pressed, QToolBar#toolBar QPushButton:pressed { background: @selBg@; }
QToolBar#toolBar QToolButton:checked, QToolBar#toolBar QPushButton:checked { background: transparent; color: @text@; }
QToolBar#toolBar QToolButton:disabled, QToolBar#toolBar QPushButton:disabled { color: @muted@; background: transparent; }
/* A detail pane's action row uses the same quiet look (Worlds keeps its Play/Rename/Copy/Delete row). */
QPushButton#quietAction { background: transparent; border: 1px solid transparent; color: @text@; padding: 8px 10px; border-radius: @rSm@; }
QPushButton#quietAction:hover { background: @surfaceHi@; }
QPushButton#quietAction:pressed { background: @selBg@; }
QPushButton#quietAction:disabled { color: @muted@; background: transparent; }

/* ---- Inputs ---- */
QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser, QSpinBox, QDoubleSpinBox, QComboBox, QDateTimeEdit, QKeySequenceEdit {
    background: @fieldFill@; border: none; border-radius: @rSm@; padding: @inPadY@ @inPadX@; min-height: @inMinH@px; }
QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled { color: @muted@; background: @bg@; }
/* The notes page is one writing surface rather than a small field, so it gets room to breathe. */
QTextEdit#noteEditor { padding: 16px 18px; }
QComboBox QAbstractItemView { background: @popup@; border: none; border-radius: @rSm@; padding: 4px; selection-background-color: @selBg@; selection-color: @text@; outline: 0; }

/* ---- Lists / tables / trees ---- */
QListView, QListWidget, QTreeView, QTreeWidget, QTableView, QTableWidget { background: @glass@; alternate-background-color: transparent; border: none; border-radius: @rSm@; padding: 4px; gridline-color: transparent; }
QListView::item, QTreeView::item { padding: @itemPadY@ @itemPadX@; border-radius: @rXs@; }
/* A table row is one band, not a row of separate pills: no per-cell radius, no gridlines, so a
   selected row reads as a single continuous selection the way a macOS outline view does. */
QTableView::item, QTableWidget::item { padding: 0 @itemPadX@; border: none; border-radius: 0; }
QTreeView#treeView::item, QTreeView#treeView::branch { border: none; border-radius: 0; }
QTreeView#treeView::item { padding: 0 @itemPadX@; }
QListView::item:hover, QTreeView::item:hover, QTableView::item:hover { background: @surfaceHi@; }
QListView::item:selected, QTreeView::item:selected, QTableView::item:selected { background: @selBg@; color: @text@; }
QHeaderView { background: transparent; }
QHeaderView::section { background: @bg@; color: @muted@; border: none; border-bottom: 1px solid @border@; padding: 6px 8px; font-weight: 500; }
QTableCornerButton::section { background: @bg@; border: none; }

/* ---- Tabs ---- */
QTabWidget::pane { border: none; border-radius: @rMd@; top: -1px; background: @glass@; }
QTabBar { background: transparent; }
/* macOS tab view reads as quiet segments: a soft pill for the selected tab, no underline. */
QTabBar::tab { background: transparent; color: @muted@; padding: 6px 14px; margin: 2px 3px; border: 1px solid transparent; border-radius: @rSm@; }
QTabBar::tab:hover { color: @text@; }
QTabBar::tab:selected { color: @text@; background: @segFill@; border: 1px solid @segEdge@; font-weight: 600; }
QTabBar::tab:selected:hover { color: @text@; }

/* ---- Menus ---- */
QMenuBar { background: @rail@; padding: 3px; }
QMenuBar::item { background: transparent; padding: 5px 12px; border-radius: @rXs@; }
QMenuBar::item:selected { background: @surfaceHi@; }
/* No QMenu rule at all: a stylesheet rule for QMenu hands every row to QStyleSheetStyle, which then
   draws the labels itself - mnemonic underlines, selection to the panel edge, undimmed shortcuts.
   The panel and the rows are painted by ElysiumMarkStyle instead. */
/* Menu rows, separators, ticks and shortcuts are painted by ElysiumMarkStyle: a stylesheet cannot
   dim the shortcut column against the labels, drop the mnemonic underlines, or keep the selection
   inside the panel's padding, and the reference menus need all three. Leaving no QMenu::item rule
   is what hands the rows to the style. */

/* ---- Scrollbars ---- */
/* macOS overlay scrollbar: a thin grey capsule in a transparent track, no arrows, no groove. */
QScrollBar:vertical { background: transparent; width: 9px; margin: 2px 1px; }
QScrollBar:horizontal { background: transparent; height: 9px; margin: 1px 2px; }
QScrollBar::handle:vertical { background: @scrollHandle@; border-radius: 3.5px; min-height: 30px; margin: 0 1px; }
QScrollBar::handle:horizontal { background: @scrollHandle@; border-radius: 3.5px; min-width: 30px; margin: 1px 0; }
QScrollBar::handle:hover, QScrollBar::handle:pressed { background: @scrollHandleHi@; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }

/* ---- Progress / sliders ---- */
QProgressBar { background: @surface@; border: 1px solid @border@; border-radius: @rXs@; text-align: center; min-height: 18px; }
QProgressBar::chunk { background: @accent@; border-radius: @rXs@; }
QSlider { min-height: 20px; }
/* macOS slider: a 4px track with a round knob, not a chunky Material bar. */
QSlider::groove:horizontal { height: 4px; background: @border@; border-radius: 2px; }
QSlider::sub-page:horizontal { background: @accent@; border-radius: 2px; }
QSlider::handle:horizontal { background: @knobFill@; border: 1px solid @knobEdge@; width: 18px; height: 18px; margin: -8px 0; border-radius: 9px; }

/* ---- Misc ---- */
QStatusBar { background: @rail@; color: @muted@; }
QStatusBar::item { border: none; }
QSplitter::handle { background: transparent; }
QDialogButtonBox QPushButton { min-width: 84px; }
/* 2px of padding is what gives a checkbox room for its keyboard ring: the indicator fills the whole
   widget height otherwise, and a ring drawn outside it was clipped flat at the top and bottom. */
QCheckBox, QRadioButton { spacing: 8px; background: transparent; padding: 2px; }
/* No QSS indicator rules here on purpose: a stylesheet rule hands the indicator to QStyleSheetStyle,
   which paints a flat block with no tick. ElysiumMarkStyle draws the box, the tick and the radio dot. */
QDialogButtonBox QPushButton { border-radius: @pill@; padding: 0 20px; min-height: 30px; max-height: 30px; font-weight: 500; }
/* A stacked alert: full-width pills, the primary one light, the rest on a quiet graphite fill. */
QWidget#alertButtonStack QPushButton { background: #2C2C2E; color: @text@; border: 1px solid rgba(255,255,255,0.08); border-radius: 17px; padding: 0 16px; font-size: 13px; font-weight: 500; }
QWidget#alertButtonStack QPushButton:hover { background: #3A3A3C; }
QWidget#alertButtonStack QPushButton[primary="true"] { background: @primaryBg@; color: @primaryText@; border: 1px solid transparent; font-weight: 600; }
QCheckBox:disabled, QRadioButton:disabled { color: @muted@; }
QAbstractScrollArea { background: transparent; }
QScrollArea { border: none; }
QDockWidget { titlebar-close-icon: none; }
QDockWidget::title { background: @rail@; padding: 6px; }

/* ---- Main window: detail panel on the right, news strip at the bottom ---- */
EditableLabel, EditableLabel QLabel { padding: 6px 4px; font-size: 16px; font-weight: 400; border: none; background: transparent; }
QToolButton#changeIconButton { background: @surface@; border: none; border-radius: @rLg@; padding: 18px; }
QToolButton#changeIconButton:hover { background: @surfaceHi@; }
QToolBar#newsToolBar { background: @bg@; border-top: 1px solid @border@; padding: 4px 10px; }
QToolBar#newsToolBar QToolButton { background: transparent; border: none; color: @muted@; padding: 2px 6px; }

/* ---- Settings / instance page sidebar ---- */
QListView#pageSidebar { background: @glass@; border: none; border-radius: @rMd@; padding: 8px; min-width: 190px; }
QListView#pageSidebar::item { padding: @sidePadY@ @sidePadX@; margin: 2px 0; border-radius: @rSm@; }
QListView#pageSidebar::item:hover { background: @surfaceHi@; }
QListView#pageSidebar::item:selected { background: transparent; color: @text@; font-weight: 500; }
QLabel#pageHeader { color: @text@; font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 34px; }
QLabel#instShellName { color: @text@; font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 26px; }
QLabel#instShellSub { color: @textDim@; font-size: 12px; }
QWidget#instShellHead { background: transparent; }
QLabel#sheetTitle { color: @text@; font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 26px; }
QLabel#confirmBadge { background: rgba(214,106,106,0.16); border-radius: 12px; color: #D98C8C; font-size: 19px; font-weight: 700; }
QLabel#confirmBadgeNeutral { background: rgba(255,255,255,0.10); border-radius: 12px; color: @text@; font-size: 17px; font-weight: 600; }
QLabel#confirmTitle { color: @text@; font-size: 15px; font-weight: 600; }
QLabel#confirmBody { color: @muted@; font-size: 12px; }
/* Instance window: boxes around checkbox rows are not part of the main window's language. */
/* The instance window drops the box, so the group title needs its own row above the contents.
   Drawing it inside a zero-padding box put it straight on top of the first checkbox. */
InstanceWindow QGroupBox { background: transparent; border: none; padding: 0; margin-top: 22px; }
InstanceWindow QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 0; top: 0;
                                  padding: 0; color: @muted@; font-size: 11px; font-weight: 600; letter-spacing: 0.3px; }

/* ---- Elysium page chrome ---- */
QLabel#elysiumTitle { font-size: 20px; font-weight: 500; }
QLabel#elysiumSubtitle, QLabel[muted="true"] { color: @muted@; }
QLabel#libraryCount { font-family: "Manrope", "DejaVu Sans"; font-size: 11px; font-weight: 600; letter-spacing: 2.2px; color: @muted@; padding-left: 3px; }
QWidget#leftPane { background: transparent; border: none; }
/* The sidebar keeps its own translucent dark plane, so its labels stay readable when a bright
   backdrop or wallpaper sits behind the window. */
QWidget#sidebar { background: rgba(18,18,20,0.62); }
/* ---- Frost pass: every control is translucent glass with a light edge ---- */
QPushButton, QToolButton { background: @frost@; border: 1px solid transparent; }
QPushButton { background: @btnBg@; border: 1px solid @btnEdge@; }
QPushButton:hover, QToolButton:hover { background: @frostHi@; border-color: transparent; }
QPushButton:hover { border-color: @btnEdge@; }
QPushButton:pressed, QToolButton:pressed { background: @frost@; }
QToolButton:disabled { background: transparent; }
/* A disabled pill keeps its shape: dim text and a hairline outline, so it still reads as a button and
   the row does not change shape when it enables. */
QPushButton:disabled { background: transparent; border: 1px solid @border@; }
QPushButton:default, QPushButton[primary="true"] { background: @primaryBg@; color: @primaryText@; border: 1px solid transparent; }
QToolButton:checked { background: @selBg@; color: @text@; }
QLineEdit, QPlainTextEdit, QTextEdit, QTextBrowser, QSpinBox, QDoubleSpinBox, QComboBox, QDateTimeEdit, QKeySequenceEdit { background: @fieldFill@; border: none; }
QPlainTextEdit#logView { background: @logFill@; border: 1px solid @fieldEdge@; }
QFrame#hairline { background: @border@; border: none; }
QLineEdit:disabled, QSpinBox:disabled, QComboBox:disabled { background: transparent; }
QTabWidget::pane { background: @frost@; border: none; }
QProgressBar { background: @frost@; border: 1px solid @frostEdge@; }
/* A scroll handle is a plain faint fill with no outline: a 1px rim on a 5px capsule reads as a
   hollow ring rather than a handle. It brightens on hover. */
QScrollBar::handle:vertical, QScrollBar::handle:horizontal { background: @scrollHandle@; border: 0px solid transparent; border-radius: 2.5px; }
QHeaderView::section { background: @tableHead@; border: none; border-bottom: 1px solid @pillEdge@; padding: 6px 10px; font-size: 12px; font-weight: 600; color: @muted@; }
QGroupBox { background: @frost@; border: 1px solid transparent; border-radius: @rMd@; }
QListView, QListWidget, QTreeView, QTreeWidget, QTableView, QTableWidget { background: @fieldFill@; border: 1px solid @listEdge@; }
/* The instance window's page rail reads as the main window's rail: flat, no card, same pill. */
QListView#pageSidebar { background: @frost@; border: none; border-radius: @rMd@; padding: 8px 6px; }
QListView#pageSidebar::item:selected, QListView#pageSidebar::item:selected:active, QListView#pageSidebar::item:selected:!active { background: transparent; border: 1px solid transparent; color: @text@; font-weight: 600; }
QListView#pageSidebar::item:hover:!selected { background: rgba(255,255,255,26); border: 1px solid transparent; }
QListView#pageSidebar::item { border: 1px solid transparent; border-radius: 7px; padding: 3px 10px; margin: 1px 0; font-size: 13px; }
QFrame#elysiumCard, QFrame[card="true"] { background: @frost@; border: 1px solid transparent; border-radius: @rLg@; }
QToolBar { background: transparent; spacing: 3px; padding: 2px 0; }
QToolBar QToolButton { background: @frost@; border: 1px solid @frostEdge@; border-radius: @rSm@; padding: 5px 12px; }
QToolBar QToolButton:hover { background: @frostHi@; border-color: @accent@; }
QToolBar QToolButton:disabled { background: transparent; border-color: transparent; color: @muted@; }
QToolBar QToolButton:checked, QToolBar QToolButton:pressed { background: @selBg@; color: @text@; }
QPushButton#sidebarItem { background: transparent; border: 1px solid transparent; }
QPushButton#sidebarItem:hover { background: @frost@; border: 1px solid transparent; }
QPushButton#sidebarItem:checked { background: @rowSel@; border: 1px solid transparent; }
QWidget#sidebarUserChip, QPushButton#sidebarUserChip { background: transparent; border: 1px solid transparent; border-radius: @rMd@; text-align: left; padding: 0; min-height: 46px; max-height: 46px; }
QPushButton#sidebarUserChip:hover { background: @frost@; border: 1px solid transparent; }
QLabel#sidebarChevron { color: @muted@; font-size: 11px; background: transparent; }
QLabel#sidebarAvatar { background: @accent@; color: @accentText@; border-radius: 11px; font-size: 11px; font-weight: 600; }
QLabel#sidebarUserName { font-size: 12px; font-weight: 600; color: @text@; }
QLabel#sidebarUserSub { font-size: 10px; color: @muted@; }
QPushButton#tlClose, QPushButton#tlMin, QPushButton#tlZoom { border: 1px solid rgba(0,0,0,60); border-radius: 6px; min-width: 12px; max-width: 12px; min-height: 12px; max-height: 12px; padding: 0; }
QPushButton#tlClose { background: #ff5f57; }
QPushButton#tlMin { background: #febc2e; }
QPushButton#tlZoom { background: #28c840; }
QPushButton#tlClose:hover { background: #ff4136; }
QPushButton#tlMin:hover { background: #f5a623; }
QPushButton#tlZoom:hover { background: #1fae35; }
QLabel#windowTitle { font-size: 13px; font-weight: 600; color: @muted@; background: transparent; }
QComboBox QAbstractItemView { background: @popup@; border: 1px solid @frostEdge@; }

/* ---- Quiet macOS control geometry: combos, steppers, progress, headers ---- */
QComboBox { padding-right: 26px; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 26px; border: none; background: transparent; }
QComboBox::down-arrow { image: url(@chevron@); width: 12px; height: 8px; margin-right: 9px; }
QComboBox QAbstractItemView::item { padding: 5px 10px; border-radius: @rXs@; min-height: 20px; }
QProgressBar { background: rgba(255,255,255,0.16); border: none; border-radius: 3px; min-height: 6px; max-height: 6px; }
QProgressBar::chunk { background: @accent@; border-radius: 3px; }
QHeaderView::section { background: transparent; border: none; border-bottom: 1px solid @pillEdge@; padding: 8px 10px; font-size: 11px; font-weight: 600; color: @muted@; }
QHeaderView::section:hover { color: @text@; }
QTableView { gridline-color: transparent; }
QLabel#homeTitle { font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 34px; color: @text@; }
QLabel#homeSub { font-size: 13px; color: @muted@; }
QPushButton#homeRow, QPushButton#homeRowActive { background: transparent; border: 1px solid transparent; border-radius: @rSm@; text-align: left; min-height: 46px; }
QPushButton#homeRow:hover { background: @rowHover@; }
QPushButton#homeRowActive { background: @rowOn@; border: 1px solid transparent; }
QLabel#homeRowName { font-size: 14px; font-weight: 600; color: @text@; background: transparent; }
QPushButton#pillAction, QPushButton#heroGhostSmall, QPushButton#heroGhost { background: @pillBg@; border: 1px solid @pillEdge@; border-radius: @pill@; padding: 0 15px; min-height: 28px; max-height: 28px; color: @text@; font-size: 13px; font-weight: 500; }
QPushButton#pillAction:hover, QPushButton#heroGhostSmall:hover, QPushButton#heroGhost:hover { background: @pillHover@; }
/* The capsules line up with the sidebar wordmark's centre line, and sit 6px apart. */
QToolBar#topBar { background: transparent; border: none; spacing: 6px; padding: 30px 24px 13px 0; }
/* Floating capsules over the content: no bar behind them, a near-black fill, a thin outline,
   fully round, 34px high, 14px apart. */
QPushButton#topSearch { background: @pillBg@; border: 1px solid @pillEdge@; border-radius: 11px; padding: 0; min-width: 34px; max-width: 34px; min-height: 34px; max-height: 34px; }
QPushButton#topSearch:hover { background: @frostHi@; }
QLabel#keyChip { font-family: "Manrope", "DejaVu Sans"; font-size: 9px; letter-spacing: 1px; color: @text@; background: rgba(255,255,255,26); border: 1px solid rgba(255,255,255,30); border-radius: @rSm@; padding: 2px 6px; }
QPushButton#topAction { background: @pillBg@; border: 1px solid @pillEdge@; border-radius: 17px; padding: 0 16px; margin: 0 0 0 3px; min-height: 34px; max-height: 34px; font-size: 13px; font-weight: 500; color: @text@; }
QPushButton#topAction:hover { background: @pillHover@; }
QPushButton#topPrimary { background: @primaryBg@; color: @primaryText@; border: 1px solid transparent; border-radius: 17px; padding: 0 18px; min-height: 34px; max-height: 34px; font-size: 13px; font-weight: 600; }
QPushButton#topPrimary:hover { background: @primaryBg@; }
QLabel#heroEyebrow { font-size: 10px; letter-spacing: 1.6px; color: rgba(255,255,255,0.74); font-weight: 600; }
QLabel#heroName { font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 34px; color: #FFFFFF; }
QLabel#heroMeta { font-size: 12px; color: rgba(255,255,255,0.74); }
QPushButton#ghostPill { background: transparent; border: none; border-radius: 17px; padding: 0 18px; min-height: 34px; max-height: 34px; font-size: 13px; color: @text@; }
QPushButton#ghostPill:hover { background: rgba(255,255,255,0.08); }
QPushButton#shelfCard { background: rgba(255,255,255,0.035); border: 1px solid rgba(255,255,255,0.08); border-radius: 14px; text-align: left; padding: 0; }
QPushButton#shelfCard:hover { background: rgba(255,255,255,0.065); }
QPushButton#shelfCardActive { background: rgba(255,255,255,0.05); border: 1px solid rgba(255,255,255,0.22); border-radius: 14px; text-align: left; padding: 0; }
QLabel#shelfName { font-size: 13px; font-weight: 600; color: @text@; }
QLabel#shelfMeta { font-size: 11px; color: #9A9AA0; }
QLabel#tileKey { font-size: 10px; letter-spacing: 1.3px; color: #8A8A8E; font-weight: 600; }
QLabel#tileValue { font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 26px; color: @text@; }
QLabel#tileSub { font-size: 11px; color: #9A9AA0; }
QWidget#settingsHost { background: transparent; }
QWidget#settingsPanel { background: @panelBg@; border: 1px solid @panelEdge@; border-radius: 12px; }
QLabel#panelHead { font-size: 10px; letter-spacing: 1.4px; color: @muted@; font-weight: 600; padding-bottom: 4px; }
QWidget#settingsRow { background: transparent; border-top: 1px solid @rowDiv@; }
QWidget#settingsRow[first="true"] { border-top: 0; }
QLabel#rowLabel { font-size: 13px; color: @text@; }
QLabel#rowSub { font-size: 11px; color: @muted@; }
QLabel#rowValue { font-family: "Azeret Mono", monospace; font-size: 11px; color: @muted@; }
QPushButton#rowButton { background: @pillBg@; color: @text@; border: 1px solid @pillEdge@; border-radius: @pill@; padding: 0 14px; font-size: 12px; min-height: 24px; }
QPushButton#rowButton:hover { background: @pillHover@; }
QWidget#settingsPanel QComboBox { min-height: 24px; font-size: 12px; }
QPushButton#accentChip { border-radius: 10px; border: 1px solid rgba(255,255,255,0.18); }
QPushButton#accentChip[active="true"] { border: 2px solid rgba(255,255,255,0.85); }
QWidget#segmented { background: @segTrack@; border-radius: 8px; padding: 2px; }
QWidget#segIndicator { background: @segThumb@; border: 1px solid @segThumbEdge@; border-radius: 6px; }
QWidget#sideIndicator { background: @sideSel@; border-radius: 7px; }
QPushButton#segBtn { background: transparent; border: 0; border-radius: 6px; padding: 4px 12px; font-size: 12px; color: @segInk@; }
QPushButton#segBtn:checked { background: transparent; color: @segInkOn@; font-weight: 500; }  /* the SlideIndicator paints the fill */
QPushButton#segBtn:default { background: transparent; color: @segInk@; }
QPushButton#segBtn:default:checked { background: transparent; color: @segInkOn@; font-weight: 500; }
/* Keyboard-only focus ring. KbFocusFilter sets kbFocus from the focus reason, so a mouse press
   never paints it; the border is inset by dropping the padding a pixel so the pill keeps its size. */
QPushButton#segBtn:focus[kbFocus="true"] { border: 1px solid @focusRing@; padding: 3px 11px; }
QLabel#sidebarWordmark { font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 26px; color: @text@; padding: 0 8px; }
QLabel#sidebarSection { font-family: "Manrope", "DejaVu Sans"; font-size: 11px; font-weight: 600; letter-spacing: 0px; color: @sideHeader@; padding: 0 10px 4px 10px; }
QPushButton#sidebarSection { background: transparent; border: 0; border-radius: @rXs@; text-align: left; font-family: "Manrope", "DejaVu Sans"; font-size: 11px; font-weight: 600; letter-spacing: 0px; color: @sideHeader@; padding: 2px 10px 4px 10px; min-height: 16px; }
QPushButton#sidebarSection:hover { color: @text@; }
QPushButton#sidebarItem { background: transparent; border: 1px solid transparent; border-radius: 7px; text-align: left; padding: 0 10px; min-height: 24px; max-height: 24px; font-size: 13px; color: @text@; }
QPushButton#sidebarItem:hover { background: @frost@; }
QPushButton#sidebarItem:checked { background: transparent; border: 1px solid transparent; font-weight: 500; }  /* the SlideIndicator paints the fill */
QPushButton#sidebarItem:disabled { color: @muted@; background: transparent; }
QLabel#logoDot { background: @accent@; border-radius: @rMd@; border: 1px solid transparent; }
QLabel#monoLabel { font-family: "Manrope", "DejaVu Sans"; font-size: 10px; letter-spacing: 2px; color: @muted@; }
QLabel#monoAccent { font-family: "Manrope", "DejaVu Sans"; font-size: 11px; letter-spacing: 2px; color: @muted@; }
QLabel#splitTitle { font-family: "Crimson Pro", "Georgia", serif; font-size: 44px; font-weight: 300; color: @text@; }
QLabel#splitSub { font-size: 14px; color: @muted@; }
QPushButton#navLink, QPushButton#navLinkActive { background: transparent; border: 1px solid transparent; text-align: left; padding: 3px 0; font-family: "Manrope", "DejaVu Sans"; font-size: 13px; color: @muted@; }
QPushButton#navLinkActive { color: @text@; }
QPushButton#navLink:hover { color: @text@; background: transparent; }
QPushButton#heroPlay { background: @primaryBg@; color: @primaryText@; border: 1px solid transparent; border-radius: 16px; padding: 0 22px; min-height: 32px; max-height: 32px; font-size: 13px; font-weight: 600; }
QPushButton#heroPlay:hover { background: @primaryBg@; color: @primaryText@; }
QPushButton#heroPlay:disabled { background: @border@; color: @muted@; }
QPushButton#heroGhost { background: transparent; color: @text@; border: 1px solid @border@; border-radius: @rLg@; padding: 13px 26px; }
QPushButton#heroGhost:hover { background: @bg@; }
QPushButton#heroGhost:disabled { color: @muted@; }
QPushButton#heroGhostSmall { background: transparent; color: @text@; border: 1px solid @border@; border-radius: @rMd@; padding: 8px 18px; }
QLabel#glassPill { background: transparent; color: #ffffff; border: 1px solid transparent; padding: 7px 16px; font-family: "Manrope", "DejaVu Sans"; font-size: 10px; letter-spacing: 1px; }
QWidget#statCard QLabel { background: transparent; color: #ffffff; }
QLabel#statLabel { font-family: "Manrope", "DejaVu Sans"; font-size: 9px; letter-spacing: 2px; }
QLabel#statValue { font-family: "Crimson Pro", "Georgia", serif; font-size: 30px; font-weight: 300; }
QFrame#glassCard { background: @glassStrong@; border: 1px solid @glassBorder@; border-radius: @rLg@; }
QFrame#glassCard QLabel, QWidget#glassCard QLabel { background: transparent; color: @text@; }
QLabel#cardArt { background: rgba(18,79,92,40); border: 1px solid transparent; border-radius: @rMd@; }
QLabel#cardTitle { font-family: "Crimson Pro", "Georgia", serif; font-size: 21px; font-weight: 400; }
QToolButton#thumb { background: rgba(255,255,255,30); border: 2px solid rgba(255,255,255,60); border-radius: @rMd@; }
QToolButton#thumb:hover { background: rgba(255,255,255,100); }
QToolButton#thumb:checked { border-color: #ffffff; background: rgba(255,255,255,110); }
QPushButton#dot { padding: 0; min-width: 0; min-height: 0; background: rgba(255,255,255,120); border-radius: 4px; border: 1px solid transparent; }
QPushButton#dotActive { padding: 0; min-width: 0; min-height: 0; background: #ffffff; border-radius: 4px; border: 1px solid transparent; }
QFrame#detailCard { background: @glassStrong@; border: 1px solid @glassBorder@; border-radius: @rLg@; }
QFrame#detailCard QLabel { background: transparent; color: @text@; }
QFrame#detailCard QLabel#pill { background: @bg@; border: 1px solid transparent; color: @muted@; border-radius: 13px; padding: 4px 12px; font-size: 10px; letter-spacing: 1px; font-family: "Manrope", "DejaVu Sans"; }
QPushButton#pillLaunch { background: @pillBg@; color: @text@; border: 1px solid @pillEdge@; border-radius: 17px; padding: 0 20px; min-height: 34px; max-height: 34px; font-size: 13px; font-weight: 600; }
QPushButton#pillLaunch:hover { background: @pillHover@; }
QPushButton#pillLaunch:pressed { background: @border@; }
QPushButton#pillLaunch:disabled { background: @frost@; color: @muted@; border-color: transparent; }
QPushButton#roundAction { min-width: 52px; max-width: 52px; min-height: 52px; max-height: 52px; background: @surfaceHi@; color: @text@; border: 1px solid @border@; border-radius: @rLg@; padding: 0; }
QPushButton#roundAction:hover { background: @surfaceHi@; border-color: @frostEdge@; }
QPushButton#roundAction:disabled { color: @muted@; }
QPushButton#roundAction::menu-indicator { image: none; width: 0; }
QPushButton#pillSecondary { background: @bg@; color: @text@; border: 1px solid transparent; border-radius: @rMd@; padding: 8px 16px; }
QPushButton#pillSecondary:hover { background: @surfaceHi@; }
QPushButton#pillSecondary:disabled { color: @muted@; }
QPushButton#pillSecondary::menu-indicator { image: none; width: 0; }
QLabel#libraryTitle { font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 34px; font-weight: 400; letter-spacing: 0px; padding-bottom: 2px; }
QLineEdit#librarySearch { border-radius: @rMd@; padding: 8px 16px; min-width: 220px; background: transparent; border: none; }
QLabel#elysiumBadge { background: @badgeFill@; color: @badgeInk@; border-radius: 9px; padding: 1px 9px; font-size: 10px; font-weight: 600; letter-spacing: 0.8px; }
QFrame#emptyCard { background: @glass@; border: 1px solid @glassBorder@; border-radius: @rLg@; }
/* The empty state inside a content pane: the same surface the list itself draws, so an empty
   page and a populated one are the same card in the same place. */
QFrame#emptyListCard { background: @fieldFill@; border: 1px solid @listEdge@; border-radius: @rSm@; }
QLabel#emptyStateTitle { font-family: "Crimson Pro", "Georgia", serif; font-size: 24px; font-weight: 300; color: @text@; background: transparent; }
QLabel#emptyStateSub { font-size: 13px; color: @muted@; background: transparent; }
QLabel#emptyTitle { font-family: "Crimson Pro", "Georgia", serif; font-size: 26px; font-weight: 300; }
QWidget#dropOverlay { background: rgba(0,0,0,90); }
QFrame#dropCard { background: @glassStrong@; border: none; border-radius: @rLg@; }
QLabel#dropTitle { font-family: "Crimson Pro", "Georgia", serif; font-size: 26px; font-weight: 300; }
QFrame#commandCard { background: @cmdGlass@; border: 1px solid @glassBorder@; border-radius: @rLg@; }
QLineEdit#commandQuery { background: @frost@; border: 1px solid @frostEdge@; border-radius: @rMd@; padding: 10px 16px; font-size: 15px; }
QListWidget#commandList { background: transparent; border: none; border-radius: @rSm@; padding: 2px; }
QListWidget#commandList::item { padding: 8px 12px; border-radius: @rSm@; }
QListWidget#commandList::item { border: 1px solid transparent; }
QListWidget#commandList::item:selected { background: @frostHi@; border: 1px solid @frostEdge@; color: @text@; font-weight: 600; }
QFrame#confirmCard { background: @glassStrong@; border: 1px solid @glassBorder@; border-radius: @rLg@; }
QLabel#confirmTitle { font-family: "Crimson Pro", "Georgia", serif; font-size: 26px; font-weight: 400; }
QLabel#confirmBody { color: @muted@; font-size: 13px; }
QPushButton#dangerPill { background: @danger@; color: #ffffff; border: 1px solid transparent; border-radius: @rMd@; padding: 8px 18px; font-weight: 500; }
QPushButton#dangerPill:hover { background: @text@; color: @surface@; }
QFrame#toast { background: @glassStrong@; border: 1px solid @glassBorder@; border-radius: @rSm@; }
/* ---- Home: page header over separate floating cards ---- */
QWidget#homeColumn { background: transparent; }
QLabel#pageTitle { font-family: "Instrument Serif", "Crimson Pro", serif; font-size: 30px; color: @text@; background: transparent; }
QLabel#pageSub { font-size: 13px; color: @muted@; background: transparent; }
QLabel#heroName { font-family: "Crimson Pro", "Georgia", serif; font-size: 30px; font-weight: 400; color: @text@; background: transparent; }
QLabel#cardHead { font-size: 13px; font-weight: 600; color: @text@; background: transparent; }
QLabel#monoLabel, QLabel#monoAccent { background: transparent; }
QLabel#cardArt { background: transparent; border: 1px solid transparent; border-radius: @rLg@; }
/* ---- Checkboxes and radios: soft rounded boxes and circles, accent when on ---- */
QCheckBox, QRadioButton { spacing: 8px; }
/* ---- Downloads: a frosted list card whose rows are soft cards ---- */
QWidget#downloadList { background: @frost@; border: 1px solid @frostEdge@; border-radius: @rMd@; }
QWidget#downloadRow { background: @rowFill@; border: 1px solid transparent; border-radius: @rSm@; }
QWidget#downloadRow:hover { background: @rowHover@; }
QLabel#downloadHint { font-size: 12px; color: @muted@; background: transparent; }
QLabel#downloadName { font-size: 13px; font-weight: 500; color: @text@; background: transparent; }
/* ---- The vertical action column on instance pages: every row is a pill ---- */
QToolBar#actionsToolbar { background: transparent; border: none; padding: 30px 2px 8px 12px; spacing: 7px; }
QToolBar#actionsToolbar QToolButton { background: @pillBg@; border: 1px solid @pillEdge@; border-radius: @pill@; padding: 0 12px; min-height: 28px; max-height: 28px; color: @text@; font-size: 12px; font-weight: 500; }
QToolBar#actionsToolbar QToolButton:hover { background: @pillHover@; }
QToolBar#actionsToolbar QToolButton:disabled { background: transparent; border-color: @pillEdge@; color: @muted@; }
QToolBar#actionsToolbar::separator { background: @pillEdge@; height: 1px; margin: 4px 6px; }
/* ---- Enable/disable indicators in the resource tables: a soft rounded box, not a black glyph ---- */
QTreeView::indicator, QTableView::indicator, QListView::indicator { width: 15px; height: 15px; border-radius: 5px; border: 1px solid @pillEdge@; background: @pillBg@; }
QTreeView::indicator:checked, QTableView::indicator:checked, QListView::indicator:checked { background: @accent@; border: 1px solid @accent@; image: url(@checkAsset@); }
QTreeView::indicator:disabled, QTableView::indicator:disabled { background: transparent; border-color: @pillEdge@; }
/* The version page's package list already gets a mark from the base style; the stylesheet box
   lands on top of it and reads as a second check, so this one view keeps the native mark only. */
QTreeView#packageView::indicator { background: transparent; border: none; image: none; }
/* ---- In-stack instance pages: the card is the surface, the table is not ---- */
QWidget#pageCard QTableView, QWidget#pageCard QTreeView, QWidget#pageCard QListView, QWidget#pageCard QListWidget { background: transparent; border: none; padding: 0; }
QWidget#pageCard QHeaderView::section { background: @tableHead@; border: none; border-bottom: 1px solid @pillEdge@; padding: 7px 10px; }
QWidget#pageCard QLineEdit { background: @fieldFill@; border: none; border-radius: @rMd@; padding: 7px 12px; }
QWidget#pageCard QPushButton { background: @pillBg@; border: none; border-radius: @pill@; padding: 0 14px; min-height: 28px; max-height: 28px; font-size: 12px; font-weight: 500; }
QWidget#pageCard QPushButton:hover { background: @pillHover@; }
QPushButton#primaryPill { background: @primaryBg@; color: @primaryText@; border: 1px solid transparent; border-radius: @pill@; padding: 0 22px; min-height: 30px; max-height: 30px; font-size: 13px; font-weight: 600; }
QPushButton#primaryPill:hover { background: @primaryBg@; color: @primaryText@; }
QPushButton#primaryPill:disabled { background: @pillBg@; color: @muted@; }

QLabel#toastText { color: @text@; font-size: 13px; background: transparent; }
QPushButton#toastAction { background: @frost@; color: @text@; border: 1px solid transparent; border-radius: @rSm@; padding: 5px 14px; font-weight: 500; min-height: 18px; }
QPushButton#toastAction:hover { background: @text@; color: @surface@; }
QPushButton#toastClose { background: transparent; border: 1px solid transparent; color: @muted@; font-size: 15px; padding: 0; min-width: 22px; max-width: 22px; min-height: 22px; max-height: 22px; border-radius: 11px; }
QPushButton#toastClose:hover { background: @surfaceHi@; color: @text@; }
QFrame#glassCard, QFrame#detailCard, QFrame#emptyCard { background: @frost@; border: 1px solid @frostEdge@; border-radius: @rLg@; }

/* ---- Elysium final overrides ---- */
/* Qt scores a descendant selector by its subject only, so a rule like
   "QToolBar QToolButton" ties with the plain frost rules and the later one wins.
   Anything that has to beat the frost block lives here, at the end.
   The instance pages' action columns are WideBar toolbars; WideBar tags its
   buttons with the "widebar" property, so we can match them directly. */
/* The action column is inside the page now, so it takes no fill at all and no edge: the page glass
   runs under it. It scrolls when its actions outgrow the window. */
QToolBar#toolBar { background: transparent; border: none; padding: 10px 8px; spacing: 6px; }
QScrollArea#actionColumn, QScrollArea#actionColumn > QWidget > QWidget { background: transparent; border: none; }
/* A permanent bar made the column read as a widget rather than a list, so the handle stays out of
   sight until the pointer is on the bar itself. The wheel still scrolls the column. */
QScrollArea#actionColumn QScrollBar:vertical { background: transparent; width: 8px; margin: 6px 3px 6px 0; }
QScrollArea#actionColumn QScrollBar::handle:vertical { background: transparent; border-radius: 4px; min-height: 28px; }
QScrollArea#actionColumn QScrollBar::handle:vertical:hover { background: @scrollHandleHi@; }
QScrollArea#actionColumn QScrollBar::add-line:vertical, QScrollArea#actionColumn QScrollBar::sub-line:vertical { height: 0; }
QScrollArea#actionColumn QScrollBar::add-page:vertical, QScrollArea#actionColumn QScrollBar::sub-page:vertical { background: transparent; }
QToolBar#actionsToolbar { background: transparent; border: none; padding: 10px 8px; spacing: 6px; }
QToolBar#toolBar::separator, QToolBar#actionsToolbar::separator { background: @frostEdge@; height: 1px; margin: 5px 8px; }
QToolButton[widebar="true"] { background: @pillBg@; border: 1px solid @pillEdge@; border-radius: @pill@; padding: 4px 14px; min-height: 0px; max-height: 28px; color: @text@; font-size: 13px; font-weight: 500; }
QToolButton[widebar="true"]:hover { background: @pillHover@; border-color: @frostEdge@; }
QToolButton[widebar="true"]:pressed { background: @frostHi@; border-color: @frostEdge@; }
QToolButton[widebar="true"]:checked { background: @selBg@; border-color: @frostEdge@; }
QToolButton[widebar="true"]:disabled { background: transparent; color: @muted@; border-color: transparent; }
QToolBar QToolButton { padding: 4px 12px; min-height: 0px; }
QToolButton#qt_toolbar_ext_button { background: @frost@; border: 1px solid @frostEdge@; border-radius: @rSm@; }
QDialogButtonBox QPushButton { border-radius: @rSm@; padding: 0 20px; min-height: 30px; max-height: 30px; font-weight: 500; }
/* Message boxes are built by Qt itself, so they need their own sizing: without a width the
   text label wraps under the buttons instead of growing the sheet. */
/* An in-window sheet: a frosted card with rounded corners floating over a dimmed backdrop. */
/* A sheet card: near-black graphite, a 1px rim brighter than the fill, generous radius. */
QScrollArea#sheetScroll { background: @sheetCard@; border: 1px solid @sheetRim@; border-radius: 18px; }
/* A small message card sits alone over the dim, so in dark it takes a lifted fill; full-size sheets keep theirs. */
QScrollArea#sheetScroll[compactCard="true"] { background: @compactCard@; }
QPushButton[cardBtn="true"]:focus[kbFocus="true"] { border: 2px solid @focusRing@; }
QScrollArea#sheetScroll > QWidget > QWidget { background: transparent; }
QDialog#sheetBody { background: transparent; border: none; }
/* ---- New instance wizard (mockup B): one glass card, numbered steps down the rail ---- */
QDialog#sheetBody[wizCard="true"] { background: rgba(28,29,32,0.88); border: 1px solid @sheetRim@; border-radius: 18px; }
QWidget#wizRail { background: transparent; border-right: 1px solid @rowDiv@; }
QWidget#wizBody { background: transparent; }
QWidget#wizStep { background: transparent; }
QLabel#wizStepNum { min-width: 22px; max-width: 22px; min-height: 22px; max-height: 22px; border-radius: 11px; background: rgba(255,255,255,0.14); color: @text@; font-size: 11px; }
QLabel#wizStepText { background: transparent; color: @muted@; font-size: 13px; }
QWidget#wizStep[active="true"] QLabel#wizStepNum { background: #EDEDEF; color: #141416; font-weight: 600; }
QWidget#wizStep[active="true"] QLabel#wizStepText { color: @text@; font-weight: 600; }
QLineEdit#bigField, QLineEdit#bigField:focus { min-height: 46px; border-radius: 12px; font-size: 16px; padding: 0 16px; border: none; }
NewInstanceDialog QPushButton#ghostPill { border: none; }
/* Sources: one panel of hairline rows, the Settings-section shape. */
QWidget#sourcePanel { background: rgba(255,255,255,0.055); border: none; border-radius: 14px; }
QStackedWidget#aboutStack { background: transparent; border: none; }
QWidget#creditRow { background: transparent; border-top: 1px solid @rowDiv@; }
QWidget#creditRow[first="true"] { border-top: 0; }
QTextBrowser#sheetText { background: transparent; border: none; color: @text@; font-size: 12px; padding: 12px 16px; selection-background-color: rgba(255,255,255,0.18); }
QTextBrowser#sheetText QScrollBar:vertical { background: transparent; border: none; width: 8px; margin: 6px 4px 6px 0; }
QTextBrowser#sheetText QScrollBar::handle:vertical { background: rgba(255,255,255,0.18); border-radius: 4px; min-height: 24px; }
QTextBrowser#sheetText QScrollBar::add-line:vertical, QTextBrowser#sheetText QScrollBar::sub-line:vertical { height: 0; }
QTextBrowser#sheetText QScrollBar::add-page:vertical, QTextBrowser#sheetText QScrollBar::sub-page:vertical { background: transparent; }
QPushButton#srcRow { background: transparent; border: none; border-top: 1px solid @rowDiv@; border-radius: 0; text-align: left; padding: 10px 16px; min-height: 22px; font-size: 13px; color: @text@; }
QPushButton#srcRow[first="true"] { border-top: 0; border-top-left-radius: 13px; border-top-right-radius: 13px; }
QPushButton#srcRow[last="true"] { border-bottom-left-radius: 13px; border-bottom-right-radius: 13px; }
/* SourceRowButton paints the row's hover, selected fill and hairline itself; the sheet only carries
   the metrics. A QSS fill here was unreliable: the renderer painted the state backgrounds for the
   row and an opaque native face behind :checked. */
QPushButton#srcRow:hover, QPushButton#srcRow:checked, QPushButton#srcRow:default { background: transparent; }
QPushButton#srcRow:disabled { color: @muted@; background: transparent; }
/* Version step: filters as pills, version lists as panels of hairline rows. */
QCheckBox#filterPill { spacing: 0; padding: 5px 13px; min-height: 24px; border-radius: 13px; background: rgba(255,255,255,0.06); border: none; color: #B4B4BA; font-size: 12px; }
QCheckBox#filterPill::indicator { width: 0; height: 0; }
QLineEdit#verSearch, QLineEdit#verSearch:focus { border: none; }
QCheckBox#filterPill:hover { background: rgba(255,255,255,0.10); }
QCheckBox#filterPill:checked { background: rgba(255,255,255,0.16); color: #EDEDEF; }
QTreeView#verList { background: rgba(255,255,255,0.045); border: none; border-radius: 14px; padding: 4px; }
QTreeView#verList::item { background-color: transparent; border: none; }
QTreeView#verList QScrollBar:vertical { background: transparent; border: none; width: 8px; margin: 6px 4px 6px 0; }
QTreeView#verList QScrollBar::handle:vertical { background: rgba(255,255,255,0.18); border-radius: 4px; min-height: 24px; }
QTreeView#verList QScrollBar::add-line:vertical, QTreeView#verList QScrollBar::sub-line:vertical { height: 0; }
QTreeView#verList QScrollBar::add-page:vertical, QTreeView#verList QScrollBar::sub-page:vertical { background: transparent; }
QLabel#reviewValue { background: transparent; color: @text@; font-size: 13px; }
QDialog#sheetCard QGroupBox { margin-top: 6px; }
/* Inside the settings sheet every action is a pill, the way the mockup draws Browse and Open Folder. */
QDialog#sheetCard QPushButton { border-radius: @pill@; padding: 0 14px; min-height: 26px; }
QDialog#sheetCard QPushButton:default { padding: 0 20px; min-height: 30px; }
QDialog#sheetCard QComboBox, QDialog#sheetCard QLineEdit, QDialog#sheetCard QSpinBox { min-height: 26px; border-radius: @rSm@; }
/* Steppers: macOS-style stacked buttons split by a hairline, inset 1px so the field's radius stays clean. */
/* The step buttons are inset 3px so their corners sit inside the field's 10px arc: at 1px they
   squared off the field's rounded right end, and the divider between them ran the full height. */
QDialog#sheetCard QAbstractSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 18px; margin: 3px 3px 0 0; background: rgba(255,255,255,0.06); border: none; border-top-left-radius: 6px; border-top-right-radius: 6px; }
QDialog#sheetCard QAbstractSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 18px; margin: 0 3px 3px 0; background: rgba(255,255,255,0.06); border: none; border-bottom-left-radius: 6px; border-bottom-right-radius: 6px; }
QDialog#sheetCard QAbstractSpinBox::up-button:hover, QDialog#sheetCard QAbstractSpinBox::down-button:hover { background: rgba(255,255,255,0.12); }
QDialog#sheetCard QAbstractSpinBox::up-button:pressed, QDialog#sheetCard QAbstractSpinBox::down-button:pressed { background: rgba(255,255,255,0.18); }
/* A message box is its own top-level window. A radius there only reads as clean when the window is
   translucent and a compositor is running behind it, so the sheet stays square and takes the same
   hairline edge as the cards. */
QMessageBox { background: @popup@; border: 1px solid @glassBorder@; border-radius: 16px; padding: 14px 16px; }
QMessageBox QLabel { color: @text@; background: transparent; font-size: 13px; }
QMessageBox QPushButton { border-radius: @rSm@; padding: 0 20px; min-width: 88px; min-height: 30px; max-height: 30px; font-weight: 500; }
/* Check and radio marks: an unchecked control has to be visible on the glass. */
)QSS";
    QString s = QString::fromUtf8(tmpl);
    auto sub = [&s](const char* token, const QColor& c) { s.replace(QString("@%1@").arg(token), c.name()); };
    auto mixc = [](const QColor& a, const QColor& b, double f) { return QColor(int(a.red() + (b.red() - a.red()) * f), int(a.green() + (b.green() - a.green()) * f), int(a.blue() + (b.blue() - a.blue()) * f)); };
    QColor sec = QColor::fromHsl((p.accent.hslHue() + 40) % 360, p.accent.hslSaturation(), p.dark ? 90 : 190);
    // Panels and cards are neutral glass. The accent never fills a surface: it is reserved for
    // small active controls (checked marks, the primary button, focus rings).
    sub("bgA", mixc(p.bg, p.dark ? QColor(255, 255, 255) : QColor(0, 0, 0), p.dark ? 0.05 : 0.03));
    sub("bgB", mixc(p.bg, p.dark ? QColor(255, 255, 255) : QColor(0, 0, 0), p.dark ? 0.09 : 0.06));
    auto subs = [&s](const char* token, const QString& v) { s.replace(QString("@%1@").arg(token), v); };
    auto rgba = [](const QColor& c, int a) { return QString("rgba(%1,%2,%3,%4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(a); };
    {
        const double d = densityScale();
        auto px = [d](double v) { return QString::number(qMax(1, int(std::lround(v * d)))); };
        subs("btnPadY", px(6));
        subs("btnPadX", px(14));
        subs("btnMinH", px(20));
        subs("inPadY", px(5));
        subs("inPadX", px(9));
        subs("chevron", elysiumChevronAsset(p.muted));
        // One ring weight for the whole app: inputs, segmented buttons and switches all use it.
        subs("focusRing", p.dark ? QString("rgba(255,255,255,200)") : QString("rgba(0,0,0,150)"));
        subs("logFill", p.dark ? QString("rgba(0,0,0,70)") : QColor(int(p.bg.red() * 0.94), int(p.bg.green() * 0.94), int(p.bg.blue() * 0.94)).name());
        subs("inMinH", px(20));
        subs("itemPadY", px(5));
        subs("itemPadX", px(6));
        subs("sidePadY", px(6));
        subs("sidePadX", px(12));
        subs("menuPadY", px(5));
        subs("groupPadY", px(14));
        subs("groupPadX", px(12));
        subs("groupPadBot", px(10));
    }
    // fully rounded: vern asked for round buttons, not rounded rectangles
    subs("pill", "14px");
    // pill buttons and sidebar selection, macOS/native-settings language: white pill on light,
    // frosted white wash on dark, and a solid dark (light theme) / near-white (dark theme) primary.
    subs("pillBg", p.dark ? "rgba(255,255,255,24)" : "rgba(255,255,255,236)");
    subs("pillHover", p.dark ? "rgba(255,255,255,44)" : "rgba(255,255,255,255)");
    subs("btnBg", p.dark ? QString("rgba(255,255,255,22)") : QString("rgba(255,255,255,236)"));
    subs("btnEdge", p.dark ? QString("transparent") : QString("rgba(0,0,0,18)"));
    subs("listEdge", p.dark ? QString("rgba(255,255,255,54)") : QString("rgba(0,0,0,18)"));
    subs("pillEdge", p.dark ? "rgba(255,255,255,30)" : "rgba(0,0,0,18)");
    subs("primaryBg", p.dark ? "#f2f4f8" : "#111318");
    subs("primaryText", p.dark ? "#111318" : "#ffffff");
    subs("rowSel", p.dark ? "rgba(255,255,255,44)" : "rgba(255,255,255,242)");
    subs("rowHover", p.dark ? "rgba(255,255,255,20)" : "rgba(0,0,0,12)");
    subs("rowFill", p.dark ? "rgba(255,255,255,10)" : "rgba(0,0,0,6)");
    subs("scrollHandle", rgba(p.text, p.dark ? 46 : 58));
    subs("rowOn", p.dark ? "rgba(255,255,255,44)" : "rgba(0,0,0,20)");
    subs("tableHead", p.dark ? "rgba(255,255,255,16)" : "rgba(0,0,0,12)");
    // Settings panels: a card tinted against the window, a hairline between rows, and a divider
    // that stays visible on both appearances.
    subs("panelBg", p.dark ? QStringLiteral("rgba(255,255,255,0.045)") : QStringLiteral("rgba(255,255,255,0.62)"));
    subs("panelEdge", p.dark ? QStringLiteral("rgba(255,255,255,0.07)") : QStringLiteral("rgba(0,0,0,0.09)"));
    subs("segTrack", p.dark ? QStringLiteral("#262626") : QStringLiteral("rgba(0,0,0,0.07)"));
    subs("segThumb", p.dark ? QStringLiteral("#3A3A39") : QStringLiteral("#FFFFFF"));
    subs("segThumbEdge", p.dark ? QStringLiteral("transparent") : QStringLiteral("rgba(0,0,0,0.12)"));
    subs("segInk", p.dark ? QStringLiteral("#B4B4BA") : QStringLiteral("#5C5C62"));
    subs("segInkOn", p.dark ? QStringLiteral("#EDEDEF") : QStringLiteral("#111113"));
    subs("rowDiv", p.dark ? QStringLiteral("rgba(255,255,255,0.055)") : QStringLiteral("rgba(0,0,0,0.06)"));

    subs("rXs", QString::number(Tokens::radiusXs) + "px");
    subs("rSm", QString::number(Tokens::radiusSm) + "px");
    subs("rMd", QString::number(Tokens::radiusMd) + "px");
    subs("rLg", QString::number(Tokens::radiusLg) + "px");
    {
        const double ps = panelScale();
        auto tier = [ps](int a) { return qBound(0, int(std::lround(a * ps)), 255); };
        subs("glassStrong", rgba(p.surface, tier(p.dark ? Tokens::glassStrongAlphaDark : Tokens::glassStrongAlphaLight)));
        // A sheet is a near-opaque card in macOS: content behind it must not read through the text.
        subs("sheetFill", rgba(p.surface, p.dark ? 247 : 250));
        subs("sideSel", p.dark ? QStringLiteral("rgba(255,255,255,0.12)") : rgba(p.border, 150));
        subs("sideHeader", p.dark ? QStringLiteral("#A0A0A5") : rgba(p.muted, 255));
        subs("compactCard", p.dark ? QStringLiteral("#2A2A2C") : rgba(p.surface, 252));
        subs("sheetCard", p.dark ? QStringLiteral("#1A1A1B") : rgba(p.surface, 252));
        subs("sheetRim", p.dark ? QStringLiteral("rgba(255,255,255,0.16)") : rgba(p.border, 200));
        // A field needs a visible bed and edge on both appearances: white on white is not a field.
        subs("fieldFill", p.dark ? QString("rgba(255,255,255,18)") : elysiumFieldTint(p.bg));
        subs("fieldEdge", p.dark ? QString("rgba(255,255,255,54)") : QString("rgba(0,0,0,48)"));
        subs("scrollHandle", p.dark ? QString("rgba(255,255,255,60)") : QString("rgba(0,0,0,58)"));
        subs("scrollHandleHi", p.dark ? QString("rgba(255,255,255,96)") : QString("rgba(0,0,0,90)"));
        subs("knobFill", p.dark ? QString("#e8e8ea") : QString("#ffffff"));
        subs("knobEdge", p.dark ? QString("rgba(0,0,0,90)") : QString("rgba(0,0,0,40)"));
        // The tab pill was 10% white on a dark sheet, which read as no selection at all. It is the
        // segmented control's fill plus a hairline, so a selected tab is legible at a glance.
        subs("segFill", p.dark ? QString("rgba(255,255,255,46)") : QString("rgba(0,0,0,20)"));
        subs("segEdge", p.dark ? QString("rgba(255,255,255,30)") : QString("rgba(0,0,0,26)"));
        subs("textDim", p.dark ? QString("rgba(255,255,255,150)") : QString("rgba(0,0,0,150)"));
        subs("segEdge", p.dark ? QString("rgba(255,255,255,34)") : QString("rgba(0,0,0,16)"));
        subs("boxFill", rgba(p.surfaceHi, p.dark ? 110 : 190));
        subs("boxEdge", rgba(p.border, p.dark ? 150 : 210));
        subs("badgeFill", rgba(p.accent, p.dark ? 46 : 38));
        subs("badgeInk", p.accent.name());
        subs("glass", rgba(p.surface, tier(p.dark ? Tokens::glassAlphaDark : Tokens::glassAlphaLight)));
        const int wa = int(std::lround(windowAlpha() * 255));
        // The command bar carries its own translucency: it is a floating surface over the page, not a panel.
        {
            const QVariant cv = APPLICATION && APPLICATION->settings() ? APPLICATION->settings()->get("CommandBarOpacity") : QVariant();
            const QByteArray envOp = qgetenv("ELYSIUM_CMD_OPACITY");
            int cmdOp = cv.isValid() ? qBound(35, cv.toInt(), 100) : 97;
            if (!envOp.isEmpty())
                cmdOp = qBound(35, envOp.toInt(), 100);  // screenshot hook, like ELYSIUM_NOFX
            subs("cmdGlass", rgba(p.surfaceHi, int(std::lround(cmdOp / 100.0 * 255.0))));
        }
        // macOS dark mode has no coloured wash in the window: it is near-neutral graphite, with only the
        // faintest lift towards the rail. Light keeps a whisper of the accent.
        if (p.dark) {
            subs("winA", rgba(p.bg, wa));
            subs("winB", rgba(mixc(p.bg, p.rail, 0.45), wa));
        } else {
            // No accent in the window wash: light glass is neutral too, so the only colour in the
            // app is on controls that are actually on.
            subs("winA", rgba(p.bg, wa));
            subs("winB", rgba(mixc(p.bg, p.rail, 0.18), wa));
        }
    }
    subs("popup", rgba(p.surface, popupTranslucent() ? 208 : 255));
    subs("frost", p.dark ? QString("rgba(255,255,255,22)") : QString("rgba(255,255,255,150)"));
    subs("frostHi", p.dark ? QString("rgba(255,255,255,42)") : QString("rgba(255,255,255,215)"));
    // Selection is a neutral frost lift; the accent stays on controls, never on a row.
    subs("selBg", p.dark ? QString("rgba(255,255,255,44)") : QString("rgba(0,0,0,26)"));
    // Text selection in inputs is the one place the accent may tint: a low-alpha wash, not a fill.
    subs("selText", QString("rgba(%1,%2,%3,%4)")
                        .arg(p.accent.red())
                        .arg(p.accent.green())
                        .arg(p.accent.blue())
                        .arg(p.dark ? 110 : 70));
    subs("frostEdge", p.dark ? QString("rgba(255,255,255,46)") : QString("rgba(255,255,255,235)"));
    subs("glassBorder", p.dark ? QString("rgba(255,255,255,40)") : QString("rgba(255,255,255,230)"));
    // The display face is the user's choice, so every serif stack has to resolve to it: a rule that
    // names Instrument Serif first would otherwise keep it when the choice is Crimson Pro or DM
    // Serif Display, and the hero would wear one face while the page titles wore another.
    const QString faceToken = QStringLiteral("\u0001display\u0001");
    s.replace("\"Instrument Serif\", \"Crimson Pro\"", faceToken);
    s.replace("\"Crimson Pro\"", faceToken);
    s.replace(faceToken, "\"" + displayFont() + "\"");
    s.replace("\"Azeret Mono\"", "\"" + monoFont() + "\"");
    sub("bg", p.bg);
    sub("rail", p.rail);
    sub("surfaceHi", p.surfaceHi);
    sub("accent2", p.accent.darker(p.dark ? 170 : 150));
    sub("surface", p.surface);
    sub("border", p.border);
    sub("text", p.text);
    sub("muted", p.muted);
    sub("accentText", p.accentText);
    // A light accent needs a dark tick: a white tick on a white box is an empty box.
    subs("checkAsset", QString(p.accent.lightnessF() > 0.62 ? ":/elysium/check_dark.png" : ":/elysium/check.png"));
    sub("accent", p.accent);
    sub("danger", p.danger);
    if (qEnvironmentVariableIsSet("ELYSIUM_DUMP_QSS")) {
        QFile f(QString::fromLocal8Bit(qgetenv("ELYSIUM_DUMP_QSS")));
        if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
            f.write(s.toUtf8());
    }
    return s;
}

void ElysiumTheme::paintWindowBase(QWidget* w, double minAlpha)
{
    if (!translucent() || !APPLICATION || !APPLICATION->settings())
        return;
    // Looking the theme up walks every installed theme with a dynamic_cast, so do it once per theme id,
    // not on every repaint.
    const QString want = APPLICATION->settings()->get("ApplicationTheme").toString();
    static QString cachedId;
    static ElysiumPalette cachedPal;
    static bool cachedFound = false;
    if (want != cachedId) {
        cachedId = want;
        cachedFound = false;
        for (ITheme* t : APPLICATION->themeManager()->getValidApplicationThemes()) {
            auto* ely = dynamic_cast<ElysiumTheme*>(t);
            if (ely && t->id() == want) {
                cachedPal = ely->palette();
                cachedFound = true;
                break;
            }
        }
    }
    if (!cachedFound)
        return;
    const ElysiumPalette& pal = cachedPal;

    const int wa = int(std::lround(std::max(ElysiumTheme::windowAlpha(), minAlpha) * 255.0));
    const double k = pal.dark ? 0.45 : 0.18;
    QColor a = pal.bg;
    a.setAlpha(wa);
    QColor b(int(std::lround(a.red() + (pal.rail.red() - a.red()) * k)),
             int(std::lround(a.green() + (pal.rail.green() - a.green()) * k)),
             int(std::lround(a.blue() + (pal.rail.blue() - a.blue()) * k)), wa);

    QPainter painter(w);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(w->rect()), 16, 16);
    painter.setClipPath(clip);
    QLinearGradient g(0, 0, w->width(), w->height());
    g.setColorAt(0.0, a);
    g.setColorAt(1.0, b);
    painter.fillRect(w->rect(), g);
}
