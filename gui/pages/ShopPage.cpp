#include "ShopPage.h"

#include "ProductFilter.h"
#include "RetroTheme.h"
#include "Session.h"
#include "StoreBackend.h"
#include "widgets/MarqueeLabel.h"
#include "widgets/ProductCard.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPalette>
#include <QProgressBar>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>
#include <set>

ShopPage::ShopPage(StoreBackend& store, Session& session, QWidget* parent) : Page(store, session, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(14, 10, 14, 10);
    root->setSpacing(8);

    root->addWidget(new MarqueeLabel(
        QStringLiteral("WELCOME TO NEUROTECH 98 \u2605 THE COOLEST PC PARTS IN CYBERSPACE \u2605 "
                       "BUILD YOUR DREAM RIG TODAY \u2605 USE THE COMPATIBILITY CHECKER BEFORE YOU BUY \u2605 "
                       "BEST VIEWED IN 800x600"),
        this));

    auto* header = new QHBoxLayout();
    header->addWidget(RetroTheme::pageTitle(QStringLiteral("Shop"), this));
    header->addStretch();
    searchEdit = new QLineEdit(this);
    searchEdit->setPlaceholderText(QStringLiteral("\u2315 Search name or ID..."));
    searchEdit->setClearButtonEnabled(true);
    searchEdit->setMinimumWidth(220);
    categoryBox = new QComboBox(this);
    categoryBox->setMinimumWidth(150);
    resultCount = new QLabel(this);
    resultCount->setObjectName(QStringLiteral("PageSubtitle"));
    header->addWidget(resultCount);
    header->addSpacing(10);
    header->addWidget(searchEdit);
    header->addWidget(categoryBox);
    root->addLayout(header);

    auto* body = new QHBoxLayout();
    body->setSpacing(12);

    scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("Sunken"));
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    gridHost = new QWidget(scroll);
    gridHost->setAutoFillBackground(true);
    QPalette pal = gridHost->palette();
    pal.setBrush(QPalette::Window, QBrush(RetroTheme::checkerboard(14)));
    gridHost->setPalette(pal);
    grid = new QGridLayout(gridHost);
    grid->setContentsMargins(12, 12, 12, 12);
    grid->setSpacing(12);
    grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    scroll->setWidget(gridHost);
    emptyLabel = new QLabel(QStringLiteral("No products match your search. Try another keyword!"), gridHost);
    emptyLabel->setObjectName(QStringLiteral("PageSubtitle"));
    emptyLabel->hide();
    grid->addWidget(emptyLabel, 0, 0, 1, 3);
    body->addWidget(scroll, 1);

    auto* cartPanel = new QFrame(this);
    cartPanel->setObjectName(QStringLiteral("Panel"));
    cartPanel->setFixedWidth(330);
    auto* cartLayout = new QVBoxLayout(cartPanel);
    cartLayout->setContentsMargins(0, 0, 0, 10);
    cartLayout->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 Your cart"), cartPanel));
    auto* cartBody = new QVBoxLayout();
    cartBody->setContentsMargins(10, 4, 10, 0);

    cartTable = new QTableWidget(0, 4, cartPanel);
    cartTable->setHorizontalHeaderLabels({QStringLiteral("Item"), QStringLiteral("Qty"), QStringLiteral("Total"), QString()});
    cartTable->verticalHeader()->hide();
    cartTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    cartTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Fixed);
    cartTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::ResizeToContents);
    cartTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Fixed);
    cartTable->setColumnWidth(1, 60);
    cartTable->setColumnWidth(3, 34);
    cartTable->setSelectionMode(QAbstractItemView::NoSelection);
    cartTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    cartBody->addWidget(cartTable, 1);

    auto* totalRow = new QHBoxLayout();
    totalRow->addWidget(new QLabel(QStringLiteral("TOTAL:"), cartPanel));
    totalRow->addStretch();
    cartTotal = new QLabel(cartPanel);
    cartTotal->setObjectName(QStringLiteral("Price"));
    totalRow->addWidget(cartTotal);
    cartBody->addLayout(totalRow);

    progress = new QProgressBar(cartPanel);
    progress->setRange(0, 100);
    progress->setFormat(QStringLiteral("PROCESSING... %p%"));
    progress->hide();
    cartBody->addWidget(progress);

    auto* cartButtons = new QHBoxLayout();
    clearButton = new QPushButton(QStringLiteral("Empty"), cartPanel);
    checkoutButton = RetroTheme::accentButton(QStringLiteral("Checkout \u25BA"), cartPanel);
    cartButtons->addWidget(clearButton);
    cartButtons->addWidget(checkoutButton, 1);
    cartBody->addLayout(cartButtons);
    cartLayout->addLayout(cartBody);
    body->addWidget(cartPanel);

    root->addLayout(body, 1);

    connect(searchEdit, &QLineEdit::textChanged, this, &ShopPage::rebuildGrid);
    connect(categoryBox, &QComboBox::currentIndexChanged, this, &ShopPage::rebuildGrid);
    connect(&session, &Session::cartChanged, this, [this] {
        rebuildCart();
        if (isVisible()) {
            rebuildGrid();
        }
    }, Qt::QueuedConnection);
    connect(clearButton, &QPushButton::clicked, this, [this] {
        if (RetroTheme::confirm(this, QStringLiteral("Empty cart"), QStringLiteral("Remove every item from your cart?"))) {
            this->session.clearCart();
        }
    });
    connect(checkoutButton, &QPushButton::clicked, this, &ShopPage::checkout);
    rebuildCart();
}

void ShopPage::refresh() {
    const QString previous = categoryBox->currentData().toString();
    QSignalBlocker block(categoryBox);
    categoryBox->clear();
    categoryBox->addItem(QStringLiteral("All categories"), QString());
    std::set<std::string> categories;
    for (const Product& product : store.catalog().getAllProducts()) {
        categories.insert(product.getCategory());
    }
    for (const std::string& category : categories) {
        categoryBox->addItem(QString::fromStdString(category), QString::fromStdString(category));
    }
    const int index = categoryBox->findData(previous);
    categoryBox->setCurrentIndex(index >= 0 ? index : 0);
    rebuildGrid();
    rebuildCart();
}

void ShopPage::rebuildGrid() {
    const int scrollPos = scroll->verticalScrollBar()->value();
    for (ProductCard* card : cards) {
        card->hide();
        grid->removeWidget(card);
        card->deleteLater();
    }
    cards.clear();

    std::vector<Product> products = ProductFilter::filter(store.catalog().getAllProducts(), searchEdit->text(),
                                                          categoryBox->currentData().toString());
    ProductFilter::sortById(products);

    for (const Product& product : products) {
        const QString id = QString::fromStdString(product.getProductId());
        auto* card = new ProductCard(product, session.quantityInCart(id), gridHost);
        connect(card, &ProductCard::openRequested, this, &Page::openProductRequested);
        connect(card, &ProductCard::addToCartRequested, this, &ShopPage::addOne);
        cards.append(card);
    }
    resultCount->setText(QStringLiteral("%1 item(s)").arg(products.size()));
    currentColumns = 0;
    layoutCards();
    scroll->verticalScrollBar()->setValue(scrollPos);

    emptyLabel->setVisible(cards.isEmpty());
}

void ShopPage::layoutCards() {
    const int available = scroll->viewport()->width() - 24;
    const int columns = qMax(1, (available + 12) / (210 + 12 + 2));
    if (columns == currentColumns) {
        return;
    }
    currentColumns = columns;
    for (int i = 0; i < cards.size(); ++i) {
        grid->removeWidget(cards[i]);
        grid->addWidget(cards[i], i / columns, i % columns);
    }
}

void ShopPage::resizeEvent(QResizeEvent* event) {
    Page::resizeEvent(event);
    layoutCards();
}

void ShopPage::addOne(const QString& productId) {
    const Product* product = store.catalog().findProduct(productId.toStdString());
    if (product == nullptr) {
        return;
    }
    if (session.quantityInCart(productId) >= product->getStockQuantity()) {
        emit statusMessage(QStringLiteral("NO MORE STOCK FOR %1").arg(QString::fromStdString(product->getName()).toUpper()), true);
        return;
    }
    session.addToCart(productId, 1);
    emit statusMessage(QStringLiteral("ADDED %1 TO CART").arg(QString::fromStdString(product->getName()).toUpper()), false);
}

void ShopPage::rebuildCart() {
    cartTable->setRowCount(0);
    double total = 0.0;
    for (const auto& item : session.cart()) {
        const Product* product = store.catalog().findProduct(item.productId);
        if (product == nullptr) {
            continue;
        }
        const int row = cartTable->rowCount();
        cartTable->insertRow(row);
        const QString id = QString::fromStdString(item.productId);

        auto* name = new QTableWidgetItem(QString::fromStdString(product->getName()));
        name->setToolTip(QStringLiteral("%1 each").arg(RetroTheme::money(product->getUnitPrice())));
        cartTable->setItem(row, 0, name);

        auto* qty = new QSpinBox(cartTable);
        qty->setRange(1, qMax(1, product->getStockQuantity()));
        qty->setValue(item.quantity);
        connect(qty, &QSpinBox::valueChanged, this, [this, id](int value) { session.setCartQuantity(id, value); });
        cartTable->setCellWidget(row, 1, qty);

        const double line = product->getUnitPrice() * item.quantity;
        total += line;
        cartTable->setItem(row, 2, new QTableWidgetItem(RetroTheme::money(line)));

        auto* remove = new QPushButton(QStringLiteral("\u2716"), cartTable);
        remove->setToolTip(QStringLiteral("Remove from cart"));
        remove->setStyleSheet(QStringLiteral("padding:0; min-height:0;"));
        connect(remove, &QPushButton::clicked, this, [this, id] { session.setCartQuantity(id, 0); });
        cartTable->setCellWidget(row, 3, remove);
    }
    cartTotal->setText(RetroTheme::money(total));
    const bool hasItems = cartTable->rowCount() > 0;
    checkoutButton->setEnabled(hasItems);
    clearButton->setEnabled(hasItems);
}

void ShopPage::checkout() {
    if (session.cart().empty()) {
        return;
    }
    checkoutButton->setEnabled(false);
    clearButton->setEnabled(false);
    progress->setValue(0);
    progress->show();

    auto* anim = new QPropertyAnimation(progress, "value", this);
    anim->setDuration(700);
    anim->setStartValue(0);
    anim->setEndValue(100);
    connect(anim, &QPropertyAnimation::finished, this, [this] {
        progress->hide();
        const std::string customerId = session.userId().toStdString();
        if (!store.checkout().purchaseProduct(customerId, session.cart())) {
            rebuildCart();
            RetroTheme::error(this, QStringLiteral("Checkout rejected"), rejectionReason());
            emit statusMessage(QStringLiteral("CHECKOUT REJECTED"), true);
            return;
        }
        const std::vector<std::string> ids = store.orders().getOrderIds(customerId);
        const QString orderId = ids.empty() ? QString() : QString::fromStdString(ids.back());
        session.clearCart();
        if (!persist()) {
            return;
        }
        RetroTheme::info(this, QStringLiteral("Thank you!"),
                         QStringLiteral("Order %1 has been placed.\nYou can view the receipt under My Orders.")
                             .arg(orderId));
        emit statusMessage(QStringLiteral("ORDER %1 SAVED").arg(orderId), false);
        emit navigateRequested(PageId::Orders);
    });
    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

QString ShopPage::rejectionReason() const {
    for (const auto& item : session.cart()) {
        const Product* product = store.catalog().findProduct(item.productId);
        if (product == nullptr) {
            return QStringLiteral("Product %1 is no longer in the catalog.").arg(QString::fromStdString(item.productId));
        }
        if (item.quantity > product->getStockQuantity()) {
            return QStringLiteral("Not enough stock for %1: you asked for %2, only %3 available.")
                .arg(QString::fromStdString(product->getName()))
                .arg(item.quantity)
                .arg(product->getStockQuantity());
        }
    }
    return QStringLiteral("The purchase could not be completed.");
}
