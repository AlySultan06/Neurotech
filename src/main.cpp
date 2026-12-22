#include "CatalogManager.h"
#include "models/Product.h"

int main()
{
    CatalogManager catalog;

    Product sampleProducts[] = {
        Product("P1201", "Processor", "Processor", 13.0, 12, {}),
        Product("P1202", "Motherboard", "Motherboard", 16.0, 19, {}),
        Product("P1203", "RAM module", "RAM", 19.0, 26, {}),
        Product("P1204", "SSD drive", "Storage", 22.0, 9, {}),
        Product("P1205", "Hard disk", "Storage", 25.0, 16, {}),
        Product("P1206", "Graphics card", "Graphics", 28.0, 23, {}),
        Product("P1207", "Power supply", "Power", 31.0, 6, {}),
        Product("P1208", "Computer case", "Case", 34.0, 13, {}),
        Product("P1209", "CPU cooler", "Cooling", 37.0, 20, {}),
        Product("P1210", "Network card", "Networking", 40.0, 27, {}),
        Product("P1211", "Monitor", "Display", 43.0, 10, {}),
        Product("P1212", "meow meow", "Peripherals", 46.0, 17, {})
    };

    for (const Product& product : sampleProducts)
    {
        catalog.addProduct(product);
    }

    catalog.loadProducts();
 
}