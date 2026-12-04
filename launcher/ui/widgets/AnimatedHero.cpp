// SPDX-License-Identifier: GPL-3.0-only
#include "AnimatedHero.h"

#include <cstdio>
#include "ui/themes/ElysiumTokens.h"
#include "ui/themes/ElysiumTheme.h"

#include <QApplication>
#include <QPainter>
#include <QRandomGenerator>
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
    // The drift takes 30 s to go round and the backdrop only changes when the drift crosses one of its
    // 32 steps, so the widget repaints about once a second - not on every animation tick. Each repaint
    // re-composites the whole translucent window (and, on a blurring compositor, the blur behind it),
    // which is what kept the launcher busy while nothing was happening. It stays quiet while the window
    // is in the background or the user has asked for reduced motion.
    connect(&m_phase, &QVariantAnimation::valueChanged, this, [this] {
        if (QApplication::instance()->property("elysiumReduceMotion").toBool())
            return;
        QWidget* w = window();
        if (!w || !w->isActiveWindow())
            return;
        // The backdrop is quantised to 32 drift steps, so a repaint between two steps produces the
        // exact same pixels. Repaint on the step change, not on the animation's own tick.
        const int step = int(m_phase.currentValue().toDouble() * 32);
        if (step == m_paintedStep)
            return;
        m_paintedStep = step;
        update();
    });
    for (const char* key : { "BackdropKind", "BackdropOpacity", "BackdropBlur", "BackdropImage", "GlassBlur", "PanelOpacity", "WindowOpacity" })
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
    if (m_bare)
        return;  // the page cards are the surface; there is no panel behind them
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
    clip.addRoundedRect(r, Tokens::radiusLg, Tokens::radiusLg);
    if (m_squareLeft) {
        QPainterPath q;
        q.addRect(QRectF(r.left(), r.top(), r.width() / 2, r.height()));
        clip = clip.united(q);
    }
    p.setClipPath(clip);
    // base surface so opacity < 100 shows the pane colour
    {
        QColor base = pal.color(QPalette::Active, QPalette::Base);
        if (ElysiumTheme::translucent())
            base.setAlpha(int(Tokens::glassAlphaDark * ElysiumTheme::panelScale()));
        p.fillRect(r, base);
    }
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

namespace {
/// Multiplies saturation in place; the blurred backdrop is small (about 1/7 scale), so this is cheap.
void saturate(QImage& img, qreal factor)
{
    if (img.isNull())
        return;
    QImage out = img.convertToFormat(QImage::Format_ARGB32);
    for (int y = 0; y < out.height(); ++y) {
        auto* line = reinterpret_cast<QRgb*>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            QColor c = QColor::fromRgb(line[x]);
            float h, s, l, a;
            c.getHslF(&h, &s, &l, &a);
            if (s > 0.0f)
                c.setHslF(h, float(qBound(0.0, double(s) * factor, 1.0)), l, a);
            line[x] = c.rgba();
        }
    }
    img = out;
}

/// A 64px tiled noise at a few percent alpha: what stops a blurred panel reading as a flat gradient.
void grain(QImage& img)
{
    static const QImage noise = [] {
        QImage n(64, 64, QImage::Format_ARGB32_Premultiplied);
        n.fill(Qt::transparent);
        QRandomGenerator rng(0xE1F5);
        QPainter p(&n);
        for (int y = 0; y < 64; ++y)
            for (int x = 0; x < 64; ++x) {
                const int v = int(rng.bounded(255));
                p.setPen(QColor(v, v, v, 12));
                p.drawPoint(x, y);
            }
        return n;
    }();
    if (img.isNull())
        return;
    QImage out = img.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QPainter p(&out);
    p.setCompositionMode(QPainter::CompositionMode_SourceOver);
    p.drawTiledPixmap(out.rect(), QPixmap::fromImage(noise));
    p.end();
    img = out;
}
}  // namespace

QImage AnimatedHero::blurredBackdrop()
{
    if (size().isEmpty())
        return {};
    auto* st = APPLICATION->settings();
    const bool dark = QApplication::palette().color(QPalette::Active, QPalette::Window).lightness() < 128;
    const QString kind = st->get("BackdropKind").toString();
    const QString image = st->get("BackdropImage").toString();
    const int opacity = st->get("BackdropOpacity").toInt();
    // The drifting light only needs a coarse step; anything finer re-renders for no visible gain.
    const int step = m_motion ? int(m_phase.currentValue().toDouble() * 32) : 0;
    const QString key = QString("%1|%2|%3|%4|%5|%6|%7|%8")
                            .arg(kind, image)
                            .arg(opacity)
                            .arg(dark ? 1 : 0)
                            .arg(step)
                            .arg(width())
                            .arg(height())
                            .arg(ElysiumTheme::blurStrength());
    if (key == m_blurKey && m_blurSize == size() && !m_blurCache.isNull())
        return m_blurCache;
    static const bool perf = qEnvironmentVariableIsSet("ELYSIUM_PERF");
    QElapsedTimer perfT;
    if (perf)
        perfT.start();

    const double f = Tokens::blurFactor(ElysiumTheme::blurStrength());
    QImage small(qMax(1, int(width() / f)), qMax(1, int(height() / f)), QImage::Format_ARGB32_Premultiplied);
    small.fill(Qt::transparent);
    {
        QPainter ip(&small);
        ip.setRenderHint(QPainter::Antialiasing, true);
        ip.scale(1.0 / f, 1.0 / f);
        Backdrops::paint(ip, QRectF(0, 0, width(), height()), kind, dark, step / 32.0, image);
    }
    // Vibrancy, the way a frosted material does it: lift the saturation of the blurred backdrop and
    // add a faint grain, both on the cheap small image so the drifting light stays smooth.
    saturate(small, 1.25);
    // Two smooth passes up: the first removes the blockiness, the second softens the result.
    QImage mid = small.scaled(width() / 2, height() / 2, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    m_blurCache = mid.scaled(width(), height(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    grain(m_blurCache);
    m_blurSize = size();
    m_blurKey = key;
    if (perf)
        fprintf(stderr, "PERF hero blur build %dx%d %.1f ms\n", width(), height(), perfT.nsecsElapsed() / 1e6);
    return m_blurCache;
}
