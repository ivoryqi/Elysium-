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

#include <QApplication>
#include <QPixmapCache>
#include <QTimer>
#include <QWidget>
#include <cstdio>
#include <iostream>

#include "Application.h"
#include "minecraft/MinecraftInstance.h"
#include "InstanceList.h"

#if defined Q_OS_WIN32
#include "console/WindowsConsole.h"
#endif

// Debug only: with ELYSIUM_DEBUG_FOCUS set, every focus change is logged with the widget's class and
// object name, so a Tab walk can be read back out of the log instead of guessed at from a screenshot.
class FocusLogger : public QObject
{
  public:
    using QObject::QObject;
    bool eventFilter(QObject* o, QEvent* e) override
    {
        if (e->type() == QEvent::FocusIn) {
            if (auto* w = qobject_cast<QWidget*>(o))
                std::fprintf(stderr, "FOCUSIN %s #%s in %s\n", w->metaObject()->className(),
                             w->objectName().toUtf8().constData(),
                             w->window() ? w->window()->metaObject()->className() : "?");
        }
        return false;
    }
};

int main(int argc, char* argv[])
{
#if defined Q_OS_WIN32
    // used on Windows to attach the standard IO streams
    console::WindowsConsoleGuard _consoleGuard;
#endif

    QPixmapCache::setCacheLimit(1024 * 20);

    // initialize Qt
    Application app(argc, argv);
    switch (app.status()) {
        case Application::StartingUp:
        case Application::Initialized: {
            Q_INIT_RESOURCE(multimc);
            Q_INIT_RESOURCE(backgrounds);
            Q_INIT_RESOURCE(documents);
            Q_INIT_RESOURCE(elysiumlauncher);

            Q_INIT_RESOURCE(pe_dark);
            Q_INIT_RESOURCE(pe_light);
            Q_INIT_RESOURCE(pe_blue);
            Q_INIT_RESOURCE(pe_colored);
            Q_INIT_RESOURCE(breeze_dark);
            Q_INIT_RESOURCE(breeze_light);
            Q_INIT_RESOURCE(flat);
            Q_INIT_RESOURCE(flat_white);

            Q_INIT_RESOURCE(shaders);

            // ELYSIUM_FOCUS=<class name>|1 gives a widget keyboard focus after start-up, so a keyboard
            // ring can be shot without depending on the window manager activating a window. Debug only.
            if (const QString focusTarget = qEnvironmentVariable("ELYSIUM_FOCUS"); !focusTarget.isEmpty()) {
                std::fprintf(stderr, "FOCUSHOOK armed for %s\n", focusTarget.toUtf8().constData());
                auto* timer = new QTimer(&app);
                timer->setInterval(1200);
                QObject::connect(timer, &QTimer::timeout, &app, [focusTarget]() {
                    // Every visible top-level, active window first: without a window manager the
                    // active window stays the main one even after a second window opens.
                    QList<QWidget*> wins;
                    if (auto* act = QApplication::activeWindow())
                        wins << act;
                    for (auto* w : QApplication::topLevelWidgets())
                        if (w->isVisible() && !wins.contains(w))
                            wins << w;
                    if (wins.isEmpty()) {
                        std::fprintf(stderr, "FOCUSHOOK no window\n");
                        return;
                    }
                    for (QWidget* win : wins) {
                    const QByteArray cls = focusTarget == QLatin1String("1") ? QByteArray() : focusTarget.toUtf8();
                    for (auto* w : win->findChildren<QWidget*>()) {
                        if (!w->isVisible() || !w->isEnabled() || !(w->focusPolicy() & Qt::TabFocus))
                            continue;
                        if (!cls.isEmpty() && !w->inherits(cls.constData()))
                            continue;
                        // TabFocusReason, not OtherFocusReason: the app tags a widget "kbFocus" only
                        // when focus arrived by keyboard, and only a kbFocus widget draws the ring.
                        // Clear first: a widget that already holds focus (Qt hands it to the first
                        // focusable child when the window opens) gets no FocusIn, so the property is
                        // never set and the ring never appears.
                        w->clearFocus();
                        w->setFocus(Qt::TabFocusReason);
                        std::fprintf(stderr, "FOCUSHOOK win=%s target=%s focus=%d\n", win->metaObject()->className(),
                                     w->metaObject()->className(), int(w->hasFocus()));
                        return;
                    }
                    }
                    std::fprintf(stderr, "FOCUSHOOK no target in %d windows\n", int(wins.size()));
                });
                timer->start();
            }
            // ELYSIUM_PAGE=instance opens the instance window for the first instance once the app is
            // up, so that window can be shot without a mouse and without risking a real launch.
            // Debug only. Note the harness must actually export it: a hook that is never armed reads
            // exactly like a hook that never fires.
            if (qEnvironmentVariableIsSet("ELYSIUM_DEBUG_FOCUS"))
                qApp->installEventFilter(new FocusLogger(qApp));
            if (qEnvironmentVariable("ELYSIUM_PAGE").startsWith(QLatin1String("instance"))) {
                auto* timer = new QTimer(&app);
                timer->setSingleShot(true);
                timer->setInterval(1500);
                QObject::connect(timer, &QTimer::timeout, &app, [] {
                    auto* list = APPLICATION->instances();
                    std::fprintf(stderr, "PAGEHOOK instances=%d\n", list ? list->count() : -1);
                    if (list && list->count() > 0)
                        APPLICATION->showInstanceWindow(list->at(0));
                });
                timer->start();
            }
            return app.exec();
        }
        case Application::Failed:
            return 1;
        case Application::Succeeded:
            return 0;
        default:
            return -1;
    }
}
