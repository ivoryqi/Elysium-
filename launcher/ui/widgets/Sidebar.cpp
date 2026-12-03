// SPDX-License-Identifier: GPL-3.0-only
#include "Sidebar.h"

#include <QApplication>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/themes/ElysiumTheme.h"
#include "ui/themes/ElysiumTokens.h"

Sidebar::Sidebar(QWidget* parent) : QWidget(parent)
{
    setObjectName("sidebar");
    setFixedWidth(206);
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(12, 20, 12, 16);
    m_layout->setSpacing(2);

    auto* mark = new QLabel(tr("Elysium"), this);
    mark->setObjectName("sidebarWordmark");
    m_layout->addWidget(mark);
    m_layout->addSpacing(18);

    section(tr("LIBRARY"));
    item("home", tr("Home"), false);
    item("instances", tr("Instances"), false);
    m_layout->addSpacing(14);
    section(tr("CONTENT"));
    item("mods", tr("Mods"), true);
    item("resourcepacks", tr("Resource Packs"), true);
    item("shaders", tr("Shaders"), true);
    item("worlds", tr("Worlds"), true);
    m_layout->addStretch(1);
    item("settings", tr("Settings"), false);
    item("about", tr("About"), false);
    setCurrent("home");
    setInstanceActionsEnabled(false);
}

void Sidebar::section(const QString& label)
{
    auto* l = new QLabel(label, this);
    l->setObjectName("sidebarSection");
    m_layout->addWidget(l);
}

QPushButton* Sidebar::item(const QString& id, const QString& text, bool needsInstance)
{
    auto* b = new QPushButton(text, this);
    b->setObjectName("sidebarItem");
    b->setCheckable(true);
    b->setAutoDefault(false);
    b->setCursor(Qt::PointingHandCursor);
    b->setFocusPolicy(Qt::TabFocus);
    m_layout->addWidget(b);
    m_items.insert(id, b);
    if (needsInstance)
        m_instanceItems.append(b);
    connect(b, &QPushButton::clicked, this, [this, id] { emit navigate(id); });
    return b;
}

void Sidebar::setCurrent(const QString& id)
{
    m_current = id;
    for (auto it = m_items.begin(); it != m_items.end(); ++it)
        it.value()->setChecked(it.key() == id);
}

void Sidebar::setInstanceActionsEnabled(bool enabled)
{
    for (auto* b : m_instanceItems)
        b->setEnabled(enabled);
}

void Sidebar::paintEvent(QPaintEvent*)
{
    // frosted rail: a see-through wash plus a hairline on the inner edge
    const QPalette pal = QApplication::palette();
    const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;
    QPainter p(this);
    QColor wash = dark ? QColor(10, 14, 18) : QColor(255, 255, 255);
    wash.setAlpha(int((dark ? 90 : 120) * (ElysiumTheme::translucent() ? ElysiumTheme::panelScale() : 1.6)));
    p.fillRect(rect(), wash);
    p.setPen(QColor(255, 255, 255, dark ? 22 : 90));
    p.drawLine(width() - 1, 0, width() - 1, height());
}
