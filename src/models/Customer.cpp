#include "models/Customer.h"

Customer:: Customer(std::string userId, std::string name, std::string username, std::string password)
    :User(userId, name, username, password) {}

std::string Customer::getRole() const {
    return "Customer";
}

std::vector<std::string> Customer::getOrderHistory() const {
    return orderIds;
}

void Customer::addOrder(std::string orderId) {
    if (orderId.empty()) return; // if the list is empty
    for (size_t i = 0; i < orderIds.size(); i++) {
        if (orderId==orderIds[i]) return; //if the new order is already there do not add it again
    }
    orderIds.push_back(orderId);
}

bool Customer::removeOrder(std::string orderId) { //return true if an order is removed and false if not
    for (size_t i = 0; i < orderIds.size(); i++) {
        if (orderIds[i] == orderId) {
            orderIds.erase(orderIds.begin() + i);
            return true; // indicates an id is deleted
        }
    }
    return false; // no deleted id
}

int Customer::getOrderCount() const {
    return orderIds.size();
}