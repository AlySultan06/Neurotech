#pragma once
using namespace std;
#include <string>
#include <iostream>
#include <vector>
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
    std::string addProduct(const Product& details);
    Product* findProduct(std::string id);
    const Product* findProduct(std::string id) const;
    bool updateProduct(std::string id, const Product& details);
    bool deleteProduct(std::string id);
    std::vector<Product> getAllProducts() const;
    bool updateStock(std::string id, int change);
    Report lowStockReport();
    bool loadProducts();
    bool saveProducts();

private:
    bool validateProduct(const Product& details);

};