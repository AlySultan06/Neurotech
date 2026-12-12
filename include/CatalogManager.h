#pragma once

#include <string>

class Product;
class Report;

class CatalogManager {
private:
    Product* productHead;
    int nextProductId;
    std::string productsFile;

public:
    CatalogManager();
    std::string addProduct(const Product& details);
    Product* findProduct(std::string id);
    const Product* findProduct(std::string id) const;
    bool updateProduct(std::string id, const Product& details);
    bool deleteProduct(std::string id);
    bool updateStock(std::string id, int change);
    void displayProducts(bool availableOnly);
    Report lowStockReport(int threshold);
    bool loadProducts();
    bool saveProducts();

private:
    bool validateProduct(const Product& details);
};