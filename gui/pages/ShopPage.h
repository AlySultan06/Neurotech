#pragma once

#include "Page.h"

#include <QList>

class QComboBox;
class QGridLayout;
class QLabel;
class QLineEdit;
class QProgressBar;
class QPushButton;
class QScrollArea;
class QTableWidget;
class ProductCard;

class ShopPage : public Page {
    Q_OBJECT
public:
    ShopPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void refresh() override;

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    void rebuildGrid();
    void layoutCards();
    void rebuildCart();
    void addOne(const QString& productId);
    void checkout();
    QString rejectionReason() const;

    QLineEdit* searchEdit;
    QComboBox* categoryBox;
    QLabel* resultCount;
    QScrollArea* scroll;
    QWidget* gridHost;
    QGridLayout* grid;
    QLabel* emptyLabel;
    QList<ProductCard*> cards;
    int currentColumns = 0;

    QTableWidget* cartTable;
    QLabel* cartTotal;
    QPushButton* checkoutButton;
    QPushButton* clearButton;
    QProgressBar* progress;
};
