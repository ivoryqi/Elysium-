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

#include <QAbstractScrollArea>
#include <QFontMetrics>
#include <QScrollBar>
#include <QGraphicsEffect>
#include <QImage>
#include <QLinearGradient>
#include <QPainter>
#include <QTextBrowser>
#include <QTextDocument>
#include <QTextFrame>

namespace {
/// Fades the top and bottom edges of a scrolling widget to transparent, so the panel behind shows
/// through. Each band is up to 16px and only as tall as there is hidden content on that side, so
/// at rest the first line is not dimmed and at the end the last line is not either.
class EdgeFade : public QGraphicsEffect {
   public:
    EdgeFade(QAbstractScrollArea* area, int height) : QGraphicsEffect(area), m_area(area), m_height(height)
    {
        auto upd = [this] { update(); };
        connect(area->verticalScrollBar(), &QScrollBar::valueChanged, this, upd);
        connect(area->verticalScrollBar(), &QScrollBar::rangeChanged, this, upd);
    }

   protected:
    void draw(QPainter* painter) override
    {
        QPoint offset;
        const QPixmap src = sourcePixmap(Qt::DeviceCoordinates, &offset, QGraphicsEffect::NoPad);
        if (src.isNull())
            return;
        QImage img = src.toImage().convertToFormat(QImage::Format_ARGB32_Premultiplied);
        const qreal dpr = img.devicePixelRatio();
        auto* sb = m_area->verticalScrollBar();
        const int topH = qRound(qBound(0, sb->value(), m_height) * dpr);
        const int botH = qRound(qBound(0, sb->maximum() - sb->value(), m_height) * dpr);
        if (topH > 0 || botH > 0) {
            QImage ramp(img.size(), QImage::Format_ARGB32_Premultiplied);
            ramp.fill(QColor(0, 0, 0, 255));
            QPainter rp(&ramp);
            rp.setCompositionMode(QPainter::CompositionMode_Source);
            if (topH > 0) {
                QLinearGradient g(0, 0, 0, topH);
                g.setColorAt(0, QColor(0, 0, 0, 0));
                g.setColorAt(1, QColor(0, 0, 0, 255));
                rp.fillRect(QRect(0, 0, ramp.width(), topH), g);
            }
            if (botH > 0) {
                QLinearGradient g(0, ramp.height() - botH, 0, ramp.height());
                g.setColorAt(0, QColor(0, 0, 0, 255));
                g.setColorAt(1, QColor(0, 0, 0, 0));
                rp.fillRect(QRect(0, ramp.height() - botH, ramp.width(), botH), g);
            }
            rp.end();
            QPainter ip(&img);
            ip.setCompositionMode(QPainter::CompositionMode_DestinationIn);
            ip.drawImage(0, 0, ramp);
            ip.end();
        }
        painter->save();
        painter->setWorldTransform(QTransform());
        painter->drawImage(offset, img);
        painter->restore();
    }

   private:
    QAbstractScrollArea* m_area;
    int m_height;
};
}  // namespace

namespace ScrollFade {
void style(QTextBrowser* text)
{
    if (!text)
        return;
    if (auto* doc = text->document()) {
        doc->setDocumentMargin(QFontMetrics(text->font()).lineSpacing());  // survives setHtml: room right and under the last line
        QTextFrameFormat f = doc->rootFrame()->frameFormat();
        f.setBottomMargin(QFontMetrics(text->font()).lineSpacing() * 2);  // the last line scrolls fully clear
        f.setRightMargin(14);                                              // text never touches the scrollbar
        doc->rootFrame()->setFrameFormat(f);
    }
    text->setGraphicsEffect(new EdgeFade(text, 16));
}
}  // namespace ScrollFade
