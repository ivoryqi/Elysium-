// SPDX-License-Identifier: GPL-3.0-only
// Elysium Launcher: original backdrop artwork painted in code (no external images).
#pragma once
#include <QPainter>
#include <QRectF>
#include <QString>
#include <QStringList>

namespace Backdrops {
QStringList kinds();                 // ids: sea, clouds, peaks, ripples, grain, contour, paper, none, custom
QString label(const QString& id);
// t is the 0..1 loop phase. Paints into r (caller sets the clip).
void paint(QPainter& p, const QRectF& r, const QString& kind, bool dark, double t, const QString& customImage = QString());
}  // namespace Backdrops
