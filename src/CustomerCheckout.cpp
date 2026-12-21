#include <iostream>
#include <string>
#include "CustomerCheckout.h"
#include "CatalogManager.h"
#include "OrderPersistence.h"
#include "Report.h"
#include "models/Customer.h"
#include "models/Admin.h"
#include "models/User.h"

using namespace std;

CustomerCheckout::CustomerCheckout(CatalogManager& catalog)
    : customerHead(nullptr),
      adminHead(nullptr),
      nextCustomerId(1),
      catalog(catalog),
      orders(*(new OrderPersistence(catalog))),
      accountsFile("data/accounts.dat") {}


const Admin* CustomerCheckout::authenticateAdmin(const string username, const string password)  {
    Admin* current = adminHead;
    while (current != nullptr) {
        if (current->getUsername() == username && current->authenticate(password) == 1) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

const Customer* CustomerCheckout::authenticateCustomer(const string username, const string password)  {
    Customer* current = customerHead;
    while (current != nullptr) {
        if (username == current->getUsername() && current->authenticate(password) == 1) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

const Customer* CustomerCheckout::findCustomer(const string id)  {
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
    string newId = to_string(nextCustomerId++);
    Customer* newCustomer = new Customer(newId, name, username, password);
    newCustomer->next = customerHead;
    customerHead = newCustomer;

    return "Registration successful. Your customer ID is: " + newCustomer->getUserId();
}
