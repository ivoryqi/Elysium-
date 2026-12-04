// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2025 TheKodeToad <TheKodeToad@proton.me>
 *  Copyright (C) 2022 Tayou <git@tayou.org>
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

#include <QTimer>
#include "ui/widgets/InkQss.h"
#include "AppearanceWidget.h"
#include "ui/widgets/EdgeFilter.h"
#include <QCheckBox>
#include <QColorDialog>
#include "ui_AppearanceWidget.h"

#include <DesktopServices.h>
#include <QGraphicsOpacityEffect>
#include "BuildConfig.h"
#include <QPainter>
#include <QPixmap>
#include "ui/themes/ElysiumTheme.h"
#include "Backdrops.h"
#include "ToastStack.h"
#include "InkCheckBox.h"
#include "DripSlider.h"
#include "ToggleSwitch.h"
#include "SlideIndicator.h"
#include "ui/themes/ElysiumTokens.h"
#include <QAbstractScrollArea>
#include <QComboBox>
#include <QFileDialog>
#include <memory>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>
#include "ui/themes/ITheme.h"
#include "ui/themes/ThemeManager.h"

#include <Application.h>
#include "settings/SettingsObject.h"

namespace {
class BackdropPreview : public QWidget {
   public:
    BackdropPreview(QWidget* parent) : QWidget(parent) { setFixedHeight(130); }
    void paintEvent(QPaintEvent*) override
    {
        auto* st = APPLICATION->settings();
        const QPalette pal = QApplication::palette();
        const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        QPainterPath cp;
        cp.addRoundedRect(QRectF(rect()), 18, 18);
        p.setClipPath(cp);
        p.fillRect(rect(), pal.color(QPalette::Active, QPalette::Base));
        const QString kind = st->get("BackdropKind").toString();
        if (kind.isEmpty() || kind == "none") {
            // No art is a real choice, so say so instead of leaving a hole in the panel.
            QPen pen(pal.color(QPalette::Active, QPalette::Mid), 1, Qt::DashLine);
            pen.setDashPattern({ 3, 3 });
            p.setPen(pen);
            p.setBrush(Qt::NoBrush);
            p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 18, 18);
            p.setPen(pal.color(QPalette::Disabled, QPalette::WindowText));
            p.drawText(rect(), Qt::AlignCenter, tr("No backdrop"));
            return;
        }
        p.setOpacity(st->get("BackdropOpacity").toInt() / 100.0);
        Backdrops::paint(p, QRectF(rect()), kind, dark, 0.0, st->get("BackdropImage").toString());
    }
};
}  // namespace

/// A settings page scrolls. A combo box under the pointer otherwise swallows the wheel and changes
/// a setting by accident - scrolling this page used to switch the whole theme.
class WheelGuard : public QObject {
   public:
    using QObject::QObject;

   protected:
    bool eventFilter(QObject* obj, QEvent* ev) override
    {
        if (ev->type() == QEvent::Wheel) {
            auto* w = qobject_cast<QWidget*>(obj);
            if (w && !w->hasFocus()) {
                QWidget* p = w->parentWidget();
                while (p && !qobject_cast<QAbstractScrollArea*>(p))
                    p = p->parentWidget();
                if (auto* area = qobject_cast<QAbstractScrollArea*>(p))
                    QCoreApplication::sendEvent(area->viewport(), ev);
                return true;
            }
        }
        return QObject::eventFilter(obj, ev);
    }
};

AppearanceWidget::AppearanceWidget(bool themesOnly, QWidget* parent)
    : QWidget(parent), m_ui(new Ui::AppearanceWidget), m_themesOnly(themesOnly)
{
    m_ui->setupUi(this);

    connect(m_ui->enableCatCheckBox, &QCheckBox::toggled, m_ui->catSettingsBox, &QWidget::setEnabled);

    // ---- Elysium: Appearance, laid out like the approved settings sheet: panels of control rows ----
    {
        auto* st = APPLICATION->settings();
        auto* host = new QWidget(this);
        host->setObjectName("settingsHost");
        auto* cols = new QHBoxLayout(host);
        cols->setContentsMargins(0, 0, 0, 0);
        cols->setSpacing(16);
        auto* leftCol = new QVBoxLayout();
        leftCol->setSpacing(16);
        auto* rightCol = new QVBoxLayout();
        rightCol->setSpacing(16);
        cols->addLayout(leftCol, 1);
        cols->addLayout(rightCol, 1);

        QList<QVBoxLayout*> panels;
        auto panel = [&](QVBoxLayout* col, const QString& title) {
            // Caption above the card, the way every other page of the sheet draws one, rather than
            // inside it: the card then holds only its rows.
            auto* block = new QWidget(host);
            auto* bl = new QVBoxLayout(block);
            bl->setContentsMargins(0, 0, 0, 0);
            bl->setSpacing(6);
            auto* head = new QLabel(title.toUpper(), block);
            head->setObjectName("groupCaption");
            setInkStyle(head, "color:rgba(255,255,255,0.58);font-size:11px;font-weight:600;letter-spacing:1px;"
                                "background:transparent;padding:0 0 0 4px;font-family:\"" + ElysiumTheme::monoFont() + "\";");
            // The mono and sans fonts have different line heights; a fixed height keeps the cards where
            // they sit whichever font the setting picks.
            head->setFixedHeight(16);
            bl->addWidget(head);
            auto* p = new QWidget(block);
            p->setObjectName("settingsPanel");
            auto* pv = new QVBoxLayout(p);
            pv->setContentsMargins(14, 12, 14, 12);
            pv->setSpacing(0);
            bl->addWidget(p);
            col->addWidget(block);
            panels.append(pv);
            return pv;
        };
        auto row = [](QVBoxLayout* pv, const QString& label, const QString& sub, QWidget* control) {
            auto* parent = pv->parentWidget();
            auto* r = new QWidget(parent);
            r->setObjectName("settingsRow");
            r->setProperty("first", pv->count() <= 1);
            auto* rl = new QHBoxLayout(r);
            rl->setContentsMargins(0, 9, 0, 9);
            rl->setSpacing(12);
            auto* lc = new QVBoxLayout();
            lc->setSpacing(1);
            auto* l = new QLabel(label, r);
            l->setObjectName("rowLabel");
            lc->addWidget(l);
            if (!sub.isEmpty()) {
                auto* s2 = new QLabel(sub, r);
                s2->setObjectName("rowSub");
                lc->addWidget(s2);
            }
            rl->addLayout(lc, 1);
            rl->addWidget(control, 0, Qt::AlignVCenter);
            pv->addWidget(r);
            return r;
        };
        auto sliderRow = [&](QVBoxLayout* pv, const QString& label, const QString& sub, const char* key, int lo, int hi,
                             const QString& suffix, std::function<void(int)> extra = nullptr) {
            auto* parent = pv->parentWidget();
            auto* wrap = new QWidget(parent);
            auto* wl = new QHBoxLayout(wrap);
            wl->setContentsMargins(0, 0, 0, 0);
            wl->setSpacing(12);
            auto* sl = new QSlider(Qt::Horizontal, wrap);
            sl->setRange(lo, hi);
            const QVariant cur = st->get(key);
            const int v0 = cur.isValid() ? qBound(lo, cur.toInt(), hi) : hi;
            sl->setValue(v0);
            sl->setFixedWidth(96);
            auto* val = new QLabel(QString::number(v0) + suffix, wrap);
            val->setObjectName("rowValue");
            val->setFixedWidth(42);
            // Fixed, not left to the row: a row that was short on width squeezed this wrapper below its
            // own minimum and the knob at 100% ended up on top of the value text.
            wrap->setFixedWidth(96 + 12 + 42);
            val->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            wl->addWidget(sl);
            wl->addWidget(val);
            row(pv, label, sub, wrap);
            connect(sl, &QSlider::valueChanged, this, [key, val, suffix, extra](int x) {
                val->setText(QString::number(x) + suffix);
                APPLICATION->settings()->set(key, x);
                // A backdrop slider only repaints its own preview; everything else re-renders the theme.
                if (extra)
                    extra(x);
                else
                    APPLICATION->themeManager()->applyCurrentlySelectedTheme();
            });
            return sl;
        };

        // ---- Window
        auto* wp = panel(leftCol, tr("Window"));
        sliderRow(wp, tr("Window opacity"), tr("Desktop showing through"), "WindowOpacity", Tokens::windowOpacityMin, 100, "%");
        sliderRow(wp, tr("Panel opacity"), tr("Sidebar, cards, top bar"), "PanelOpacity", Tokens::panelOpacityMin, 100, "%");
        sliderRow(wp, tr("Glass blur"), tr("Blur behind the window"), "GlassBlur", 0, Tokens::glassBlurMax, " px");
        {
            auto* sw = new ToggleSwitch(wp->parentWidget());
            sw->setChecked(!st->get("WindowTranslucent").toBool(), false);
            row(wp, tr("Reduce transparency"), tr("Solid surfaces, no blur"), sw);
            connect(sw, &ToggleSwitch::toggled, this, [](bool on) {
                APPLICATION->settings()->set("WindowTranslucent", !on);
                APPLICATION->themeManager()->applyCurrentlySelectedTheme();
            });
        }

        // ---- Command bar
        auto* cp = panel(leftCol, tr("Command bar"));
        sliderRow(cp, tr("Command bar opacity"), tr("Separate from panels"), "CommandBarOpacity", 35, 100, "%");
        {
            auto* key = new QLabel(tr("Ctrl+K"), cp->parentWidget());
            key->setObjectName("rowValue");
            row(cp, tr("Open with"), tr("Keyboard shortcut"), key);
        }

        // ---- Appearance: accent + density
        auto* ap = panel(rightCol, tr("Appearance"));
        {
            auto* parent = ap->parentWidget();
            auto* wrap = new QWidget(parent);
            auto* wl = new QHBoxLayout(wrap);
            wl->setContentsMargins(0, 0, 0, 0);
            wl->setSpacing(7);
            // shared: the restyle lambda outlives this scope through the click handlers
            auto chips = std::make_shared<QList<QPushButton*>>();
            // the neutral chip first: the theme's own greyscale, which is the default
            QStringList presets;
            presets << QString();
            for (const QString& preset : ElysiumTheme::accentPresets())
                presets << preset;
            auto restyle = [this, chips]() {
                const QString cur = APPLICATION->settings()->get("AccentColor").toString();
                // A ring is the only mark that reads on every swatch colour, including the pale ones.
                const bool dark = palette().color(QPalette::Window).lightness() < 128;
                const QString ringOff = QStringLiteral("transparent");
                for (auto* c : *chips) {
                    const QString v = c->property("accentValue").toString();
                    const bool on = v.compare(cur, Qt::CaseInsensitive) == 0 || (v.isEmpty() && cur.isEmpty());
                    const QString bg = v.isEmpty() ? QStringLiteral("#E6E6E9") : v;
                    // the ring has to read against its own swatch, so a pale swatch takes a dark ring
                    const QString ringOn = QColor(bg).lightness() > 150 ? QStringLiteral("rgba(96,96,104,0.95)")
                                                                        : QStringLiteral("rgba(255,255,255,0.95)");
                    // the ring is always 2px so a swatch does not change size when it is picked
                    c->setStyleSheet(QStringLiteral("QPushButton { background: %1; border-radius: 11px; border: 2px solid %2;"
                                                    " min-width: 20px; max-width: 20px; min-height: 20px; max-height: 20px; padding: 0; }")
                                         .arg(bg, on ? ringOn : ringOff));
                    c->setProperty("active", on);
                }
            };
            auto pick = [this, restyle](const QString& color) {
                APPLICATION->settings()->set("AccentColor", color);
                APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                restyle();
            };
            for (const QString& preset : presets) {
                auto* chip = new QPushButton(wrap);
                chip->setObjectName("accentChip");
                chip->setProperty("accentValue", preset);
                chip->setFixedSize(20, 20);
                chip->setCursor(Qt::PointingHandCursor);
                chip->setToolTip(preset.isEmpty() ? tr("Neutral (theme default)") : preset);
                connect(chip, &QPushButton::clicked, this, [pick, preset] { pick(preset); });
                chips->append(chip);
                wl->addWidget(chip);
            }
            auto* custom = new QPushButton(tr("Custom"), wrap);
            custom->setObjectName("ghostPill");
            custom->setMinimumWidth(92);
            custom->setCursor(Qt::PointingHandCursor);
            connect(custom, &QPushButton::clicked, this, [this, pick, st] {
                QColor start(st->get("AccentColor").toString());
                if (!start.isValid())
                    start = QColor("#E6E6E9");
                const QColor c = QColorDialog::getColor(start, this, tr("Accent color"));
                if (c.isValid())
                    pick(c.name());
            });
            // Nine swatches plus Custom do not fit on one line at this column width, so Custom
            // sits on its own line under them instead of being clipped by the card's edge.
            wl->addStretch(1);
            // label above, chips below: ten chips plus Custom do not fit beside a label in a half column
            auto* accentBox = new QWidget(parent);
            accentBox->setObjectName("settingsRow");
            accentBox->setProperty("first", ap->count() <= 1);
            auto* abl = new QVBoxLayout(accentBox);
            abl->setContentsMargins(0, 9, 0, 9);
            abl->setSpacing(6);
            auto* al = new QLabel(tr("Accent"), accentBox);
            al->setObjectName("rowLabel");
            auto* as = new QLabel(tr("Neutral keeps every control greyscale"), accentBox);
            as->setObjectName("rowSub");
            abl->addWidget(al);
            abl->addWidget(as);
            abl->addWidget(wrap);
            auto* customRow = new QHBoxLayout();
            customRow->setContentsMargins(0, 0, 0, 0);
            customRow->addWidget(custom);
            customRow->addStretch(1);
            abl->addSpacing(2);
            abl->addLayout(customRow);
            ap->addWidget(accentBox);
            restyle();

            auto* segWrap = new QWidget(parent);
            auto* sl = new QHBoxLayout(segWrap);
            sl->setContentsMargins(0, 0, 0, 0);
            sl->setSpacing(2);
            segWrap->setObjectName("segmented");
            QList<QPushButton*> segs;
            for (const auto& pair : QList<QPair<QString, QString>>{ { tr("Compact"), "compact" }, { tr("Cozy"), "cozy" }, { tr("Roomy"), "roomy" } }) {
                auto* b = new QPushButton(pair.first, segWrap);
                b->setObjectName("segBtn");
                b->setAutoDefault(false);
                EdgeFilter::apply(b, 6, QColor(255, 255, 255, 0));
                b->setMinimumWidth(70);
                b->setCheckable(true);
                b->setCursor(Qt::PointingHandCursor);
                b->setProperty("val", pair.second);
                segs.append(b);
                sl->addWidget(b);
            }
            SlideIndicator::attach(segWrap, "segBtn", "segIndicator", Tokens::motionBase);
            auto syncSeg = [segs, st]() {
                const QString cur = st->get("Density").toString();
                for (auto* b : segs)
                    b->setChecked(b->property("val").toString() == cur);
            };
            for (auto* b : segs) {
                connect(b, &QPushButton::clicked, this, [this, b, syncSeg](bool) {
                    APPLICATION->settings()->set("Density", b->property("val").toString());
                    APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                    syncSeg();
                });
            }
            // label above, control below: three segmented buttons do not fit beside a label in a half column
            auto* densityBox = new QWidget(parent);
            densityBox->setObjectName("settingsRow");
            auto* dbl = new QVBoxLayout(densityBox);
            dbl->setContentsMargins(0, 9, 0, 9);
            dbl->setSpacing(6);
            auto* dl = new QLabel(tr("Density"), densityBox);
            dl->setObjectName("rowLabel");
            auto* ds = new QLabel(tr("How tight rows and buttons sit"), densityBox);
            ds->setObjectName("rowSub");
            dbl->addWidget(dl);
            dbl->addWidget(ds);
            dbl->addWidget(segWrap);
            ap->addWidget(densityBox);
            syncSeg();
        }

        // ---- Motion
        auto* mp = panel(rightCol, tr("Motion"));
        {
            auto* parent = mp->parentWidget();
            auto* sw = new ToggleSwitch(parent);
            sw->setChecked(st->get("ReduceMotion").toBool(), false);
            row(mp, tr("Reduce motion"), tr("Instant changes, no animation"), sw);
            connect(sw, &ToggleSwitch::toggled, this, [](bool on) {
                APPLICATION->settings()->set("ReduceMotion", on);
                if (qApp)
                    qApp->setProperty("elysiumReduceMotion", on);
            });
        }

        // ---- Backdrop
        auto* bp = panel(leftCol, tr("Backdrop"));
        {
            auto* parent = bp->parentWidget();
            auto* preview = new BackdropPreview(parent);
            preview->setFixedHeight(92);
            auto* pw = new QWidget(parent);
            auto* pl = new QVBoxLayout(pw);
            pl->setContentsMargins(0, 0, 0, 8);
            pl->addWidget(preview);
            bp->addWidget(pw);

            auto* kind = new QComboBox(parent);
            for (const auto& k : Backdrops::kinds())
                kind->addItem(Backdrops::label(k), k);
            kind->setCurrentIndex(qMax(0, kind->findData(st->get("BackdropKind").toString())));
            kind->setMinimumWidth(148);
            row(bp, tr("Style"), tr("Art behind the page"), kind);
            connect(kind, &QComboBox::currentIndexChanged, this, [kind, preview] {
                APPLICATION->settings()->set("BackdropKind", kind->currentData().toString());
                preview->update();
            });

            auto* pick = new QPushButton(tr("Choose..."), parent);
            pick->setObjectName("rowButton");
            pick->setCursor(Qt::PointingHandCursor);
            row(bp, tr("Custom image"), tr("PNG, JPG or WebP"), pick);
            connect(pick, &QPushButton::clicked, this, [this, kind, preview] {
                const QString f = QFileDialog::getOpenFileName(this, tr("Backdrop image"), QString(), tr("Images (*.png *.jpg *.jpeg *.webp)"));
                if (f.isEmpty())
                    return;
                APPLICATION->settings()->set("BackdropImage", f);
                APPLICATION->settings()->set("BackdropKind", "custom");
                kind->setCurrentIndex(kind->findData("custom"));
                preview->update();
            });

            auto repaintPreview = [preview](int) { preview->update(); };
            sliderRow(bp, tr("Backdrop opacity"), tr("Strength of the art"), "BackdropOpacity", 0, 100, "%", repaintPreview);
            sliderRow(bp, tr("Backdrop blur"), tr("Soft focus"), "BackdropBlur", 0, 30, " px", repaintPreview);
        }

        // ---- Fonts
        auto* fp = panel(rightCol, tr("Fonts"));
        {
            auto* parent = fp->parentWidget();
            auto addFont = [&](const QString& label, const QString& sub, const QStringList& choices, const char* key,
                               const QString& current) {
                auto* cb = new QComboBox(parent);
                cb->addItems(choices);
                cb->setCurrentText(current);
                cb->setMinimumWidth(148);
                cb->setToolTip(tr("Bundled fonts are open source (SIL OFL). A new headline font applies fully after a restart."));
                row(fp, label, sub, cb);
                connect(cb, &QComboBox::currentTextChanged, this, [key](const QString& t) {
                    APPLICATION->settings()->set(key, t);
                    APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                });
            };
            addFont(tr("Headline serif"), tr("Hero and page titles"), ElysiumTheme::displayFontChoices(), "FontDisplay",
                    ElysiumTheme::displayFont());
            addFont(tr("Mono labels"), tr("Small caps and numbers"), ElysiumTheme::monoFontChoices(), "FontMono", ElysiumTheme::monoFont());
            // The licence note lives in the dropdowns' tooltips: it explains the fonts, and the
            // fonts are the dropdowns. As a footnote it was three wrapped lines sitting on the fold.
        }

        // ---- Theme: the old form rows, moved into the panel language. The widgets themselves are the
        // ones the page already drives, so nothing about theme/icon/cat pack selection changes.
        auto* tp = panel(rightCol, tr("Theme"));
        {
            auto* parent = tp->parentWidget();
            auto comboRow = [&](const QString& label, const QString& sub, QComboBox* combo) {
                combo->setParent(parent);
                // Same footprint for the three pickers, whatever the longest entry is: a combo that
                // sizes to its widest item pushes the row past the card and gets cut at the edge.
                combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
                combo->setMinimumContentsLength(15);
                combo->setMinimumWidth(0);
                row(tp, label, sub, combo);
            };
            comboRow(tr("Theme"), tr("Window and control colours"), m_ui->widgetStyleComboBox);
            comboRow(tr("Icons"), tr("Toolbar and list icons"), m_ui->iconsComboBox);
            comboRow(tr("Cat pack"), tr("Launcher artwork"), m_ui->catPackComboBox);

            auto* actions = new QWidget(parent);
            auto* al = new QHBoxLayout(actions);
            al->setContentsMargins(0, 0, 0, 0);
            al->setSpacing(8);
            // Three full captions ("Reload All", "Open Folder" twice) do not fit a half-width card; the
            // tooltips carry the full meaning.
            m_ui->reloadThemesButton->setText(tr("Reload"));
            m_ui->widgetStyleFolder->setText(tr("Themes"));
            m_ui->iconsFolder->setText(tr("Icons"));
            for (auto* b : { m_ui->reloadThemesButton, m_ui->widgetStyleFolder, m_ui->iconsFolder }) {
                b->setParent(actions);
                b->setObjectName("rowButton");
                b->setCursor(Qt::PointingHandCursor);
                al->addWidget(b);
                b->setMinimumWidth(b->fontMetrics().horizontalAdvance(b->text()) + 28);
            }
            row(tp, tr("Folders"), QString(), actions);
            m_ui->themingBox->hide();
        }

        // panels keep their rows at the top instead of stretching them to match the taller column
        for (auto* pv : panels)
            pv->addStretch(1);
        leftCol->addStretch(1);
        rightCol->addStretch(1);
        m_ui->verticalLayout->insertWidget(0, host);  // the sheet opens on these controls, not on the theme picker
        // The panels above replaced Prism's Appearance controls, but the originals are still in the
        // .ui and still in this layout under them: the theme picker, the console font, the cat and its
        // preview. Two Appearance sections on one page is not a page anyone can finish, so the original
        // block is hidden rather than deleted - it can be re-homed later if any of it is wanted back.
        for (auto* legacy : findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly))
            if (legacy != host)
                legacy->hide();
    }

    {
        auto* guard = new WheelGuard(this);
        for (auto* cb : findChildren<QComboBox*>())
            cb->installEventFilter(guard);
    }

    m_ui->catPreview->setGraphicsEffect(new QGraphicsOpacityEffect(this));

    m_defaultFormat = QTextCharFormat(m_ui->consolePreview->currentCharFormat());

    if (themesOnly) {
        m_ui->catPackLabel->hide();
        m_ui->catPackComboBox->hide();
        m_ui->catPackFolder->hide();
        m_ui->settingsBox->hide();
        m_ui->consolePreview->hide();
        m_ui->catPreview->hide();
    } else {
        loadSettings();

        updateConsolePreview();
        updateCatPreview();
    }

    connect(m_ui->fontSizeBox, &QSpinBox::valueChanged, this, &AppearanceWidget::updateConsolePreview);
    connect(m_ui->consoleFont, &QFontComboBox::currentFontChanged, this, &AppearanceWidget::updateConsolePreview);

    connect(m_ui->iconsComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyIconTheme);
    connect(m_ui->widgetStyleComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyWidgetTheme);
    connect(m_ui->catPackComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyCatTheme);
    connect(m_ui->catOpacitySlider, &QAbstractSlider::valueChanged, this, &AppearanceWidget::updateCatPreview);

    connect(m_ui->iconsFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getIconThemesFolder().path()); });
    connect(m_ui->widgetStyleFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getApplicationThemesFolder().path()); });
    connect(m_ui->catPackFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getCatPacksFolder().path()); });
    connect(m_ui->reloadThemesButton, &QPushButton::clicked, this, [this] {
        m_themeSettingsLoaded = false;
        loadThemeSettings();
    });
}

AppearanceWidget::~AppearanceWidget()
{
    delete m_ui;
}

void AppearanceWidget::applySettings()
{
    SettingsObject* settings = APPLICATION->settings();
    QString consoleFontFamily = m_ui->consoleFont->currentFont().family();
    settings->set("ConsoleFont", consoleFontFamily);
    settings->set("ConsoleFontSize", m_ui->fontSizeBox->value());
    const bool catEnabled = m_ui->enableCatCheckBox->isChecked();
    settings->set("EnableCat", catEnabled);
    if (!catEnabled) {
        settings->set("TheCat", false);
    }
    settings->set("CatOpacity", m_ui->catOpacitySlider->value());
    auto catFit = m_ui->catFitComboBox->currentIndex();
    settings->set("CatFit", catFit == 0 ? "fit" : catFit == 1 ? "fill" : "strech");
}

void AppearanceWidget::loadSettings()
{
    SettingsObject* settings = APPLICATION->settings();
    QString fontFamily = settings->get("ConsoleFont").toString();
    QFont consoleFont(fontFamily);
    m_ui->consoleFont->setCurrentFont(consoleFont);

    bool conversionOk = true;
    int fontSize = settings->get("ConsoleFontSize").toInt(&conversionOk);
    if (!conversionOk) {
        fontSize = 11;
    }
    m_ui->fontSizeBox->setValue(fontSize);

    m_ui->enableCatCheckBox->setChecked(settings->get("EnableCat").toBool());
    m_ui->catOpacitySlider->setValue(settings->get("CatOpacity").toInt());

    auto catFit = settings->get("CatFit").toString();
    m_ui->catFitComboBox->setCurrentIndex(catFit == "fit" ? 0 : catFit == "fill" ? 1 : 2);
}

void AppearanceWidget::retranslateUi()
{
    m_ui->retranslateUi(this);
}

void AppearanceWidget::applyIconTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalIconTheme = settings->get("IconTheme").toString();
    auto newIconTheme = m_ui->iconsComboBox->itemData(index).toString();
    if (originalIconTheme != newIconTheme) {
        settings->set("IconTheme", newIconTheme);
        APPLICATION->themeManager()->applyCurrentlySelectedTheme();
    }
}

void AppearanceWidget::applyWidgetTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalAppTheme = settings->get("ApplicationTheme").toString();
    auto newAppTheme = m_ui->widgetStyleComboBox->itemData(index).toString();
    if (originalAppTheme != newAppTheme) {
        settings->set("ApplicationTheme", newAppTheme);
        APPLICATION->themeManager()->applyCurrentlySelectedTheme();
    }

    updateConsolePreview();
}

void AppearanceWidget::applyCatTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalCat = settings->get("BackgroundCat").toString();
    auto newCat = m_ui->catPackComboBox->itemData(index).toString();
    if (originalCat != newCat) {
        settings->set("BackgroundCat", newCat);
    }

    APPLICATION->currentCatChanged(index);
    updateCatPreview();
}

void AppearanceWidget::loadThemeSettings()
{
    if (m_themeSettingsLoaded) {
        return;
    }
    m_themeSettingsLoaded = true;

    APPLICATION->themeManager()->refresh();

    m_ui->iconsComboBox->blockSignals(true);
    m_ui->widgetStyleComboBox->blockSignals(true);
    m_ui->catPackComboBox->blockSignals(true);

    m_ui->iconsComboBox->clear();
    m_ui->widgetStyleComboBox->clear();
    m_ui->catPackComboBox->clear();

    SettingsObject* settings = APPLICATION->settings();

    const QString currentIconTheme = settings->get("IconTheme").toString();
    const auto iconThemes = APPLICATION->themeManager()->getValidIconThemes();

    {
        auto restoreOldIconTheme = qScopeGuard([prev = QIcon::themeName()] { QIcon::setThemeName(prev); });
        const auto sampleIcon = QIcon::fromTheme("appearance");
        for (int i = 0; i < iconThemes.count(); ++i) {
            const IconTheme* theme = iconThemes[i];

            QIcon::setThemeName(theme->id());
            m_ui->iconsComboBox->addItem(sampleIcon.pixmap(32, 32), theme->name(), theme->id());

            if (currentIconTheme == theme->id())
                m_ui->iconsComboBox->setCurrentIndex(i);
        }
    }

    const QString currentTheme = settings->get("ApplicationTheme").toString();
    auto themes = APPLICATION->themeManager()->getValidApplicationThemes();
    for (int i = 0; i < themes.count(); ++i) {
        ITheme* theme = themes[i];

        // Elysium themes get a swatch: background with an accent dot.
        if (auto* ely = dynamic_cast<ElysiumTheme*>(theme)) {
            QPixmap pm(22, 22);
            pm.fill(Qt::transparent);
            QPainter pt(&pm);
            pt.setRenderHint(QPainter::Antialiasing);
            pt.setPen(QPen(ely->palette().border, 1));
            pt.setBrush(ely->palette().bg);
            pt.drawRoundedRect(QRectF(1, 1, 20, 20), 6, 6);
            pt.setPen(Qt::NoPen);
            pt.setBrush(ely->palette().accent);
            pt.drawEllipse(QRectF(6, 6, 10, 10));
            pt.end();
            m_ui->widgetStyleComboBox->addItem(QIcon(pm), theme->name(), theme->id());
        } else {
            m_ui->widgetStyleComboBox->addItem(theme->name(), theme->id());
        }

        if (!theme->tooltip().isEmpty())
            m_ui->widgetStyleComboBox->setItemData(i, theme->tooltip(), Qt::ToolTipRole);

        if (currentTheme == theme->id())
            m_ui->widgetStyleComboBox->setCurrentIndex(i);
    }

    if (!m_themesOnly) {
        const QString currentCat = settings->get("BackgroundCat").toString();
        const auto cats = APPLICATION->themeManager()->getValidCatPacks();
        for (int i = 0; i < cats.count(); ++i) {
            const CatPack* cat = cats[i];

            QIcon catIcon = QIcon(QString("%1").arg(cat->path()));
            m_ui->catPackComboBox->addItem(catIcon, cat->name(), cat->id());

            if (currentCat == cat->id())
                m_ui->catPackComboBox->setCurrentIndex(i);
        }
    }

    m_ui->iconsComboBox->blockSignals(false);
    m_ui->widgetStyleComboBox->blockSignals(false);
    m_ui->catPackComboBox->blockSignals(false);
}

void AppearanceWidget::updateConsolePreview()
{
    const LogColors& colors = APPLICATION->themeManager()->getLogColors();

    int fontSize = m_ui->fontSizeBox->value();
    QString fontFamily = m_ui->consoleFont->currentFont().family();
    m_ui->consolePreview->clear();
    m_defaultFormat.setFont(QFont(fontFamily, fontSize));

    auto print = [this, colors](const QString& message, MessageLevel level) {
        QTextCharFormat format(m_defaultFormat);

        QColor bg = colors.background.value(level);
        QColor fg = colors.foreground.value(level);

        if (bg.isValid())
            format.setBackground(bg);

        if (fg.isValid())
            format.setForeground(fg);

        // append a paragraph/line
        auto workCursor = m_ui->consolePreview->textCursor();
        workCursor.movePosition(QTextCursor::End);
        workCursor.insertText(message, format);
        workCursor.insertBlock();
    };

    print(QString("%1 version: %2\n").arg(BuildConfig.LAUNCHER_DISPLAYNAME, BuildConfig.printableVersionString()), MessageLevel::Launcher);

    QDate today = QDate::currentDate();

    if (today.month() == 10 && today.day() == 31)
        print(tr("[ERROR] OOoooOOOoooo! A spooky error!"), MessageLevel::Error);
    else
        print(tr("[ERROR] A spooky error!"), MessageLevel::Error);

    print(tr("[INFO] A harmless message..."), MessageLevel::Info);
    print(tr("[WARN] A not so spooky warning."), MessageLevel::Warning);
    print(tr("[DEBUG] A secret debugging message..."), MessageLevel::Debug);
    print(tr("[FATAL] A terrifying fatal error!"), MessageLevel::Fatal);
}

void AppearanceWidget::updateCatPreview()
{
    QIcon catPackIcon(APPLICATION->themeManager()->getCatPack());
    m_ui->catPreview->setIcon(catPackIcon);

    auto effect = dynamic_cast<QGraphicsOpacityEffect*>(m_ui->catPreview->graphicsEffect());
    if (effect)
        effect->setOpacity(m_ui->catOpacitySlider->value() / 100.0);
}
