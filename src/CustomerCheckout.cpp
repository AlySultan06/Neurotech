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
    this->accountsFile = "data/users.dat";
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
    Customer* current = customerHead;
    while (current != nullptr) {
        if (id == current->getUserId()) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

string CustomerCheckout::registerCustomer(string name, string username, string password) {
    Customer* current = customerHead;
    while (current != nullptr) {
        if (current->getUsername() == username) {
            return "Registration failed: Username already exists.";
        }
        current = current->next;
    }
    string newId ="C" + to_string(nextCustomerId++);
    Customer* newCustomer = new Customer(newId, name, username, password);
    newCustomer->next = customerHead;
    customerHead = newCustomer;

    return "Registration successful. Your customer ID is: " + newCustomer->getUserId();
}

bool CustomerCheckout::purchaseProduct(string customerId, string productId, int qty) {
    
    if (findCustomer(customerId) == nullptr) {
        return false;
    }
    Product* current = catalog.findProduct(productId);
    if (current == nullptr) {
        return false;
    }
    if (qty <= 0 || qty > current->getStockQuantity()) {
        return false;
    }
    catalog.updateStock(productId, current->getStockQuantity() - qty);
    orders.recordOrder(customerId, {OrderItem(productId, current->getName(), current->getUnitPrice(), qty)});
    return true;
}
Report CustomerCheckout::getReceipt(string customerId)  {
    if (findCustomer(customerId) == nullptr) {
        return Report(); 
    }
    return orders.getReceipt(customerId);
}


bool CustomerCheckout::saveAccounts() {
    std::ofstream file(accountsFile);
    if (!file.is_open()) {
        return false;
    }

    
    Customer* currCust = customerHead;
    while (currCust != nullptr) {
        file << "CUSTOMER,"
             << currCust->getUserId() << ","
             << currCust->getName() << ","
             << currCust->getUsername() << ","
             << currCust->getPassword() << "\n";
        currCust = currCust->next;
    }

    
    Admin* currAdmin = adminHead;
    while (currAdmin != nullptr) {
        file << "ADMIN,"
             << currAdmin->getUserId() << ","
             << currAdmin->getName() << ","
             << currAdmin->getUsername() << ","
             << currAdmin->getPassword() << "\n";
        currAdmin = currAdmin->next;
    }

    file.close();
    return true;
}
bool CustomerCheckout::loadAccounts() {
    std::ifstream file(accountsFile);
    if (!file.is_open()) {
        return false; 
    }

    std::string line;
    int maxId = 1500; 

    while (std::getline(file, line)) {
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
    return true;
}