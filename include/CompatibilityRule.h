#pragma once
#include <string>
using namespace std;

// Each rule is one node in a hash table bucket's collision chain.
class CompatibilityRule {
public:
    string categoryA;
    string categoryB;
    string fieldA;
    string operation;
    string fieldB;
    string conditionSide;
    string conditionField;
    string conditionValue;
    CompatibilityRule* next;

    CompatibilityRule(const string& categoryA,
                      const string& categoryB,
                      const string& fieldA,
                      const string& operation,
                      const string& fieldB);

    bool compare(const string& valueA, const string& valueB,
                 string& reason) const;

    static string trim(const string& text);
    static string toUpper(const string& text);
};
