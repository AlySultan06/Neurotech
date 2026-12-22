#include "models/Product.h"

Product::Product(std::string productId, std::string name, std::string category, double unitPrice, int stockQuantity, std::map<std::string, std::string> specs, std::vector<std::string> imgsPaths)
{
    this->productId = productId;
    this->name = name;
    this->category = category;
    this->unitPrice = unitPrice;
    this->stockQuantity = stockQuantity;
    this->specs = specs;
    this->imgsPaths = imgsPaths;
}

std::string Product::getProductId() const
{
    return productId;
}

std::string Product::getName() const
{
    return name;
}

std::string Product::getCategory() const
{
    return category;
}

double Product::getUnitPrice() const
{
    return unitPrice;
}

int Product::getStockQuantity() const
{
    return stockQuantity;
}

std::map<std::string, std::string> Product::getSpecifications() const
{
    return specs;
}

void Product::setName(std::string name)
{
    this->name = name;
}

void Product::setCategory(std::string category)
{
    this->category = category;
}

void Product::setUnitPrice(double unitPrice)
{
    this->unitPrice = unitPrice;
}

void Product::setStockQuantity(int stockQuantity)
{
    this->stockQuantity = stockQuantity;
}

void Product::setSpecifications(std::map<std::string, std::string> specs)
{
    this->specs = specs;
}

std::vector<std::string> Product::getImgsPaths() const
{
    return imgsPaths;
}

void Product::setImgsPaths(std::vector<std::string> imgsPaths)
{
    this->imgsPaths = imgsPaths;
}
