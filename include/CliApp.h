#pragma once

#include "StoreBackend.h"

#include <string>
#include <vector>


class CliApp {
private:
    StoreBackend backend;
    std::string currentUserId;
    bool isAdmin;
    std::vector<CustomerCheckout::CartItem> cart;


    std::string readLine(const std::string& prompt) const;
    int readInt(const std::string& prompt, int minV, int maxV) const;
    double readDouble(const std::string& prompt) const;
    void pause() const;
    void header(const std::string& title) const;


    void mainMenu();
    void login();
    void registerAccount();
    void customerMenu();
    void adminMenu();


    void browseProducts();
    void viewProduct();
    void addToCart();
    void viewCart();
    void checkout();
    void viewReceipt();
    void checkCompatibility();


    void addProduct();
    void editProduct();
    void deleteProduct();
    void restock();
    void lowStock();
    void listCustomers();

    void printProducts(const std::vector<Product>& products) const;
    void logout();

public:
    CliApp();
    int run();
};
