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

#pragma once

#include <QDialog>
#include <QPixmap>
#include <QWidget>

/**
 * Elysium: a macOS-style sheet. The dialog stops being a separate top-level window and becomes a
 * frosted card floating inside the main window over a dimmed backdrop. Escape closes it, and it
 * follows the window as it resizes.
 */
class SheetOverlay : public QWidget {
    Q_OBJECT

   public:
    // Takes ownership of the dialog and deletes itself once the dialog is finished.
    static void present(QDialog* dialog, QWidget* host);

    // The two small prompts that Qt only offers as static blocking calls. They keep the same
    // call shape as QInputDialog's statics, but the prompt is a sheet like every other dialog.
    static QString inputText(QWidget* host, const QString& title, const QString& label, const QString& text, bool* ok = nullptr);
    static QString inputItem(QWidget* host, const QString& title, const QString& label, const QStringList& items, int current,
                             bool* ok = nullptr);

    // Same as present(), but blocks until the sheet closes and returns QDialog::exec()'s result,
    // for the callers that act on whether the dialog was accepted.
    static int run(QDialog* dialog, QWidget* host);

   protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    explicit SheetOverlay(QWidget* host);
    void dismiss();
    void animatePresent(class QScrollArea* scroll);

    QWidget* m_host = nullptr;
    QDialog* m_dialog = nullptr;
    QPixmap m_backdrop;  // blurred snapshot of the host, taken before the sheet appears
    // Present/dismiss animation: the card is grabbed once and painted fading/scaling
    // while the real widget is hidden; empty pixmap = settled, live widget on screen.
    QPixmap m_cardShot;
    QRect m_cardRect;
    qreal m_anim = 1.0;
    bool m_dismissing = false;
};
