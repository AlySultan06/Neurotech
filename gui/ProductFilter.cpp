#include "ProductFilter.h"

#include <algorithm>

std::vector<Product> ProductFilter::filter(const std::vector<Product>& products, const QString& text,
                                           const QString& category) {
    std::vector<Product> result;
    const QString needle = text.trimmed();
    for (const Product& product : products) {
        if (!category.isEmpty() && QString::fromStdString(product.getCategory()) != category) {
            continue;
        }
        if (!needle.isEmpty() &&
            !QString::fromStdString(product.getName()).contains(needle, Qt::CaseInsensitive) &&
            !QString::fromStdString(product.getProductId()).contains(needle, Qt::CaseInsensitive)) {
            continue;
        }
        result.push_back(product);
    }
    return result;
}

void ProductFilter::sortById(std::vector<Product>& products) {
    std::sort(products.begin(), products.end(), [](const Product& a, const Product& b) {
        bool okA = false;
        bool okB = false;
        const int na = QString::fromStdString(a.getProductId()).toInt(&okA);
        const int nb = QString::fromStdString(b.getProductId()).toInt(&okB);
        if (okA && okB) {
            return na < nb;
        }
        return a.getProductId() < b.getProductId();
    });
}
