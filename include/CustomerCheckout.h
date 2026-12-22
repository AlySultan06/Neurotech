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
    std::string registerCustomer(std::string name, std::string username, std::string password);
    const Customer* authenticateCustomer(std::string username, std::string password);
    const Admin* authenticateAdmin(std::string username, std::string password);
    const Customer* findCustomer(std::string id);
    bool purchaseProduct(std::string customerId, std::string productId, int qty);
    Report getReceipt(std::string customerId);
    bool loadAccounts();
    bool saveAccounts();
};