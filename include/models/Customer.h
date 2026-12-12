#pragma once

#include "models/User.h"
#include "models/OrderItem.h"

#include <string>
#include <vector>

class Customer : public User {
private:
    std::vector<std::string> orderIds;

public:
    Customer(std::string userId, std::string name, std::string username, std::string password);
    std::string getRole() override;
    std::vector<std::string> getOrderHistory();
    void addOrder(const OrderItem& item);
    bool removeOrder(std::string orderId);
    int getOrderCount();

    Customer* next = nullptr;
   
};