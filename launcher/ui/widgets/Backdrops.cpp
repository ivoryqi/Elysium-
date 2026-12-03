// SPDX-License-Identifier: GPL-3.0-only
#include "Backdrops.h"
#include "ui/themes/ElysiumTheme.h"

#include <QHash>
#include <QImage>
#include <QLinearGradient>
#include <QPainterPath>
#include <QRadialGradient>
#include <QRandomGenerator>
#include <QtMath>
#include <cmath>

// The resource object lives in a static library, so it needs an explicit init.
static void ensureBackdropResources()
{
    static const bool once = [] {
        Q_INIT_RESOURCE(backdrops);
        return true;
    }();
    Q_UNUSED(once);
}

namespace Backdrops {

QStringList kinds()
{
    return { "sea", "clouds", "peaks", "caucasus", "cloudsea", "silverthorne", "ripples", "grain", "contour", "paper", "none", "custom" };
}

QString label(const QString& id)
{
    if (id == "sea") return "Sea";
    if (id == "clouds") return "Above the clouds";
    if (id == "peaks") return "Peaks";
    if (id == "caucasus") return "Caucasus";
    if (id == "cloudsea") return "Sea of clouds";
    if (id == "silverthorne") return "Silverthorne";
    if (id == "ripples") return "Ripples";
    if (id == "grain") return "Grain";
    if (id == "contour") return "Contour lines";
    if (id == "paper") return "Paper";
    if (id == "none") return "None";
    return "Custom image";
}

static QColor mix(const QColor& a, const QColor& b, double f)
{
    return QColor(int(a.red() + (b.red() - a.red()) * f), int(a.green() + (b.green() - a.green()) * f), int(a.blue() + (b.blue() - a.blue()) * f));
}

static void softCloud(QPainter& p, QPointF c, double w, double h, QColor col, int alpha)
{
    p.setPen(Qt::NoPen);
    for (int i = 0; i < 6; ++i) {
        QPointF q(c.x() + (i - 2.5) * w * 0.2, c.y() + ((i % 2) ? -h * 0.18 : h * 0.12));
        QRadialGradient g(q, w * 0.3);
        col.setAlpha(alpha);
        g.setColorAt(0, col);
        col.setAlpha(0);
        g.setColorAt(1, col);
        p.setBrush(g);
        p.drawEllipse(q, w * 0.3, h * 0.55);
    }
}

static void paintSea(QPainter& p, const QRectF& r, bool dark, double t)
{
    const double a = t * 2 * M_PI;
    QLinearGradient sky(r.topLeft(), r.bottomLeft());
    sky.setColorAt(0.0, dark ? QColor("#0f4c5a") : QColor("#bfe3ea"));
    sky.setColorAt(0.6, dark ? QColor("#0c3a46") : QColor("#e2efee"));
    sky.setColorAt(1.0, dark ? QColor("#08262e") : QColor("#e2efee"));
    p.fillRect(r, sky);

    // sun with a soft halo
    const QPointF sunC(r.width() * 0.72, r.height() * 0.50 + 4 * qSin(a));
    const double sr = r.height() * 0.09;
    QRadialGradient halo(sunC, sr * 3.2);
    QColor hc = dark ? QColor("#98ded6") : QColor("#fff8ea");
    hc.setAlpha(dark ? 60 : 130);
    halo.setColorAt(0, hc);
    hc.setAlpha(0);
    halo.setColorAt(1, hc);
    p.setPen(Qt::NoPen);
    p.setBrush(halo);
    p.drawEllipse(sunC, sr * 3.2, sr * 3.2);
    p.setBrush(dark ? QColor("#98ded6") : QColor("#fbf7ee"));
    p.drawEllipse(sunC, sr, sr);

    // soft clouds drifting right
    auto cloud = [&](double cx, double cy, double w, double h, int alpha) {
        QColor c = dark ? QColor(190, 215, 220) : QColor(255, 255, 255);
        const double x = r.left() + std::fmod(cx * r.width() + t * r.width() * 0.35 + r.width() * 1.4, r.width() * 1.4) - r.width() * 0.2;
        for (int i = 0; i < 5; ++i) {
            QRadialGradient g(QPointF(x + (i - 2) * w * 0.22, cy * r.height() + ((i % 2) ? -h * 0.15 : h * 0.1)), w * 0.3);
            c.setAlpha(alpha);
            g.setColorAt(0, c);
            c.setAlpha(0);
            g.setColorAt(1, c);
            p.setBrush(g);
            p.drawEllipse(QPointF(x + (i - 2) * w * 0.22, cy * r.height() + ((i % 2) ? -h * 0.15 : h * 0.1)), w * 0.3, h * 0.5);
        }
    };
    cloud(0.18, 0.18, r.width() * 0.55, r.height() * 0.12, dark ? 70 : 150);
    cloud(0.60, 0.28, r.width() * 0.45, r.height() * 0.10, dark ? 50 : 120);
    cloud(0.95, 0.12, r.width() * 0.35, r.height() * 0.08, dark ? 40 : 110);

    // layered waves
    const QColor top = dark ? QColor("#15707c") : QColor("#82c4cb");
    const QColor bot = dark ? QColor("#07242c") : QColor("#124f5c");
    for (int i = 0; i < 5; ++i) {
        const double f = i / 4.0;
        const double base = r.height() * (0.58 + 0.10 * i);
        const double amp = r.height() * (0.022 + 0.006 * i);
        const double k = 2 * M_PI / (r.width() * (0.9 - 0.12 * i));
        const double ph = a * (i % 2 ? 1 : -1) + i * 1.7;
        QPainterPath w;
        w.moveTo(r.left(), r.bottom());
        for (double x = r.left(); x <= r.right() + 6; x += 6)
            w.lineTo(x, base + amp * qSin(k * x + ph) + amp * 0.35 * qSin(2.1 * k * x - ph));
        w.lineTo(r.right(), r.bottom());
        w.closeSubpath();
        QColor c(int(top.red() + (bot.red() - top.red()) * f), int(top.green() + (bot.green() - top.green()) * f), int(top.blue() + (bot.blue() - top.blue()) * f));
        p.setBrush(c);
        p.drawPath(w);
    }
}

static void paintClouds(QPainter& p, const QRectF& r, bool dark, double t)
{
    const double a = t * 2 * M_PI;
    QLinearGradient sky(r.topLeft(), r.bottomLeft());
    sky.setColorAt(0, dark ? QColor("#0d2a4a") : QColor("#7fb2dc"));
    sky.setColorAt(0.55, dark ? QColor("#2d4a6c") : QColor("#dbe9f2"));
    sky.setColorAt(1, dark ? QColor("#6a6275") : QColor("#fbe7c9"));
    p.fillRect(r, sky);
    // distant peaks
    QPainterPath pk;
    pk.moveTo(r.left() + r.width() * 0.45, r.top() + r.height() * 0.62);
    const double xs[] = { 0.52, 0.58, 0.63, 0.70, 0.76, 0.85, 1.0 };
    const double ys[] = { 0.46, 0.50, 0.40, 0.48, 0.44, 0.52, 0.5 };
    for (int i = 0; i < 7; ++i) pk.lineTo(r.left() + r.width() * xs[i], r.top() + r.height() * ys[i]);
    pk.lineTo(r.right(), r.bottom());
    pk.lineTo(r.left() + r.width() * 0.4, r.bottom());
    pk.closeSubpath();
    p.setPen(Qt::NoPen);
    p.setBrush(dark ? QColor(30, 45, 75, 230) : QColor(120, 140, 172, 200));
    p.drawPath(pk);
    // cloud sea: several banks
    for (int row = 0; row < 5; ++row) {
        const double y = r.top() + r.height() * (0.58 + row * 0.1);
        for (int i = 0; i < 7; ++i) {
            const double x = r.left() + std::fmod(i * 0.19 * r.width() + t * r.width() * (0.12 + row * 0.03) * (row % 2 ? -1 : 1) + r.width() * 3, r.width() * 1.3) - r.width() * 0.15;
            softCloud(p, QPointF(x, y + 6 * qSin(a + i)), r.width() * (0.35 + row * 0.04), r.height() * 0.2, dark ? QColor(150, 170, 200) : (row < 2 ? QColor(255, 244, 228) : QColor(255, 255, 255)), dark ? 70 : 150);
        }
    }
}

static void paintPeaks(QPainter& p, const QRectF& r, bool dark, double t)
{
    const double a = t * 2 * M_PI;
    QLinearGradient sky(r.topLeft(), r.bottomLeft());
    sky.setColorAt(0, dark ? QColor("#2a2540") : QColor("#f2d3b0"));
    sky.setColorAt(0.6, dark ? QColor("#5a4a58") : QColor("#f8e6cf"));
    sky.setColorAt(1, dark ? QColor("#3a3550") : QColor("#e9d2b8"));
    p.fillRect(r, sky);
    QRadialGradient glow(QPointF(r.width() * 0.55, r.height() * 0.45), r.width() * 0.5);
    glow.setColorAt(0, dark ? QColor(255, 180, 120, 90) : QColor(255, 235, 200, 190));
    glow.setColorAt(1, QColor(255, 235, 200, 0));
    p.fillRect(r, glow);
    QPainterPath ridge;
    ridge.moveTo(r.left() + r.width() * 0.2, r.bottom());
    const double xs[] = { 0.28, 0.36, 0.43, 0.47, 0.53, 0.58, 0.64, 0.70, 0.80 };
    const double ys[] = { 0.60, 0.42, 0.34, 0.37, 0.26, 0.31, 0.30, 0.45, 0.62 };
    for (int i = 0; i < 9; ++i) ridge.lineTo(r.left() + r.width() * xs[i], r.top() + r.height() * ys[i]);
    ridge.lineTo(r.left() + r.width() * 0.9, r.bottom());
    ridge.closeSubpath();
    QLinearGradient rg(r.topLeft(), r.bottomLeft());
    rg.setColorAt(0, dark ? QColor("#1b2238") : QColor("#4a5268"));
    rg.setColorAt(1, dark ? QColor("#10162a") : QColor("#2e3550"));
    p.setPen(Qt::NoPen);
    p.setBrush(rg);
    p.drawPath(ridge);
    for (int row = 0; row < 4; ++row) {
        const double y = r.top() + r.height() * (0.55 + row * 0.13);
        for (int i = 0; i < 6; ++i) {
            const double x = r.left() + std::fmod(i * 0.24 * r.width() + t * r.width() * 0.1 * (row % 2 ? -1 : 1) + r.width() * 3, r.width() * 1.4) - r.width() * 0.2;
            QColor c = row < 2 ? (dark ? QColor(210, 170, 160) : QColor(255, 226, 196)) : (dark ? QColor(40, 50, 85) : QColor(70, 82, 120));
            softCloud(p, QPointF(x, y + 5 * qSin(a + i * 1.3)), r.width() * 0.42, r.height() * 0.22, c, row < 2 ? 130 : 200);
        }
    }
}

static void paintRipples(QPainter& p, const QRectF& r, bool dark, double t)
{
    p.fillRect(r, dark ? QColor("#0f2a33") : QColor("#e4f1f2"));
    p.setBrush(Qt::NoBrush);
    for (int k = 0; k < 3; ++k) {
        const QPointF c(r.width() * (0.25 + 0.3 * k), r.height() * (0.35 + 0.2 * (k % 2)));
        for (int i = 0; i < 9; ++i) {
            const double rad = std::fmod(i * 46 + t * 92 + k * 31, 414.0);
            const double fade = 1.0 - rad / 414.0;
            QColor col = dark ? QColor(150, 220, 225) : QColor(20, 120, 140);
            col.setAlphaF(0.22 * fade);
            p.setPen(QPen(col, 1.5));
            p.drawEllipse(c, rad, rad * 0.8);
        }
    }
}

static void paintGrain(QPainter& p, const QRectF& r, bool dark)
{
    p.fillRect(r, dark ? QColor("#141c20") : QColor("#eef0ea"));
    QRadialGradient g(QPointF(r.width() * 0.3, r.height() * 0.2), r.width() * 0.8);
    g.setColorAt(0, dark ? QColor(60, 110, 120, 90) : QColor(255, 255, 255, 160));
    g.setColorAt(1, QColor(0, 0, 0, 0));
    p.fillRect(r, g);
    QRandomGenerator rng(7);
    p.setPen(Qt::NoPen);
    const int n = int(r.width() * r.height() / 90);
    for (int i = 0; i < n; ++i) {
        const int v = rng.bounded(2) ? 255 : 0;
        p.setBrush(QColor(v, v, v, dark ? (v ? 14 : 30) : (v ? 40 : 14)));
        p.drawRect(QRectF(rng.bounded(int(r.width())), rng.bounded(int(r.height())), 1.5, 1.5));
    }
}

static void paintContour(QPainter& p, const QRectF& r, bool dark, double t)
{
    p.fillRect(r, dark ? QColor("#10211f") : QColor("#f1f2ea"));
    p.setBrush(Qt::NoBrush);
    const double a = t * 2 * M_PI;
    for (int i = 0; i < 26; ++i) {
        QPainterPath path;
        const double base = r.height() * (0.05 + i * 0.04);
        for (double x = r.left(); x <= r.right() + 8; x += 8) {
            const double y = base + 22 * qSin(x * 0.006 + i * 0.35 + a) + 14 * qSin(x * 0.013 - i * 0.2 - a);
            if (x == r.left()) path.moveTo(x, y); else path.lineTo(x, y);
        }
        QColor c = dark ? QColor(140, 210, 190) : QColor(40, 110, 100);
        c.setAlpha(i % 5 == 0 ? 70 : 34);
        p.setPen(QPen(c, i % 5 == 0 ? 1.4 : 1.0));
        p.drawPath(path);
    }
}

static void paintPaper(QPainter& p, const QRectF& r, bool dark)
{
    p.fillRect(r, dark ? QColor("#1d1b19") : QColor("#f4efe6"));
    QRandomGenerator rng(11);
    p.setPen(Qt::NoPen);
    for (int i = 0; i < int(r.width() * r.height() / 400); ++i) {
        p.setBrush(QColor(dark ? 255 : 90, dark ? 240 : 70, dark ? 220 : 40, 10));
        p.drawEllipse(QPointF(rng.bounded(int(r.width())), rng.bounded(int(r.height()))), 1.2, 0.8);
    }
}

void paint(QPainter& p, const QRectF& r, const QString& kind, bool dark, double t, const QString& customImage)
{
    if (kind == "caucasus" || kind == "cloudsea" || kind == "silverthorne") {
        // Bundled CC0 photographs (see launcher/resources/backdrops/CREDITS.md).
        ::ensureBackdropResources();
        static QHash<QString, QImage> cache;
        if (!cache.contains(kind))
            cache.insert(kind, QImage(":/backdrops/" + kind + ".jpg"));
        const QImage& img = cache.value(kind);
        if (!img.isNull()) {
            const QSizeF s = QSizeF(img.size()).scaled(r.size(), Qt::KeepAspectRatioByExpanding);
            p.drawImage(QRectF(r.center().x() - s.width() / 2, r.center().y() - s.height() / 2, s.width(), s.height()), img);
            // Photographs are busy: a corner scrim keeps the headline and mono labels readable.
            QLinearGradient scrim(r.topLeft(), r.bottomRight());
            scrim.setColorAt(0.0, dark ? QColor(6, 14, 18, 215) : QColor(255, 255, 255, 165));
            scrim.setColorAt(0.5, dark ? QColor(6, 14, 18, 90) : QColor(255, 255, 255, 70));
            scrim.setColorAt(1.0, QColor(0, 0, 0, 0));
            p.fillRect(r, scrim);
            // Header band: titles and search sit along the top edge.
            QLinearGradient band(r.topLeft(), QPointF(r.left(), r.top() + qMin(150.0, r.height() * 0.3)));
            band.setColorAt(0.0, dark ? QColor(6, 14, 18, 150) : QColor(255, 255, 255, 110));
            band.setColorAt(1.0, QColor(0, 0, 0, 0));
            p.fillRect(r, band);
            return;
        }
        paintSea(p, r, dark, t);
    } else if (kind == "sea") paintSea(p, r, dark, t);
    else if (kind == "clouds") paintClouds(p, r, dark, t);
    else if (kind == "peaks") paintPeaks(p, r, dark, t);
    else if (kind == "ripples") paintRipples(p, r, dark, t);
    else if (kind == "grain") paintGrain(p, r, dark);
    else if (kind == "contour") paintContour(p, r, dark, t);
    else if (kind == "paper") paintPaper(p, r, dark);
    else if (kind == "custom" && !customImage.isEmpty()) {
        QImage img(customImage);
        if (!img.isNull()) {
            const QSizeF s = QSizeF(img.size()).scaled(r.size(), Qt::KeepAspectRatioByExpanding);
            p.drawImage(QRectF(r.center().x() - s.width() / 2, r.center().y() - s.height() / 2, s.width(), s.height()), img);
            return;
        }
        paintSea(p, r, dark, t);
    } else if (kind == "none") {
        // translucent window: leave it clear so the desktop (blurred by the compositor) shows through
        if (!ElysiumTheme::translucent())
            p.fillRect(r, dark ? QColor("#161615") : QColor("#f2f1ef"));
    } else {
        // An unknown or unset kind is graphite, not a scene: the wallpaper is not where the colour
        // should come from.
        QLinearGradient graphite(r.topLeft(), r.bottomRight());
        graphite.setColorAt(0.0, dark ? QColor("#1b1b1a") : QColor("#eceae6"));
        graphite.setColorAt(1.0, dark ? QColor("#101010") : QColor("#dcd9d4"));
        p.fillRect(r, graphite);
    }
}

}  // namespace Backdrops
