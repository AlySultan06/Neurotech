#pragma once

#include "Page.h"

class QLineEdit;
class QPushButton;
class QSpinBox;
class QTableWidget;

class AdminCatalogPage : public Page {
    Q_OBJECT
public:
    AdminCatalogPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void refresh() override;

private:
    QString selectedId() const;
    QStringList knownCategories() const;
    void addProduct();
    void editProduct();
    void deleteProduct();
    void applyStockChange();
    void updateButtons();

    QLineEdit* filterEdit;
    QTableWidget* table;
    QPushButton* editButton;
    QPushButton* deleteButton;
    QSpinBox* stockDelta;
    QPushButton* stockButton;
};
