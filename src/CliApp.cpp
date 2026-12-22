#include "CliApp.h"
#include "models/Admin.h"
#include "models/Customer.h"

#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>

using std::cout;
using std::string;
using std::vector;

CliApp::CliApp() : isAdmin(false) {}



string CliApp::readLine(const string& prompt) const {
    cout << prompt;
    string s;
    std::getline(std::cin, s);
    if (!std::cin) { std::cin.clear(); }
    return s;
}

int CliApp::readInt(const string& prompt, int minV, int maxV) const {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos = 0;
            int v = std::stoi(s, &pos);
            if (pos == s.size() && v >= minV && v <= maxV) return v;
        } catch (...) {}
        cout << "  Enter a number between " << minV << " and " << maxV << ".\n";
    }
}

double CliApp::readDouble(const string& prompt) const {
    while (true) {
        string s = readLine(prompt);
        try {
            size_t pos = 0;
            double v = std::stod(s, &pos);
            if (pos == s.size() && v >= 0) return v;
        } catch (...) {}
        cout << "  Enter a non-negative number.\n";
    }
}

void CliApp::pause() const { readLine("\nPress Enter to continue..."); }

void CliApp::header(const string& title) const {
    cout << "\n==== " << title << " ====\n";
}



int CliApp::run() {
    string problems;
    if (!backend.loadAll(problems)) {
        cout << "Warning: some data failed to load:\n" << problems << "\n";
    }
    mainMenu();
    backend.saveAll();
    cout << "Goodbye.\n";
    return 0;
}

void CliApp::mainMenu() {
    while (true) {
        header("NEUROTECH - Computer Components Store");
        cout << "1. Login\n2. Register\n0. Exit\n";
        int c = readInt("> ", 0, 2);
        if (c == 0) return;
        if (c == 1) login(); else registerAccount();
        if (!currentUserId.empty()) {
            if (isAdmin) adminMenu(); else customerMenu();
        }
    }
}

void CliApp::login() {
    header("Login");
    string u = readLine("Username: ");
    string p = readLine("Password: ");
    if (const Admin* a = backend.checkout().authenticateAdmin(u, p)) {
        currentUserId = a->getUserId();
        isAdmin = true;
        cout << "Welcome, admin.\n";
    } else if (const Customer* c = backend.checkout().authenticateCustomer(u, p)) {
        currentUserId = ((const User*)c)->getUserId();
        isAdmin = false;
        cout << "Welcome, " << ((const User*)c)->getName() << ".\n";
    } else {
        cout << "Invalid credentials.\n";
        pause();
    }
}

void CliApp::registerAccount() {
    header("Register");
    string n = readLine("Full name: ");
    string u = readLine("Username: ");
    string p = readLine("Password: ");
    string id = backend.checkout().registerCustomer(n, u, p);
    if (id.empty()) cout << "Registration failed (invalid input or username taken).\n";
    else { cout << "Registered. Your customer id: " << id << "\n"; backend.checkout().saveAccounts(); }
    pause();
}

void CliApp::logout() {
    currentUserId.clear();
    isAdmin = false;
    cart.clear();
}



void CliApp::customerMenu() {
    while (!currentUserId.empty()) {
        header("Customer Menu");
        cout << "1. Browse products\n2. View product details\n3. Add to cart\n"
                "4. View cart\n5. Checkout\n6. Receipt / orders\n"
                "7. Check compatibility\n0. Logout\n";
        switch (readInt("> ", 0, 7)) {
            case 1: browseProducts(); break;
            case 2: viewProduct(); break;
            case 3: addToCart(); break;
            case 4: viewCart(); pause(); break;
            case 5: checkout(); break;
            case 6: viewReceipt(); break;
            case 7: checkCompatibility(); break;
            case 0: logout(); break;
        }
    }
}

void CliApp::printProducts(const vector<Product>& products) const {
    cout << std::left << std::setw(8) << "ID" << std::setw(34) << "Name"
         << std::setw(14) << "Category" << std::right << std::setw(10) << "Price"
         << std::setw(8) << "Stock" << "\n";
    cout << string(74, '-') << "\n";
    for (const auto& p : products) {
        cout << std::left << std::setw(8) << p.getProductId()
             << std::setw(34) << p.getName().substr(0, 33)
             << std::setw(14) << p.getCategory().substr(0, 13)
             << std::right << std::setw(10) << std::fixed << std::setprecision(2)
             << p.getUnitPrice() << std::setw(8) << p.getStockQuantity() << "\n";
    }
}

void CliApp::browseProducts() {
    header("Products");
    string cat = readLine("Filter by category (blank = all): ");
    vector<Product> all = backend.catalog().getAllProducts(), shown;
    for (const auto& p : all)
        if (cat.empty() || p.getCategory() == cat) shown.push_back(p);
    if (shown.empty()) cout << "No products found.\n"; else printProducts(shown);
    pause();
}

void CliApp::viewProduct() {
    string id = readLine("Product id: ");
    const Product* p = backend.catalog().findProduct(id);
    if (!p) { cout << "Not found.\n"; pause(); return; }
    header(p->getName());
    cout << "ID: " << p->getProductId() << "\nCategory: " << p->getCategory()
         << "\nPrice: " << std::fixed << std::setprecision(2) << p->getUnitPrice()
         << "\nStock: " << p->getStockQuantity() << "\nSpecs:\n";
    for (const auto& kv : p->getSpecifications())
        cout << "  " << kv.first << ": " << kv.second << "\n";
    pause();
}

void CliApp::addToCart() {
    string id = readLine("Product id: ");
    const Product* p = backend.catalog().findProduct(id);
    if (!p) { cout << "Not found.\n"; pause(); return; }
    int q = readInt("Quantity: ", 1, 10000);
    int already = 0;
    for (const auto& it : cart) if (it.productId == id) already += it.quantity;
    if (already + q > p->getStockQuantity()) {
        cout << "Not enough stock (" << p->getStockQuantity() << " available).\n";
        pause();
        return;
    }
    for (auto& it : cart)
        if (it.productId == id) { it.quantity += q; cout << "Cart updated.\n"; pause(); return; }
    cart.push_back({id, q});
    cout << "Added to cart.\n";
    pause();
}

void CliApp::viewCart() {
    header("Cart");
    if (cart.empty()) { cout << "Cart is empty.\n"; return; }
    double total = 0;
    for (const auto& it : cart) {
        const Product* p = backend.catalog().findProduct(it.productId);
        if (!p) continue;
        double line = p->getUnitPrice() * it.quantity;
        total += line;
        cout << p->getProductId() << "  " << p->getName() << "  x" << it.quantity
             << "  = " << std::fixed << std::setprecision(2) << line << "\n";
    }
    cout << "Total: " << std::fixed << std::setprecision(2) << total << "\n";
}

void CliApp::checkout() {
    viewCart();
    if (cart.empty()) { pause(); return; }
    if (readLine("Confirm purchase? (y/n): ") != "y") return;
    if (backend.checkout().purchaseProduct(currentUserId, cart)) {
        cart.clear();
        backend.saveAll();
        cout << "Purchase complete.\n";
    } else {
        cout << "Purchase failed (check stock).\n";
    }
    pause();
}

void CliApp::viewReceipt() {
    Report r = backend.checkout().getReceipt(currentUserId);
    header(r.title.empty() ? "Receipt" : r.title);
    cout << (r.body.empty() ? "No orders yet." : r.body) << "\n";
    pause();
}

void CliApp::checkCompatibility() {
    header("Compatibility Check");
    string a = readLine("First product id: ");
    string b = readLine("Second product id: ");
    string reason;
    bool ok = backend.compatibility().checkCompatibility(a, b, reason);
    cout << (ok ? "COMPATIBLE" : "NOT COMPATIBLE") << "\n";
    if (!reason.empty()) cout << reason << "\n";
    pause();
}



void CliApp::adminMenu() {
    while (!currentUserId.empty()) {
        header("Admin Menu");
        cout << "1. List products\n2. Add product\n3. Edit product\n"
                "4. Delete product\n5. Adjust stock\n6. Low-stock report\n"
                "7. List customers\n0. Logout\n";
        switch (readInt("> ", 0, 7)) {
            case 1: header("Products"); printProducts(backend.catalog().getAllProducts()); pause(); break;
            case 2: addProduct(); break;
            case 3: editProduct(); break;
            case 4: deleteProduct(); break;
            case 5: restock(); break;
            case 6: lowStock(); break;
            case 7: listCustomers(); break;
            case 0: logout(); break;
        }
    }
}

void CliApp::addProduct() {
    header("Add Product");
    string name = readLine("Name: ");
    string cat = readLine("Category: ");
    double price = readDouble("Price: ");
    int stock = readInt("Stock: ", 0, 1000000);
    std::map<string, string> specs;
    cout << "Specs (key then value; blank key to finish)\n";
    while (true) {
        string k = readLine("  key: ");
        if (k.empty()) break;
        specs[k] = readLine("  value: ");
    }
    Product p("", name, cat, price, stock, specs);
    string id = backend.catalog().addProduct(p);
    if (id.empty()) cout << "Invalid product; not added.\n";
    else { backend.catalog().saveProducts(); cout << "Added with id " << id << "\n"; }
    pause();
}

void CliApp::editProduct() {
    string id = readLine("Product id: ");
    const Product* cur = backend.catalog().findProduct(id);
    if (!cur) { cout << "Not found.\n"; pause(); return; }
    Product p = *cur;
    string s = readLine("Name [" + p.getName() + "] (blank = keep): ");
    if (!s.empty()) p.setName(s);
    s = readLine("Category [" + p.getCategory() + "] (blank = keep): ");
    if (!s.empty()) p.setCategory(s);
    s = readLine("Price [" + std::to_string(p.getUnitPrice()) + "] (blank = keep): ");
    if (!s.empty()) try { p.setUnitPrice(std::stod(s)); } catch (...) { cout << "Bad price, kept.\n"; }
    s = readLine("Stock [" + std::to_string(p.getStockQuantity()) + "] (blank = keep): ");
    if (!s.empty()) try { p.setStockQuantity(std::stoi(s)); } catch (...) { cout << "Bad stock, kept.\n"; }
    if (backend.catalog().updateProduct(id, p)) { backend.catalog().saveProducts(); cout << "Updated.\n"; }
    else cout << "Update rejected.\n";
    pause();
}

void CliApp::deleteProduct() {
    string id = readLine("Product id: ");
    if (readLine("Delete " + id + "? (y/n): ") != "y") return;
    if (backend.catalog().deleteProduct(id)) { backend.catalog().saveProducts(); cout << "Deleted.\n"; }
    else cout << "Not found.\n";
    pause();
}

void CliApp::restock() {
    string id = readLine("Product id: ");
    int d = readInt("Change (+/-): ", -1000000, 1000000);
    if (backend.catalog().updateStock(id, d)) { backend.catalog().saveProducts(); cout << "Stock updated.\n"; }
    else cout << "Failed (unknown id or stock would go negative).\n";
    pause();
}

void CliApp::lowStock() {
    Report r = backend.catalog().lowStockReport();
    header(r.title.empty() ? "Low Stock" : r.title);
    cout << r.body << "\n";
    pause();
}

void CliApp::listCustomers() {
    header("Customers");
    for (const Customer* c : backend.checkout().getAllCustomers()) {
        const User* u = (const User*)c;
        cout << u->getUserId() << "  " << u->getName() << "  (" << u->getUsername() << ")\n";
    }
    pause();
}
