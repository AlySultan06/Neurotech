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

CustomerCheckout::~CustomerCheckout() {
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

vector<const Customer*> CustomerCheckout::getAllCustomers() const {
    vector<const Customer*> customers;
    for (Customer* current = customerHead; current != nullptr; current = current->next) {
        customers.push_back(current);
    }
    return customers;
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

bool CustomerCheckout::purchaseProduct(string customerId, const vector<CartItem>& cart) {

    if (findCustomer(customerId) == nullptr) {
        return false;
    }
    if (cart.empty()) {
        return false;
    }

    vector<CartItem> merged;
    for (size_t i = 0; i < cart.size(); i++) {
        if (cart[i].quantity <= 0) {
            return false;
        }
        bool found = false;
        for (size_t j = 0; j < merged.size(); j++) {
            if (merged[j].productId == cart[i].productId) {
                merged[j].quantity += cart[i].quantity;
                found = true;
            }
        }
        if (!found) {
            merged.push_back(cart[i]);
        }
    }

    vector<OrderItem> items;
    for (size_t i = 0; i < merged.size(); i++) {
        Product* current = catalog.findProduct(merged[i].productId);
        if (current == nullptr) {
            return false;
        }
        if (merged[i].quantity > current->getStockQuantity()) {
            return false;
        }
        items.push_back(OrderItem(merged[i].productId, current->getName(), current->getUnitPrice(), merged[i].quantity));
    }

    for (size_t i = 0; i < merged.size(); i++) {
        Product* current = catalog.findProduct(merged[i].productId);
        catalog.updateStock(merged[i].productId, current->getStockQuantity() - merged[i].quantity);
    }
    orders.recordOrder(customerId, items);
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