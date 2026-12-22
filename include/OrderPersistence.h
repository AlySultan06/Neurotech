#pragma once

#include "models/OrderItem.h"

#include <string>
#include <vector>

class CatalogManager;
class Order;
class Report;

class OrderPersistence {
private:
    Order* orderHead;
    int nextOrderId;
    CatalogManager& catalog;
    std::string ordersFile;

public:
    OrderPersistence(CatalogManager& catalog);
    ~OrderPersistence();
    OrderPersistence(const OrderPersistence&) = delete;
    OrderPersistence& operator=(const OrderPersistence&) = delete;
    std::string recordOrder(std::string customerId, const std::vector<OrderItem>& items);
    Order* findOrder(std::string orderId);
    bool returnProduct(std::string customerId, std::string orderId, std::string productId, int qty);
    Report getReceipt(std::string customerId) const;
    int countOrders(std::string customerId);
    std::vector<std::string> getOrderIds(std::string customerId) const;
    bool hasReturnableOrders(std::string productId);
    bool loadOrders();
    bool saveOrders();
};