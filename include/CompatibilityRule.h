#pragma once

#include <string>

class CompatibilityRule {
public:
    std::string categoryA;
    std::string categoryB;
    std::string specField;
    CompatibilityRule* next = nullptr;
};