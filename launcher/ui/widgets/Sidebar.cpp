// SPDX-License-Identifier: GPL-3.0-only
#include "Sidebar.h"

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/themes/ElysiumTheme.h"
#include "ui/themes/ElysiumTokens.h"

namespace {

/// Thin monochrome outline glyphs, drawn rather than loaded so they follow the theme text colour
/// and read as native sidebar icons instead of full-colour artwork.
QIcon glyph(const QString& id, const QColor& c)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(2, 2);
    QPen pen(c, 1.35);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    if (id == "home") {
        // Lucide-style house: outline plus a door, same stroke weight as the other rows
        p.drawPolyline(QPolygonF({ QPointF(2.3, 7.4), QPointF(8.0, 2.4), QPointF(13.7, 7.4) }));
        p.drawPolyline(QPolygonF({ QPointF(3.6, 6.6), QPointF(3.6, 13.4), QPointF(12.4, 13.4), QPointF(12.4, 6.6) }));
        p.drawPolyline(QPolygonF({ QPointF(6.5, 13.4), QPointF(6.5, 9.6), QPointF(9.5, 9.6), QPointF(9.5, 13.4) }));
    } else if (id == "instances") {
        for (int x : { 2.6, 8.6 })
            for (int y : { 2.6, 8.6 })
                p.drawRoundedRect(QRectF(x, y, 4.8, 4.8), 1.4, 1.4);
    } else if (id == "mods") {
        p.drawRoundedRect(QRectF(3.0, 3.4, 10.0, 9.8), 2.2, 2.2);
        p.drawEllipse(QPointF(8.0, 3.4), 1.6, 1.6);
    } else if (id == "resourcepacks") {
        p.drawRoundedRect(QRectF(2.4, 3.6, 11.2, 8.8), 1.8, 1.8);
        p.drawPolyline(QPolygonF({ QPointF(2.6, 11.0), QPointF(6.2, 7.4), QPointF(9.0, 10.2), QPointF(10.6, 8.6), QPointF(13.4, 11.2) }));
    } else if (id == "shaders") {
        QPainterPath star;
        star.moveTo(8, 1.8);
        star.quadTo(8.9, 7.1, 14.2, 8);
        star.quadTo(8.9, 8.9, 8, 14.2);
        star.quadTo(7.1, 8.9, 1.8, 8);
        star.quadTo(7.1, 7.1, 8, 1.8);
        p.drawPath(star);
    } else if (id == "worlds") {
        p.drawEllipse(QPointF(8, 8), 5.6, 5.6);
        p.drawLine(QPointF(2.6, 8), QPointF(13.4, 8));
        p.drawEllipse(QPointF(8, 8), 2.6, 5.6);
    } else if (id == "settings") {
        p.drawLine(QPointF(2.6, 5.2), QPointF(13.4, 5.2));
        p.drawLine(QPointF(2.6, 10.8), QPointF(13.4, 10.8));
        p.setBrush(c);
        p.drawEllipse(QPointF(5.6, 5.2), 1.5, 1.5);
        p.drawEllipse(QPointF(10.4, 10.8), 1.5, 1.5);
    } else if (id == "about") {
        p.drawEllipse(QPointF(8, 8), 5.6, 5.6);
        p.drawLine(QPointF(8, 7.2), QPointF(8, 11.2));
        p.setBrush(c);
        p.drawEllipse(QPointF(8, 4.9), 0.8, 0.8);
    }
    p.end();
    return QIcon(pm);
}

}  // namespace

Sidebar::Sidebar(QWidget* parent) : QWidget(parent)
{
    setObjectName("sidebar");
    setFixedWidth(206);
    m_layout = new QVBoxLayout(this);
    m_layout->setContentsMargins(12, 12, 12, 14);
    m_layout->setSpacing(2);

    // ---- traffic lights, macOS style: close / minimise / zoom ----
    {
        auto* tl = new QHBoxLayout();
        tl->setContentsMargins(2, 0, 0, 0);
        tl->setSpacing(8);
        auto dot = [this, tl](const QString& name, const QString& tip, const char* slot) {
            auto* b = new QPushButton(this);
            b->setObjectName(name);
            b->setToolTip(tip);
            b->setFlat(true);
            b->setCursor(Qt::ArrowCursor);
            b->setFocusPolicy(Qt::NoFocus);
            b->setFixedSize(12, 12);
            tl->addWidget(b);
            if (QString(slot) == "close")
                connect(b, &QPushButton::clicked, this, [this] { window()->close(); });
            else if (QString(slot) == "min")
                connect(b, &QPushButton::clicked, this, [this] { window()->showMinimized(); });
            else
                connect(b, &QPushButton::clicked, this, [this] {
                    auto* w = window();
                    w->isMaximized() ? w->showNormal() : w->showMaximized();
                });
        };
        dot("tlClose", tr("Close"), "close");
        dot("tlMin", tr("Minimise"), "min");
        dot("tlZoom", tr("Zoom"), "zoom");
        tl->addStretch(1);
        m_layout->addLayout(tl);
        m_layout->addSpacing(12);
    }

    auto* mark = new QLabel(tr("Elysium"), this);
    mark->setObjectName("sidebarWordmark");
    m_layout->addWidget(mark);
    m_layout->addSpacing(16);

    section(tr("Library"));
    item("home", tr("Home"), false);
    item("instances", tr("Instances"), false);
    m_layout->addSpacing(12);
    section(tr("Content"));
    item("mods", tr("Mods"), true);
    item("resourcepacks", tr("Resource Packs"), true);
    item("shaders", tr("Shaders"), true);
    item("worlds", tr("Worlds"), true);
    m_layout->addStretch(1);

    // ---- account chip, like the user chip at the foot of a native sidebar ----
    {
        auto* chip = new QWidget(this);
        chip->setObjectName("sidebarUserChip");
        auto* cl = new QHBoxLayout(chip);
        cl->setContentsMargins(8, 6, 8, 6);
        cl->setSpacing(8);
        auto* av = new QLabel(chip);
        av->setObjectName("sidebarAvatar");
        av->setFixedSize(22, 22);
        av->setAlignment(Qt::AlignCenter);
        av->setText(tr("E"));
        auto* col = new QVBoxLayout();
        col->setContentsMargins(0, 0, 0, 0);
        col->setSpacing(0);
        auto* nm = new QLabel(tr("Elysium Launcher"), chip);
        nm->setObjectName("sidebarUserName");
        auto* sub = new QLabel(tr("Local profile"), chip);
        sub->setObjectName("sidebarUserSub");
        col->addWidget(nm);
        col->addWidget(sub);
        cl->addWidget(av);
        cl->addLayout(col, 1);
        m_layout->addWidget(chip);
    }

    m_layout->addSpacing(6);
    section(tr("Account"));
    item("settings", tr("Settings"), false);
    item("about", tr("About"), false);
    setCurrent("home");
    setInstanceActionsEnabled(false);
    refreshIcons();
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
    b->setIconSize(QSize(Tokens::iconSm, Tokens::iconSm));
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

void Sidebar::refreshIcons()
{
    const QPalette pal = QApplication::palette();
    const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;
    QColor c = pal.color(QPalette::Active, QPalette::WindowText);
    c.setAlpha(dark ? 190 : 170);
    for (auto it = m_items.begin(); it != m_items.end(); ++it)
        it.value()->setIcon(glyph(it.key(), c));
}

void Sidebar::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::PaletteChange || event->type() == QEvent::StyleChange)
        refreshIcons();
    QWidget::changeEvent(event);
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
