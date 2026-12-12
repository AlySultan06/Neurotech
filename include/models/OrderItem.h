#pragma once

#include <string>

class OrderItem {
private:
    std::string productId;
    std::string productNameAtPurchase;
    double unitPriceAtPurchase;
    int quantity;
    int returnedQuantity = 0;

public:
    OrderItem(std::string productId, std::string productNameAtPurchase, double unitPriceAtPurchase, int quantity);
    std::string getProductId() const;
    std::string getProductNameAtPurchase() const;
    double getUnitPriceAtPurchase() const;
    int getQuantity() const;
    int getReturnedQuantity() const;
    int getRemainingQuantity() const;
    double calculateSubtotal();
    bool returnQuantity(int qty);
};