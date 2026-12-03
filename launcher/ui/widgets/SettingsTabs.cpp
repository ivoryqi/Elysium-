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
#include "SettingsTabs.h"

#include <QApplication>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QLinearGradient>
#include <QPainterPath>
#include <QWheelEvent>

namespace {
constexpr int kInset = 3;      // the track's own padding, the way macOS insets a segmented control
constexpr int kHeight = 30;
constexpr int kPadX = 13;      // horizontal padding inside one tab
constexpr int kTrackRadius = 9;
constexpr int kPillRadius = 7;
}  // namespace

SettingsTabs::SettingsTabs(QWidget* parent) : QWidget(parent)
{
    setFixedHeight(kHeight);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);
    m_anim = new QVariantAnimation(this);
    m_anim->setDuration(180);
    m_anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(m_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
        m_pill = v.toReal();
        update();
    });
}

void SettingsTabs::setLabels(const QStringList& labels)
{
    if (m_labels == labels)
        return;
    m_labels = labels;
    m_widths.clear();
    const QFontMetrics fm(font());
    for (const QString& l : m_labels)
        m_widths.append(qMax<qreal>(44.0, fm.horizontalAdvance(l) + 2.0 * kPadX));
    if (m_current >= m_labels.size())
        m_current = qMax(0, m_labels.size() - 1);
    m_pill = m_current;
    m_scroll = 0;
    setFixedWidth(int(std::ceil(contentWidth())));
    updateGeometry();
    update();
}

qreal SettingsTabs::tabWidth(int index) const
{
    if (index < 0 || index >= m_widths.size())
        return 0;
    return m_widths.at(index);
}

qreal SettingsTabs::contentWidth() const
{
    qreal total = 2.0 * kInset;
    for (qreal w : m_widths)
        total += w;
    return total;
}

qreal SettingsTabs::tabX(int index) const
{
    qreal x = kInset - m_scroll;
    for (int i = 0; i < index && i < m_widths.size(); ++i)
        x += m_widths.at(i);
    return x;
}

qreal SettingsTabs::maxScroll() const
{
    return qMax<qreal>(0.0, contentWidth() - width());
}

QSize SettingsTabs::sizeHint() const
{
    return QSize(int(std::ceil(contentWidth())), kHeight);
}

void SettingsTabs::setCurrent(int index, bool animate)
{
    if (index < 0 || index >= m_labels.size())
        return;
    const bool wasCurrent = (index == m_current);
    m_current = index;
    const bool reduce = qApp && qApp->property("elysiumReduceMotion").toBool();
    if (animate && !reduce && !wasCurrent) {
        m_anim->stop();
        m_anim->setStartValue(m_pill);
        m_anim->setEndValue(qreal(index));
        m_anim->start();
    } else {
        m_anim->stop();
        m_pill = index;
    }
    ensureVisible(tabX(index), tabWidth(index));
    update();
}

void SettingsTabs::ensureVisible(qreal x, qreal w)
{
    qreal s = m_scroll;
    if (x - kInset < 0)
        s += (x - kInset);
    else if (x + w + kInset > width())
        s += (x + w + kInset - width());
    s = qBound<qreal>(0.0, s, maxScroll());
    if (!qFuzzyCompare(s, m_scroll)) {
        m_scroll = s;
        update();
    }
}

int SettingsTabs::indexAt(const QPoint& p) const
{
    for (int i = 0; i < m_labels.size(); ++i) {
        const qreal x = tabX(i);
        if (p.x() >= x && p.x() < x + tabWidth(i))
            return i;
    }
    return -1;
}

void SettingsTabs::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QPalette pal = QApplication::palette();
    const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;

    // The track is a recessed well: darker at the top, a bright hairline along the lower lip.
    const QRectF track(0.5, 0.5, width() - 1.0, height() - 1.0);
    QLinearGradient well(0, 0, 0, height());
    if (dark) {
        well.setColorAt(0.0, QColor(0, 0, 0, 70));
        well.setColorAt(1.0, QColor(255, 255, 255, 16));
    } else {
        well.setColorAt(0.0, QColor(0, 0, 0, 26));
        well.setColorAt(1.0, QColor(255, 255, 255, 170));
    }
    p.setPen(Qt::NoPen);
    p.setBrush(well);
    p.drawRoundedRect(track, kTrackRadius, kTrackRadius);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(dark ? QColor(255, 255, 255, 26) : QColor(0, 0, 0, 30), 1));
    p.drawRoundedRect(track, kTrackRadius, kTrackRadius);
    // lower lip highlight
    p.setPen(QPen(dark ? QColor(255, 255, 255, 38) : QColor(255, 255, 255, 220), 1));
    p.drawLine(QPointF(kTrackRadius, height() - 0.5), QPointF(width() - kTrackRadius, height() - 0.5));

    if (m_labels.isEmpty())
        return;

    // The pill sits between two tabs while it slides, so its rect is interpolated from the
    // animated position rather than snapped to a tab.
    const int lo = qBound(0, int(std::floor(m_pill)), m_labels.size() - 1);
    const int hi = qBound(0, int(std::ceil(m_pill)), m_labels.size() - 1);
    const qreal t = qBound<qreal>(0.0, m_pill - lo, 1.0);
    const qreal pillX = tabX(lo) + (tabX(hi) - tabX(lo)) * t;
    const qreal pillW = tabWidth(lo) + (tabWidth(hi) - tabWidth(lo)) * t;

    QPainterPath clip;
    clip.addRoundedRect(track.adjusted(kInset, kInset, -kInset, -kInset), kPillRadius, kPillRadius);
    p.save();
    p.setClipPath(clip);
    const QRectF pill(pillX, kInset, pillW, height() - 2.0 * kInset);
    // soft shadow under the raised pill
    p.setPen(Qt::NoPen);
    for (int i = 3; i >= 1; --i) {
        p.setBrush(QColor(0, 0, 0, dark ? 22 : 12));
        p.drawRoundedRect(pill.adjusted(-i * 0.5, i * 0.6, i * 0.5, i * 1.2), kPillRadius, kPillRadius);
    }
    // glass body: lighter at the top, the way light falls on a raised surface
    QLinearGradient body(0, pill.top(), 0, pill.bottom());
    if (dark) {
        body.setColorAt(0.0, QColor(255, 255, 255, 78));
        body.setColorAt(1.0, QColor(255, 255, 255, 36));
    } else {
        body.setColorAt(0.0, QColor(255, 255, 255, 255));
        body.setColorAt(1.0, QColor(244, 246, 249, 240));
    }
    p.setBrush(body);
    p.drawRoundedRect(pill, kPillRadius, kPillRadius);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(dark ? QColor(255, 255, 255, 40) : QColor(0, 0, 0, 30), 1));
    p.drawRoundedRect(pill.adjusted(0.5, 0.5, -0.5, -0.5), kPillRadius, kPillRadius);
    // specular edge along the top
    p.setPen(QPen(QColor(255, 255, 255, dark ? 90 : 255), 1));
    p.drawLine(QPointF(pill.left() + kPillRadius * 0.8, pill.top() + 1.0), QPointF(pill.right() - kPillRadius * 0.8, pill.top() + 1.0));
    p.restore();

    QFont f = font();
    f.setPointSizeF(qMax(9.0, f.pointSizeF()));
    f.setWeight(QFont::Medium);
    for (int i = 0; i < m_labels.size(); ++i) {
        const qreal x = tabX(i);
        if (x + tabWidth(i) < 0 || x > width())
            continue;
        QFont fi = f;
        if (i == m_current)
            fi.setWeight(QFont::DemiBold);
        p.setFont(fi);
        QColor c = pal.color(QPalette::Active, QPalette::WindowText);
        if (i != m_current)
            c.setAlpha(i == m_hover ? 220 : 150);
        p.setPen(c);
        p.drawText(QRectF(x, kInset, tabWidth(i), height() - 2.0 * kInset), Qt::AlignCenter, m_labels.at(i));
    }
}

void SettingsTabs::mousePressEvent(QMouseEvent* event)
{
    if (event->button() != Qt::LeftButton)
        return QWidget::mousePressEvent(event);
    const int i = indexAt(event->pos());
    if (i >= 0 && i != m_current) {
        setCurrent(i);
        emit activated(i);
    }
    setFocus(Qt::MouseFocusReason);
}

void SettingsTabs::mouseMoveEvent(QMouseEvent* event)
{
    const int i = indexAt(event->pos());
    if (i != m_hover) {
        m_hover = i;
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void SettingsTabs::leaveEvent(QEvent* event)
{
    if (m_hover != -1) {
        m_hover = -1;
        update();
    }
    QWidget::leaveEvent(event);
}

void SettingsTabs::wheelEvent(QWheelEvent* event)
{
    // A tab strip that overflows scrolls sideways; a strip that fits passes the wheel on so the
    // settings page behind it still scrolls.
    if (maxScroll() <= 0) {
        event->ignore();
        return;
    }
    const int dy = event->angleDelta().y();
    const int dx = event->angleDelta().x();
    const qreal step = (dy != 0 ? dy : dx) / 120.0 * 48.0;
    m_scroll = qBound<qreal>(0.0, m_scroll - step, maxScroll());
    update();
    event->accept();
}

void SettingsTabs::keyPressEvent(QKeyEvent* event)
{
    int next = m_current;
    switch (event->key()) {
        case Qt::Key_Left:
            next = qMax(0, m_current - 1);
            break;
        case Qt::Key_Right:
            next = qMin(m_labels.size() - 1, m_current + 1);
            break;
        case Qt::Key_Home:
            next = 0;
            break;
        case Qt::Key_End:
            next = m_labels.size() - 1;
            break;
        default:
            return QWidget::keyPressEvent(event);
    }
    if (next != m_current) {
        setCurrent(next);
        emit activated(next);
    }
    event->accept();
}
