#include "CatalogManager.h"
#include "models/Product.h"
#include "Report.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>

CatalogManager::CatalogManager()
{
    productHead = NULL;
    nextProductId = 0;
    productsFile = "data/products.dat";
}

CatalogManager::~CatalogManager()
{
    clearProducts();
}

void CatalogManager::clearProducts()
{
    while (productHead != nullptr)
    {
        Product *old = productHead;
        productHead = productHead->next;
        delete old;
    }
}

string CatalogManager::addProduct(const Product &details)
{
    if (!validateProduct(details))
    {
        return "";
    }

    string id;
    do
    {
        id = to_string(++nextProductId);
    } while (findProduct(id) != nullptr);

    Product *newProduct = new Product(id, details.getName(), details.getCategory(), details.getUnitPrice(), details.getStockQuantity(), details.getSpecifications());
    newProduct->next = productHead;
    productHead = newProduct;
    return id;
}

Product *CatalogManager::findProduct(std::string id)
{
    if (productHead == nullptr)
    {
        return nullptr;
    }
    Product *curr = productHead;
    while (curr != nullptr)
    {
        if (curr->getProductId() == id)
        {
            return curr;
        }
        else
        {
            curr = curr->next;
        }
    }
    return nullptr;
}

const Product *CatalogManager::findProduct(std::string id) const
{
    Product *curr = productHead;
    while (curr != nullptr)
    {
        if (curr->getProductId() == id)
        {
            return curr;
        }
        else
        {
            curr = curr->next;
        }
    }
    return nullptr;
}

bool CatalogManager::updateProduct(std::string id, const Product &details)
{
    if (!validateProduct(details))
    {
        return false;
    }
    Product *curr = findProduct(id);
    if (curr == nullptr)
    {
        return false;
    }
    curr->setName(details.getName());
    curr->setCategory(details.getCategory());
    curr->setUnitPrice(details.getUnitPrice());
    curr->setStockQuantity(details.getStockQuantity());
    curr->setSpecifications(details.getSpecifications());
    return true;
}

bool CatalogManager::deleteProduct(std::string id)
{
    Product *prev = nullptr;
    Product *curr = productHead;
    while (curr != nullptr)
    {
        if (curr->getProductId() == id)
        {
            if (prev == nullptr)
            {
                productHead = curr->next;
            }
            else
            {
                prev->next = curr->next;
            }
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool CatalogManager::updateStock(std::string id, int change)
{
    Product *p = findProduct(id);
    if (p == nullptr)
    {
        return false;
    }
    long long updated = static_cast<long long>(p->getStockQuantity()) + change;
    if (updated < 0 || updated > 2000000000LL)
    {
        return false;
    }
    p->setStockQuantity(static_cast<int>(updated));
    return true;
}

Report CatalogManager::lowStockReport(int threshold)
{
    Report report;
    report.title = "Low Stock Report (stock <= " + to_string(threshold) + ")";
    report.body = "";

    for (Product *curr = productHead; curr != nullptr; curr = curr->next)
    {
        if (curr->getStockQuantity() <= threshold)
        {
            report.body += "Product ID: " + curr->getProductId() + " | Name: " + curr->getName() + " | Category: " + curr->getCategory() + " | Stock: " + to_string(curr->getStockQuantity()) + "\n";
        }
    }

    if (report.body.empty())
    {
        report.body = "No low-stock products.\n";
    }

    return report;
}

// Replaces characters that would break the file format.
static string cleanField(string text, const string &bad)
{
    for (size_t i = 0; i < text.size(); i++)
    {
        if (bad.find(text[i]) != string::npos || text[i] == '\r' || text[i] == '\n')
        {
            text[i] = ' ';
        }
    }
    return text;
}

// File format: id|name|category|price|stock|key=value;key=value
bool CatalogManager::saveProducts()
{
    ofstream outFile(productsFile);
    if (!outFile)
    {
        cerr << "ERROR OPENING FILE: " << productsFile << '\n';
        return false;
    }

    outFile << fixed << setprecision(2);
    for (Product *curr = productHead; curr != nullptr; curr = curr->next)
    {
        string specs;
        map<string, string> specMap = curr->getSpecifications();
        for (map<string, string>::const_iterator it = specMap.begin(); it != specMap.end(); ++it)
        {
            if (!specs.empty())
            {
                specs += ';';
            }
            specs += cleanField(it->first, "|;=") + "=" + cleanField(it->second, "|;");
        }
        outFile << cleanField(curr->getProductId(), "|") << '|'
                << cleanField(curr->getName(), "|") << '|'
                << cleanField(curr->getCategory(), "|") << '|'
                << curr->getUnitPrice() << '|'
                << curr->getStockQuantity() << '|'
                << specs << '\n';
    }

    outFile.flush();
    return outFile.good();
}

// Loads products keeping the IDs stored in the file (orders refer to them).
bool CatalogManager::loadProducts()
{
    ifstream inFile(productsFile);
    if (!inFile)
    {
        cerr << "ERROR OPENING FILE: " << productsFile << '\n';
        return false;
    }

    clearProducts();
    nextProductId = 0;
    Product *tail = nullptr;

    string line;
    while (getline(inFile, line))
    {
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (line.empty())
        {
            continue;
        }

        stringstream fields(line);
        string id, name, category, price, stock, specs;
        if (!getline(fields, id, '|') || !getline(fields, name, '|') ||
            !getline(fields, category, '|') ||
            !getline(fields, price, '|') ||
            !getline(fields, stock, '|'))
        {
            cerr << "product data is not full: " << line << endl;
            continue;
        }
        getline(fields, specs); // specs may legitimately be empty

        map<string, string> productSpecs;
        stringstream fieldSpec(specs);
        string entry;
        while (getline(fieldSpec, entry, ';'))
        {
            size_t pos = entry.find('=');
            if (pos == string::npos)
            {
                continue;
            }
            productSpecs.insert_or_assign(entry.substr(0, pos), entry.substr(pos + 1));
        }

        try
        {
            Product p(id, name, category, stod(price), stoi(stock), productSpecs);
            if (!validateProduct(p) || id.empty() || findProduct(id) != nullptr)
            {
                cerr << "skipping invalid or duplicate product: " << line << endl;
                continue;
            }
            Product *node = new Product(p);
            if (tail == nullptr)
            {
                productHead = node;
            }
            else
            {
                tail->next = node;
            }
            tail = node;

            size_t used = 0;
            int numeric = stoi(id, &used);
            if (used == id.size() && numeric > nextProductId)
            {
                nextProductId = numeric;
            }
        }
        catch (const exception &)
        {
            cerr << "skipping unreadable product: " << line << endl;
        }
    }
    return true;
}

bool CatalogManager::validateProduct(const Product &details)
{
    return !details.getName().empty() && !details.getCategory().empty() && details.getStockQuantity() >= 0 && details.getUnitPrice() >= 0;
}
