#include "VersionSelectWidget.h"

#include <QApplication>
#include <QEvent>
#include <QHeaderView>
#include <QKeyEvent>
#include <QProgressBar>
#include <QLabel>
#include <QStackedLayout>
#include <QVBoxLayout>

#include "VersionProxyModel.h"

#include "ui/dialogs/CustomMessageBox.h"

VersionSelectWidget::VersionSelectWidget(QWidget* parent) : QWidget(parent)
{
    setObjectName(QStringLiteral("VersionSelectWidget"));
    verticalLayout = new QVBoxLayout(this);
    verticalLayout->setObjectName(QStringLiteral("verticalLayout"));
    verticalLayout->setContentsMargins(0, 0, 0, 0);

    m_proxyModel = new VersionProxyModel(this);

    listView = new VersionListView(this);
    listView->setObjectName(QStringLiteral("listView"));
    listView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    listView->setAlternatingRowColors(true);
    listView->setRootIsDecorated(false);
    listView->setItemsExpandable(false);
    listView->setWordWrap(true);
    listView->header()->setCascadingSectionResizes(true);
    listView->header()->setStretchLastSection(false);
    listView->setModel(m_proxyModel);
    // The search goes above the list it filters, not under it: a field below a list reads as belonging
    // to whatever comes next, and here what comes next is another list.
    search = new QLineEdit(this);
    search->setObjectName("verSearch");
    search->setPlaceholderText(tr("Search"));
    search->setClearButtonEnabled(true);
    verticalLayout->addWidget(search);
    connect(search, &QLineEdit::textEdited, this, [this](const QString& value) {
        m_proxyModel->setSearch(value);
        if (!value.isEmpty() || !listView->selectionModel()->hasSelection()) {
            const QModelIndex first = listView->model()->index(0, 0);
            listView->selectionModel()->setCurrentIndex(first, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            listView->scrollToTop();
        } else
            listView->scrollTo(listView->selectionModel()->currentIndex(), QAbstractItemView::PositionAtCenter);
    });
    search->installEventFilter(this);
    // An empty list is a message, not a container. Swapping the widget is the whole fix: a bare label
    // has no card to inherit, so nothing needs restyling and no height needs pinning and unpinning.
    m_stackHost = new QWidget(this);
    m_stack = new QStackedLayout(m_stackHost);
    m_stack->setContentsMargins(0, 0, 0, 0);
    m_emptyLabel = new QLabel(m_stackHost);
    m_emptyLabel->setObjectName("rowSub");
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_emptyLabel->setWordWrap(true);
    m_stack->addWidget(listView);
    m_stack->addWidget(m_emptyLabel);
    verticalLayout->addWidget(m_stackHost);

    sneakyProgressBar = new QProgressBar(this);
    sneakyProgressBar->setObjectName(QStringLiteral("sneakyProgressBar"));
    sneakyProgressBar->setFormat(QStringLiteral("%p%"));
    verticalLayout->addWidget(sneakyProgressBar);
    sneakyProgressBar->setHidden(true);
    connect(listView->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &VersionSelectWidget::currentRowChanged);

    // A version list has one row height for every row, so it can simply end on a boundary: a list cut
    // through the middle of a version reads as broken even when it scrolls fine. The settings pages
    // need a fade because their content is arbitrary; this one only needs a modulo.
    auto snapHeight = [this] {
        if (m_snapped || m_proxyModel->rowCount() == 0)
            return;
        const int rowHeight = listView->sizeHintForRow(0);
        if (rowHeight <= 0)
            return;
        const int rows = qMax(3, listView->height() / rowHeight);
        listView->setFixedHeight(rows * rowHeight + 2 * listView->frameWidth());
        m_snapped = true;
    };
    connect(m_proxyModel, &QAbstractItemModel::modelReset, this, snapHeight);
    connect(m_proxyModel, &QAbstractItemModel::rowsInserted, this, snapHeight);
    connect(m_proxyModel, &QAbstractItemModel::modelReset, this, &VersionSelectWidget::updateEmptyPage);
    connect(m_proxyModel, &QAbstractItemModel::rowsInserted, this, &VersionSelectWidget::updateEmptyPage);
    connect(m_proxyModel, &QAbstractItemModel::rowsRemoved, this, &VersionSelectWidget::updateEmptyPage);
    // The mod loader's list starts empty and stays that way until a loader is picked, so no model
    // signal ever arrives to put it on its empty page: without this it kept painting the view's own
    // message inside the list's card while the version list above it showed the bare label.
    updateEmptyPage();

    QMetaObject::connectSlotsByName(this);
}

void VersionSelectWidget::updateEmptyPage()
{
    const bool empty = m_proxyModel->rowCount() == 0;
    if (empty) {
        // "No versions are currently available" is true of an empty list and a lie about a filtered
        // one: the versions exist, the search just excluded them. Say which one happened.
        const bool filtered = !search->text().trimmed().isEmpty();
        m_emptyLabel->setText(filtered ? tr("No versions match your search.") : listView->emptyText());
    }
    m_stack->setCurrentIndex(empty ? 1 : 0);
}

void VersionSelectWidget::setCurrentVersion(const QString& version)
{
    m_currentVersion = version;
    m_proxyModel->setCurrentVersion(version);
}

void VersionSelectWidget::setEmptyString(QString emptyString)
{
    listView->setEmptyString(emptyString);
    updateEmptyPage();
}

void VersionSelectWidget::setEmptyErrorString(QString emptyErrorString)
{
    listView->setEmptyErrorString(emptyErrorString);
    updateEmptyPage();
}

void VersionSelectWidget::setEmptyMode(VersionListView::EmptyMode mode)
{
    listView->setEmptyMode(mode);
}

VersionSelectWidget::~VersionSelectWidget() {}

void VersionSelectWidget::setResizeOn(int column)
{
    listView->header()->setSectionResizeMode(resizeOnColumn, QHeaderView::ResizeToContents);
    resizeOnColumn = column;
    listView->header()->setSectionResizeMode(resizeOnColumn, QHeaderView::Stretch);
}

bool VersionSelectWidget::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == search && event->type() == QEvent::KeyPress) {
        const QKeyEvent* keyEvent = (QKeyEvent*)event;
        const bool up = keyEvent->key() == Qt::Key_Up;
        const bool down = keyEvent->key() == Qt::Key_Down;
        if (up || down) {
            const QModelIndex index = listView->model()->index(listView->currentIndex().row() + (up ? -1 : 1), 0);
            if (index.row() >= 0 && index.row() < listView->model()->rowCount()) {
                listView->selectionModel()->setCurrentIndex(index, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
                return true;
            }
        }
    }

    return QObject::eventFilter(watched, event);
}

void VersionSelectWidget::initialize(BaseVersionList* vlist, bool forceLoad)
{
    m_vlist = vlist;
    m_proxyModel->setSourceModel(vlist);
    listView->header()->setSectionResizeMode(QHeaderView::ResizeToContents);
    listView->header()->setSectionResizeMode(resizeOnColumn, QHeaderView::Stretch);

    if (!m_vlist->isLoaded() || forceLoad) {
        loadList();
    } else {
        if (m_proxyModel->rowCount() == 0) {
            listView->setEmptyMode(VersionListView::String);
        }
        preselect();
    }
}

void VersionSelectWidget::closeEvent(QCloseEvent* event)
{
    QWidget::closeEvent(event);
}

void VersionSelectWidget::loadList(bool forceReload)
{
    m_load_task = m_vlist->getLoadTask(forceReload);
    connect(m_load_task.get(), &Task::succeeded, this, &VersionSelectWidget::onTaskSucceeded);
    connect(m_load_task.get(), &Task::failed, this, &VersionSelectWidget::onTaskFailed);
    connect(m_load_task.get(), &Task::progress, this, &VersionSelectWidget::changeProgress);
    if (!m_load_task->isRunning()) {
        m_load_task->start();
    }
    sneakyProgressBar->setHidden(false);
}

void VersionSelectWidget::onTaskSucceeded()
{
    if (m_proxyModel->rowCount() == 0) {
        listView->setEmptyMode(VersionListView::String);
    }
    sneakyProgressBar->setHidden(true);
    preselect();
    m_load_task.reset();
}

void VersionSelectWidget::onTaskFailed(const QString& reason)
{
    CustomMessageBox::selectable(this, tr("Error"), tr("List update failed:\n%1").arg(reason), QMessageBox::Warning)->show();
    onTaskSucceeded();
}

void VersionSelectWidget::changeProgress(qint64 current, qint64 total)
{
    sneakyProgressBar->setMaximum(total);
    sneakyProgressBar->setValue(current);
}

void VersionSelectWidget::currentRowChanged(const QModelIndex& current, const QModelIndex&)
{
    auto variant = m_proxyModel->data(current, BaseVersionList::VersionPointerRole);
    emit selectedVersionChanged(variant.value<BaseVersion::Ptr>());
}

void VersionSelectWidget::preselect()
{
    if (preselectedAlready)
        return;
    selectCurrent();
    if (preselectedAlready)
        return;
    selectRecommended();
}

void VersionSelectWidget::selectCurrent()
{
    if (m_currentVersion.isEmpty()) {
        return;
    }
    auto idx = m_proxyModel->getVersion(m_currentVersion);
    if (idx.isValid()) {
        preselectedAlready = true;
        listView->selectionModel()->setCurrentIndex(idx, QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
        listView->scrollTo(idx, QAbstractItemView::PositionAtCenter);
    }
}

void VersionSelectWidget::selectSearch()
{
    search->setFocus();
}

VersionListView* VersionSelectWidget::view()
{
    return listView;
}

void VersionSelectWidget::selectRecommended()
{
    auto idx = m_proxyModel->getRecommended();
    if (idx.isValid()) {
        preselectedAlready = true;
        listView->selectionModel()->setCurrentIndex(idx, QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
        listView->scrollTo(idx, QAbstractItemView::PositionAtCenter);
    }
}

bool VersionSelectWidget::hasVersions() const
{
    return m_proxyModel->rowCount(QModelIndex()) != 0;
}

BaseVersion::Ptr VersionSelectWidget::selectedVersion() const
{
    auto currentIndex = listView->selectionModel()->currentIndex();
    auto variant = m_proxyModel->data(currentIndex, BaseVersionList::VersionPointerRole);
    return variant.value<BaseVersion::Ptr>();
}

void VersionSelectWidget::setFuzzyFilter(BaseVersionList::ModelRoles role, QString filter)
{
    m_proxyModel->setFilter(role, Filters::contains(filter));
}

void VersionSelectWidget::setExactFilter(BaseVersionList::ModelRoles role, QString filter)
{
    m_proxyModel->setFilter(role, Filters::equals(filter));
}

void VersionSelectWidget::setExactIfPresentFilter(BaseVersionList::ModelRoles role, QString filter)
{
    m_proxyModel->setFilter(role, Filters::equalsOrEmpty(filter));
}

void VersionSelectWidget::setFilter(BaseVersionList::ModelRoles role, Filter filter)
{
    m_proxyModel->setFilter(role, filter);
}
