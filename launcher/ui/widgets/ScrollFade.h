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

class QTextBrowser;

namespace ScrollFade {
/// One place for every scrolling text panel: a full line of room under the last line so it can
/// scroll clear, a gap between the text and the scrollbar, and a short fade at the bottom edge so a
/// partly visible line reads as "more below" instead of as a cut. Call after the text is set.
void style(QTextBrowser* text);
}  // namespace ScrollFade
