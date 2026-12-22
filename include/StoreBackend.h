#pragma once

#include "CatalogManager.h"
#include "CompatibilityEngine.h"
#include "CustomerCheckout.h"
#include "OrderPersistence.h"

#include <string>

class StoreBackend {
private:
    CatalogManager catalogManager;
    OrderPersistence orderStore;
    CustomerCheckout checkoutService;
    CompatibilityEngine compatibilityEngine;

public:
    StoreBackend();

    bool loadAll(std::string& problems);
    bool saveAll();

    CatalogManager& catalog();
    OrderPersistence& orders();
    CustomerCheckout& checkout();
    CompatibilityEngine& compatibility();
};
