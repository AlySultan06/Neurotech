#pragma once

#include "models/Product.h"

#include <QString>
#include <vector>

namespace ProductFilter {
std::vector<Product> filter(const std::vector<Product>& products, const QString& text, const QString& category);
void sortById(std::vector<Product>& products);
}
