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
    std::string getProductId() const;
    std::string getName() const;
    std::string getCategory() const;
    double getUnitPrice() const;
    int getStockQuantity() const;
    std::map<std::string, std::string> getSpecifications() const;
    void setUnitPrice(double price);
    void setStockQuantity(int quantity);

    Product* next = nullptr;
   
};