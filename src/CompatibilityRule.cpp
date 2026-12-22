#include "CompatibilityRule.h"
#include <sstream>
using namespace std;

CompatibilityRule::CompatibilityRule(const string& categoryA,
    const string& categoryB, const string& fieldA,
    const string& operation, const string& fieldB)
    : categoryA(categoryA), categoryB(categoryB), fieldA(fieldA),
      operation(operation), fieldB(fieldB), conditionSide(""),
      conditionField(""), conditionValue(""), next(nullptr) {
}

string CompatibilityRule::trim(const string& text) {
    string::size_type first = text.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    string::size_type last = text.find_last_not_of(" \t\r\n");
    return text.substr(first, last - first + 1);
}

string CompatibilityRule::toUpper(const string& text) {
    string result = text;
    for (int i = 0; i < (int)result.length(); i++) {
        if (result[i] >= 'a' && result[i] <= 'z') {
            result[i] = result[i] - 'a' + 'A';
        }
    }
    return result;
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

static bool readCount(const string& item, string& token, int& number) {
    int colon = (int)item.find(':');
    if (colon <= 0 || colon == (int)item.length() - 1) return false;
    token = CompatibilityRule::trim(item.substr(0, colon));
    string digits = CompatibilityRule::trim(item.substr(colon + 1));
    if (token.empty() || digits.empty()) return false;
    number = 0;
    for (int i = 0; i < (int)digits.length(); i++) {
        if (digits[i] < '0' || digits[i] > '9') return false;
        number = number * 10 + (digits[i] - '0');
    }
    return true;
}

static bool validCounts(const string& text) {
    if (text == "NONE") return true;
    if (text.empty() || text[text.length() - 1] == ',') return false;
    istringstream input(text);
    string item;
    while (getline(input, item, ',')) {
        string token;
        int number = 0;
        if (!readCount(CompatibilityRule::trim(item), token, number)) return false;
    }
    return true;
}

static int countOf(const string& list, const string& wanted) {
    if (list == "NONE") return 0;
    istringstream input(list);
    string item;
    while (getline(input, item, ',')) {
        string token;
        int number = 0;
        if (readCount(CompatibilityRule::trim(item), token, number) && token == wanted) {
            return number;
        }
    }
    return 0;
}

bool CompatibilityRule::compare(const string& valueA,
    const string& valueB, string& reason) const {
    string left = toUpper(trim(valueA));
    string right = toUpper(trim(valueB));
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
    } else if (operation == "COUNTS_GTE") {
        if (!validCounts(left) || !validCounts(right)) {
            reason = "Cannot check: counts must look like TOKEN:number, for example CPU8:1.";
            return false;
        }
        passed = true;
        if (right != "NONE") {
            istringstream requiredItems(right);
            string item;
            while (getline(requiredItems, item, ',')) {
                string token;
                int needed = 0;
                readCount(trim(item), token, needed);
                if (countOf(left, token) < needed) {
                    passed = false;
                    break;
                }
            }
        }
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
