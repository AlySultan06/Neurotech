#include <iostream>
#include <string>
#include "CustomerCheckout.h"
#include "CatalogManager.h"
#include "OrderPersistence.h"
#include "Report.h"
#include "models/Customer.h"
#include "models/Admin.h"
#include "models/User.h"
#include "models/Product.h"
#include <fstream>
#include <sstream>
using namespace std;

CustomerCheckout::CustomerCheckout(CatalogManager& catalog, OrderPersistence& orders)
    : catalog(catalog),
      orders(orders) 
{
    this->customerHead = nullptr;
    this->adminHead = nullptr;
    this->nextCustomerId = 1501;
    this->accountsFile = "data/customers.dat";
}

CustomerCheckout::~CustomerCheckout() {
    clearAccounts();
}

void CustomerCheckout::clearAccounts() {
    while (customerHead != nullptr) {
        Customer* next = customerHead->next;
        delete customerHead;
        customerHead = next;
    }
    while (adminHead != nullptr) {
        Admin* next = adminHead->next;
        delete adminHead;
        adminHead = next;
    }
}

Customer* CustomerCheckout::findCustomerNode(const string& id) {
    for (Customer* current = customerHead; current != nullptr; current = current->next) {
        if (current->getUserId() == id) {
            return current;
        }
    }
    return nullptr;
}

const Admin* CustomerCheckout::authenticateAdmin( string username,  string password)  {
    Admin* current = adminHead;
    while (current != nullptr) {
        if (current->getUsername() == username && current->getPassword() == password) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

const Customer* CustomerCheckout::authenticateCustomer( string username,  string password)  {
    Customer* current = customerHead;
    while (current != nullptr) {
        if (username == current->getUsername() && current->getPassword() == password) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

const Customer* CustomerCheckout::findCustomer( string id)  {
    return findCustomerNode(id);
}

string CustomerCheckout::registerCustomer(string name, string username, string password) {
    Customer* current = customerHead;
    while (current != nullptr) {
        if (current->getUsername() == username) {
            return "Registration failed: Username already exists.";
        }
        current = current->next;
    }
    if (name.empty() || username.empty() || password.empty()) {
        return "Registration failed: Name, username and password are required.";
    }
    string newId ="C" + to_string(nextCustomerId++);
    Customer* newCustomer = new Customer(newId, name, username, password);
    newCustomer->next = customerHead;
    customerHead = newCustomer;

    return "Registration successful. Your customer ID is: " + newCustomer->getUserId();
}

bool CustomerCheckout::purchaseProduct(string customerId, string productId, int qty) {
    Customer* customer = findCustomerNode(customerId);
    if (customer == nullptr) {
        return false;
    }
    Product* current = catalog.findProduct(productId);
    if (current == nullptr) {
        return false;
    }
    if (qty <= 0 || qty > current->getStockQuantity()) {
        return false;
    }
    // Record the order first so stock is never removed for an order that failed.
    string orderId = orders.recordOrder(customerId, {OrderItem(productId, current->getName(), current->getUnitPrice(), qty)});
    if (orderId.empty()) {
        return false;
    }
    catalog.updateStock(productId, -qty);
    customer->addOrder(orderId);
    return true;
}

bool CustomerCheckout::returnProduct(string customerId, string orderId, string productId, int qty) {
    if (findCustomer(customerId) == nullptr) {
        return false;
    }
    return orders.returnProduct(customerId, orderId, productId, qty);
}

Report CustomerCheckout::getReceipt(string customerId)  {
    if (findCustomer(customerId) == nullptr) {
        return Report(); 
    }
    return orders.getReceipt(customerId);
}


// Commas and line breaks would corrupt the comma-separated file.
static string cleanField(string text) {
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == ',' || text[i] == '\r' || text[i] == '\n') {
            text[i] = ' ';
        }
    }
    return text;
}

bool CustomerCheckout::saveAccounts() {
    std::ofstream file(accountsFile);
    if (!file.is_open()) {
        return false;
    }

    
    Customer* currCust = customerHead;
    while (currCust != nullptr) {
        file << "CUSTOMER,"
             << cleanField(currCust->getUserId()) << ","
             << cleanField(currCust->getName()) << ","
             << cleanField(currCust->getUsername()) << ","
             << cleanField(currCust->getPassword()) << "\n";
        currCust = currCust->next;
    }

    
    Admin* currAdmin = adminHead;
    while (currAdmin != nullptr) {
        file << "ADMIN,"
             << cleanField(currAdmin->getUserId()) << ","
             << cleanField(currAdmin->getName()) << ","
             << cleanField(currAdmin->getUsername()) << ","
             << cleanField(currAdmin->getPassword()) << "\n";
        currAdmin = currAdmin->next;
    }

    file.close();
    return true;
}
// The system needs at least one admin to be usable (demo credentials).
void CustomerCheckout::addDefaultAdmin() {
    if (adminHead == nullptr) {
        adminHead = new Admin("A1001", "Store Admin", "admin", "admin123");
    }
}

bool CustomerCheckout::loadAccounts() {
    clearAccounts();
    nextCustomerId = 1501;

    std::ifstream file(accountsFile);
    if (!file.is_open()) {
        addDefaultAdmin();
        return false;
    }

    std::string line;
    int maxId = 1500; 

    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty()) continue;

        std::stringstream ss(line);
        std::string role, id, name, username, password;

        std::getline(ss, role, ',');
        std::getline(ss, id, ',');
        std::getline(ss, name, ',');
        std::getline(ss, username, ',');
        std::getline(ss, password, ',');

        if (role == "CUSTOMER") {
            Customer* c = new Customer(id, name, username, password);
            c->next = customerHead;
            customerHead = c;

            if (id.size() > 1 && id[0] == 'C') {
                try {
                    int numId = std::stoi(id.substr(1)); 
                    if (numId > maxId) {
                        maxId = numId;
                    }
                } catch (...) {}
            }
        } else if (role == "ADMIN") {
            Admin* a = new Admin(id, name, username, password);
            a->next = adminHead;
            adminHead = a;
        }
    }

    nextCustomerId = maxId + 1;
    file.close();

    // Rebuild each customer's order list from the loaded orders.
    for (Customer* c = customerHead; c != nullptr; c = c->next) {
        vector<string> ids = orders.getOrderIds(c->getUserId());
        for (size_t i = 0; i < ids.size(); i++) {
            c->addOrder(ids[i]);
        }
    }
    addDefaultAdmin();
    return true;
}