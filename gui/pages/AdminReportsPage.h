#pragma once

#include "Page.h"

class QLabel;
class QPlainTextEdit;
class QTableWidget;

class AdminReportsPage : public Page {
    Q_OBJECT
public:
    AdminReportsPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void refresh() override;

private:
    QPlainTextEdit* lowStockText;
    QLabel* productsCounter;
    QLabel* customersCounter;
    QLabel* ordersCounter;
    QTableWidget* customerTable;
};
