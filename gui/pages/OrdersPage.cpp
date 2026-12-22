#include "OrdersPage.h"

#include "RetroTheme.h"
#include "Report.h"
#include "Session.h"
#include "StoreBackend.h"
#include "models/Order.h"

#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QTableWidget>
#include <QVBoxLayout>

OrdersPage::OrdersPage(StoreBackend& store, Session& session, QWidget* parent) : Page(store, session, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 12, 18, 12);

    auto* header = new QHBoxLayout();
    header->addWidget(RetroTheme::pageTitle(QStringLiteral("My Orders"), this));
    header->addStretch();
    header->addWidget(new QLabel(QStringLiteral("Orders placed:"), this));
    countLabel = new QLabel(this);
    countLabel->setObjectName(QStringLiteral("BigNumber"));
    header->addWidget(countLabel);
    root->addLayout(header);

    auto* splitter = new QSplitter(Qt::Horizontal, this);

    auto* left = new QWidget(splitter);
    auto* leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 Orders"), left));
    orderList = new QListWidget(left);
    leftLayout->addWidget(orderList, 1);
    splitter->addWidget(left);

    auto* middle = new QWidget(splitter);
    auto* midLayout = new QVBoxLayout(middle);
    midLayout->setContentsMargins(0, 0, 0, 0);
    orderHeader = RetroTheme::sectionTitle(QStringLiteral("\u25A0 Order details"), middle);
    midLayout->addWidget(orderHeader);
    itemsTable = new QTableWidget(0, 6, middle);
    itemsTable->setHorizontalHeaderLabels({QStringLiteral("ID"), QStringLiteral("Product"), QStringLiteral("Unit"),
                                           QStringLiteral("Bought"), QStringLiteral("Returned"),
                                           QStringLiteral("Subtotal")});
    itemsTable->verticalHeader()->hide();
    itemsTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    itemsTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    itemsTable->setSelectionMode(QAbstractItemView::SingleSelection);
    itemsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    itemsTable->setAlternatingRowColors(true);
    midLayout->addWidget(itemsTable, 1);

    auto* returnRow = new QHBoxLayout();
    returnRow->addWidget(new QLabel(QStringLiteral("Return quantity:"), middle));
    returnQty = new QSpinBox(middle);
    returnRow->addWidget(returnQty);
    returnButton = RetroTheme::accentButton(QStringLiteral("\u21BA Return selected item"), middle);
    returnRow->addWidget(returnButton);
    returnRow->addStretch();
    midLayout->addLayout(returnRow);
    splitter->addWidget(middle);

    auto* right = new QWidget(splitter);
    auto* rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 Receipt"), right));
    receipt = new QPlainTextEdit(right);
    receipt->setObjectName(QStringLiteral("Receipt"));
    receipt->setReadOnly(true);
    receipt->setLineWrapMode(QPlainTextEdit::NoWrap);
    rightLayout->addWidget(receipt, 1);
    splitter->addWidget(right);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setStretchFactor(2, 2);
    root->addWidget(splitter, 1);

    connect(orderList, &QListWidget::currentRowChanged, this, &OrdersPage::showOrder);
    connect(itemsTable, &QTableWidget::itemSelectionChanged, this, &OrdersPage::updateReturnControls);
    connect(returnButton, &QPushButton::clicked, this, &OrdersPage::returnSelected);
}

void OrdersPage::refresh() {
    const std::string customerId = session.userId().toStdString();
    const QString previous = orderList->currentItem() ? orderList->currentItem()->data(Qt::UserRole).toString() : QString();

    QSignalBlocker block(orderList);
    orderList->clear();
    std::vector<std::string> ids = store.orders().getOrderIds(customerId);
    for (auto it = ids.rbegin(); it != ids.rend(); ++it) {
        Order* order = store.orders().findOrder(*it);
        if (order == nullptr) {
            continue;
        }
        auto* item = new QListWidgetItem(QStringLiteral("%1   %2\n%3")
                                             .arg(QString::fromStdString(order->getOrderId()))
                                             .arg(RetroTheme::money(order->calculateTotal()))
                                             .arg(QString::fromStdString(order->getStatus())));
        item->setData(Qt::UserRole, QString::fromStdString(order->getOrderId()));
        orderList->addItem(item);
    }
    countLabel->setText(QString::number(store.orders().countOrders(customerId)));
    receipt->setPlainText(QString::fromStdString(store.checkout().getReceipt(customerId).body));

    int select = 0;
    for (int i = 0; i < orderList->count(); ++i) {
        if (orderList->item(i)->data(Qt::UserRole).toString() == previous) {
            select = i;
        }
    }
    if (orderList->count() > 0) {
        orderList->setCurrentRow(select);
    }
    block.unblock();
    showOrder();
}

void OrdersPage::showOrder() {
    itemsTable->setRowCount(0);
    QListWidgetItem* current = orderList->currentItem();
    if (current == nullptr) {
        orderHeader->setText(QStringLiteral("\u25A0 No orders yet \u2014 go shopping!"));
        updateReturnControls();
        return;
    }
    Order* order = store.orders().findOrder(current->data(Qt::UserRole).toString().toStdString());
    if (order == nullptr) {
        updateReturnControls();
        return;
    }
    orderHeader->setText(QStringLiteral("\u25A0 Order %1  \u00B7  %2")
                             .arg(QString::fromStdString(order->getOrderId()),
                                  QString::fromStdString(order->getStatus())));
    for (const OrderItem& item : order->getOrderItems()) {
        const int row = itemsTable->rowCount();
        itemsTable->insertRow(row);
        auto* id = new QTableWidgetItem(QString::fromStdString(item.getProductId()));
        id->setData(Qt::UserRole, item.getRemainingQuantity());
        itemsTable->setItem(row, 0, id);
        itemsTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(item.getProductNameAtPurchase())));
        itemsTable->setItem(row, 2, new QTableWidgetItem(RetroTheme::money(item.getUnitPriceAtPurchase())));
        itemsTable->setItem(row, 3, new QTableWidgetItem(QString::number(item.getQuantity())));
        itemsTable->setItem(row, 4, new QTableWidgetItem(QString::number(item.getReturnedQuantity())));
        itemsTable->setItem(row, 5, new QTableWidgetItem(
                                        RetroTheme::money(item.getRemainingQuantity() * item.getUnitPriceAtPurchase())));
    }
    if (itemsTable->rowCount() > 0) {
        itemsTable->selectRow(0);
    }
    updateReturnControls();
}

void OrdersPage::updateReturnControls() {
    const int row = itemsTable->currentRow();
    const int remaining = row >= 0 && itemsTable->item(row, 0) ? itemsTable->item(row, 0)->data(Qt::UserRole).toInt() : 0;
    returnQty->setRange(remaining > 0 ? 1 : 0, remaining);
    returnQty->setEnabled(remaining > 0);
    returnButton->setEnabled(remaining > 0);
    returnButton->setToolTip(remaining > 0 ? QString() : QStringLiteral("Nothing left to return for this item"));
}

void OrdersPage::returnSelected() {
    QListWidgetItem* current = orderList->currentItem();
    const int row = itemsTable->currentRow();
    if (current == nullptr || row < 0) {
        return;
    }
    const QString orderId = current->data(Qt::UserRole).toString();
    const QString productId = itemsTable->item(row, 0)->text();
    const QString name = itemsTable->item(row, 1)->text();
    const int qty = returnQty->value();
    if (!RetroTheme::confirm(this, QStringLiteral("Return item"),
                             QStringLiteral("Return %1 x %2 from order %3?").arg(qty).arg(name, orderId))) {
        return;
    }
    if (!store.orders().returnProduct(session.userId().toStdString(), orderId.toStdString(),
                                        productId.toStdString(), qty)) {
        RetroTheme::error(this, QStringLiteral("Return rejected"),
                          QStringLiteral("The return could not be processed. The product may no longer be in the "
                                         "catalog, or the quantity is more than you can return."));
        emit statusMessage(QStringLiteral("RETURN REJECTED"), true);
        return;
    }
    if (persist()) {
        emit statusMessage(QStringLiteral("RETURNED %1 x %2").arg(qty).arg(name.toUpper()), false);
    }
}
