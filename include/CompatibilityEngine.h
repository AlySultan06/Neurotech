#pragma once

#include <string>

class CatalogManager;
class CompatibilityRule;
class Product;

class CompatibilityEngine {
private:
    const CatalogManager& catalog;
    CompatibilityRule* ruleHead;
    std::string rulesFile;

public:
    CompatibilityEngine(CatalogManager& catalog);
    bool checkCompatibility(std::string idA, std::string idB, std::string& reason);
    bool loadRules();
    bool saveRules();

private:
    const CompatibilityRule* findRule(std::string categoryA, std::string categoryB);
    std::string getSpecValue(const Product& product, std::string field) const;
};