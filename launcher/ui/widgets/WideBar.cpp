#include "WideBar.h"

#include <QContextMenuEvent>
#include <QCryptographicHash>
#include <QMainWindow>
#include <QPaintEvent>
#include <QPainter>
#include <QScrollArea>
#include <QToolBar>
#include <QToolButton>

#include <algorithm>

class ActionButton : public QToolButton {
    Q_OBJECT
   public:
    ActionButton(QAction* action, QWidget* parent = nullptr, bool use_default_action = false)
        : QToolButton(parent), m_action(action), m_use_default_action(use_default_action)
    {
        setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
        setProperty("widebar", true);  // lets the theme style these as pills
        setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
        // workaround for breeze and breeze forks
        setProperty("_kde_toolButton_alignment", Qt::AlignLeft);

        if (m_use_default_action) {
            setDefaultAction(action);
        } else {
            connect(this, &ActionButton::clicked, action, &QAction::trigger);
        }
        connect(action, &QAction::changed, this, &ActionButton::actionChanged);

        actionChanged();
    };
   protected:
    void paintEvent(QPaintEvent* ev) override
    {
        // A vertical action column is a list of commands, not a stack of captions: Qt centres a tool
        // button's text, so the labels are painted here, left-aligned, with the hover fill still
        // hugging the whole row the way it does elsewhere in the app.
        auto* bar = qobject_cast<QToolBar*>(parentWidget());
        if (!bar || bar->orientation() != Qt::Vertical) {
            QToolButton::paintEvent(ev);
            return;
        }
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing, true);
        const bool on = isEnabled();
        if (underMouse() || isDown()) {
            QColor fill = palette().color(QPalette::Highlight);
            fill.setAlpha(isDown() ? 64 : 34);
            p.setPen(Qt::NoPen);
            p.setBrush(fill);
            p.drawRoundedRect(rect().adjusted(1, 1, -1, -1), 6, 6);
        }
        p.setPen(palette().color(on ? QPalette::Active : QPalette::Disabled, QPalette::ButtonText));
        p.setFont(font());
        QRect r = rect().adjusted(12, 0, -10, 0);
        if (!icon().isNull()) {
            const QSize is = iconSize();
            const QPixmap pm = icon().pixmap(is, on ? QIcon::Normal : QIcon::Disabled);
            p.drawPixmap(QRect(r.left(), r.center().y() - is.height() / 2, is.width(), is.height()), pm);
            r.setLeft(r.left() + is.width() + 8);
        }
        p.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, text());
    }

   public slots:
    void actionChanged()
    {
        setEnabled(m_action->isEnabled());
        // better pop up mode
        if (m_action->menu()) {
            setPopupMode(QToolButton::MenuButtonPopup);
        }
        if (!m_use_default_action) {
            setMenu(m_action->menu());
            setChecked(m_action->isChecked());
            setCheckable(m_action->isCheckable());
            setText(m_action->text());
            setIcon(m_action->icon());
            setToolTip(m_action->toolTip());
            setHidden(!m_action->isVisible());
        }
        setFocusPolicy(Qt::NoFocus);
    }

   private:
    QAction* m_action;
    bool m_use_default_action;
};

QScrollArea* elysiumActionColumn(QMainWindow* page, WideBar* bar)
{
    page->removeToolBar(bar);
    bar->setOrientation(Qt::Vertical);
    auto* scroll = new QScrollArea(page->centralWidget());
    scroll->setObjectName("actionColumn");
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(false);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    scroll->setAttribute(Qt::WA_TranslucentBackground);
    scroll->viewport()->setAutoFillBackground(false);
    scroll->setWidget(bar);
    // The bar keeps its full height inside the scroll area, so it scrolls rather than collapsing
    // its overflow into a chevron.
    bar->setMinimumHeight(bar->sizeHint().height());
    // The column reads as a list, so its scroll handle stays out of sight until the pointer is on it.
    // A widget-level sheet is used here because the app sheet's scrollbar rules win for this child.
    if (auto* sb = scroll->verticalScrollBar()) {
        sb->setStyleSheet(QStringLiteral(
            "QScrollBar:vertical { background: transparent; border: none; width: 6px; margin: 6px 2px 6px 0; }"
            "QScrollBar::handle:vertical { background: transparent; border: none; border-radius: 3px; min-height: 28px; }"
            "QScrollBar::handle:vertical:hover { background: rgba(255, 255, 255, 46); }"
            "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0; }"
            "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background: transparent; }"));
    }
    if (auto* ext = bar->findChild<QToolButton*>(QStringLiteral("qt_toolbar_ext_button")))
        ext->hide();
    // The scroll area does not resize its widget, so the bar keeps whatever width it is given
    // here. Size it from the widest button's hint plus the bar's own margins; anything narrower
    // and the buttons clip their labels (they paint left-aligned text up to their right
    // padding). Neither the button hints nor the bar's margins are final at construction time
    // (the app sheet lands later), so the width is recomputed whenever the bar's hint changes.
    class ColumnSizer : public QObject {
       public:
        ColumnSizer(WideBar* bar, QScrollArea* scroll) : QObject(bar), m_bar(bar), m_scroll(scroll) { apply(); }
        bool eventFilter(QObject* watched, QEvent* event) override
        {
            if (watched == m_bar && (event->type() == QEvent::LayoutRequest || event->type() == QEvent::Show ||
                                     event->type() == QEvent::StyleChange || event->type() == QEvent::FontChange))
                apply();
            return false;
        }

       private:
        void apply()
        {
            m_bar->ensurePolished();
            int need = 0;
            for (auto* button : m_bar->findChildren<ActionButton*>()) {
                button->ensurePolished();
                need = std::max(need, button->sizeHint().width());
            }
            const auto margins = m_bar->contentsMargins();
            need += margins.left() + margins.right();
            const int width = std::max(m_bar->sizeHint().width(), need);
            if (width == m_last)
                return;
            m_last = width;
            m_bar->setFixedWidth(width);
            m_scroll->setFixedWidth(width + 6);
        }
        WideBar* m_bar;
        QScrollArea* m_scroll;
        int m_last = -1;
    };
    bar->installEventFilter(new ColumnSizer(bar, scroll));
    return scroll;
}

WideBar::WideBar(const QString& title, QWidget* parent) : QToolBar(title, parent)
{
    setFloatable(false);
    setMovable(false);
}

WideBar::WideBar(QWidget* parent) : QToolBar(parent)
{
    setFloatable(false);
    setMovable(false);
}

void WideBar::addAction(QAction* action)
{
    BarEntry entry;
    entry.bar_action = addWidget(new ActionButton(action, this, m_use_default_action));
    // Elysium: tag the button with its bar so the theme can style the bar's buttons.
    entry.bar_action->setProperty("widebar", true);
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.push_back(entry);
}

void WideBar::addSeparator()
{
    BarEntry entry;
    entry.bar_action = QToolBar::addSeparator();
    entry.type = BarEntry::Type::Separator;

    m_entries.push_back(entry);
}

auto WideBar::getMatching(QAction* act) -> QList<BarEntry>::iterator
{
    auto iter = std::ranges::find_if(m_entries, [act](const BarEntry& entry) { return entry.menu_action == act; });

    return iter;
}

void WideBar::insertActionBefore(QAction* before, QAction* action)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return;

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, new ActionButton(action, this, m_use_default_action));
    entry.bar_action->setProperty("widebar", true);
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.insert(iter, entry);
}

void WideBar::insertActionAfter(QAction* after, QAction* action)
{
    auto iter = getMatching(after);
    if (iter == m_entries.end())
        return;

    iter++;
    // the action to insert after is present
    // however, the element after it isn't valid
    if (iter == m_entries.end()) {
        // append the action instead of inserting it
        addAction(action);
        return;
    }

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, new ActionButton(action, this, m_use_default_action));
    entry.bar_action->setProperty("widebar", true);
    entry.menu_action = action;
    entry.type = BarEntry::Type::Action;

    m_entries.insert(iter, entry);
}

QAction* WideBar::insertWidgetBefore(QAction* before, QWidget* widget)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return nullptr;

    return insertWidget(iter->bar_action, widget);
}

void WideBar::insertSpacer(QAction* action)
{
    auto iter = getMatching(action);
    if (iter == m_entries.end())
        return;

    auto* spacer = new QWidget();
    spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    BarEntry entry;
    entry.bar_action = insertWidget(iter->bar_action, spacer);
    entry.type = BarEntry::Type::Spacer;
    m_entries.insert(iter, entry);
}

QAction* WideBar::insertSeparator(QAction* before)
{
    auto iter = getMatching(before);
    if (iter == m_entries.end())
        return nullptr;

    BarEntry entry;
    entry.bar_action = QToolBar::insertSeparator(iter->bar_action);
    entry.menu_action = entry.bar_action;
    entry.type = BarEntry::Type::Separator;

    m_entries.insert(iter, entry);
    return entry.bar_action;
}

QMenu* WideBar::createContextMenu(QWidget* parent, const QString& title)
{
    auto* contextMenu = new QMenu(title, parent);
    for (auto& item : m_entries) {
        switch (item.type) {
            default:
            case BarEntry::Type::None:
                break;
            case BarEntry::Type::Separator:
            case BarEntry::Type::Spacer:
                contextMenu->addSeparator();
                break;
            case BarEntry::Type::Action:
                contextMenu->addAction(item.menu_action);
                break;
        }
    }
    return contextMenu;
}

void WideBar::removeAction(QAction* action)
{
    auto iter = getMatching(action);
    if (iter == m_entries.end())
        return;

    iter->bar_action->setVisible(false);
    removeAction(iter->bar_action);
    m_entries.erase(iter);
}

#include "WideBar.moc"
