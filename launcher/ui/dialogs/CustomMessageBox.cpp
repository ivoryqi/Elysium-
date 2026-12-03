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

#include "CustomMessageBox.h"

#include <QAbstractButton>
#include <QIcon>
#include <QTimer>

namespace {
// Elysium: the desktop theme puts emoji-ish glyphs on standard dialog buttons.
// Strip them so message boxes match the rest of the frosted UI.
class MessageBox : public QMessageBox {
   public:
    using QMessageBox::QMessageBox;

   protected:
    bool event(QEvent* e) override
    {
        if (e->type() == QEvent::Show) {
            QTimer::singleShot(0, this, [this] {
                for (auto* b : buttons()) {
                    if (b)
                        b->setIcon(QIcon());
                }
            });
        }
        return QMessageBox::event(e);
    }
};
}  // namespace

namespace CustomMessageBox {
QMessageBox* selectable(QWidget* parent,
                        const QString& title,
                        const QString& text,
                        QMessageBox::Icon icon,
                        QMessageBox::StandardButtons buttons,
                        QMessageBox::StandardButton defaultButton,
                        QCheckBox* checkBox)
{
    auto* messageBox = new MessageBox(parent);
    messageBox->setAttribute(Qt::WA_DeleteOnClose);
    messageBox->setWindowTitle(title);
    messageBox->setText(text);
    messageBox->setStandardButtons(buttons);
    messageBox->setDefaultButton(defaultButton);
    messageBox->setTextInteractionFlags(Qt::TextSelectableByMouse);
    messageBox->setIcon(icon);
    messageBox->setTextInteractionFlags(Qt::TextBrowserInteraction);
    if (checkBox) {
        messageBox->setCheckBox(checkBox);
    }

    return messageBox;
}
}  // namespace CustomMessageBox
