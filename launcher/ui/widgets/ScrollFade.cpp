// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Elysium Launcher - Minecraft Launcher
 *  Copyright (C) 2026 Elysium Launcher contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 */
#include "ScrollFade.h"

#include <QFontMetrics>
#include <QGraphicsEffect>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextFrame>

namespace {
/// Fades the bottom edge of a widget to transparent, so the panel behind shows through.
class BottomFade : public QGraphicsEffect {
   public:
    explicit BottomFade(QObject* parent, int height) : QGraphicsEffect(parent), m_height(height) {}

   protected:
    void draw(QPainter* painter) override
    {
        QPoint offset;
        const QPixmap src = sourcePixmap(Qt::DeviceCoordinates, &offset, QGraphicsEffect::NoPad);
        if (src.isNull())
            return;
        QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        const qreal dpr = img.devicePixelRatio();
        const int h = qRound(m_height * dpr);
        QPainter p(&img);
        p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        QLinearGradient g(0, img.height() - h, 0, img.height());
        g.setColorAt(0, QColor(0, 0, 0, 255));
        g.setColorAt(1, QColor(0, 0, 0, 0));
        p.fillRect(QRect(0, 0, img.width(), img.height()), QColor(0, 0, 0, 255));  // keep everything above the fade
        p.end();
        // second pass: only the bottom band gets the ramp
        QImage ramp(img.size(), QImage::Format_ARGB32_Premultiplied);
        ramp.fill(Qt::transparent);
        QPainter rp(&ramp);
        rp.fillRect(QRect(0, 0, img.width(), img.height() - h), QColor(0, 0, 0, 255));
        rp.fillRect(QRect(0, img.height() - h, img.width(), h), g);
        rp.end();
        QPainter ip(&img);
        ip.setCompositionMode(QPainter::CompositionMode_DestinationIn);
        ip.drawImage(0, 0, ramp);
        ip.end();
        painter->save();
        painter->setWorldTransform(QTransform());
        painter->drawImage(offset, img);
        painter->restore();
    }

   private:
    int m_height;
};
}  // namespace

namespace ScrollFade {
void style(QTextBrowser* text)
{
    if (!text)
        return;
    if (auto* doc = text->document()) {
        QTextFrameFormat f = doc->rootFrame()->frameFormat();
        f.setBottomMargin(QFontMetrics(text->font()).lineSpacing() * 2);  // the last line scrolls fully clear
        f.setRightMargin(14);                                              // text never touches the scrollbar
        doc->rootFrame()->setFrameFormat(f);
    }
    text->setGraphicsEffect(new BottomFade(text, 16));
}
}  // namespace ScrollFade
