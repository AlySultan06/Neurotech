#pragma once

#include <string>

class Admin;
class CatalogManager;
class Customer;
class OrderPersistence;
class Report;

class CustomerCheckout {
private:
    Customer* customerHead;
    Admin* adminHead;
    int nextCustomerId;
    CatalogManager& catalog;
    OrderPersistence& orders;
    std::string accountsFile;

public:
    CustomerCheckout(CatalogManager& catalog, OrderPersistence& orders);
    ~CustomerCheckout();
    CustomerCheckout(const CustomerCheckout&) = delete;
    CustomerCheckout& operator=(const CustomerCheckout&) = delete;
    std::string registerCustomer(std::string name, std::string username, std::string password);
    const Customer* authenticateCustomer(std::string username, std::string password);
    const Admin* authenticateAdmin(std::string username, std::string password);
    const Customer* findCustomer(std::string id);
    bool purchaseProduct(std::string customerId, std::string productId, int qty);
    bool returnProduct(std::string customerId, std::string orderId, std::string productId, int qty);
    Report getReceipt(std::string customerId);
    // Load orders (OrderPersistence::loadOrders) before accounts so order lists can be rebuilt.
    bool loadAccounts();
    bool saveAccounts();

private:
    Customer* findCustomerNode(const std::string& id);
    void clearAccounts();
    void addDefaultAdmin();
};