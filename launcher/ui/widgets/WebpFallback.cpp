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
QImage load(const QString& path)
{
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

void reportStartup()
{
    if (qtReadsWebp())
        qInfo() << "<> WebP: Qt can decode it.";
    else if (lib().ok())
        qInfo() << "<> WebP: Qt has no WebP plugin; decoding with the host libwebp instead.";
    else
        qWarning() << "<> WebP: unavailable (no Qt plugin and no libwebp found). WebP icons will show fallback tiles.";
}
}  // namespace WebpFallback
