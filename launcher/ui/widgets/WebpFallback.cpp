// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "WebpFallback.h"

#include <QByteArray>
#include <QDebug>
#include <QFile>
#include <QImageReader>
#include <QLibrary>
#include <QLinearGradient>
#include <QPainter>
#include <QPen>
#include <QFont>

namespace {
using DecodeRGBA = uint8_t* (*)(const uint8_t*, size_t, int*, int*);
using FreeFn = void (*)(void*);

struct Lib {
    QLibrary lib;
    DecodeRGBA decode = nullptr;
    FreeFn free = nullptr;
    Lib()
    {
        // The library's own prototypes are tiny and stable, so no libwebp headers are needed to build.
        for (const char* name : { "webp", "libwebp.so.7", "libwebp.so.6", "libwebp.so" }) {
            lib.setFileName(QString::fromLatin1(name));
            if (lib.load())
                break;
        }
        if (lib.isLoaded()) {
            decode = reinterpret_cast<DecodeRGBA>(lib.resolve("WebPDecodeRGBA"));
            free = reinterpret_cast<FreeFn>(lib.resolve("WebPFree"));
        }
    }
    bool ok() const { return decode && free; }
};

Lib& lib()
{
    static Lib l;
    return l;
}

bool qtReadsWebp()
{
    return QImageReader::supportedImageFormats().contains("webp");
}
}  // namespace

namespace WebpFallback {
bool disabled()
{
    static const bool off = !qEnvironmentVariableIsEmpty("ELYSIUM_NO_WEBP") && qEnvironmentVariable("ELYSIUM_NO_WEBP") != QLatin1String("0");
    return off;
}

QImage load(const QString& path)
{
    if (disabled()) {
        QFile f(path);
        if (f.open(QIODevice::ReadOnly)) {
            const QByteArray head = f.read(12);
            if (head.size() == 12 && head.startsWith("RIFF") && head.mid(8, 4) == "WEBP")
                return {};
        }
    }
    QImage img(path);
    if (!img.isNull())
        return img;
    if (!lib().ok())
        return {};
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    const QByteArray data = f.readAll();
    if (data.size() < 12 || !data.startsWith("RIFF") || data.mid(8, 4) != "WEBP")
        return {};
    int w = 0, h = 0;
    uint8_t* rgba = lib().decode(reinterpret_cast<const uint8_t*>(data.constData()), size_t(data.size()), &w, &h);
    if (!rgba)
        return {};
    QImage out = QImage(rgba, w, h, w * 4, QImage::Format_RGBA8888).copy();
    lib().free(rgba);
    return out;
}

QPixmap letterTile(const QString& name, int size)
{
    const qreal dpr = 2.0;
    QPixmap pm(QSize(size, size) * dpr);
    pm.setDevicePixelRatio(dpr);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    QLinearGradient g(0, 0, size, size);
    g.setColorAt(0, QColor(255, 255, 255, 54));
    g.setColorAt(1, QColor(255, 255, 255, 26));
    p.setBrush(g);
    p.setPen(QPen(QColor(255, 255, 255, 40), 1));
    p.drawRoundedRect(QRectF(0.5, 0.5, size - 1, size - 1), size * 0.2, size * 0.2);
    QFont f = p.font();
    f.setPixelSize(int(size * 0.42));
    f.setWeight(QFont::DemiBold);
    p.setFont(f);
    p.setPen(QColor(255, 255, 255, 220));
    p.drawText(QRect(0, 0, size, size), Qt::AlignCenter, name.trimmed().left(1).toUpper());
    return pm;
}

void reportStartup()
{
    if (disabled())
        qWarning() << "<> WebP: disabled by ELYSIUM_NO_WEBP; WebP icons will show fallback tiles.";
    else if (qtReadsWebp())
        qInfo() << "<> WebP: Qt can decode it.";
    else if (lib().ok())
        qInfo() << "<> WebP: Qt has no WebP plugin; decoding with the host libwebp instead.";
    else
        qWarning() << "<> WebP: unavailable (no Qt plugin and no libwebp found). WebP icons will show fallback tiles.";
}
}  // namespace WebpFallback
