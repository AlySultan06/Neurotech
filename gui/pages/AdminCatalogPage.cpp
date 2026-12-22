#include "AdminCatalogPage.h"

#include "ImageResolver.h"
#include "ProductFilter.h"
#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"
#include "dialogs/ProductEditorDialog.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <set>

namespace {
enum Column { ColImage, ColId, ColName, ColCategory, ColPrice, ColStock, ColCount };

class NumericItem : public QTableWidgetItem {
public:
    using QTableWidgetItem::QTableWidgetItem;
    bool operator<(const QTableWidgetItem& other) const override {
        return data(Qt::UserRole + 1).toDouble() < other.data(Qt::UserRole + 1).toDouble();
    }
};
}

AdminCatalogPage::AdminCatalogPage(StoreBackend& store, Session& session, QWidget* parent)
    : Page(store, session, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 12, 18, 12);

    auto* header = new QHBoxLayout();
    header->addWidget(RetroTheme::pageTitle(QStringLiteral("Catalog Manager"), this));
    header->addStretch();
    filterEdit = new QLineEdit(this);
    filterEdit->setPlaceholderText(QStringLiteral("\u2315 Filter..."));
    filterEdit->setClearButtonEnabled(true);
    filterEdit->setMinimumWidth(220);
    header->addWidget(filterEdit);
    root->addLayout(header);

    auto* toolbar = new QHBoxLayout();
    auto* addButton = RetroTheme::accentButton(QStringLiteral("+ Add product"), this);
    editButton = new QPushButton(QStringLiteral("\u270E Edit"), this);
    deleteButton = new QPushButton(QStringLiteral("\u2716 Delete"), this);
    toolbar->addWidget(addButton);
    toolbar->addWidget(editButton);
    toolbar->addWidget(deleteButton);
    toolbar->addSpacing(30);
    toolbar->addWidget(new QLabel(QStringLiteral("Stock change:"), this));
    stockDelta = new QSpinBox(this);
    stockDelta->setRange(-100000, 100000);
    stockDelta->setValue(5);
    stockDelta->setPrefix(QStringLiteral("\u00B1 "));
    toolbar->addWidget(stockDelta);
    stockButton = new QPushButton(QStringLiteral("Apply"), this);
    toolbar->addWidget(stockButton);
    toolbar->addStretch();
    root->addLayout(toolbar);

    table = new QTableWidget(0, ColCount, this);
    table->setHorizontalHeaderLabels({QString(), QStringLiteral("ID"), QStringLiteral("Name"),
                                      QStringLiteral("Category"), QStringLiteral("Price"), QStringLiteral("Stock")});
    table->verticalHeader()->hide();
    table->verticalHeader()->setDefaultSectionSize(48);
    table->setIconSize(QSize(56, 42));
    table->setColumnWidth(ColImage, 66);
    table->horizontalHeader()->setSectionResizeMode(ColName, QHeaderView::Stretch);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setSortingEnabled(true);
    root->addWidget(table, 1);

    connect(filterEdit, &QLineEdit::textChanged, this, &AdminCatalogPage::refresh);
    connect(table, &QTableWidget::itemSelectionChanged, this, &AdminCatalogPage::updateButtons);
    connect(table, &QTableWidget::cellDoubleClicked, this, &AdminCatalogPage::editProduct);
    connect(addButton, &QPushButton::clicked, this, &AdminCatalogPage::addProduct);
    connect(editButton, &QPushButton::clicked, this, &AdminCatalogPage::editProduct);
    connect(deleteButton, &QPushButton::clicked, this, &AdminCatalogPage::deleteProduct);
    connect(stockButton, &QPushButton::clicked, this, &AdminCatalogPage::applyStockChange);
}

void AdminCatalogPage::refresh() {
    const QString keep = selectedId();
    table->setSortingEnabled(false);
    table->setRowCount(0);
    std::vector<Product> products = ProductFilter::filter(store.catalog().getAllProducts(), filterEdit->text(), QString());
    ProductFilter::sortById(products);
    for (const Product& p : products) {
        const int row = table->rowCount();
        table->insertRow(row);
        const QString id = QString::fromStdString(p.getProductId());

        auto* image = new QTableWidgetItem(QIcon(ImageResolver::firstImage(p.getImgsPaths(), QSize(56, 42))), QString());
        table->setItem(row, ColImage, image);
        auto* idItem = new NumericItem(id);
        idItem->setData(Qt::UserRole, id);
        idItem->setData(Qt::UserRole + 1, id.toDouble());
        table->setItem(row, ColId, idItem);
        table->setItem(row, ColName, new QTableWidgetItem(QString::fromStdString(p.getName())));
        table->setItem(row, ColCategory, new QTableWidgetItem(QString::fromStdString(p.getCategory())));
        auto* price = new NumericItem(RetroTheme::money(p.getUnitPrice()));
        price->setData(Qt::UserRole + 1, p.getUnitPrice());
        table->setItem(row, ColPrice, price);
        auto* stock = new NumericItem(QString::number(p.getStockQuantity()));
        stock->setData(Qt::UserRole + 1, p.getStockQuantity());
        if (p.getStockQuantity() <= 5) {
            stock->setForeground(RetroTheme::Red);
            stock->setText(stock->text() + QStringLiteral("  \u26A0 LOW"));
        }
        table->setItem(row, ColStock, stock);
    }
    table->setSortingEnabled(true);
    table->sortByColumn(ColId, Qt::AscendingOrder);

    for (int row = 0; row < table->rowCount(); ++row) {
        if (table->item(row, ColId)->data(Qt::UserRole).toString() == keep) {
            table->selectRow(row);
        }
    }
    updateButtons();
}

QString AdminCatalogPage::selectedId() const {
    const int row = table->currentRow();
    if (row < 0 || table->item(row, ColId) == nullptr || table->selectedItems().isEmpty()) {
        return QString();
    }
    return table->item(row, ColId)->data(Qt::UserRole).toString();
}

QStringList AdminCatalogPage::knownCategories() const {
    std::set<QString> all = {QStringLiteral("Processor"), QStringLiteral("Motherboard"), QStringLiteral("RAM"),
                             QStringLiteral("Storage"),   QStringLiteral("Graphics"),    QStringLiteral("Power"),
                             QStringLiteral("Case"),      QStringLiteral("Cooling"),     QStringLiteral("Networking"),
                             QStringLiteral("Display"),   QStringLiteral("Peripherals")};
    for (const Product& p : store.catalog().getAllProducts()) {
        all.insert(QString::fromStdString(p.getCategory()));
    }
    return QStringList(all.begin(), all.end());
}

void AdminCatalogPage::updateButtons() {
    const bool has = !selectedId().isEmpty();
    editButton->setEnabled(has);
    deleteButton->setEnabled(has);
    stockButton->setEnabled(has);
}

void AdminCatalogPage::addProduct() {
    ProductEditorDialog dialog(ImageResolver::dataDir(), knownCategories(), nullptr, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    Product details = dialog.product();
    Product withPlaceholder(QStringLiteral("NEW").toStdString(), details.getName(), details.getCategory(),
                            details.getUnitPrice(), details.getStockQuantity(), details.getSpecifications(),
                            details.getImgsPaths());
    const std::string id = store.catalog().addProduct(withPlaceholder);
    if (id == "Product not validated") {
        RetroTheme::error(this, QStringLiteral("Add product"), QStringLiteral("The product details were rejected."));
        return;
    }
    if (persist()) {
        emit statusMessage(QStringLiteral("PRODUCT #%1 ADDED").arg(QString::fromStdString(id)), false);
    }
}

void AdminCatalogPage::editProduct() {
    const QString id = selectedId();
    const Product* existing = store.catalog().findProduct(id.toStdString());
    if (existing == nullptr) {
        return;
    }
    ProductEditorDialog dialog(ImageResolver::dataDir(), knownCategories(), existing, this);
    if (dialog.exec() != QDialog::Accepted) {
        return;
    }
    if (!store.catalog().updateProduct(id.toStdString(), dialog.product())) {
        RetroTheme::error(this, QStringLiteral("Edit product"), QStringLiteral("The product details were rejected."));
        return;
    }
    if (persist()) {
        emit statusMessage(QStringLiteral("PRODUCT #%1 UPDATED").arg(id), false);
    }
}

void AdminCatalogPage::deleteProduct() {
    const QString id = selectedId();
    const Product* product = store.catalog().findProduct(id.toStdString());
    if (product == nullptr) {
        return;
    }
    const QString name = QString::fromStdString(product->getName());
    if (store.orders().hasReturnableOrders(id.toStdString())) {
        RetroTheme::error(this, QStringLiteral("Cannot delete"),
                          QStringLiteral("%1 still appears in orders that can be returned.\n"
                                         "Deleting it would make those returns impossible.")
                              .arg(name));
        return;
    }
    if (!RetroTheme::confirm(this, QStringLiteral("Delete product"),
                             QStringLiteral("Permanently delete #%1 %2?").arg(id, name))) {
        return;
    }
    if (store.catalog().deleteProduct(id.toStdString()) && persist()) {
        emit statusMessage(QStringLiteral("PRODUCT #%1 DELETED").arg(id), false);
    }
}

void AdminCatalogPage::applyStockChange() {
    const QString id = selectedId();
    const int delta = stockDelta->value();
    if (id.isEmpty() || delta == 0) {
        return;
    }
    const Product* product = store.catalog().findProduct(id.toStdString());
    const int newStock = product ? product->getStockQuantity() + delta : -1;
    if (newStock < 0) {
        RetroTheme::error(this, QStringLiteral("Stock change"), QStringLiteral("Stock cannot go below zero."));
        return;
    }
    if (!store.catalog().updateStock(id.toStdString(), newStock)) {
        return;
    }
    if (persist()) {
        emit statusMessage(QStringLiteral("STOCK #%1 %2%3").arg(id, delta > 0 ? QStringLiteral("+") : QString()).arg(delta),
                           false);
    }
}
