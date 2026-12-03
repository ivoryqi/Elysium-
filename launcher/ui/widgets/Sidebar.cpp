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

/// Soft-tinted sidebar glyphs: each row keeps its own gentle hue, drawn as a filled,
/// softly lit shape with a rounded stroke so the rail reads like a native coloured sidebar
/// instead of a set of flat monochrome symbols.
QColor hue(const QString& id, bool dark)
{
    struct Entry { const char* id; QRgb dark; QRgb light; };
    static const Entry table[] = {
        { "home", 0xff4c9bff, 0xff2e7ce0 },
        { "instances", 0xffb07bff, 0xff8a5cd6 },
        { "mods", 0xff4cd97b, 0xff2fa85c },
        { "resourcepacks", 0xffffae45, 0xffd9822b },
        { "shaders", 0xffff7da3, 0xffe05576 },
        { "worlds", 0xff3fd0c4, 0xff1fa79c },
        { "downloads", 0xff5ac8fa, 0xff2e9bc4 },
        { "settings", 0xffa9a9b2, 0xff8a8a92 },
        { "about", 0xffa9a9b2, 0xff8a8a92 },
    };
    for (const auto& e : table)
        if (id == QLatin1String(e.id))
            return QColor::fromRgba(dark ? e.dark : e.light);
    return QColor::fromRgba(dark ? 0xffa9a9b2 : 0xff8a8a92);
}

QIcon glyph(const QString& id, const QColor& tint)
{
    QPixmap pm(32, 32);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.scale(2, 2);

    // soft vertical light: a touch brighter at the top, easing into the tint
    QLinearGradient lit(0, 1, 0, 15);
    QColor hi = tint.lighter(138);
    hi.setAlpha(125);
    QColor lo = tint.darker(122);
    lo.setAlpha(62);
    lit.setColorAt(0.0, hi);
    lit.setColorAt(1.0, lo);
    const QBrush fill(lit);

    QColor ink = tint;
    ink.setAlpha(246);
    QPen pen(ink, 1.3);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);

    const auto solid = [&] { p.setPen(pen); p.setBrush(fill); };
    const auto open = [&] { p.setPen(pen); p.setBrush(Qt::NoBrush); };

    if (id == "home") {
        // a soft house: rounded shoulders on the roof line and a rounded door, matching the weight of the other rows
        QPainterPath body;
        body.moveTo(3.6, 12.9);
        body.lineTo(3.6, 7.6);
        body.quadTo(3.6, 6.9, 4.2, 6.4);
        body.lineTo(7.3, 3.8);
        body.quadTo(8.0, 3.2, 8.7, 3.8);
        body.lineTo(11.8, 6.4);
        body.quadTo(12.4, 6.9, 12.4, 7.6);
        body.lineTo(12.4, 12.9);
        body.quadTo(12.4, 13.5, 11.8, 13.5);
        body.lineTo(4.2, 13.5);
        body.quadTo(3.6, 13.5, 3.6, 12.9);
        solid();
        p.drawPath(body);
        open();
        QPainterPath door;
        door.moveTo(6.5, 13.5);
        door.lineTo(6.5, 10.6);
        door.quadTo(6.5, 10.0, 7.1, 10.0);
        door.lineTo(8.9, 10.0);
        door.quadTo(9.5, 10.0, 9.5, 10.6);
        door.lineTo(9.5, 13.5);
        p.drawPath(door);
    } else if (id == "instances") {
        solid();
        for (int x : { 2.6, 8.6 })
            for (int y : { 2.6, 8.6 })
                p.drawRoundedRect(QRectF(x, y, 4.8, 4.8), 1.4, 1.4);
    } else if (id == "mods") {
        solid();
        p.drawRoundedRect(QRectF(3.0, 3.4, 10.0, 9.8), 2.2, 2.2);
        p.drawEllipse(QPointF(8.0, 3.4), 1.6, 1.6);
    } else if (id == "resourcepacks") {
        solid();
        p.drawRoundedRect(QRectF(2.4, 3.6, 11.2, 8.8), 1.8, 1.8);
        open();
        p.drawPolyline(QPolygonF({ QPointF(2.6, 11.0), QPointF(6.2, 7.4), QPointF(9.0, 10.2), QPointF(10.6, 8.6), QPointF(13.4, 11.2) }));
    } else if (id == "shaders") {
        solid();
        QPainterPath star;
        star.moveTo(8, 1.8);
        star.quadTo(8.9, 7.1, 14.2, 8);
        star.quadTo(8.9, 8.9, 8, 14.2);
        star.quadTo(7.1, 8.9, 1.8, 8);
        star.quadTo(7.1, 7.1, 8, 1.8);
        p.drawPath(star);
    } else if (id == "downloads") {
        open();
        p.drawLine(QPointF(8.0, 2.4), QPointF(8.0, 9.4));
        p.drawPolyline(QPolygonF({ QPointF(4.6, 6.2), QPointF(8.0, 9.6), QPointF(11.4, 6.2) }));
        p.drawPolyline(QPolygonF({ QPointF(3.0, 11.2), QPointF(3.0, 13.2), QPointF(13.0, 13.2), QPointF(13.0, 11.2) }));
    } else if (id == "worlds") {
        solid();
        p.drawEllipse(QPointF(8, 8), 5.6, 5.6);
        open();
        p.drawLine(QPointF(2.6, 8), QPointF(13.4, 8));
        p.drawEllipse(QPointF(8, 8), 2.6, 5.6);
    } else if (id == "settings") {
        open();
        p.drawLine(QPointF(2.6, 5.2), QPointF(13.4, 5.2));
        p.drawLine(QPointF(2.6, 10.8), QPointF(13.4, 10.8));
        solid();
        p.drawEllipse(QPointF(5.6, 5.2), 1.5, 1.5);
        p.drawEllipse(QPointF(10.4, 10.8), 1.5, 1.5);
    } else if (id == "about") {
        solid();
        p.drawEllipse(QPointF(8, 8), 5.6, 5.6);
        open();
        p.drawLine(QPointF(8, 7.2), QPointF(8, 11.2));
        solid();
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
    m_layout->setContentsMargins(12, 18, 12, 14);
    m_layout->setSpacing(2);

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
    m_layout->addSpacing(12);
    item("downloads", tr("Downloads"), false);
    m_layout->addStretch(1);

    // ---- account chip, like the user chip at the foot of a native sidebar ----
    {
        auto* chip = new QPushButton(this);  // one account entry point: the chip opens the account menu
        chip->setObjectName("sidebarUserChip");
        chip->setFlat(true);
        chip->setAutoDefault(false);
        chip->setCursor(Qt::PointingHandCursor);
        chip->setToolTip(tr("Account"));
        chip->setFixedHeight(46);
        connect(chip, &QPushButton::clicked, this, [this] { emit accountMenuRequested(); });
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
        auto* chev = new QLabel(QString::fromUtf8("\u2304"), chip);
        chev->setObjectName("sidebarChevron");
        chev->setAttribute(Qt::WA_TransparentForMouseEvents);
        cl->addWidget(chev);
        m_layout->addWidget(chip);
    }

    m_layout->addSpacing(6);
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
    for (auto it = m_items.begin(); it != m_items.end(); ++it)
        it.value()->setIcon(glyph(it.key(), hue(it.key(), dark)));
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
