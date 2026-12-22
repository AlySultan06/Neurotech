# Neurotech
A computer components store management system made for the data structures group project
A C++ console application for managing a computer components store. This Group 12 university project is centered on recording component specifications and checking whether selected components are compatible. The design also covers product and stock management, customer checkout, order history, returns, and persistence between runs.

## Build and run (Windows / PowerShell)

Run these steps in PowerShell. Before configuring, make sure the current directory is the project root, where `CMakeLists.txt` is located.

1. Check whether CMake is available:

   ```powershell
   cmake --version
   ```

   If CMake is not installed, install it with:

   ```powershell
   winget install --id Kitware.CMake -e
   ```

   If `cmake` is not recognized but `C:\Program Files\CMake\bin\cmake.exe` exists, CMake is installed but its directory is not on `PATH`; continue to step 2.

2. Add CMake to your user `PATH` (run once):

   ```powershell
   $cmakeBin = 'C:\Program Files\CMake\bin'
   $userPath = [Environment]::GetEnvironmentVariable('Path', 'User')
   $entries = @($userPath -split ';' | Where-Object { $_ })

   if ($entries -notcontains $cmakeBin) {
       [Environment]::SetEnvironmentVariable('Path', (@($entries) + $cmakeBin) -join ';', 'User')
   }
   ```

   Close and reopen PowerShell (and VS Code, if applicable), then verify with `cmake --version`.

3. Configure, build, and run the program:

   ```powershell
   cmake -S . -B build -G 'MinGW Makefiles' -DCMAKE_CXX_COMPILER='C:\msys64\ucrt64\bin\g++.exe'
   cmake --build build
   .\build\neurotech.exe
   ```

   The configure command creates the `build` directory. You can usually skip it for later code changes unless `CMakeLists.txt` changes.

   **Warning:** The current program calls `saveProducts()`, which overwrites `data\products.dat` when run. Back up that file first if you need to preserve its contents.

## Features

The planned application supports:

- **Admin catalog management:** Add and delete products, adjust prices and stock, search the catalog, and review low-stock items.
- **Customer accounts and checkout:** Register and sign in, check stock before purchase, reject quantities that exceed available inventory, and view itemized receipts.
- **Compatibility checking:** Store key specifications for components and validate combinations using explicit rules, such as CPU socket, RAM generation, case form factor, or power-supply wattage.
- **Order history and returns:** Track orders by customer, count customer orders, process eligible item returns, and restore returned quantities to inventory.
- **File persistence:** Load application data at startup and save changes so they are retained after the application closes.

Compatibility checks should explain their results and be demonstrated with valid as well as boundary or invalid test cases.

## System Architecture

The design keeps domain types in individual headers under `include/models/`, with their source files under `src/models/`. Feature modules have their own headers in `include/` and implementations in `src/`, keeping model definitions and application services organized separately.

### Planned classes

| Class | Responsibility |
|---|---|
| `User` | Shared base type for application users. |
| `Admin` | Admin identity and role-specific data. |
| `Customer` | Customer identity and order-related data. |
| `Product` | Product details, price, inventory, and component specifications. |
| `Order` | Purchased items, customer association, and order state. |
| `OrderItem` | A product and quantity contained in an order. |
| `CompatibilityRule` | A rule used to validate component compatibility. |
| `Report` | Report data, including low-stock results. |
| `CatalogManager` | Product lookup, catalog CRUD, stock and price changes, and low-stock reporting. |
| `CompatibilityEngine` | Component specifications and compatibility validation. |
| `CustomerCheckout` | Registration, authentication, stock validation, checkout, and receipts. |
| `OrderPersistence` | Order history, returns, and data serialization/deserialization. |
| `CliApp` | Console menus, module coordination, and the demonstration workflow. |

`main.cpp` provides the entry point and application lifecycle.

### Class diagram

```mermaid
classDiagram
    direction LR

    class User {
        #userId: string
        #name: string
        #username: string
        #password: string
        +User(userId: string, name: string, username: string, password: string)
        +getUserId() string const
        +getName() string const
        +getUsername() string const
        +getRole() string const
        +authenticate(password: string) bool
        +getPassword() string const
    }

    class Admin {
        +next: Admin* = nullptr
        +Admin(userId: string, name: string, username: string, password: string)
        +getRole() string const
    }

    class Customer {
        -orderIds: vector~string~
        +next: Customer* = nullptr
        +Customer(userId: string, name: string, username: string, password: string)
        +getRole() string const
        +getOrderHistory() vector~string~ const
        +addOrder(orderId: string) void
        +removeOrder(orderId: string) bool
        +getOrderCount() int const
    }

    class Product {
        -productId: string
        -name: string
        -category: string
        -unitPrice: double
        -stockQuantity: int
        -specs: map~string,string~
        +next: Product* = nullptr
        +Product(productId: string, name: string, category: string, unitPrice: double, stockQuantity: int, specs: map~string,string~)
        +getProductId() string const
        +getName() string const
        +getCategory() string const
        +getUnitPrice() double const
        +getStockQuantity() int const
        +getSpecifications() map~string,string~ const
        +setName(name: string) void
        +setCategory(category: string) void
        +setUnitPrice(unitPrice: double) void
        +setStockQuantity(stockQuantity: int) void
        +setSpecifications(specs: map~string,string~) void
    }

    class Order {
        -orderId: string
        -customerId: string
        -orderItems: vector~OrderItem~
        -status: string
        +next: Order* = nullptr
        +Order(orderId: string, customerId: string)
        +getOrderId() string const
        +getCustomerId() string const
        +getStatus() string const
        +getOrderItems() const vector~OrderItem~& const
        +addItem(item: const OrderItem&) bool
        +returnItem(productId: string, qty: int) bool
        +calculateTotal() double
    }

    class OrderItem {
        -productId: string
        -productNameAtPurchase: string
        -unitPriceAtPurchase: double
        -quantity: int
        -returnedQuantity: int = 0
        +OrderItem(productId: string, productNameAtPurchase: string, unitPriceAtPurchase: double, quantity: int)
        +getProductId() string const
        +getProductNameAtPurchase() string const
        +getUnitPriceAtPurchase() double const
        +getQuantity() int const
        +getReturnedQuantity() int const
        +getRemainingQuantity() int const
        +calculateSubtotal() double
        +returnQuantity(qty: int) bool
    }

    class CompatibilityRule {
        +categoryA: string
        +categoryB: string
        +fieldA: string
        +operation: string
        +fieldB: string
        +next: CompatibilityRule*
        +CompatibilityRule(categoryA: const string&, categoryB: const string&, fieldA: const string&, operation: const string&, fieldB: const string&)
        +compare(valueA: const string&, valueB: const string&, reason: string&) bool const
        +trim(text: const string&) string$
    }

    class Report {
        +title: string
        +body: string
    }

    class CatalogManager {
        -productHead: Product*
        -nextProductId: int
        -productsFile: string
        +CatalogManager()
        +~CatalogManager()
        +addProduct(details: const Product&) string
        +findProduct(id: string) Product*
        +findProduct(id: string) const Product* const
        +updateProduct(id: string, details: const Product&) bool
        +deleteProduct(id: string) bool
        +updateStock(id: string, change: int) bool  %% signed delta
        +lowStockReport(threshold: int = 5) Report
        +loadProducts() bool
        +saveProducts() bool
        -validateProduct(details: const Product&) bool
        -clearProducts() void
    }

    class CompatibilityEngine {
        -TABLE_SIZE: int = 31$
        -table: CompatibilityRule*[31]
        -catalog: const CatalogManager&
        -rulesFile: string
        -rulesLoaded: bool
        +CompatibilityEngine(catalog: const CatalogManager&, file: string = "data/compatibility.dat")
        +~CompatibilityEngine()
        +checkCompatibility(idA: string, idB: string, reason: string&) bool const
        +loadRules() bool
        +saveRules() bool
        +hasLoadedRules() bool const
        +printTable() void const
        -hashPair(categoryA: const string&, categoryB: const string&) int const
        -clearTable(heads: CompatibilityRule*[]) void
        -insertRule(heads: CompatibilityRule*[], rule: CompatibilityRule*) void
        -readRule(line: const string&, rule: CompatibilityRule*&) bool
        -getSpecValue(product: const Product&, field: string) string const
    }

    class CustomerCheckout {
        -customerHead: Customer*
        -adminHead: Admin*
        -nextCustomerId: int
        -catalog: CatalogManager&
        -orders: OrderPersistence&
        -accountsFile: string
        +CustomerCheckout(catalog: CatalogManager&, orders: OrderPersistence&)
        +~CustomerCheckout()
        +registerCustomer(name: string, username: string, password: string) string
        +authenticateCustomer(username: string, password: string) const Customer*
        +authenticateAdmin(username: string, password: string) const Admin*
        +findCustomer(id: string) const Customer*
        +purchaseProduct(customerId: string, productId: string, qty: int) bool
        +returnProduct(customerId: string, orderId: string, productId: string, qty: int) bool
        +getReceipt(customerId: string) Report
        +loadAccounts() bool
        +saveAccounts() bool
        -findCustomerNode(id: const string&) Customer*
        -clearAccounts() void
        -addDefaultAdmin() void
    }

    class OrderPersistence {
        -orderHead: Order*
        -nextOrderId: int
        -catalog: CatalogManager&
        -ordersFile: string
        +OrderPersistence(catalog: CatalogManager&)
        +~OrderPersistence()
        +recordOrder(customerId: string, items: const vector~OrderItem~&) string
        +findOrder(orderId: string) Order*
        +returnProduct(customerId: string, orderId: string, productId: string, qty: int) bool
        +getReceipt(customerId: string) Report const
        +countOrders(customerId: string) int
        +getOrderIds(customerId: string) vector~string~ const
        +hasReturnableOrders(productId: string) bool
        +loadOrders() bool
        +saveOrders() bool
    }

    class CliApp {
        -catalog: CatalogManager
        -compatibility: CompatibilityEngine
        -orders: OrderPersistence
        -checkout: CustomerCheckout
        +CliApp()
        +run() int
        -loadData() bool
        -saveData() bool
        -mainMenu() void
        -customerMenu(customerId: string) void
        -adminMenu() void
        -handleCompatibility() void
        -handleDeleteProduct() void
    }

    User <|-- Admin
    User <|-- Customer
    CliApp *-- CatalogManager : catalog
    CliApp *-- CompatibilityEngine : compatibility
    CliApp *-- CustomerCheckout : checkout
    CliApp *-- OrderPersistence : orders
    CompatibilityEngine --> CatalogManager : catalog
    CompatibilityEngine --> CompatibilityRule : table buckets
    CompatibilityEngine ..> Product : reads specifications
    CatalogManager --> Product : productHead
    CatalogManager ..> Report : creates
    CustomerCheckout --> Customer : customerHead
    CustomerCheckout --> Admin : adminHead
    CustomerCheckout --> CatalogManager : catalog
    CustomerCheckout --> OrderPersistence : orders
    CustomerCheckout ..> Report : returns
    OrderPersistence --> Order : orderHead
    OrderPersistence --> CatalogManager : catalog
    OrderPersistence ..> OrderItem : records items
    OrderPersistence ..> Report : creates
    Order *-- OrderItem : order lines
```

### Directory structure

```text
store_management_system/
├── CMakeLists.txt
├── README.md
├── data/
│   ├── products.dat
│   ├── customers.dat
│   ├── orders.dat
│   └── compatibility.dat
├── include/
│   ├── CatalogManager.h
│   ├── CliApp.h
│   ├── CompatibilityEngine.h
│   ├── CompatibilityRule.h
│   ├── CustomerCheckout.h
│   ├── OrderPersistence.h
│   ├── Report.h
│   └── models/
│       ├── Admin.h
│       ├── Customer.h
│       ├── Order.h
│       ├── OrderItem.h
│       ├── Product.h
│       └── User.h
└── src/
    ├── main.cpp
    ├── CatalogManager.cpp
    ├── CliApp.cpp
    ├── CompatibilityEngine.cpp
    ├── CompatibilityRule.cpp
    ├── CustomerCheckout.cpp
    ├── OrderPersistence.cpp
    └── models/
        ├── Admin.cpp
        ├── Customer.cpp
        ├── Order.cpp
        ├── OrderItem.cpp
        ├── Product.cpp
        └── User.cpp
```

## Data Persistence

The design is limited to **four persistent data files**:

| File | Intended contents |
|---|---|
| `data/products.dat` | Product records, prices, stock quantities, and component specifications. |
| `data/customers.dat` | Fictional customer and admin accounts (`ROLE,id,name,username,password`). A default admin (`admin` / `admin123`) is created if none exists. |
| `data/orders.dat` | Order items, customer links, and order/return state. |
| `data/compatibility.dat` | Compatibility rules or component compatibility data. |

The file format and record delimiters should be defined by the implementation. Keep the application’s working directory at the project root when running it so relative paths to `data/` resolve consistently. Do not use real customer information in sample or test data.


## Demonstration Workflow

Use the console menus to demonstrate the required assignment scenarios:

1. Start the application and load the saved catalog, customers, orders, and compatibility data.
2. Register a customer, then sign in with a test account.
3. Display the available products and their key specifications.
4. Purchase a valid quantity and show the receipt linked to the resulting order.
5. Attempt to purchase more units than are in stock and show that checkout is rejected with a clear validation message.
6. Return an eligible item from a previous order and show the updated order state and restored stock.
7. Sign in as an admin; add a product, adjust a product's price or stock, and delete a product.
8. Run the low-stock report and display a customer's order count.
9. Demonstrate component-specification and compatibility checks with valid and boundary/invalid cases, then close and restart the program to verify persistence.

Prepare at least five test orders across at least two test customers, including successful purchases, an attempted purchase exceeding available stock, and a valid return. The failed over-stock attempt should be shown as rejected rather than recorded as a successful order.

