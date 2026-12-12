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
    std::string getProductId();
    std::string getProductNameAtPurchase();
    double getUnitPriceAtPurchase();
    int getQuantity();
    int getReturnedQuantity();
    int getRemainingQuantity();
    double calculateSubtotal();
    bool returnQuantity(int qty);
};