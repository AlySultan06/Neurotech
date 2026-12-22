#include "StoreBackend.h"

StoreBackend::StoreBackend()
    : catalogManager(),
      orderStore(catalogManager),
      checkoutService(catalogManager, orderStore),
      compatibilityEngine(catalogManager) {}

bool StoreBackend::loadAll(std::string& problems) {
    problems = "";
    if (!catalogManager.loadProducts()) {
        problems += "Could not read data/products.dat\n";
    }
    if (!orderStore.loadOrders()) {
        problems += "Could not read data/orders.dat\n";
    }
    if (!checkoutService.loadAccounts()) {
        problems += "Could not read data/users.dat\n";
    }
    if (!compatibilityEngine.hasLoadedRules()) {
        problems += "Could not read data/compatibility.dat\n";
    }
    return problems.empty();
}

bool StoreBackend::saveAll() {
    bool productsSaved = catalogManager.saveProducts();
    bool ordersSaved = orderStore.saveOrders();
    bool accountsSaved = checkoutService.saveAccounts();
    return productsSaved && ordersSaved && accountsSaved;
}

CatalogManager& StoreBackend::catalog() { return catalogManager; }
OrderPersistence& StoreBackend::orders() { return orderStore; }
CustomerCheckout& StoreBackend::checkout() { return checkoutService; }
CompatibilityEngine& StoreBackend::compatibility() { return compatibilityEngine; }
