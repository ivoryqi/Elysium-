// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#pragma once

#include <QImage>
#include <QPixmap>
#include <QString>

/// Qt only reads WebP when the host has its imageformats plugin. Modrinth serves most project logos
/// as WebP, so without a decoder every such icon is blank. This loads an image file through Qt first
/// and, for a WebP that Qt cannot read, decodes it with the host's libwebp, opened at run time. If
/// neither is there the image is null and callers show their normal fallback tile.
/// ELYSIUM_NO_WEBP=1 skips both decoders, to test the no-decoder path without changing the host.
namespace WebpFallback {
QImage load(const QString& path);
/// A rounded tile with the first letter of `name`, for an icon that is missing or cannot be decoded.
QPixmap letterTile(const QString& name, int size = 64);
/// Logs one line at startup saying which WebP path is active.
void reportStartup();
}  // namespace WebpFallback
