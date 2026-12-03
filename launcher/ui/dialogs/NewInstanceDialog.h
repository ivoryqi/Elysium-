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

#pragma once

#include <QDialog>
#include <QHash>

#include "InstanceTask.h"
#include "ui/pages/BasePageProvider.h"

class PageContainer;
class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QStackedLayout;
class QToolButton;
class ImportPage;
class FlamePage;

class NewInstanceDialog : public QDialog, public BasePageProvider {
    Q_OBJECT

   public:
    explicit NewInstanceDialog(const QString& initialGroup,
                               const QString& url = QString(),
                               const QMap<QString, QString>& extraInfo = {},
                               QWidget* parent = nullptr);
    ~NewInstanceDialog() override = default;

    void updateDialogState();

    void setSuggestedPack(const QString& name = QString(), InstanceTask* task = nullptr);
    void setSuggestedPack(const QString& name, QString version, InstanceTask* task = nullptr);
    void setSuggestedIconFromFile(const QString& path, const QString& name);
    void setSuggestedIcon(const QString& key);

    InstanceTask* extractTask();

    QString dialogTitle() override;
    QList<BasePage*> getPages() override;

    QString instName() const;
    bool copyTemplateDir() const;
    QString instGroup() const;
    QString iconKey() const;
    QString instDir() const;
    void refreshInstDirBox();

   public slots:
    void accept() override;
    void reject() override;
    void keyPressEvent(QKeyEvent* event) override;

   private slots:
    void iconClicked();
    void nameEdited(const QString& text);
    void selectedPageChanged(BasePage* previous, BasePage* selected);

   private:
    void importIconNow();
    bool eventFilter(QObject* watched, QEvent* event) override;
    void goToStep(int step);
    void stepForward();
    void updateNav();
    void refreshReview();
    QWidget* makeReviewRow(const QString& label, QWidget* field, bool first);

   private:
    PageContainer* m_container = nullptr;

    QLineEdit* m_instNameTextBox = nullptr;
    QComboBox* m_groupBox = nullptr;
    QComboBox* m_instDirBox = nullptr;
    QToolButton* m_iconButton = nullptr;
    QCheckBox* m_copyTemplateDirCheckbox = nullptr;

    QStackedLayout* m_stepStack = nullptr;
    QLabel* m_stepCap = nullptr;
    QLabel* m_stepTitle = nullptr;
    QPushButton* m_backButton = nullptr;
    QPushButton* m_nextButton = nullptr;
    QList<QWidget*> m_stepRows;
    QHash<QString, QPushButton*> m_sourceButtons;
    QLabel* m_reviewSource = nullptr;
    QLabel* m_reviewName = nullptr;
    QLabel* m_reviewVersion = nullptr;
    int m_step = 0;

    QString m_instIconKey;
    ImportPage* m_importPage = nullptr;
    std::unique_ptr<InstanceTask> m_creationTask;

    bool m_importIcon = false;
    QString m_importIconPath;
    QString m_importIconName;

    QString m_importVersion;

    QString m_suggestedName;
    bool m_nameFieldSelectedOnce = false;
    bool m_nameFieldEditedByUser = false;

    QString m_searchTerm;
};
