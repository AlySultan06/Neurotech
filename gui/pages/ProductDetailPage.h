#pragma once

#include "Page.h"

class ImageGallery;
class QLabel;
class QPushButton;
class QSpinBox;
class QTableWidget;

class ProductDetailPage : public Page {
    Q_OBJECT
public:
    ProductDetailPage(StoreBackend& store, Session& session, QWidget* parent = nullptr);
    void setProduct(const QString& productId);
    void refresh() override;

private:
    QString productId;
    ImageGallery* gallery;
    QLabel* nameLabel;
    QLabel* metaLabel;
    QLabel* priceLabel;
    QLabel* stockLabel;
    QTableWidget* specsTable;
    QSpinBox* quantitySpin;
    QPushButton* addButton;
    QPushButton* compatButton;
};
