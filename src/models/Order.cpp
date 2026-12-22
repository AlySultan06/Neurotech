#include "models/Order.h"

    std::string computeOrderStatus(const std::vector<OrderItem>& items) {
    if (items.empty()) {
        return "Completed";
    }

    bool anyReturned = false;
    bool anyRemaining = false;

    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].getReturnedQuantity() > 0) {
            anyReturned = true;
        }
        if (items[i].getRemainingQuantity() > 0) {
            anyRemaining = true;
        }
    }

    if (anyReturned && !anyRemaining) {
        return "Returned";
    }
    if (anyReturned && anyRemaining) {
        return "Partially Returned";
    }
    return "Completed";
}

// constructor
Order::Order(std::string orderId, std::string customerId)
    : orderId(orderId),
      customerId(customerId),
      status("Completed") {}

// getters
std::string Order::getOrderId() const {
    return orderId;
}

std::string Order::getCustomerId() const {
    return customerId;
}

std::string Order::getStatus() const {
    return status;
}

const std::vector<OrderItem>& Order::getOrderItems() const {
    return orderItems;
}

bool Order::addItem(const OrderItem& item) {
    if (item.getProductId().empty() || item.getQuantity() <= 0 || item.getUnitPriceAtPurchase() < 0.0) {
        return false; // ignoring the invalid cases
    }

    for (size_t i = 0; i < orderItems.size(); i++) {
        if (orderItems[i].getProductId() == item.getProductId()) { // if item is already in the order do not put it as a new one
            int combinedQty = orderItems[i].getQuantity() + item.getQuantity(); // combine
            int combinedReturned = orderItems[i].getReturnedQuantity() + item.getReturnedQuantity(); // combine

            OrderItem merged( // now construct the new object using the neew values
                orderItems[i].getProductId(),
                orderItems[i].getProductNameAtPurchase(),
                orderItems[i].getUnitPriceAtPurchase(),
                combinedQty
            ); merged.returnQuantity(combinedReturned);
            
            orderItems[i] = merged; // replace the list's old version with the new one
            status = computeOrderStatus(orderItems); // new status after the changes
            return true;
        }
    }

    orderItems.push_back(item); // if not duplicate we normally put the item in the order's list
    status = computeOrderStatus(orderItems);
    return true;
}

bool Order::returnItem(std::string productId, int qty) {
    if (productId.empty() || qty <= 0) { // to prevent any empty id's or negative quantities
        return false;
    }

    for (size_t i = 0; i < orderItems.size(); i++) {
        if (orderItems[i].getProductId() == productId) { // find the item we want to return
            if (!orderItems[i].returnQuantity(qty)) { // if the returnQuantity() made any error or had a wrong qty, returns false
                return false;                         // so this acts like if(!false) = if true .. so we return false
            }
            status = computeOrderStatus(orderItems);
            return true;
        }
    }

    return false; // anything else will be wrong so we return false
}

double Order::calculateTotal() {
    double total = 0.0;
    for (size_t i = 0; i < orderItems.size(); i++) { // loop over all the elements and add the total subprice to the total
        total += orderItems[i].calculateSubtotal();
    }
    return total;
}