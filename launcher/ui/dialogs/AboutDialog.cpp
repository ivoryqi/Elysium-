// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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

#include "AboutDialog.h"
#include <QIcon>
#include "Application.h"
#include "BuildConfig.h"
#include "Markdown.h"
#include "StringUtils.h"
#include "ui_AboutDialog.h"

#include <net/NetJob.h>

namespace {
QString getCreditsHtml()
{
    QFile dataFile(":/documents/credits.html");
    if (!dataFile.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open file" << dataFile.fileName() << "for reading:" << dataFile.errorString();
        return {};
    }
    QString fileContent = QString::fromUtf8(dataFile.readAll());
    dataFile.close();

    return fileContent.arg(QObject::tr("%1 Developers").arg("Prism Launcher"), QObject::tr("MultiMC Developers"),
                           QObject::tr("With special thanks to"));
}

QString getLicenseHtml()
{
    QFile dataFile(":/documents/COPYING.md");
    if (dataFile.open(QIODevice::ReadOnly)) {
        QString output = markdownToHTML(dataFile.readAll());
        dataFile.close();
        return output;
    } else {
        qWarning() << "Failed to open file" << dataFile.fileName() << "for reading:" << dataFile.errorString();
        return QString();
    }
}

}  // namespace

AboutDialog::AboutDialog(QWidget* parent) : QDialog(parent), ui(new Ui::AboutDialog)
{
    ui->setupUi(this);

    QString launcherName = BuildConfig.LAUNCHER_DISPLAYNAME;

    setWindowTitle(tr("About %1").arg(launcherName));

    QString chtml = getCreditsHtml();
    ui->creditsText->setHtml(StringUtils::htmlListPatch(chtml));

    QString lhtml = getLicenseHtml();
    ui->licenseText->setHtml(StringUtils::htmlListPatch(lhtml));

    ui->urlLabel->setOpenExternalLinks(true);

    ui->icon->setPixmap(APPLICATION->logo().pixmap(64));
    ui->title->setText(launcherName);

    ui->versionLabel->setText(BuildConfig.printableVersionString());

    if (!BuildConfig.BUILD_PLATFORM.isEmpty())
        ui->platformLabel->setText(tr("Platform") + ": " + BuildConfig.BUILD_PLATFORM);
    else
        ui->platformLabel->setVisible(false);

    if (!BuildConfig.GIT_COMMIT.isEmpty())
        ui->commitLabel->setText(tr("Commit: %1").arg(BuildConfig.GIT_COMMIT));
    else
        ui->commitLabel->setVisible(false);

    if (!BuildConfig.BUILD_DATE.isEmpty())
        ui->buildDateLabel->setText(tr("Build date: %1").arg(BuildConfig.BUILD_DATE));
    else
        ui->buildDateLabel->setVisible(false);

    if (!BuildConfig.VERSION_CHANNEL.isEmpty())
        ui->channelLabel->setText(tr("Channel") + ": " + BuildConfig.VERSION_CHANNEL);
    else
        ui->channelLabel->setVisible(false);

    QString urlText("<html><head/><body><p><a href=\"%1\">%1</a></p></body></html>");
    ui->urlLabel->setText(urlText.arg(BuildConfig.LAUNCHER_GIT));

    ui->copyLabel->setText(BuildConfig.LAUNCHER_COPYRIGHT);

    // Elysium: one alignment rule for the whole sheet. The header (icon, name, version) stays
    // centred; every fact under it is left-aligned so labels line up down a single edge.
    if (auto* aboutLayout = ui->aboutTab->layout()) {
        for (auto* w : {static_cast<QWidget*>(ui->aboutLabel), static_cast<QWidget*>(ui->urlLabel),
                        static_cast<QWidget*>(ui->copyLabel), static_cast<QWidget*>(ui->platformLabel),
                        static_cast<QWidget*>(ui->buildDateLabel), static_cast<QWidget*>(ui->commitLabel),
                        static_cast<QWidget*>(ui->channelLabel)}) {
            aboutLayout->setAlignment(w, Qt::AlignLeft | Qt::AlignTop);
        }
    }
    for (auto* label : {ui->aboutLabel, ui->urlLabel, ui->copyLabel, ui->platformLabel, ui->buildDateLabel, ui->commitLabel, ui->channelLabel})
        label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    connect(ui->closeButton, &QPushButton::clicked, this, &AboutDialog::close);

    connect(ui->aboutQt, &QPushButton::clicked, APPLICATION, &QApplication::aboutQt);
    ui->aboutQt->setAutoDefault(false);
    ui->aboutQt->setMinimumWidth(96);
    // Elysium: the sheet card sizes itself from this dialog's size hint, so the .ui file no longer
    // carries a tall spacer that stretched the About tab and pushed the buttons off the card.
    resize(width(), qMin(height(), 500));
}

AboutDialog::~AboutDialog()
{
    delete ui;
}
