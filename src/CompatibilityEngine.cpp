#include "CompatibilityEngine.h"
#include "CompatibilityRule.h"
#include "CatalogManager.h"
///////////////////////////
#include <fstream>
#include <sstream>

CompatibilityEngine::CompatibilityEngine(CatalogManager& catalog)
    : catalog(catalog), ruleHead(nullptr), rulesFile("data/compatibility.dat") { // initiallizing the catalog, rulehead, file
        loadRules(); // i will remove this if aly or whoever is working on CliApp will loadRules himself
}

bool CompatibilityEngine::loadRules() {
    std::ifstream inFile(rulesFile); // open rulesFile for reading
    if (!inFile.is_open()) { // if it is not opened
        return false;
    }

    // delete the existing nodes to avoid duplicates if it was called more than one time
    CompatibilityRule* curr = ruleHead;
    while (curr != nullptr) {
        CompatibilityRule* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    ruleHead = nullptr;

    CompatibilityRule* tail = nullptr;
    std::string line;

    while (std::getline(inFile, line)) { // Keep reading one line at a time until there are no more lines left in the file
        if (line.empty()) {
            continue;
        }

        std::stringstream ss(line);
        std::string categoryA, categoryB, specField; // create variables to put the names in

        if (!std::getline(ss, categoryA, '|') ||
            !std::getline(ss, categoryB, '|') ||
            !std::getline(ss, specField, '|')) {
            continue; // Skip lines that have errors
        }

        if (categoryA.empty() || categoryB.empty() || specField.empty()) { // if any field is empty we will skipp it
            continue; // Skip them
        }

        CompatibilityRule* newRule = new CompatibilityRule(); // creating a new node and then assigning each variable to its data field
        newRule->categoryA = categoryA;
        newRule->categoryB = categoryB;
        newRule->specField = specField;
        newRule->next = nullptr;

        if (ruleHead == nullptr) { // if empty
            ruleHead = newRule;
            tail = newRule;
        } else { // not emptyy
            tail->next = newRule;
            tail = newRule;
        }
    }

    inFile.close(); 
    return true; // only in this case we are returning true not false
}

bool CompatibilityEngine::saveRules() {
    std::ofstream outFile(rulesFile); // open rulesFile for writing
    if (!outFile.is_open()) { // if it could not be opened
        return false;
    }

    CompatibilityRule* curr = ruleHead;
    while (curr != nullptr) { // walk every node and write it in the same format loadRules reads
        outFile << curr->categoryA << "|"
                << curr->categoryB << "|"
                << curr->specField << "\n";
        curr = curr->next;
    }

    outFile.close();
    return true;
}