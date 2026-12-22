# Neurotech
A computer components store management system made for the data structures group project.

Neurotech is a C++ desktop application, built with Qt Widgets, for running a computer components store. This Group 12 university project centres on recording component specifications and checking whether selected components are compatible. It also covers product and stock management, customer checkout with a shopping cart, order history, returns, and saving data between runs. The interface has a red-and-white, 1990s-style look.

## Build and run (Windows / PowerShell)

Run these steps in PowerShell from the project root, where `CMakeLists.txt` is located. The project uses the MSYS2 UCRT64 toolchain (`C:\msys64\ucrt64`).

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

3. Install Qt 6 into MSYS2 (run once):

   ```powershell
   C:\msys64\usr\bin\bash.exe -lc "pacman -S --needed --noconfirm mingw-w64-ucrt-x86_64-qt6-base mingw-w64-ucrt-x86_64-qt6-svg mingw-w64-ucrt-x86_64-qt6-imageformats"
   ```

4. Configure, build, and run:

   ```powershell
   $env:PATH = 'C:\msys64\ucrt64\bin;' + $env:PATH   # compiler + Qt DLLs
   cmake -S . -B build -G 'MinGW Makefiles' -DCMAKE_CXX_COMPILER='C:\msys64\ucrt64\bin\g++.exe' -DCMAKE_PREFIX_PATH='C:\msys64\ucrt64'
   cmake --build build
   .\build\neurotech.exe
   ```

   The configure command creates the `build` directory. You only need to repeat it if `CMakeLists.txt` changes.

   The program needs the Qt DLLs from `C:\msys64\ucrt64\bin`, so keep that folder on `PATH`. If you would rather double-click the `.exe`, copy the DLLs next to it with `C:\msys64\ucrt64\bin\windeployqt6.exe build\neurotech.exe`.

**Finding the data folder:** the program looks for a folder containing `data\products.dat`: first the executable's folder, then up to four parent folders. That makes `build\neurotech.exe` find the project's `data\` from any working directory. It then switches its working directory to that folder, because the backend opens `data\...` paths. To use another location, set `NEUROTECH_HOME` to the folder that contains `data\`. Changes are saved after each action and again when the window closes.

**Demo accounts:** customer `mohamed` / `1234`, customer `ahmed` / `5678`, customer `sara` / `sara2024`, admin `admin` / `admin123`.

## Features

- **Admin catalog management:** Add, edit and delete products (with images and specifications), adjust stock, search the catalog, and run the stock report.
- **Customer accounts and checkout:** Register and sign in, add one or more products to a cart, and check out the whole cart as one order. A cart that asks for more than the available stock is rejected with a clear message. Itemised receipts are available.
- **Compatibility checking:** Store key specifications for components and validate pairs using explicit rules, such as CPU socket, RAM generation, case form factor, or power-supply wattage. Each result explains its reason.
- **Order history and returns:** Track orders by customer, count customer orders, return eligible items, and restore returned quantities to inventory.
- **File persistence:** Load data at startup and save changes so they are kept after the application closes.

## Screens

The GUI has **9 screens**: 8 pages in the main window plus 1 pop-up dialog.

| # | Screen | Who | Purpose |
|---|---|---|---|
| 1 | Login | Everyone | Sign in as a customer or an admin; link to registration. |
| 2 | Register | Guest | Create a customer account. |
| 3 | Shop | Customer | Product grid with pictures, search, category filter, scrolling banner, and the shopping cart with checkout. |
| 4 | Product Detail | Customer | Image gallery, specifications, quantity, add to cart, shortcut to the compatibility checker. |
| 5 | My Orders | Customer | Order list, order items, return of selected items, and the printed receipt. |
| 6 | Compatibility Checker | Both | Pick two products and see PASS / FAIL with the engine's explanation. |
| 7 | Admin Catalog | Admin | Product table; add, edit, delete, and change stock. Products that still have returnable orders cannot be deleted. |
| 8 | Admin Reports | Admin | Stock report (`lowStockReport`) and the number of orders per customer. |
| 9 | Product Editor (pop-up) | Admin | Edit name, category, price, stock, specifications and images. |

Navigation buttons along the top change with the signed-in role. **Back** (or Esc) returns to the previous screen, and **Log out** returns to the login screen.

## System Architecture

The backend keeps domain types in individual headers under `include/models/`, with their source files under `src/models/`. Feature modules have their own headers in `include/` and implementations in `src/`. CMake builds the backend as the plain C++ library `neurotech_core`, which the GUI and the tests both link against.

### Backend classes

| Class | Responsibility |
|---|---|
| `User` | Shared base type for application users. |
| `Admin` | Admin identity and role-specific data. |
| `Customer` | Customer identity and order-related data. |
| `Product` | Product details, price, inventory, component specifications, and image paths (`imgsPaths`). |
| `Order` | Purchased items, customer association, and order state. |
| `OrderItem` | A product and quantity contained in an order. |
| `CompatibilityRule` | A rule used to validate component compatibility. |
| `Report` | Report data, including low-stock results. |
| `CatalogManager` | Product lookup, catalog CRUD, stock and price changes, and low-stock reporting. |
| `CompatibilityEngine` | Component specifications and compatibility validation. |
| `CustomerCheckout` | Registration, authentication, cart checkout with stock validation, returns, and receipts. |
| `OrderPersistence` | Order history, returns, and data serialization/deserialization. |
| `StoreBackend` | Owns the catalog, order, checkout, and compatibility modules, and loads/saves them together. |
| `CliApp` | Console menus, module coordination, and the demonstration workflow. |

The backend contains no user-interface code. The Qt GUI in `gui/` (see [GUI architecture](#gui-architecture)) uses it through `StoreBackend`, and `gui/main.cpp` is the entry point.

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
        -imgsPaths: vector~string~
        +next: Product* = nullptr
        +Product(productId: string, name: string, category: string, unitPrice: double, stockQuantity: int, specs: map~string,string~, imgsPaths: vector~string~ = {})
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
        +getImgsPaths() vector~string~ const
        +setImgsPaths(imgsPaths: vector~string~) void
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
        +conditionSide: string
        +conditionField: string
        +conditionValue: string
        +next: CompatibilityRule*
        +CompatibilityRule(categoryA: const string&, categoryB: const string&, fieldA: const string&, operation: const string&, fieldB: const string&)
        +compare(valueA: const string&, valueB: const string&, reason: string&) bool const
        +trim(text: const string&) string$
        +toUpper(text: const string&) string$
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
        +getAllProducts() vector~Product~ const
        +updateStock(id: string, change: int) bool
        +lowStockReport() Report
        +loadProducts() bool
        +saveProducts() bool
        -validateProduct(details: const Product&) bool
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
        -getSpecValue(product: const Product&, field: const string&) string const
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
        +getAllCustomers() vector~const Customer*~ const
        +purchaseProduct(customerId: string, cart: const vector~CartItem~&) bool
        +getReceipt(customerId: string) Report
        +loadAccounts() bool
        +saveAccounts() bool
    }

    class CartItem {
        +productId: string
        +quantity: int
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

    class StoreBackend {
        -catalogManager: CatalogManager
        -orderStore: OrderPersistence
        -checkoutService: CustomerCheckout
        -compatibilityEngine: CompatibilityEngine
        +StoreBackend()
        +loadAll(problems: string&) bool
        +saveAll() bool
        +catalog() CatalogManager&
        +orders() OrderPersistence&
        +checkout() CustomerCheckout&
        +compatibility() CompatibilityEngine&
    }

    class CliApp {
        -backend: StoreBackend
        -currentUserId: string
        -isAdmin: bool
        -cart: vector~CartItem~
        +CliApp()
        +run() int
        -readLine(prompt: const string&) string const
        -readInt(prompt: const string&, minV: int, maxV: int) int const
        -readDouble(prompt: const string&) double const
        -pause() void const
        -header(title: const string&) void const
        -mainMenu() void
        -login() void
        -registerAccount() void
        -customerMenu() void
        -adminMenu() void
        -browseProducts() void
        -viewProduct() void
        -addToCart() void
        -viewCart() void
        -checkout() void
        -viewReceipt() void
        -checkCompatibility() void
        -addProduct() void
        -editProduct() void
        -deleteProduct() void
        -restock() void
        -lowStock() void
        -listCustomers() void
        -printProducts(products: const vector~Product~&) void const
        -logout() void
    }

    User <|-- Admin
    User <|-- Customer
    CliApp *-- StoreBackend : backend
    StoreBackend *-- CatalogManager : catalogManager
    StoreBackend *-- OrderPersistence : orderStore
    StoreBackend *-- CustomerCheckout : checkoutService
    StoreBackend *-- CompatibilityEngine : compatibilityEngine
    CliApp ..> CartItem : cart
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
    CustomerCheckout +-- CartItem
    OrderPersistence --> Order : orderHead
    OrderPersistence --> CatalogManager : catalog
    OrderPersistence ..> OrderItem : records items
    OrderPersistence ..> Report : creates
    Order *-- OrderItem : order lines
```

### GUI architecture

The Qt Widgets front end lives in `gui/` and is built as the library `neurotech_gui`, plus the `neurotech` executable. Screens call the backend through `StoreBackend`; no business rules are copied into the GUI.

```mermaid
classDiagram
    direction LR
    class MainWindow {
        -stack: QStackedWidget*
        -pages: QMap~PageId, Page*~
        -history: QVector~PageId~
        +MainWindow(store: StoreBackend&, session: Session&)
        -navigate(id: PageId, remember: bool) void
        -goBack() void
        -animateIn(page: QWidget*) void
        -rebuildNav() void
        -showStatus(text: QString, isError: bool) void
    }
    class Session {
        -currentRole: Role
        -currentUserId: QString
        -cartItems: vector~CartItem~
        +logIn(role, userId, name) void
        +logOut() void
        +addToCart(productId, quantity) void
        +setCartQuantity(productId, quantity) void
        +clearCart() void
        +notifyDataChanged() void
    }
    class Page {
        <<abstract>>
        #store: StoreBackend&
        #session: Session&
        +refresh() void
        #persist() bool
    }
    class ProductEditorDialog {
        +product() Product const
    }
    MainWindow *-- Page : 8 pages
    MainWindow --> Session
    MainWindow --> StoreBackend
    Page <|-- LoginPage
    Page <|-- RegisterPage
    Page <|-- ShopPage
    Page <|-- ProductDetailPage
    Page <|-- OrdersPage
    Page <|-- CompatibilityPage
    Page <|-- AdminCatalogPage
    Page <|-- AdminReportsPage
    Page --> StoreBackend : calls modules
    Page --> Session
    AdminCatalogPage ..> ProductEditorDialog : opens
    ShopPage *-- ProductCard
    ShopPage *-- MarqueeLabel
    ProductDetailPage *-- ImageGallery
```

- **`Session`** holds the signed-in user and the cart. Its signals (`loggedIn`, `loggedOut`, `cartChanged`, `dataChanged`) keep every page up to date.
- **`Page::persist()`** saves through `StoreBackend::saveAll()` after every change, then sends `dataChanged`.
- **`ProductFilter`** does the search, the category filter and the sorting by ID on the list from `CatalogManager::getAllProducts()`.
- **`DataLocator`** finds the data folder. **`ImageResolver`** loads product pictures (Qt resources or files in `data/`) and draws a "NO IMAGE" placeholder when one is missing.
- **`RetroTheme`** and `resources/theme/retro.qss` hold the whole visual style. Page changes fade and slide in, and buttons press in like Windows 95 buttons.

### Directory structure

```text
neurotech/
├── CMakeLists.txt
├── README.md
├── data/
│   ├── products.dat
│   ├── users.dat
│   ├── orders.dat
│   ├── compatibility.dat
│   └── images/              (created when an admin adds a picture)
├── include/                 backend headers
│   ├── CatalogManager.h
│   ├── CompatibilityEngine.h
│   ├── CompatibilityRule.h
│   ├── CustomerCheckout.h
│   ├── OrderPersistence.h
│   ├── Report.h
│   ├── StoreBackend.h
│   └── models/
│       ├── Admin.h
│       ├── Customer.h
│       ├── Order.h
│       ├── OrderItem.h
│       ├── Product.h
│       └── User.h
├── src/                     backend sources (same names as include/)
│   └── models/
├── gui/                     Qt Widgets front end
│   ├── main.cpp
│   ├── MainWindow.h/.cpp
│   ├── Session.h/.cpp
│   ├── DataLocator.h/.cpp
│   ├── ImageResolver.h/.cpp
│   ├── ProductFilter.h/.cpp
│   ├── RetroTheme.h/.cpp
│   ├── pages/               Page + the 8 screens
│   ├── dialogs/             ProductEditorDialog
│   └── widgets/             ProductCard, ImageGallery, MarqueeLabel
└── resources/
    ├── resources.qrc
    ├── fonts/               VT323 pixel font (SIL Open Font License)
    ├── theme/               retro.qss + arrow icons
    └── images/
        ├── CREDITS.md       source and licence of every photo
        └── products/        product photos compiled into the program
```

## Data Persistence

The application uses **four data files**, all under `data/`:

| File | Format (one record per line) |
|---|---|
| `products.dat` | `id\|name\|category\|price\|stock\|key=value;key=value\|image1,image2` |
| `users.dat` | `CUSTOMER,id,name,username,password` or `ADMIN,id,name,username,password`. Admin accounts are only created by adding an `ADMIN` line to this file. |
| `orders.dat` | A `NEXT_ID\|n` header, then `ORDER\|id\|customerId\|status` followed by its `ITEM\|productId\|name\|unitPrice\|qty\|returnedQty` lines. |
| `compatibility.dat` | `categoryA\|categoryB\|fieldA\|operation\|fieldB`, optionally followed by `A:field\|value` or `B:field\|value` (the rule is used only when that side matches). Operations: `EQ`, `GTE`, `CONTAINS`, `CONTAINS_ALL`, `INTERSECTS`, `COUNTS_GTE` (`TOKEN:number` lists). Categories and values ignore case. Lines starting with `#` are comments. |

Image paths in `products.dat` either start with `:/` (photos compiled into the program from `resources/`) or are relative to the data folder (pictures an admin adds, copied into `data/images/`). Lines with only six fields (no images) still load. Do not use real customer information in sample or test data.

## Product images

The 21 product photos come from Wikimedia Commons under free licences, and they were resized to at most 640 px. [resources/images/CREDITS.md](resources/images/CREDITS.md) lists the author, source and licence for each one. Several licences (CC BY, CC BY-SA) require this credit to stay with the images.

## Demonstration Workflow

Use the GUI to demonstrate the required assignment scenarios:

1. Start the application and load the saved catalog, customers, orders, and compatibility data.
2. Register a customer, then sign in with a test account.
3. Display the available products and their key specifications.
4. Add one or more products to the cart, check out, and show the receipt linked to the new order under **My Orders**.
5. Attempt to buy more units than are in stock and show that checkout is rejected with a clear message, with nothing recorded and stock unchanged.
6. Return an eligible item from a previous order and show the updated order state and restored stock.
7. Sign in as an admin; add a product, adjust a product's price or stock, and delete a product.
8. Run the low-stock report and display a customer's order count.
9. Demonstrate component-specification and compatibility checks with valid and boundary/invalid cases, then close and restart the program to verify persistence.

Prepare at least five test orders across at least two test customers, including successful purchases, an attempted purchase exceeding available stock, and a valid return. The failed over-stock attempt should be shown as rejected rather than recorded as a successful order.
