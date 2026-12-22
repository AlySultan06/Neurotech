#include "ProductDetailPage.h"

#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"
#include "widgets/ImageGallery.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

ProductDetailPage::ProductDetailPage(StoreBackend& store, Session& session, QWidget* parent)
    : Page(store, session, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 12, 18, 12);

    auto* top = new QHBoxLayout();
    auto* back = new QPushButton(QStringLiteral("\u25C4 Back to shop"), this);
    top->addWidget(back);
    top->addStretch();
    root->addLayout(top);

    auto* body = new QHBoxLayout();
    body->setSpacing(22);
    gallery = new ImageGallery(this);
    body->addWidget(gallery, 0, Qt::AlignTop);

    auto* info = new QVBoxLayout();
    info->setSpacing(8);
    nameLabel = RetroTheme::pageTitle(QString(), this);
    nameLabel->setWordWrap(true);
    metaLabel = new QLabel(this);
    metaLabel->setObjectName(QStringLiteral("PageSubtitle"));
    priceLabel = new QLabel(this);
    priceLabel->setObjectName(QStringLiteral("BigNumber"));
    stockLabel = new QLabel(this);
    stockLabel->setObjectName(QStringLiteral("Badge"));
    info->addWidget(nameLabel);
    info->addWidget(metaLabel);
    auto* priceRow = new QHBoxLayout();
    priceRow->addWidget(priceLabel);
    priceRow->addSpacing(12);
    priceRow->addWidget(stockLabel, 0, Qt::AlignVCenter);
    priceRow->addStretch();
    info->addLayout(priceRow);

    info->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 Specifications"), this));
    specsTable = new QTableWidget(0, 2, this);
    specsTable->setHorizontalHeaderLabels({QStringLiteral("Property"), QStringLiteral("Value")});
    specsTable->verticalHeader()->hide();
    specsTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
    specsTable->horizontalHeader()->setStretchLastSection(true);
    specsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    specsTable->setAlternatingRowColors(true);
    specsTable->setSelectionMode(QAbstractItemView::NoSelection);
    info->addWidget(specsTable, 1);

    auto* buyRow = new QHBoxLayout();
    buyRow->addWidget(new QLabel(QStringLiteral("Quantity:"), this));
    quantitySpin = new QSpinBox(this);
    quantitySpin->setMinimumWidth(70);
    buyRow->addWidget(quantitySpin);
    addButton = RetroTheme::accentButton(QStringLiteral("Add to cart"), this);
    buyRow->addWidget(addButton);
    buyRow->addStretch();
    compatButton = new QPushButton(QStringLiteral("Check compatibility with\u2026"), this);
    buyRow->addWidget(compatButton);
    info->addLayout(buyRow);

    body->addLayout(info, 1);
    root->addLayout(body, 1);

    connect(back, &QPushButton::clicked, this, [this] { emit navigateRequested(PageId::Shop); });
    connect(compatButton, &QPushButton::clicked, this, [this] { emit compatibilityRequested(productId); });
    connect(addButton, &QPushButton::clicked, this, [this] {
        const int qty = quantitySpin->value();
        if (qty <= 0) {
            return;
        }
        this->session.addToCart(productId, qty);
        emit statusMessage(QStringLiteral("ADDED %1 x %2 TO CART").arg(qty).arg(nameLabel->text().toUpper()), false);
        refresh();
    });
    connect(&session, &Session::cartChanged, this, [this] {
        if (isVisible()) {
            refresh();
        }
    });
}

void ProductDetailPage::setProduct(const QString& id) {
    productId = id;
    const Product* product = store.catalog().findProduct(id.toStdString());
    gallery->setImages(product != nullptr ? product->getImgsPaths() : std::vector<std::string>());
    refresh();
}

void ProductDetailPage::refresh() {
    const Product* product = store.catalog().findProduct(productId.toStdString());
    if (product == nullptr) {
        nameLabel->setText(QStringLiteral("Product not found"));
        metaLabel->clear();
        priceLabel->clear();
        stockLabel->hide();
        specsTable->setRowCount(0);
        addButton->setEnabled(false);
        quantitySpin->setEnabled(false);
        compatButton->setEnabled(false);
        return;
    }

    nameLabel->setText(QString::fromStdString(product->getName()));
    metaLabel->setText(QStringLiteral("%1  \u00B7  Product #%2")
                           .arg(QString::fromStdString(product->getCategory()), productId));
    priceLabel->setText(RetroTheme::money(product->getUnitPrice()));

    const int stock = product->getStockQuantity();
    const int inCart = session.quantityInCart(productId);
    const int available = stock - inCart;
    stockLabel->show();
    if (stock <= 0) {
        stockLabel->setText(QStringLiteral("SOLD OUT"));
        stockLabel->setProperty("kind", "out");
    } else if (stock <= 5) {
        stockLabel->setText(QStringLiteral("ONLY %1 LEFT!").arg(stock));
        stockLabel->setProperty("kind", "low");
    } else {
        stockLabel->setText(QStringLiteral("%1 IN STOCK").arg(stock));
        stockLabel->setProperty("kind", QVariant());
    }
    stockLabel->style()->unpolish(stockLabel);
    stockLabel->style()->polish(stockLabel);

    const std::map<std::string, std::string> specs = product->getSpecifications();
    specsTable->setRowCount(0);
    for (const auto& entry : specs) {
        const int row = specsTable->rowCount();
        specsTable->insertRow(row);
        specsTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(entry.first)));
        specsTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(entry.second)));
    }

    quantitySpin->setEnabled(available > 0);
    quantitySpin->setRange(available > 0 ? 1 : 0, qMax(0, available));
    addButton->setEnabled(available > 0);
    addButton->setText(inCart > 0 ? QStringLiteral("Add to cart (%1 already in cart)").arg(inCart)
                                  : QStringLiteral("Add to cart"));
    compatButton->setEnabled(true);
}
