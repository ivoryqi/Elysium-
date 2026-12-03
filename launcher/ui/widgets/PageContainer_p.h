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
    static const QSet<QString> brand = {"modrinth", "curseforge", "ftb", "technic", "atlauncher"};
    return brand.contains(pageId);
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
        size.setHeight(qMax(size.height(), 40));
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
                QIcon icon = page->icon();
                if (icon.isNull())
                    icon = m_emptyIcon;
                else if (!elysiumKeepsBrandIcon(page->id()))
                    icon = elysiumMonoIcon(icon, elysiumRailInk());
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
            QColor hi = pal.color(QPalette::Active, QPalette::Highlight);
            hi.setAlpha(dark ? 0 : 60);
            painter->setPen(QPen(QColor(255, 255, 255, dark ? 46 : 200), 1));
            painter->setBrush(dark ? QColor(255, 255, 255, 48) : hi);
            painter->drawPath(path);
            painter->restore();
        }
    }
    QStyledItemDelegate::paint(painter, option, index);
}
