// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <QImage>
#include <QPixmap>
#include <QWidget>
#include <algorithm>
#include <vector>

/// In-app frosted blur: blurs a snapshot of our own window's content, so sheets, popups and the
/// command bar get a real blur behind them without depending on the desktop compositor.
namespace ElysiumBlur {

// One separable box blur pass on a premultiplied ARGB32 image, in place.
inline void boxBlur(QImage& img, int radius)
{
    if (radius < 1 || img.isNull())
        return;
    const int w = img.width(), h = img.height();
    QImage tmp(img.size(), img.format());
    const int win = radius * 2 + 1;
    auto pass = [&](const QImage& src, QImage& dst, bool horizontal) {
        const int lines = horizontal ? h : w;
        const int len = horizontal ? w : h;
        for (int l = 0; l < lines; ++l) {
            auto px = [&](int i) -> QRgb {
                i = std::clamp(i, 0, len - 1);
                return horizontal ? reinterpret_cast<const QRgb*>(src.constScanLine(l))[i] : reinterpret_cast<const QRgb*>(src.constScanLine(i))[l];
            };
            int a = 0, r = 0, g = 0, b = 0;
            for (int i = -radius; i <= radius; ++i) {
                const QRgb c = px(i);
                a += qAlpha(c); r += qRed(c); g += qGreen(c); b += qBlue(c);
            }
            for (int i = 0; i < len; ++i) {
                const QRgb out = qRgba(r / win, g / win, b / win, a / win);
                if (horizontal)
                    reinterpret_cast<QRgb*>(dst.scanLine(l))[i] = out;
                else
                    reinterpret_cast<QRgb*>(dst.scanLine(i))[l] = out;
                const QRgb add = px(i + radius + 1), sub = px(i - radius);
                a += qAlpha(add) - qAlpha(sub); r += qRed(add) - qRed(sub); g += qGreen(add) - qGreen(sub); b += qBlue(add) - qBlue(sub);
            }
        }
    };
    pass(img, tmp, true);
    pass(tmp, img, false);
}

/// Blurs `src` (device pixels). `downscale` shrinks it first so the blur is cheap, then it is stretched back.
inline QPixmap blurred(const QPixmap& src, int downscale = 6, int radius = 3, int passes = 3)
{
    if (src.isNull())
        return src;
    QImage small = src.toImage()
                       .convertToFormat(QImage::Format_ARGB32_Premultiplied)
                       .scaled(qMax(1, src.width() / downscale), qMax(1, src.height() / downscale), Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    for (int i = 0; i < passes; ++i)
        boxBlur(small, radius);
    QPixmap out = QPixmap::fromImage(small.scaled(src.size(), Qt::IgnoreAspectRatio, Qt::SmoothTransformation));
    out.setDevicePixelRatio(src.devicePixelRatio());
    return out;
}

/// Snapshot of `w` as it looks right now, blurred. Call before showing anything that covers `w`.
inline QPixmap blurredSnapshot(QWidget* w, int downscale = 6)
{
    QPixmap p = w->grab();
    return blurred(p, downscale);
}

}  // namespace ElysiumBlur
