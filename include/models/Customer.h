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
    std::string getRole() const override;
    std::vector<std::string> getOrderHistory() const;
    void addOrder(std::string orderId);
    bool removeOrder(std::string orderId);
    int getOrderCount() const;

    Customer* next = nullptr;
   
};