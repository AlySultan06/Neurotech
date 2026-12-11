# Neurotech
A computer components store management system made for the data structures group project
A C++ console application for managing a computer components store. This Group 12 university project is centered on recording component specifications and checking whether selected components are compatible. The design also covers product and stock management, customer checkout, order history, returns, and persistence between runs.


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
    ├── Report.cpp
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
| `data/customers.dat` | Fictional customer and account records used by the application. |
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

