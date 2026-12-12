#pragma once

#include "CatalogManager.h"
#include "CompatibilityEngine.h"
#include "CustomerCheckout.h"
#include "OrderPersistence.h"

#include <string>

class CliApp
{
private:
    CatalogManager catalog;
    CompatibilityEngine compatibility;
    OrderPersistence orders;
    CustomerCheckout checkout;

public:
    CliApp();
    int run();

private:
    bool loadData();
    bool saveData();
    void mainMenu();
    void customerMenu(std::string customerId);
    void adminMenu();
    void handleCompatibility();
    void handleDeleteProduct();
};