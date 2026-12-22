#pragma once

#include "models/OrderItem.h"

#include <string>
#include <vector>

class Order {
private:
    std::string orderId;
    std::string customerId;
    std::vector<OrderItem> orderItems;
    std::string status;

public:
    Order(std::string orderId, std::string customerId);
    std::string getOrderId() const;
    std::string getCustomerId() const;
    std::string getStatus() const;
    const std::vector<OrderItem>& Order::getOrderItems() const;
    bool addItem(const OrderItem& item);
    bool returnItem(std::string productId, int qty);
    double calculateTotal();

    Order* next = nullptr;
    
};