#pragma once

#include "Page.h"

class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

class OrdersPage : public Page {
    Q_OBJECT
public:
    OrdersPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void refresh() override;

private:
    void showOrder();
    void updateReturnControls();
    void returnSelected();

    QLabel* countLabel;
    QListWidget* orderList;
    QLabel* orderHeader;
    QTableWidget* itemsTable;
    QSpinBox* returnQty;
    QPushButton* returnButton;
    QPlainTextEdit* receipt;
};
