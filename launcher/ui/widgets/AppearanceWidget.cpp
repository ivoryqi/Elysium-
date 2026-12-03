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

#include "AppearanceWidget.h"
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
#include "ui/themes/ElysiumTokens.h"
#include <QComboBox>
#include <QFileDialog>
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
        p.setOpacity(st->get("BackdropOpacity").toInt() / 100.0);
        Backdrops::paint(p, QRectF(rect()), st->get("BackdropKind").toString(), dark, 0.0, st->get("BackdropImage").toString());
    }
};
}  // namespace

AppearanceWidget::AppearanceWidget(bool themesOnly, QWidget* parent)
    : QWidget(parent), m_ui(new Ui::AppearanceWidget), m_themesOnly(themesOnly)
{
    m_ui->setupUi(this);

    connect(m_ui->enableCatCheckBox, &QCheckBox::toggled, m_ui->catSettingsBox, &QWidget::setEnabled);

    // Elysium: motion preference. Applies immediately.
    {
        auto* reduce = new InkCheckBox(tr("Reduce motion (turn off animations)"), this);
        reduce->setChecked(APPLICATION->settings()->get("ReduceMotion").toBool());
        connect(reduce, &QCheckBox::toggled, this, [](bool on) { APPLICATION->settings()->set("ReduceMotion", on); });
        m_ui->verticalLayout->insertWidget(1, reduce);
    }


    // Elysium: accent color and UI density (Customize)
    {
        auto* box = new QGroupBox(tr("Accent and density"), this);
        auto* v = new QVBoxLayout(box);
        auto* st = APPLICATION->settings();

        auto* swatchRow = new QHBoxLayout();
        swatchRow->setSpacing(8);
        auto* custom = new QPushButton(tr("Custom..."), box);
        auto* reset = new QPushButton(tr("Theme default"), box);
        QList<QPushButton*> chips;
        for (const QString& preset : ElysiumTheme::accentPresets()) {
            auto* chip = new QPushButton(box);
            chip->setFixedSize(28, 28);
            chip->setCursor(Qt::PointingHandCursor);
            chip->setProperty("accentValue", preset);
            chips.append(chip);
            swatchRow->addWidget(chip);
        }
        // Style the chips once they all exist: a filled dot for each preset, ringed when it is the active one.
        auto restyle = [chips]() {
            const QString cur = APPLICATION->settings()->get("AccentColor").toString();
            const QString ink = QApplication::palette().color(QPalette::Active, QPalette::WindowText).name();
            for (auto* c : chips) {
                const QString v = c->property("accentValue").toString();
                const bool on = !cur.isEmpty() && v.compare(cur, Qt::CaseInsensitive) == 0;
                c->setStyleSheet(QString("QPushButton { background: %1; border: 2px solid %2; border-radius: 14px; padding: 0; min-width: 0; min-height: 0; }"
                                         "QPushButton:hover { border-color: %3; }")
                                     .arg(v, on ? ink : QString("transparent"), ink));
                c->setToolTip(on ? tr("%1 (current accent)").arg(v) : v);
            }
        };
        auto pick = [this, restyle](const QString& color) {
            auto* st = APPLICATION->settings();
            const QString before = st->get("AccentColor").toString();
            st->set("AccentColor", color);
            APPLICATION->themeManager()->applyCurrentlySelectedTheme();
            restyle();
            if (before == color)
                return;
            const QString label = color.isEmpty() ? tr("Accent back to the theme's own") : tr("Accent set to %1").arg(color);
            if (auto* stack = ToastStack::of(this)) {
                stack->toast(label, tr("Undo"), [this, before] {
                    APPLICATION->settings()->set("AccentColor", before);
                    APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                });
            }
        };
        for (auto* chip : chips) {
            const QString v = chip->property("accentValue").toString();
            connect(chip, &QPushButton::clicked, this, [pick, v] { pick(v); });
        }
        swatchRow->addWidget(custom);
        connect(custom, &QPushButton::clicked, this, [this, pick, st] {
            QColor start(st->get("AccentColor").toString());
            if (!start.isValid())
                start = QColor("#2bb8d0");
            const QColor c = QColorDialog::getColor(start, this, tr("Accent color"));
            if (c.isValid())
                pick(c.name());
        });
        connect(reset, &QPushButton::clicked, this, [pick] { pick(QString()); });
        swatchRow->addWidget(reset);
        swatchRow->addStretch(1);
        v->addLayout(swatchRow);
        restyle();

        auto* drow = new QHBoxLayout();
        drow->addWidget(new QLabel(tr("Density"), box));
        auto* dens = new QComboBox(box);
        dens->addItem(tr("Compact"), "compact");
        dens->addItem(tr("Cozy"), "cozy");
        dens->addItem(tr("Roomy"), "roomy");
        dens->setCurrentIndex(qMax(0, dens->findData(st->get("Density").toString())));
        drow->addWidget(dens, 1);
        v->addLayout(drow);
        connect(dens, &QComboBox::currentIndexChanged, this, [this, dens](int) {
            auto* st = APPLICATION->settings();
            const QString before = st->get("Density").toString();
            const QString now = dens->currentData().toString();
            if (before == now)
                return;
            st->set("Density", now);
            APPLICATION->themeManager()->applyCurrentlySelectedTheme();
            if (auto* stack = ToastStack::of(this)) {
                stack->toast(tr("Density: %1").arg(dens->currentText()), tr("Undo"), [this, dens, before] {
                    APPLICATION->settings()->set("Density", before);
                    APPLICATION->themeManager()->applyCurrentlySelectedTheme();
                    dens->setCurrentIndex(qMax(0, dens->findData(before)));
                });
            }
        });

        auto* rrow = new QHBoxLayout();
        rrow->addWidget(new QLabel(tr("Rail side"), box));
        auto* rail = new QComboBox(box);
        rail->addItem(tr("Left"), "left");
        rail->addItem(tr("Right"), "right");
        rail->setCurrentIndex(qMax(0, rail->findData(st->get("RailSide").toString())));
        rrow->addWidget(rail, 1);
        v->addLayout(rrow);
        connect(rail, &QComboBox::currentIndexChanged, this, [rail](int) {
            APPLICATION->settings()->set("RailSide", rail->currentData().toString());
        });

        auto* note = new QLabel(tr("Accent recolors buttons, selections and highlights in the current theme. Density sets how tight rows and buttons sit. Rail side moves the navigation rail and the library text pane."), box);
        note->setObjectName("monoLabel");
        note->setWordWrap(true);
        v->addWidget(note);
        m_ui->verticalLayout->insertWidget(1, box);
    }
    // Elysium: translucency. For compositors that blur behind translucent windows (Hyprland, KWin, ...).
    {
        auto* tbox = new QGroupBox(tr("Translucency"), this);
        auto* tv = new QVBoxLayout(tbox);
        auto* st = APPLICATION->settings();
        auto* note = new QLabel(tr("Makes the window see-through so your desktop compositor can blur what is behind it. "
                                   "Turn it off on setups without a compositor."),
                                tbox);
        note->setWordWrap(true);
        note->setObjectName("monoLabel");
        tv->addWidget(note);
        auto* on = new InkCheckBox(tr("Translucent window"), tbox);
        on->setChecked(st->get("WindowTranslucent").toBool());
        connect(on, &QCheckBox::toggled, this, [](bool v) { APPLICATION->settings()->set("WindowTranslucent", v); });
        tv->addWidget(on);
        auto addT = [&](const QString& name, const char* key, int lo, int hi) {
            auto* l = new QLabel(name, tbox);
            l->setObjectName("monoLabel");
            auto* sl = new DripSlider(tbox);
            sl->setRange(lo, hi);
            sl->setValue(st->get(key).toInt());
            tv->addWidget(l);
            tv->addWidget(sl);
            connect(sl, &QSlider::valueChanged, this, [key](int x) {
                APPLICATION->settings()->set(key, x);
                APPLICATION->themeManager()->applyCurrentlySelectedTheme();
            });
        };
        addT(tr("Window opacity"), "WindowOpacity", Tokens::windowOpacityMin, 100);
        addT(tr("Panel opacity"), "PanelOpacity", Tokens::panelOpacityMin, 100);
        addT(tr("Glass blur"), "GlassBlur", 0, Tokens::glassBlurMax);
        addT(tr("Command bar opacity"), "CommandBarOpacity", 35, 100);
        m_ui->verticalLayout->insertWidget(1, tbox);
    }

    // Elysium: font choices (Customize)
    {
        auto* box = new QGroupBox(tr("Fonts"), this);
        auto* g = new QVBoxLayout(box);
        auto addCombo = [&](const QString& label, const QStringList& choices, const char* key, const QString& current) {
            auto* h = new QHBoxLayout();
            h->addWidget(new QLabel(label, box));
            auto* cb = new QComboBox(box);
            cb->addItems(choices);
            cb->setCurrentText(current);
            h->addWidget(cb, 1);
            g->addLayout(h);
            connect(cb, &QComboBox::currentTextChanged, this, [key](const QString& t) {
                APPLICATION->settings()->set(key, t);
                APPLICATION->themeManager()->applyCurrentlySelectedTheme();
            });
        };
        addCombo(tr("Headline serif"), ElysiumTheme::displayFontChoices(), "FontDisplay", ElysiumTheme::displayFont());
        addCombo(tr("Mono labels"), ElysiumTheme::monoFontChoices(), "FontMono", ElysiumTheme::monoFont());
        auto* note = new QLabel(tr("All bundled fonts are open source (SIL OFL). Headlines refresh fully after a restart."), box);
        note->setObjectName("monoLabel");
        note->setWordWrap(true);
        g->addWidget(note);
        m_ui->verticalLayout->insertWidget(2, box);
    }
    // Elysium: backdrop picker (Customize)
    {
        auto* box = new QGroupBox(tr("Backdrop"), this);
        auto* v = new QVBoxLayout(box);
        auto* st = APPLICATION->settings();
        auto* preview = new BackdropPreview(box);
        v->addWidget(preview);
        auto* kind = new QComboBox(box);
        for (const auto& k : Backdrops::kinds())
            kind->addItem(Backdrops::label(k), k);
        kind->setCurrentIndex(qMax(0, kind->findData(st->get("BackdropKind").toString())));
        auto* row = new QHBoxLayout();
        row->addWidget(new QLabel(tr("Style"), box));
        row->addWidget(kind, 1);
        auto* pick = new QPushButton(tr("Choose image..."), box);
        row->addWidget(pick);
        v->addLayout(row);
        auto addSlider = [&](const QString& name, const char* key, int maxv) {
            auto* h = new QVBoxLayout();
            auto* l = new QLabel(name, box);
            l->setObjectName("monoLabel");
            auto* sl = new DripSlider(box);
            sl->setRange(0, maxv);
            sl->setValue(st->get(key).toInt());
            h->addWidget(l);
            h->addWidget(sl);
            v->addLayout(h);
            connect(sl, &QSlider::valueChanged, this, [key, preview](int x) {
                APPLICATION->settings()->set(key, x);
                preview->update();
            });
        };
        addSlider(tr("Opacity"), "BackdropOpacity", 100);
        addSlider(tr("Blur"), "BackdropBlur", 30);
        connect(kind, &QComboBox::currentIndexChanged, this, [=] {
            APPLICATION->settings()->set("BackdropKind", kind->currentData().toString());
            preview->update();
        });
        connect(pick, &QPushButton::clicked, this, [=] {
            const QString f = QFileDialog::getOpenFileName(this, tr("Backdrop image"), QString(), tr("Images (*.png *.jpg *.jpeg *.webp)"));
            if (f.isEmpty())
                return;
            APPLICATION->settings()->set("BackdropImage", f);
            APPLICATION->settings()->set("BackdropKind", "custom");
            kind->setCurrentIndex(kind->findData("custom"));
            preview->update();
        });
        m_ui->verticalLayout->insertWidget(1, box);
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
