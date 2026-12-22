#include "CompatibilityEngine.h"
#include "CatalogManager.h"
#include "models/Product.h"
#include <fstream>
#include <sstream>
#include <iostream>
#include <map>
using namespace std;

// A RAM module count must be a positive whole number, not a fraction.
static bool positiveWholeNumber(const string& text) {
    if (text.empty() || text.find_first_not_of("0123456789") != string::npos)
        return false;
    stringstream input(text);
    int number = 0;
    input >> number;
    return !input.fail() && number > 0;
}

CompatibilityEngine::CompatibilityEngine(const CatalogManager& source, string file)
    : catalog(source), rulesFile(file), rulesLoaded(false) {
    for (int i = 0; i < TABLE_SIZE; i++) table[i] = nullptr;
    loadRules();
}

CompatibilityEngine::~CompatibilityEngine() {
    clearTable(table);
}

// Sort the two category names so reversing the products uses the same bucket.
int CompatibilityEngine::hashPair(const string& categoryA, const string& categoryB) const {
    string a = CompatibilityRule::toUpper(categoryA);
    string b = CompatibilityRule::toUpper(categoryB);
    string key;
    if (a < b) key = a + "|" + b;
    else key = b + "|" + a;

    int index = 0;
    for (unsigned int i = 0; i < key.length(); i++) {
        index = (index * 37 + static_cast<unsigned char>(key[i])) % TABLE_SIZE;
    }
    return index;
}

void CompatibilityEngine::insertRule(CompatibilityRule* heads[], CompatibilityRule* rule) {
    int index = hashPair(rule->categoryA, rule->categoryB);
    rule->next = heads[index]; // The old head becomes the second node.
    heads[index] = rule;       // Insert the new rule at the beginning.
}

void CompatibilityEngine::clearTable(CompatibilityRule* heads[]) {
    for (int i = 0; i < TABLE_SIZE; i++) {
        while (heads[i] != nullptr) {
            CompatibilityRule* old = heads[i];
            heads[i] = old->next;
            delete old;
        }
    }
}

// File format: categoryA|categoryB|fieldA|operation|fieldB
bool CompatibilityEngine::readRule(const string& line, CompatibilityRule*& rule) {
    stringstream input(line);
    string fields[5];
    for (int i = 0; i < 5; i++) {
        if (!getline(input, fields[i], '|')) {
            //momken error message hena
            return false;
        }
        fields[i] = CompatibilityRule::trim(fields[i]);
        if (fields[i].empty()) {
            //momken error message hena = "A rule field is empty.";
            return false;
        }
    }
    string condition;
    string conditionValue;
    bool hasCondition = false;
    if (getline(input, condition, '|')) {
        if (!getline(input, conditionValue, '|')) {
            return false;
        }
        condition = CompatibilityRule::trim(condition);
        conditionValue = CompatibilityRule::trim(conditionValue);
        if (condition.length() < 3 || conditionValue.empty() ||
            (condition[0] != 'A' && condition[0] != 'B') || condition[1] != ':') {
            return false;
        }
        hasCondition = true;
    }
    string extra;
    if (getline(input, extra, '|') || line[line.length() - 1] == '|') {
        //momken error message hena = "A rule has extra fields.";
        return false;
    }
    if (CompatibilityRule::toUpper(fields[0]) == CompatibilityRule::toUpper(fields[1])) {
        //momken error message hena = "A rule must compare two different categories.";
        return false;
    }
    string op = CompatibilityRule::toUpper(fields[3]);
    if (op != "EQ" && op != "GTE" && op != "CONTAINS" &&
        op != "CONTAINS_ALL" && op != "INTERSECTS" && op != "COUNTS_GTE") {
        //momken error message hena = "Unknown comparison: " + op;
        return false;
    }
    rule = new CompatibilityRule(fields[0], fields[1], fields[2], op, fields[4]);
    if (hasCondition) {
        rule->conditionSide = condition.substr(0, 1);
        rule->conditionField = condition.substr(2);
        rule->conditionValue = conditionValue;
    }
    return true;
}

bool CompatibilityEngine::loadRules() {
    ifstream input(rulesFile);
    if (!input) {
        //momken error message] hena = "Cannot open " + rulesFile;
        return false;
    }

    // Build a temporary table. A bad input file leaves existing rules unchanged.
    CompatibilityRule* newTable[TABLE_SIZE];
    for (int i = 0; i < TABLE_SIZE; i++) newTable[i] = nullptr;
    string line;
    int lineNumber = 0;
    int count = 0;

    while (getline(input, line)) {
        lineNumber++;
        line = CompatibilityRule::trim(line);
        if (line.empty() || line[0] == '#') continue;

        CompatibilityRule* rule = nullptr;
        if (!readRule(line, rule)) {
            //momken error message] hena 
            clearTable(newTable);
            return false;
        }

        // The same pair may have several checks, but reject an identical rule.
        int index = hashPair(rule->categoryA, rule->categoryB);
        CompatibilityRule* current = newTable[index];
        while (current != nullptr) {
            if (CompatibilityRule::toUpper(current->categoryA) == CompatibilityRule::toUpper(rule->categoryA) &&
                CompatibilityRule::toUpper(current->categoryB) == CompatibilityRule::toUpper(rule->categoryB) &&
                current->fieldA == rule->fieldA && current->fieldB == rule->fieldB &&
                current->operation == rule->operation &&
                current->conditionSide == rule->conditionSide &&
                current->conditionField == rule->conditionField &&
                CompatibilityRule::toUpper(current->conditionValue) == CompatibilityRule::toUpper(rule->conditionValue)) {
                //momken error message] hena = "Duplicate rule at line " + to_string(lineNumber);
                delete rule;
                clearTable(newTable);
                return false;
            }
            current = current->next;
        }
        insertRule(newTable, rule);
        count++;
    }

    if (input.bad() || count == 0) {
        //momken error message] hena = "The rules file could not be read or contains no rules.";
        clearTable(newTable);
        return false;
    }

    clearTable(table);
    for (int i = 0; i < TABLE_SIZE; i++) table[i] = newTable[i];
    rulesLoaded = true;
    //momken error message] hena.clear();
    return true;
}

bool CompatibilityEngine::saveRules() {
    if (!rulesLoaded) {
        //momken error message] hena = "No rules are loaded.";
        return false;
    }
    ofstream output(rulesFile);
    if (!output) {
        //momken error message] hena = "Cannot write " + rulesFile;
        return false;
    }
    for (int i = 0; i < TABLE_SIZE; i++) {
        CompatibilityRule* current = table[i];
        while (current != nullptr) {
            output << current->categoryA << '|' << current->categoryB << '|'
                   << current->fieldA << '|' << current->operation << '|'
                   << current->fieldB;
            if (current->conditionSide != "") {
                output << '|' << current->conditionSide << ':' << current->conditionField
                       << '|' << current->conditionValue;
            }
            output << '\n';
            current = current->next;
        }
    }
    output.close();
    if (!output) {
        //momken error message] hena = "An error occurred while saving the rules.";
        return false;
    }
    //momken error message] hena.clear();
    return true;
}

string CompatibilityEngine::getSpecValue(const Product& product,
                                              const string& field) const {
    // Product already uses a map. The compatibility hash table itself is manual.
    map<string, string> specs = product.getSpecifications();
    if (specs.count(field) == 0) return "";
    return CompatibilityRule::trim(specs[field]);
}

bool CompatibilityEngine::checkCompatibility(string idA, string idB,
                                              string& reason) const {
    if (!rulesLoaded) {
        reason = "Cannot check: no valid compatibility rules are loaded.";
        return false;
    }
    const Product* productA = catalog.findProduct(idA);
    const Product* productB = catalog.findProduct(idB);
    if (productA == nullptr || productB == nullptr) {
        reason = "Cannot check: product ID was not found.";
        return false;
    }

    string categoryA = CompatibilityRule::toUpper(productA->getCategory());
    string categoryB = CompatibilityRule::toUpper(productB->getCategory());
    int index = hashPair(categoryA, categoryB);
    CompatibilityRule* current = table[index];
    bool found = false;
    int checked = 0;

    while (current != nullptr) {
        string ruleA = CompatibilityRule::toUpper(current->categoryA);
        string ruleB = CompatibilityRule::toUpper(current->categoryB);
        bool direct = ruleA == categoryA && ruleB == categoryB;
        bool reverse = ruleA == categoryB && ruleB == categoryA;
        if (direct || reverse) {
            found = true;
            // Keep rule operands in their declared order, even for reversed IDs.
            const Product* left = direct ? productA : productB;
            const Product* right = direct ? productB : productA;

            if (current->conditionSide != "") {
                const Product* conditionProduct = right;
                if (current->conditionSide == "A") conditionProduct = left;
                string actual = getSpecValue(*conditionProduct, current->conditionField);
                if (CompatibilityRule::toUpper(actual) != CompatibilityRule::toUpper(current->conditionValue)) {
                    current = current->next;
                    continue;
                }
            }
            string valueA = getSpecValue(*left, current->fieldA);
            string valueB = getSpecValue(*right, current->fieldB);
            if ((current->fieldA == "memorySlots" && !positiveWholeNumber(valueA)) ||
                (current->fieldB == "moduleCount" && !positiveWholeNumber(valueB))) {
                reason = "Cannot check: RAM slot and module counts must be positive whole numbers.";
                return false;
            }
            string detail;
            if (!current->compare(valueA, valueB, detail)) {
                reason = detail + " [" + current->categoryA + "." + current->fieldA +
                         " = '" + valueA + "', " + current->categoryB + "." +
                         current->fieldB + " = '" + valueB + "']";
                return false;
            }
            checked++;
        }
        current = current->next;
    }

    if (!found) {
        reason = "Cannot check: no rule exists for these two categories.";
        return false;
    }
    if (checked == 0) {
        reason = "Compatible: none of the rules for these two categories apply to these products.";
        return true;
    }
    reason = "Compatible for the " + to_string(checked) +
             " basic checks in the rules file.";
    return true;
}

bool CompatibilityEngine::hasLoadedRules() const {
    return rulesLoaded;
}



void CompatibilityEngine::printTable() const {
    for (int i = 0; i < TABLE_SIZE; i++) {
        CompatibilityRule* current = table[i];
        if (current == nullptr) continue;
        cout << "Bucket " << i << ":\n";
        while (current != nullptr) {
            cout << "  " << current->categoryA << " / " << current->categoryB
                      << ": " << current->fieldA << ' ' << current->operation
                      << ' ' << current->fieldB;
            if (current->conditionSide != "") {
                cout << " (only when " << current->conditionSide << "." << current->conditionField
                     << " = " << current->conditionValue << ")";
            }
            cout << '\n';
            current = current->next;
        }
    }
}
