#pragma once

#include <map>
#include <string>

class Product {
private:
    std::string productId;
    std::string name;
    std::string category;
    double unitPrice;
    int stockQuantity;
    std::map<std::string, std::string> specs;

public:
    Product(std::string productId, std::string name, std::string category, double unitPrice, int stockQuantity, std::map<std::string, std::string> specs);
    std::string getProductId();
    std::string getName();
    std::string getCategory();
    double getUnitPrice();
    int getStockQuantity();
    std::map<std::string, std::string> getSpecifications();
    void setUnitPrice(double price);
    void setStockQuantity(int quantity);

    Product* next = nullptr;
   
};