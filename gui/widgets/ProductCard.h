#pragma once

#include "models/Product.h"

#include <QFrame>

class QLabel;
class QPushButton;

class ProductCard : public QFrame {
    Q_OBJECT
public:
    explicit ProductCard(const Product& product, int quantityInCart, QWidget* parent = nullptr);
    QString productId() const { return id; }

signals:
    void openRequested(const QString& productId);
    void addToCartRequested(const QString& productId);

protected:
    void mouseReleaseEvent(QMouseEvent* event) override;

private:
    QString id;
};
