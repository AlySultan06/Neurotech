#include "CompatibilityRule.h"
#include <sstream>
using namespace std;

CompatibilityRule::CompatibilityRule(const string& categoryA,
    const string& categoryB, const string& fieldA,
    const string& operation, const string& fieldB)
    : categoryA(categoryA), categoryB(categoryB), fieldA(fieldA),
      operation(operation), fieldB(fieldB), next(nullptr) {
}

string CompatibilityRule::trim(const string& text) {
    string::size_type first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    string::size_type last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

// Accept ordinary non-negative numbers, such as 32, 750 or 2.5.
static bool readNumber(const string& text, double& number) {
    bool hasDigit = false;
    int dots = 0;
    for (string::size_type i = 0; i < text.length(); i++) {
        if (text[i] >= '0' && text[i] <= '9') hasDigit = true;
        else if (text[i] == '.') dots++;
        else return false;
    }
    if (!hasDigit || dots > 1) return false;
    istringstream input(text);
    input >> number;
    return !input.fail() && input.eof() && number >= 0;
}

// NONE means a known empty list. An empty field means missing information.
static bool validList(const string& text) {
    if (text == "NONE") return true;
    if (text.empty() || text[text.length() - 1] == ',') return false;
    istringstream input(text);
    string item;
    while (getline(input, item, ',')) {
        item = CompatibilityRule::trim(item);
        if (item.empty() || item == "NONE" ||
            item.find('|') != string::npos) return false;
    }
    return true;
}

// Compare whole items, so AM4 does not accidentally match AM45.
static bool contains(const string& list, const string& wanted) {
    if (list == "NONE" || wanted == "NONE") return false;
    istringstream input(list);
    string item;
    while (getline(input, item, ',')) {
        if (CompatibilityRule::trim(item) == wanted) return true;
    }
    return false;
}

bool CompatibilityRule::compare(const string& valueA,
    const string& valueB, string& reason) const {
    string left = trim(valueA);
    string right = trim(valueB);
    if (left.empty() || right.empty()) {
        reason = "Cannot check: missing value for " +
                 (left.empty() ? fieldA : fieldB) + ".";
        return false;
    }

    bool passed = false;
    if (operation == "EQ") {
        passed = (left == right);
    } else if (operation == "GTE") {
        double available = 0;
        double required = 0;
        if (!readNumber(left, available) || !readNumber(right, required)) {
            reason = "Cannot check: " + fieldA + " and " + fieldB +
                     " must be non-negative numbers without units.";
            return false;
        }
        passed = (available >= required);
    } else if (operation == "CONTAINS" ||
               operation == "CONTAINS_ALL" || operation == "INTERSECTS") {
        if (!validList(left) || !validList(right)) {
            reason = "Cannot check: malformed comma-separated list.";
            return false;
        }

        if (operation == "CONTAINS") {
            if (right == "NONE" || right.find(',') != string::npos) {
                reason = "Cannot check: CONTAINS needs one required item.";
                return false;
            }
            passed = contains(left, right);
        } else if (operation == "CONTAINS_ALL") {
            passed = true;
            if (right != "NONE") {
                istringstream requiredItems(right);
                string item;
                while (getline(requiredItems, item, ',')) {
                    if (!contains(left, trim(item))) {
                        passed = false;
                        break;
                    }
                }
            }
        } else {
            istringstream requiredItems(right);
            string item;
            while (getline(requiredItems, item, ',')) {
                if (contains(left, trim(item))) {
                    passed = true;
                    break;
                }
            }
        }
    } else {
        reason = "Cannot check: unknown operation " + operation + ".";
        return false;
    }

    if (passed) {
        reason = "Basic check passed: " + fieldA + " " + operation + " " + fieldB + ".";
    } else {
        reason = "Incompatible: " + fieldA + " (" + left + ") " + operation +
                 " " + fieldB + " (" + right + ") failed.";
    }
    return passed;
}
