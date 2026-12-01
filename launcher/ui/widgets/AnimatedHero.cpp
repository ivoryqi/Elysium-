// SPDX-License-Identifier: GPL-3.0-only
#include "AnimatedHero.h"

#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>
#include <QtMath>
#include <cmath>
#include <QImage>
#include "Application.h"
#include "settings/SettingsObject.h"
#include "Backdrops.h"
#include "settings/Setting.h"

AnimatedHero::AnimatedHero(QWidget* parent) : QFrame(parent)
{
    m_phase.setStartValue(0.0);
    m_phase.setEndValue(1.0);
    m_phase.setDuration(30000);
    m_phase.setLoopCount(-1);
    m_phase.setEasingCurve(QEasingCurve::Linear);
    connect(&m_phase, &QVariantAnimation::valueChanged, this, [this] { update(); });
    for (const char* key : { "BackdropKind", "BackdropOpacity", "BackdropBlur", "BackdropImage" })
        connect(APPLICATION->settings()->getSetting(key).get(), &Setting::SettingChanged, this, [this] { update(); });
}

void AnimatedHero::setMotionEnabled(bool on)
{
    m_motion = on;
    if (on && isVisible())
        m_phase.start();
    else
        m_phase.pause();
    update();
}

void AnimatedHero::showEvent(QShowEvent* e)
{
    QFrame::showEvent(e);
    if (m_motion)
        m_phase.start();
}

void AnimatedHero::hideEvent(QHideEvent* e)
{
    QFrame::hideEvent(e);
    m_phase.pause();
}

void AnimatedHero::paintEvent(QPaintEvent*)
{
    const QPalette pal = QApplication::palette();
    const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;
    const double t = m_motion ? m_phase.currentValue().toDouble() : 0.0;
    auto* st = APPLICATION->settings();
    const QString kind = st->get("BackdropKind").toString();
    const int opacity = st->get("BackdropOpacity").toInt();
    const int blur = st->get("BackdropBlur").toInt();

    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect());
    QPainterPath clip;
    clip.addRoundedRect(r, 30, 30);
    if (m_squareLeft) {
        QPainterPath q;
        q.addRect(QRectF(r.left(), r.top(), r.width() / 2, r.height()));
        clip = clip.united(q);
    }
    p.setClipPath(clip);
    // base surface so opacity < 100 shows the pane colour
    p.fillRect(r, pal.color(QPalette::Active, QPalette::Base));
    p.setOpacity(qBound(0, opacity, 100) / 100.0);
    if (blur > 0) {
        const double f = 1.0 + blur / 3.0;
        QImage img(qMax(1, int(r.width() / f)), qMax(1, int(r.height() / f)), QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);
        QPainter ip(&img);
        ip.setRenderHint(QPainter::Antialiasing, true);
        ip.scale(1.0 / f, 1.0 / f);
        Backdrops::paint(ip, r, kind, dark, t, st->get("BackdropImage").toString());
        ip.end();
        p.setRenderHint(QPainter::SmoothPixmapTransform, true);
        p.drawImage(r, img);
    } else {
        Backdrops::paint(p, r, kind, dark, t, st->get("BackdropImage").toString());
    }
}
