#pragma once
using namespace std;
#include <string>
#include <iostream>
#include "models/Product.h"
#include "Report.h"

class CatalogManager {
private:
    Product* productHead;
    int nextProductId;
    std::string productsFile;

public:
    CatalogManager();
    ~CatalogManager();
    // Assigns a fresh ID; returns it, or "" if the details are invalid.
    std::string addProduct(const Product& details);
    Product* findProduct(std::string id);
    const Product* findProduct(std::string id) const;
    bool updateProduct(std::string id, const Product& details);
    bool deleteProduct(std::string id);
    // 'change' is a signed delta (negative to remove stock). Fails if stock would go below 0.
    bool updateStock(std::string id, int change);
    Report lowStockReport(int threshold = 5);
    bool loadProducts();
    bool saveProducts();

private:
    bool validateProduct(const Product& details);
    void clearProducts();
    CatalogManager(const CatalogManager&) = delete;
    CatalogManager& operator=(const CatalogManager&) = delete;

};