#include <iostream>
#include <string>
#include "CustomerCheckout.h"
#include "CatalogManager.h"
#include "models/Customer.h"
#include "models/Admin.h"

using namespace std;

int main() {
    CatalogManager catalog;
    CustomerCheckout checkout(catalog);

    // 1. اختبار registerCustomer (أول مرة - مفروض ينجح وياخد ID = "1")
    cout << "=== Test 1: registerCustomer (New User) ===\n";
    cout << checkout.registerCustomer("Mohamed", "mohamed", "pass123") << "\n";

    // 2. اختبار registerCustomer (نفس الـ username - مفروض يرفضه)
    cout << "\n=== Test 2: registerCustomer (Duplicate Username) ===\n";
    cout << checkout.registerCustomer("Ahmed", "mohamed", "0000") << "\n";

    // 3. اختبار authenticateCustomer (بيانات صح - مفروض يرجع PASS)
    cout << "\n=== Test 3: authenticateCustomer (Correct) ===\n";
    const Customer* cust = checkout.authenticateCustomer("mohamed", "pass123");
    if (cust != nullptr) {
        cout << "PASS: Logged in as " << cust->getUsername() << "\n";
    } else {
        cout << "FAIL: Login failed\n";
    }

    // 4. اختبار authenticateCustomer (باسورد غلط - مفروض يرجع FAIL)
    cout << "\n=== Test 4: authenticateCustomer (Wrong Password) ===\n";
    const Customer* wrongCust = checkout.authenticateCustomer("mohamed", "wrong");
    if (wrongCust != nullptr) {
        cout << "PASS: Logged in as " << wrongCust->getUsername() << "\n";
    } else {
        cout << "FAIL: Wrong password rejected (Expected)\n";
    }

    // 5. اختبار findCustomer (بـ ID = "1" اللي لسه مسجلينه)
    cout << "\n=== Test 5: findCustomer (Existing ID) ===\n";
    const Customer* found = checkout.findCustomer("1");
    if (found != nullptr) {
        cout << "PASS: Customer found -> ID: " << found->getUserId()
             << ", Username: " << found->getUsername() << "\n";
    } else {
        cout << "FAIL: Customer not found\n";
    }

    // 6. اختبار authenticateAdmin (طبيعي يرجع FAIL لأن مفيش Admin اتضاف في adminHead)
    cout << "\n=== Test 6: authenticateAdmin ===\n";
    const Admin* admin = checkout.authenticateAdmin("admin", "1234");
    if (admin != nullptr) {
        cout << "PASS: Admin logged in -> " << admin->getUsername() << "\n";
    } else {
        cout << "FAIL: Admin not found (Expected if adminHead is nullptr)\n";
    }
    

    return 0;
}