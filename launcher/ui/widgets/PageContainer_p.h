/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <QEvent>
#include <QListView>
#include <QScrollBar>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QPainterPath>
#include <QVariantAnimation>
#include <QApplication>
#include <QSet>
#include "Application.h"
#include "settings/SettingsObject.h"


class BasePage;
const int pageIconSize = 24;

// Elysium: the rail is a column of thin monochrome outline marks, not a row of app logos.
// Recolor any icon to a single ink so every page in the sidebar reads as one set. Brand marks
// (mod platforms) are the exception: recognition beats consistency there.
inline QIcon elysiumMonoIcon(const QIcon& src, const QColor& ink)
{
    if (src.isNull())
        return src;
    QIcon out;
    for (int s : {16, 20, 24, 32, 48}) {
        QPixmap pm = src.pixmap(QSize(s, s));
        if (pm.isNull())
            continue;
        pm = pm.scaled(s, s, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        QPixmap tinted(pm.size());
        tinted.fill(Qt::transparent);
        {
            QPainter p(&tinted);
            p.drawPixmap(0, 0, pm);
            p.setCompositionMode(QPainter::CompositionMode_SourceIn);
            p.fillRect(tinted.rect(), ink);
        }
        tinted.setDevicePixelRatio(pm.devicePixelRatio());
        out.addPixmap(tinted);
    }
    return out;
}

inline bool elysiumKeepsBrandIcon(const QString& pageId)
{
    static const QSet<QString> brand = {"modrinth", "curseforge", "flame", "ftb", "legacy_ftb",
                                         "import_ftb", "technic", "atlauncher", "atl"};
    return brand.contains(pageId);
}

// Elysium: thin outline marks for the page sidebar. The upstream icon set is heavy and
// filled, which reads as a different family from the rail above it, so every known page gets
// a single-weight line glyph drawn here instead. Unknown ids return a null icon and fall back
// to the recoloured upstream art.
inline QIcon elysiumLineGlyph(const QString& pageId, const QColor& ink)
{
    QString kind;
    if (pageId == "console" || pageId == "notes" || pageId.contains("log"))
        kind = "page";
    else if (pageId == "version")
        kind = "cube";
    else if (pageId.contains("mod"))
        kind = "blocks";
    else if (pageId == "resourcepacks" || pageId == "datapacks")
        kind = "layers";
    else if (pageId == "shaderpacks")
        kind = "sparkle";
    else if (pageId.contains("world"))
        kind = "globe";
    else if (pageId.contains("server"))
        kind = "server";
    else if (pageId.contains("screenshot"))
        kind = "image";
    else if (pageId == "settings" || pageId.contains("option"))
        kind = "sliders";
    else if (pageId == "managed_pack")
        kind = "package";
    else if (pageId == "appearance-settings" || pageId.contains("appearance"))
        kind = "palette";
    else if (pageId.contains("language"))
        kind = "speech";
    else if (pageId.contains("java"))
        kind = "cup";
    else if (pageId == "accounts")
        kind = "people";
    else if (pageId.contains("tool"))
        kind = "wrench";
    else if (pageId == "apis")
        kind = "key";
    else if (pageId.contains("proxy") || pageId == "services")
        kind = "globe";
    else if (pageId == "global-settings" || pageId.contains("settings"))
        kind = "sliders";
    else if (pageId.contains("minecraft") || pageId == "vanilla")
        kind = "cube";
    else if (pageId.contains("import"))
        kind = "import";
    else
        return QIcon();

    auto paint = [&](QPixmap& pm) {
        pm.fill(Qt::transparent);
        QPainter p(&pm);
        p.setRenderHint(QPainter::Antialiasing, true);
        const qreal s = pm.width() / 48.0;
        p.scale(s, s);
        QPen pen(ink);
        pen.setWidthF(3.2);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        if (kind == "page") {
            p.drawRoundedRect(QRectF(11, 7, 26, 34), 4, 4);
            p.drawLine(QPointF(17, 17), QPointF(31, 17));
            p.drawLine(QPointF(17, 24), QPointF(31, 24));
            p.drawLine(QPointF(17, 31), QPointF(26, 31));
        } else if (kind == "cube") {
            QPainterPath hex;
            hex.moveTo(24, 6);
            hex.lineTo(39, 15);
            hex.lineTo(39, 33);
            hex.lineTo(24, 42);
            hex.lineTo(9, 33);
            hex.lineTo(9, 15);
            hex.closeSubpath();
            p.drawPath(hex);
            p.drawLine(QPointF(9, 15), QPointF(24, 24));
            p.drawLine(QPointF(39, 15), QPointF(24, 24));
            p.drawLine(QPointF(24, 24), QPointF(24, 42));
        } else if (kind == "blocks") {
            // Two small squares stacked diagonally put twice the ink of any other mark in the rail
            // and read as a filled blob at 16px. A single divided square keeps the same weight as
            // its neighbours.
            p.drawRoundedRect(QRectF(8, 8, 32, 32), 5, 5);
            p.drawLine(QPointF(24, 8), QPointF(24, 40));
            p.drawLine(QPointF(8, 24), QPointF(40, 24));
        } else if (kind == "layers") {
            QPainterPath top;
            top.moveTo(7, 15);
            top.lineTo(24, 7);
            top.lineTo(41, 15);
            top.lineTo(24, 23);
            top.closeSubpath();
            p.drawPath(top);
            p.drawLine(QPointF(7, 25), QPointF(24, 33));
            p.drawLine(QPointF(41, 25), QPointF(24, 33));
            p.drawLine(QPointF(7, 33), QPointF(24, 41));
            p.drawLine(QPointF(41, 33), QPointF(24, 41));
        } else if (kind == "sparkle") {
            QPainterPath st;
            st.moveTo(24, 6);
            st.cubicTo(26, 17, 31, 22, 42, 24);
            st.cubicTo(31, 26, 26, 31, 24, 42);
            st.cubicTo(22, 31, 17, 26, 6, 24);
            st.cubicTo(17, 22, 22, 17, 24, 6);
            st.closeSubpath();
            p.drawPath(st);
        } else if (kind == "globe") {
            p.drawEllipse(QPointF(24, 24), 17, 17);
            p.drawEllipse(QPointF(24, 24), 7.5, 17);
            p.drawLine(QPointF(7, 24), QPointF(41, 24));
        } else if (kind == "server") {
            p.drawRoundedRect(QRectF(7, 9, 34, 12), 3, 3);
            p.drawRoundedRect(QRectF(7, 27, 34, 12), 3, 3);
            p.setBrush(ink);
            p.drawEllipse(QPointF(13, 15), 1.6, 1.6);
            p.drawEllipse(QPointF(13, 33), 1.6, 1.6);
            p.setBrush(Qt::NoBrush);
        } else if (kind == "image") {
            p.drawRoundedRect(QRectF(6, 9, 36, 30), 4, 4);
            p.drawEllipse(QPointF(17, 19), 3.2, 3.2);
            QPainterPath hill;
            hill.moveTo(9, 35);
            hill.lineTo(19, 25);
            hill.lineTo(27, 32);
            hill.lineTo(33, 27);
            hill.lineTo(39, 34);
            p.drawPath(hill);
        } else if (kind == "sliders") {
            p.drawLine(QPointF(7, 13), QPointF(41, 13));
            p.drawLine(QPointF(7, 24), QPointF(41, 24));
            p.drawLine(QPointF(7, 35), QPointF(41, 35));
            p.setBrush(ink);
            p.drawEllipse(QPointF(31, 13), 3.4, 3.4);
            p.drawEllipse(QPointF(17, 24), 3.4, 3.4);
            p.drawEllipse(QPointF(34, 35), 3.4, 3.4);
            p.setBrush(Qt::NoBrush);
        } else if (kind == "palette") {
            p.drawEllipse(QPointF(24, 24), 15, 15);
            p.setBrush(ink);
            p.drawEllipse(QPointF(17, 18), 1.8, 1.8);
            p.drawEllipse(QPointF(24, 15), 1.8, 1.8);
            p.drawEllipse(QPointF(31, 18), 1.8, 1.8);
            p.setBrush(Qt::NoBrush);
        } else if (kind == "speech") {
            QPainterPath b;
            b.addRoundedRect(QRectF(7, 9, 34, 24), 6, 6);
            p.drawPath(b);
            p.drawLine(QPointF(15, 33), QPointF(15, 41));
            p.drawLine(QPointF(15, 41), QPointF(23, 33));
        } else if (kind == "cup") {
            p.drawRoundedRect(QRectF(11, 16, 19, 20), 3, 3);
            QPainterPath h;
            h.moveTo(30, 21);
            h.cubicTo(38, 21, 38, 31, 30, 31);
            p.drawPath(h);
            p.drawLine(QPointF(8, 41), QPointF(33, 41));
        } else if (kind == "people") {
            p.drawEllipse(QPointF(18, 16), 6.5, 6.5);
            QPainterPath s1;
            s1.moveTo(7, 38);
            s1.cubicTo(7, 28, 29, 28, 29, 38);
            p.drawPath(s1);
            p.drawEllipse(QPointF(33, 19), 5, 5);
            QPainterPath s2;
            s2.moveTo(31, 30);
            s2.cubicTo(38, 30, 41, 34, 41, 38);
            p.drawPath(s2);
        } else if (kind == "wrench") {
            p.drawLine(QPointF(12, 37), QPointF(28, 21));
            QPainterPath j;
            j.moveTo(26, 15);
            j.cubicTo(26, 9, 36, 9, 36, 15);
            j.cubicTo(36, 19, 30, 20, 30, 26);
            p.drawPath(j);
        } else if (kind == "key") {
            p.drawEllipse(QPointF(15, 24), 6.5, 6.5);
            p.drawLine(QPointF(21, 24), QPointF(39, 24));
            p.drawLine(QPointF(32, 24), QPointF(32, 31));
            p.drawLine(QPointF(38, 24), QPointF(38, 30));
        } else if (kind == "import") {
            p.drawLine(QPointF(24, 7), QPointF(24, 26));
            p.drawLine(QPointF(17, 19), QPointF(24, 26));
            p.drawLine(QPointF(31, 19), QPointF(24, 26));
            QPainterPath tray;
            tray.moveTo(8, 28);
            tray.lineTo(8, 38);
            tray.lineTo(40, 38);
            tray.lineTo(40, 28);
            p.drawPath(tray);
        } else if (kind == "package") {
            p.drawRoundedRect(QRectF(8, 14, 32, 27), 3, 3);
            p.drawLine(QPointF(8, 22), QPointF(40, 22));
            p.drawLine(QPointF(24, 22), QPointF(24, 41));
            p.drawLine(QPointF(17, 9), QPointF(24, 14));
            p.drawLine(QPointF(31, 9), QPointF(24, 14));
        }
    };

    QIcon out;
    for (int s : {24, 48}) {
        QPixmap pm(s, s);
        paint(pm);
        out.addPixmap(pm);
    }
    return out;
}

inline QColor elysiumRailInk()
{
    QColor ink = QApplication::palette().color(QPalette::WindowText);
    ink.setAlpha(215);
    return ink;
}

class PageView;

class PageViewDelegate : public QStyledItemDelegate {
   public:
    PageViewDelegate(QObject* parent) : QStyledItemDelegate(parent) {}
    QSize sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
    {
        QSize size = QStyledItemDelegate::sizeHint(option, index);
        size.setHeight(qMax(size.height(), 30));
        return size;
    }
    void paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override;
};

class PageModel : public QAbstractListModel {
   public:
    PageModel(QObject* parent = 0) : QAbstractListModel(parent)
    {
        QPixmap empty(pageIconSize, pageIconSize);
        empty.fill(Qt::transparent);
        m_emptyIcon = QIcon(empty);
    }
    virtual ~PageModel() {}

    int rowCount(const QModelIndex& parent = QModelIndex()) const { return parent.isValid() ? 0 : m_pages.size(); }
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const
    {
        switch (role) {
            case Qt::DisplayRole:
                return m_pages.at(index.row())->displayName();
            case Qt::DecorationRole: {
                const auto* page = m_pages.at(index.row());
                QIcon icon;
                if (elysiumKeepsBrandIcon(page->id()))
                    icon = page->icon();
                else
                    icon = elysiumLineGlyph(page->id(), elysiumRailInk());
                if (icon.isNull())
                    icon = elysiumMonoIcon(page->icon(), elysiumRailInk());
                if (icon.isNull())
                    icon = m_emptyIcon;
                // HACK: fixes icon stretching on windows. TODO: report Qt bug for this
                return QIcon(icon.pixmap(QSize(48, 48)));
            }
        }
        return QVariant();
    }

    void setPages(const QList<BasePage*>& pages)
    {
        beginResetModel();
        m_pages = pages;
        endResetModel();
    }
    const QList<BasePage*>& pages() const { return m_pages; }

    BasePage* findPageEntryById(QString id)
    {
        for (auto page : m_pages) {
            if (page->id() == id)
                return page;
        }
        return nullptr;
    }

    QList<BasePage*> m_pages;
    QIcon m_emptyIcon;
};

class PageView : public QListView {
    Q_OBJECT
   public:
    PageView(QWidget* parent = 0) : QListView(parent)
    {
        setSizePolicy(QSizePolicy::MinimumExpanding, QSizePolicy::Expanding);
        setItemDelegate(new PageViewDelegate(this));
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        // Elysium: the selection pill glides between rows instead of jumping.
        m_glide = new QVariantAnimation(this);
        m_glide->setDuration(230);
        m_glide->setEasingCurve(QEasingCurve::OutCubic);
        connect(m_glide, &QVariantAnimation::valueChanged, this, [this](const QVariant& v) {
            m_pill = v.toRectF();
            viewport()->update();
        });
    }

    /// Jump the pill straight to the current row (used after scrolling or a model change).
    void snapPill()
    {
        const QRect r = visualRect(currentIndex());
        m_pill = r.isNull() ? QRectF() : QRectF(r);
        viewport()->update();
    }

    virtual QSize sizeHint() const
    {
        int width = sizeHintForColumn(0) + frameWidth() * 2 + 5;
        if (verticalScrollBar()->isVisible())
            width += verticalScrollBar()->width();
        return QSize(width, 100);
    }

    // The list scrolls; it must not set the window's minimum height (11 rows pushed the instance
    // window past a 720p screen and cut off Kill/Close).
    QSize minimumSizeHint() const override { return QSize(sizeHint().width(), 80); }

    virtual bool eventFilter(QObject* obj, QEvent* event)
    {
        if (obj == verticalScrollBar() && (event->type() == QEvent::Show || event->type() == QEvent::Hide))
            updateGeometry();
        return QListView::eventFilter(obj, event);
    }

   protected:
    void currentChanged(const QModelIndex& current, const QModelIndex& previous) override
    {
        QListView::currentChanged(current, previous);
        const QRect r = visualRect(current);
        const QRectF target(r);
        if (r.isNull())
            return;
        const bool motion = !(APPLICATION && APPLICATION->settings() && APPLICATION->settings()->get("ReduceMotion").toBool());
        m_glide->stop();
        if (!motion || m_pill.isNull()) {
            m_pill = target;
            viewport()->update();
            return;
        }
        m_glide->setStartValue(m_pill);
        m_glide->setEndValue(target);
        m_glide->start();
    }

    void scrollContentsBy(int dx, int dy) override
    {
        QListView::scrollContentsBy(dx, dy);
        m_glide->stop();
        const QRect r = visualRect(currentIndex());
        m_pill = r.isNull() ? QRectF() : QRectF(r);
    }

   protected:
    void showEvent(QShowEvent* event) override
    {
        QListView::showEvent(event);
        snapPill();
    }

    void resizeEvent(QResizeEvent* event) override
    {
        QListView::resizeEvent(event);
        snapPill();
    }

   public:
    /// Where the gliding selection pill currently is, in viewport coordinates.
    QRectF pillRect() const { return m_pill; }

   private:
    QVariantAnimation* m_glide = nullptr;
    QRectF m_pill;
};

inline void PageViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    // option.widget is the view itself, or its viewport depending on the Qt path; accept either.
    QWidget* widget = const_cast<QWidget*>(option.widget);
    auto* view = qobject_cast<PageView*>(widget);
    if (!view && widget)
        view = qobject_cast<PageView*>(widget->parentWidget());
    if (view && (option.state & QStyle::State_Selected)) {
        QRectF pill = view->pillRect();
        if (pill.isNull())
            pill = QRectF(view->visualRect(index));
        if (!pill.isNull()) {
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            QPainterPath path;
            path.addRoundedRect(pill.adjusted(2, 1, -2, -1), 12, 12);
            // frosted pill, same language as the main sidebar's selected row
            const QPalette pal = QApplication::palette();
            const bool dark = pal.color(QPalette::Active, QPalette::Window).lightness() < 128;
            // Neutral frost lift, never the accent: the accent belongs to controls, not rows.
            painter->setPen(QPen(QColor(255, 255, 255, dark ? 46 : 200), 1));
            painter->setBrush(dark ? QColor(255, 255, 255, 48) : QColor(0, 0, 0, 20));
            painter->drawPath(path);
            painter->restore();
        }
    }
    QStyledItemDelegate::paint(painter, option, index);
}
