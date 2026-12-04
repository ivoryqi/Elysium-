// SPDX-License-Identifier: GPL-3.0-only
#include "Sidebar.h"
#include "SlideIndicator.h"
#include <QImage>
#include <QPainter>
#include <QPainterPath>

#include <QApplication>
#include <QEvent>
#include <QHBoxLayout>
#include <QIcon>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QKeyEvent>
#include <QPushButton>
#include <QVBoxLayout>

#include "ui/themes/ElysiumTheme.h"
#include "ui/themes/ElysiumTokens.h"

/// Thin monochrome outline glyphs, drawn rather than loaded so they follow the theme text colour
/// and read as native sidebar icons instead of full-colour artwork. The settings sheet's sidebar
/// draws its rows with the same glyphs.
QIcon sidebarGlyph(const QString& id, const QColor& c)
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
        p.drawPath(body);
        QPainterPath door;
        door.moveTo(6.5, 13.5);
        door.lineTo(6.5, 10.6);
        door.quadTo(6.5, 10.0, 7.1, 10.0);
        door.lineTo(8.9, 10.0);
        door.quadTo(9.5, 10.0, 9.5, 10.6);
        door.lineTo(9.5, 13.5);
        p.drawPath(door);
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
    } else if (id == "downloads") {
        p.drawLine(QPointF(8.0, 2.4), QPointF(8.0, 9.4));
        p.drawPolyline(QPolygonF({ QPointF(4.6, 6.2), QPointF(8.0, 9.6), QPointF(11.4, 6.2) }));
        p.drawPolyline(QPolygonF({ QPointF(3.0, 11.2), QPointF(3.0, 13.2), QPointF(13.0, 13.2), QPointF(13.0, 11.2) }));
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
    } else if (id == "launcher-settings") {
        p.drawLine(QPointF(2.6, 5.2), QPointF(13.4, 5.2));
        p.drawLine(QPointF(2.6, 10.8), QPointF(13.4, 10.8));
        p.setBrush(c);
        p.drawEllipse(QPointF(5.6, 5.2), 1.5, 1.5);
        p.drawEllipse(QPointF(10.4, 10.8), 1.5, 1.5);
    } else if (id == "language-settings") {
        p.drawRoundedRect(QRectF(2.6, 3.0, 10.8, 7.6), 2.4, 2.4);
        p.drawPolyline(QPolygonF({ QPointF(5.6, 10.6), QPointF(5.2, 13.0), QPointF(8.2, 10.6) }));
    } else if (id == "appearance-settings") {
        p.drawEllipse(QPointF(8, 8), 5.6, 5.6);
        QPainterPath half;
        half.moveTo(8, 2.4);
        half.arcTo(QRectF(2.4, 2.4, 11.2, 11.2), 90, 180);
        half.closeSubpath();
        p.setBrush(c);
        p.drawPath(half);
    } else if (id == "minecraft-settings") {
        QPolygonF hex({ QPointF(8, 2.2), QPointF(13.2, 5.0), QPointF(13.2, 11.0), QPointF(8, 13.8), QPointF(2.8, 11.0), QPointF(2.8, 5.0) });
        p.drawPolygon(hex);
        p.drawPolyline(QPolygonF({ QPointF(2.8, 5.0), QPointF(8, 8.0), QPointF(13.2, 5.0) }));
        p.drawLine(QPointF(8, 8.0), QPointF(8, 13.8));
    } else if (id == "java-settings") {
        p.drawRoundedRect(QRectF(3.2, 6.2, 7.4, 6.6), 1.8, 1.8);
        QPainterPath handle;
        handle.moveTo(10.6, 7.4);
        handle.quadTo(13.6, 7.4, 13.6, 9.4);
        handle.quadTo(13.6, 11.4, 10.6, 11.4);
        p.drawPath(handle);
        p.drawLine(QPointF(5.4, 2.8), QPointF(5.4, 4.6));
        p.drawLine(QPointF(8.2, 2.8), QPointF(8.2, 4.6));
    } else if (id == "accounts") {
        p.drawEllipse(QPointF(8, 5.6), 2.5, 2.5);
        QPainterPath sh;
        sh.moveTo(3.2, 13.4);
        sh.quadTo(3.2, 9.4, 8, 9.4);
        sh.quadTo(12.8, 9.4, 12.8, 13.4);
        p.drawPath(sh);
    } else if (id == "apis") {
        p.drawRoundedRect(QRectF(2.8, 3.2, 10.4, 4.0), 1.6, 1.6);
        p.drawRoundedRect(QRectF(2.8, 8.8, 10.4, 4.0), 1.6, 1.6);
        p.setBrush(c);
        p.drawEllipse(QPointF(5.2, 5.2), 0.7, 0.7);
        p.drawEllipse(QPointF(5.2, 10.8), 0.7, 0.7);
    } else if (id == "external-tools") {
        p.drawLine(QPointF(3.8, 12.2), QPointF(9.0, 7.0));
        p.drawEllipse(QPointF(10.6, 5.4), 2.6, 2.6);
    } else if (id == "proxy-settings") {
        p.drawLine(QPointF(2.8, 5.6), QPointF(13.0, 5.6));
        p.drawPolyline(QPolygonF({ QPointF(10.6, 3.2), QPointF(13.0, 5.6), QPointF(10.6, 8.0) }));
        p.drawLine(QPointF(13.2, 10.8), QPointF(3.0, 10.8));
        p.drawPolyline(QPolygonF({ QPointF(5.4, 8.4), QPointF(3.0, 10.8), QPointF(5.4, 13.2) }));
    }
    p.end();
    return QIcon(pm);
}

Sidebar::Sidebar(QWidget* parent) : QWidget(parent)
{
    setObjectName("sidebar");
    setFixedWidth(206);
    m_layout = new QVBoxLayout(this);
    // 2px, not 18: the wordmark's line box is taller than its glyphs, so a larger top margin put
    // its centre ~18px below the toolbar capsules. This lines the two up on one row.
    m_layout->setContentsMargins(12, 4, 12, 14);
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
    m_sectionLayout = nullptr;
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
        av->setFixedSize(26, 26);
        av->setAlignment(Qt::AlignCenter);
        av->setText(tr("E"));
        m_avatar = av;
        auto* col = new QVBoxLayout();
        col->setContentsMargins(0, 0, 0, 0);
        col->setSpacing(0);
        auto* nm = new QLabel(tr("Elysium Launcher"), chip);
        nm->setObjectName("sidebarUserName");
        m_userName = nm;
        auto* sub = new QLabel(tr("Local profile"), chip);
        sub->setObjectName("sidebarUserSub");
        m_userSub = sub;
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
    // 220ms per the motion spec (selection pill); segmented controls use motionBase (200).
    SlideIndicator::attach(this, "sidebarItem", "sideIndicator", 220);
}

void Sidebar::setAccount(const QString& name, const QPixmap& face)
{
    if (!m_avatar)
        return;
    const int side = 26;
    const qreal dpr = devicePixelRatioF();
    QPixmap head(QSize(side, side) * dpr);
    head.setDevicePixelRatio(dpr);
    head.fill(Qt::transparent);
    QImage src(8, 8, QImage::Format_ARGB32);
    if (!face.isNull()) {
        src = face.scaled(8, 8, Qt::IgnoreAspectRatio, Qt::FastTransformation).toImage().convertToFormat(QImage::Format_ARGB32);
    } else {
        // A drawn default head for the no-skin case: a plain 8x8 face, not a Mojang asset.
        src.fill(QColor("#c08a62"));
        QPainter sp(&src);
        sp.fillRect(0, 0, 8, 2, QColor("#4a3222"));
        sp.fillRect(0, 2, 1, 1, QColor("#4a3222"));
        sp.fillRect(7, 2, 1, 1, QColor("#4a3222"));
        sp.fillRect(1, 4, 2, 1, QColor("#ffffff"));
        sp.fillRect(5, 4, 2, 1, QColor("#ffffff"));
        sp.fillRect(2, 4, 1, 1, QColor("#3c3a8f"));
        sp.fillRect(5, 4, 1, 1, QColor("#3c3a8f"));
        sp.fillRect(3, 5, 2, 1, QColor("#9a6a48"));
        sp.fillRect(2, 6, 4, 1, QColor("#6e4730"));
    }
    QPainter p(&head);
    p.setRenderHint(QPainter::Antialiasing, true);
    QPainterPath clip;
    clip.addRoundedRect(QRectF(0, 0, side, side), 7, 7);
    p.setClipPath(clip);
    p.setRenderHint(QPainter::SmoothPixmapTransform, false);
    p.drawImage(QRectF(0, 0, side, side), src);
    p.setClipping(false);
    p.setPen(QPen(QColor(255, 255, 255, 40), 1));
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(QRectF(0.5, 0.5, side - 1, side - 1), 7, 7);
    m_avatar->setPixmap(head);
    m_avatar->setStyleSheet("background: transparent;");
    if (m_userName)
        m_userName->setText(name.isEmpty() ? tr("Elysium Launcher") : name);
    if (m_userSub)
        m_userSub->setText(name.isEmpty() ? tr("Local profile") : tr("Minecraft account"));
}

void Sidebar::section(const QString& label)
{
    auto* header = new QPushButton(this);
    header->setObjectName("sidebarSection");
    header->setFlat(true);
    header->setCheckable(true);
    header->setChecked(true);
    header->setAutoDefault(false);
    header->setCursor(Qt::PointingHandCursor);
    header->setFocusPolicy(Qt::NoFocus);
    m_layout->addWidget(header);

    auto* body = new QWidget(this);
    body->setObjectName("sidebarSectionBody");
    auto* bl = new QVBoxLayout(body);
    bl->setContentsMargins(0, 0, 0, 0);
    bl->setSpacing(2);
    m_layout->addWidget(body);
    m_sectionLayout = bl;

    auto setLabel = [header, label](bool open) {
        header->setText(QStringLiteral("%1  %2").arg(label, open ? QString::fromUtf8("\u2304") : QString::fromUtf8("\u203A")));
    };
    setLabel(true);
    connect(header, &QPushButton::toggled, this, [header, body, setLabel](bool open) {
        body->setVisible(open);
        setLabel(open);
    });
}

bool Sidebar::eventFilter(QObject* watched, QEvent* event)
{
    // Up/Down between the rail items, wherever the focus currently sits inside one.
    if (event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Up || key->key() == Qt::Key_Down) {
            QList<QPushButton*> rows;
            for (auto* b : m_items)
                if (b->isVisible() && b->isEnabled())
                    rows.append(b);
            if (!rows.isEmpty()) {
                int i = rows.indexOf(qobject_cast<QPushButton*>(watched));
                if (i >= 0) {
                    i = (i + (key->key() == Qt::Key_Down ? 1 : rows.size() - 1)) % rows.size();
                    rows[i]->setFocus(Qt::TabFocusReason);
                    return true;
                }
            }
        }
    }
    return QWidget::eventFilter(watched, event);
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
    if (m_sectionLayout)
        m_sectionLayout->addWidget(b);
    else
        m_layout->addWidget(b);
    m_items.insert(id, b);
    if (needsInstance)
        m_instanceItems.append(b);
    b->installEventFilter(this);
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
        it.value()->setIcon(sidebarGlyph(it.key(), c));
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
