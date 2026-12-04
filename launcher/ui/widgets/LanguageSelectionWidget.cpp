#include "LanguageSelectionWidget.h"

#include <QCheckBox>
#include <QPainter>
#include <QStyledItemDelegate>
#include <QHash>
#include <QTimer>
#include <QHeaderView>
#include <QLabel>
#include <QTreeView>
#include <QVBoxLayout>
#include "Application.h"
#include "BuildConfig.h"
#include "settings/Setting.h"
#include "settings/SettingsObject.h"
#include "translations/TranslationsModel.h"

namespace {
// The theme rounds every cell of a selected row on its own, so the name cell's right corners and
// the completeness cell's left ones meet in a pinch. Paint the selection once across the row, with
// rounding only on its outer ends, and let the cells draw their text over it.
class LanguageTreeView : public QTreeView {
   public:
    using QTreeView::QTreeView;

   protected:
    void drawRow(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const override
    {
        // drawRow's own option does not carry the selection state; ask the selection model.
        const bool selected = selectionModel() && selectionModel()->isRowSelected(index.row(), index.parent());
        if (selected) {
            const bool dark = palette().color(QPalette::Window).lightness() < 128;
            painter->save();
            painter->setRenderHint(QPainter::Antialiasing, true);
            painter->setPen(Qt::NoPen);
            painter->setBrush(dark ? QColor(255, 255, 255, 44) : QColor(0, 0, 0, 26));
            painter->drawRoundedRect(QRectF(option.rect).adjusted(0, 1, 0, -1), 6, 6);
            painter->restore();
        }
        QTreeView::drawRow(painter, option, index);
    }
};
}  // namespace

LanguageSelectionWidget::LanguageSelectionWidget(QWidget* parent)
    : QWidget(parent)
    , m_verticalLayout(new QVBoxLayout(this))
    , m_languageView(new LanguageTreeView(this))
    , m_helpUsLabel(new QLabel(this))
    , m_formatCheckbox(new QCheckBox(this))
{
    m_verticalLayout->setObjectName(QStringLiteral("verticalLayout"));

    m_languageView->setObjectName(QStringLiteral("languageView"));
    m_languageView->setStyleSheet(QStringLiteral("QTreeView::item:selected { background: transparent; }"));
    m_languageView->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_languageView->setAlternatingRowColors(true);
    m_languageView->setRootIsDecorated(false);
    m_languageView->setItemsExpandable(false);
    m_languageView->setWordWrap(true);
    // Without uniform row heights the first setCurrentIndex sizes every row (about 100 ms).
    m_languageView->setUniformRowHeights(true);
    m_languageView->header()->setCascadingSectionResizes(true);
    m_languageView->header()->setStretchLastSection(false);
    m_verticalLayout->addWidget(m_languageView);

    m_helpUsLabel->setObjectName(QStringLiteral("helpUsLabel"));
    m_helpUsLabel->setTextInteractionFlags(Qt::LinksAccessibleByMouse);
    m_helpUsLabel->setOpenExternalLinks(true);
    m_helpUsLabel->setWordWrap(true);
    m_verticalLayout->addWidget(m_helpUsLabel);

    m_formatCheckbox->setObjectName(QStringLiteral("formatCheckbox"));
    m_formatCheckbox->setCheckState(APPLICATION->settings()->get("UseSystemLocale").toBool() ? Qt::Checked : Qt::Unchecked);
    connect(m_formatCheckbox, &QCheckBox::checkStateChanged, this,
            [this]() { APPLICATION->translations()->setUseSystemLocale(m_formatCheckbox->isChecked()); });
    m_verticalLayout->addWidget(m_formatCheckbox);

    auto* translations = APPLICATION->translations();
    auto index = translations->selectedIndex();
    m_languageView->setModel(translations);
    m_languageView->setCurrentIndex(index);
    // ResizeToContents measures every row of every translation, about 100 ms each time Settings opens.
    // Only the name column needs to flex; the rest get a fixed width.
    m_languageView->header()->setSectionResizeMode(QHeaderView::Fixed);
    m_languageView->header()->setDefaultSectionSize(130);
    m_languageView->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    connect(m_languageView->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &LanguageSelectionWidget::languageRowChanged);
    m_verticalLayout->setContentsMargins(0, 0, 0, 0);
    m_verticalLayout->setSpacing(12);

    auto languageSetting = APPLICATION->settings()->getSetting("Language");
    connect(languageSetting.get(), &Setting::SettingChanged, this, &LanguageSelectionWidget::languageSettingChanged);
}

void LanguageSelectionWidget::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    // Let the layout settle first: the row height is only known once the view has a font and a style.
    QTimer::singleShot(0, this, &LanguageSelectionWidget::snapListToWholeRows);
}

void LanguageSelectionWidget::snapListToWholeRows()
{
    if (!m_languageView->model() || m_languageView->model()->rowCount() == 0)
        return;
    // The row height the view actually lays out with, not the one it reports before styling.
    const int rowHeight = m_languageView->visualRect(m_languageView->model()->index(0, 0)).height();
    if (rowHeight <= 0)
        return;
    const int headerHeight = m_languageView->header()->height();
    const int frame = m_languageView->frameWidth();
    const int available = m_languageView->viewport()->height();
    if (available < rowHeight)
        return;
    // A list box that ends part-way through a row leaves a sliver of that row under the edge.
    // Shrink the box to the last whole row so every visible row is complete and evenly spaced;
    // the page's own scroll takes the rest.
    const int wholeRows = (available / rowHeight) * rowHeight;
    if (wholeRows >= available)
        return;
    m_languageView->setFixedHeight(2 * frame + headerHeight + wholeRows);
}

QString LanguageSelectionWidget::getSelectedLanguageKey() const
{
    auto* translations = APPLICATION->translations();
    return translations->data(m_languageView->currentIndex(), Qt::UserRole).toString();
}

void LanguageSelectionWidget::retranslate()
{
    QString text = tr("Don't see your language or the quality is poor?<br/><a href=\"%1\">Help us with translations!</a>")
                       .arg(BuildConfig.TRANSLATIONS_URL);
    m_helpUsLabel->setText(text);
    m_formatCheckbox->setText(tr("Use system regional standards"));
}

void LanguageSelectionWidget::languageRowChanged(const QModelIndex& current, const QModelIndex& previous)
{
    if (current == previous) {
        return;
    }
    auto* translations = APPLICATION->translations();
    QString key = translations->data(current, Qt::UserRole).toString();
    translations->selectLanguage(key);
    translations->updateLanguage(key);
}

void LanguageSelectionWidget::languageSettingChanged(const Setting& /*unused*/, const QVariant& /*unused*/)
{
    auto* translations = APPLICATION->translations();
    auto index = translations->selectedIndex();
    m_languageView->setCurrentIndex(index);
}
