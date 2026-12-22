#include "models/OrderItem.h"

//constructor
OrderItem::OrderItem(std::string productId, std::string productNameAtPurchase, double unitPriceAtPurchase, int quantity)
    : productId(productId),
      productNameAtPurchase(productNameAtPurchase),
      returnedQuantity(0) 
      {
        if (unitPriceAtPurchase < 0.0) this->unitPriceAtPurchase = 0.0; // to prevent unitPriceAtPurchase to hold negative number
        else this->unitPriceAtPurchase = unitPriceAtPurchase;

        if (quantity < 0) this->quantity = 0; // prevents quantity from holding negative number
        else this->quantity = quantity;
      }

// getters

std::string OrderItem::getProductId() const {
    return productId;
}

std::string OrderItem::getProductNameAtPurchase() const {
    return productNameAtPurchase;
}

double OrderItem::getUnitPriceAtPurchase() const {
    return unitPriceAtPurchase;
}

int OrderItem::getQuantity() const { // initial number of items being ordered
    return quantity;
}

int OrderItem::getReturnedQuantity() const { // number of items that are returned
    return returnedQuantity;
}


int OrderItem::getRemainingQuantity() const { // number of items remaining after returning from the quantity bought
    return quantity - returnedQuantity;
}

double OrderItem::calculateSubtotal() { // final quantity * price of one
    return getRemainingQuantity() * unitPriceAtPurchase;
}

bool OrderItem::returnQuantity(int qty) {
    if (qty <= 0 || qty > getRemainingQuantity()) { // to ignore the negative/zero numbers and quantities more than the ordered ones
        return false;
    }
    returnedQuantity += qty;
    return true;
}