#include "AdminReportsPage.h"

#include "RetroTheme.h"
#include "Report.h"
#include "Session.h"
#include "StoreBackend.h"
#include "models/Customer.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QPlainTextEdit>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>

#include <algorithm>

namespace {
QString counterText(int value) {
    return QStringLiteral("%1").arg(value, 6, 10, QLatin1Char('0'));
}

QFrame* counterBox(const QString& caption, QLabel*& number, QWidget* parent) {
    auto* box = new QFrame(parent);
    box->setObjectName(QStringLiteral("Panel"));
    auto* layout = new QVBoxLayout(box);
    number = new QLabel(box);
    number->setAlignment(Qt::AlignCenter);
    number->setStyleSheet(QStringLiteral("font-family:'VT323'; font-size:40px; color:#FF3B50; background:#000000;"
                                         "padding:0 10px; letter-spacing:4px;"));
    auto* label = new QLabel(caption, box);
    label->setAlignment(Qt::AlignCenter);
    label->setStyleSheet(QStringLiteral("font-weight:bold;"));
    layout->addWidget(number);
    layout->addWidget(label);
    return box;
}
}

AdminReportsPage::AdminReportsPage(StoreBackend& store, Session& session, QWidget* parent)
    : Page(store, session, parent) {
    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(18, 12, 18, 12);
    root->setSpacing(10);
    root->addWidget(RetroTheme::pageTitle(QStringLiteral("Reports"), this));

    auto* counters = new QHBoxLayout();
    counters->addWidget(counterBox(QStringLiteral("PRODUCTS"), productsCounter, this));
    counters->addWidget(counterBox(QStringLiteral("CUSTOMERS"), customersCounter, this));
    counters->addWidget(counterBox(QStringLiteral("ORDERS"), ordersCounter, this));
    counters->addStretch();
    root->addLayout(counters);

    auto* body = new QHBoxLayout();
    body->setSpacing(14);

    auto* left = new QVBoxLayout();
    left->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 Stock report"), this));
    lowStockText = new QPlainTextEdit(this);
    lowStockText->setObjectName(QStringLiteral("Receipt"));
    lowStockText->setReadOnly(true);
    lowStockText->setLineWrapMode(QPlainTextEdit::NoWrap);
    left->addWidget(lowStockText, 1);
    body->addLayout(left, 3);

    auto* right = new QVBoxLayout();
    right->addWidget(RetroTheme::sectionTitle(QStringLiteral("\u25A0 Orders per customer"), this));
    customerTable = new QTableWidget(0, 4, this);
    customerTable->setHorizontalHeaderLabels(
        {QStringLiteral("ID"), QStringLiteral("Name"), QStringLiteral("User name"), QStringLiteral("Orders")});
    customerTable->verticalHeader()->hide();
    customerTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Stretch);
    customerTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    customerTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    customerTable->setAlternatingRowColors(true);
    right->addWidget(customerTable, 1);
    body->addLayout(right, 2);

    root->addLayout(body, 1);

}

void AdminReportsPage::refresh() {
    const Report report = store.catalog().lowStockReport();
    lowStockText->setPlainText(QString::fromStdString(report.title) + QStringLiteral("\n") +
                               QString(QLatin1Char('=')).repeated(static_cast<int>(report.title.size())) +
                               QStringLiteral("\n") + QString::fromStdString(report.body));

    std::vector<const Customer*> customers = store.checkout().getAllCustomers();
    std::sort(customers.begin(), customers.end(),
              [](const Customer* a, const Customer* b) { return a->getUserId() < b->getUserId(); });
    customerTable->setRowCount(0);
    int totalOrders = 0;
    for (const Customer* customer : customers) {
        const int row = customerTable->rowCount();
        customerTable->insertRow(row);
        const int count = store.orders().countOrders(customer->getUserId());
        totalOrders += count;
        customerTable->setItem(row, 0, new QTableWidgetItem(QString::fromStdString(customer->getUserId())));
        customerTable->setItem(row, 1, new QTableWidgetItem(QString::fromStdString(customer->getName())));
        customerTable->setItem(row, 2, new QTableWidgetItem(QString::fromStdString(customer->getUsername())));
        auto* orders = new QTableWidgetItem(QString::number(count));
        orders->setTextAlignment(Qt::AlignCenter);
        customerTable->setItem(row, 3, orders);
    }

    productsCounter->setText(counterText(static_cast<int>(store.catalog().getAllProducts().size())));
    customersCounter->setText(counterText(static_cast<int>(customers.size())));
    ordersCounter->setText(counterText(totalOrders));
}
