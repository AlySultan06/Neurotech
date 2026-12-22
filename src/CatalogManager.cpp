#include "CatalogManager.h"
#include "models/Product.h"
#include "Report.h"
#include <fstream>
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
    while (productHead != nullptr)
    {
        Product *next = productHead->next;
        delete productHead;
        productHead = next;
    }
}

vector<Product> CatalogManager::getAllProducts() const
{
    vector<Product> products;
    for (Product *curr = productHead; curr != nullptr; curr = curr->next)
    {
        products.push_back(*curr);
        products.back().next = nullptr;
    }
    return products;
}

string CatalogManager::addProduct(const Product &details)
{
    if (!validateProduct(details))
    {
        return "Product not validated";
    }

    string id = details.getProductId();
    if (id == "NEW")
    {
        id = to_string(++nextProductId);
    }
    else if (stoi(id) > nextProductId)
    {
        nextProductId = stoi(id);
    }

    Product *newProduct = new Product(id, details.getName(), details.getCategory(), details.getUnitPrice(), details.getStockQuantity(), details.getSpecifications(), details.getImgsPaths());
    if (productHead == nullptr)
    {
        productHead = newProduct;
    }
    else
    {
        newProduct->next = productHead;
        productHead = newProduct;
    }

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
    Product *curr = productHead;
    while (curr != nullptr)
    {
        if (curr->getProductId() == id)
        {
            curr->setName(details.getName());
            curr->setCategory(details.getCategory());
            curr->setUnitPrice(details.getUnitPrice());
            curr->setStockQuantity(details.getStockQuantity());
            curr->setSpecifications(details.getSpecifications());
            curr->setImgsPaths(details.getImgsPaths());
            return true;
        }
        curr = curr->next;
    }
    return false;
}

bool CatalogManager::deleteProduct(std::string id)
{
    Product *curr = productHead;
    Product *prev = productHead;
    if (productHead == nullptr)
    {
        return false;
    }
    while (curr != nullptr)
    {
        if (curr->getProductId() == id)
        {
            if (curr->next == nullptr)
            {
                if (curr == productHead)
                {
                    productHead = nullptr;
                }
                prev->next = nullptr;
                delete curr;
                return true;
            }
            else if (productHead == curr)
            {
                productHead = productHead->next;
                delete curr;
                return true;
            }
            else
            {
                prev->next = curr->next;
                delete curr;
                return true;
            }
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool CatalogManager::updateStock(std::string id, int change)
{

    Product *p = findProduct(id);
    if (p != nullptr)
    {
        p->setStockQuantity(change);
        return true;
    }
    return false;
}

Report CatalogManager::lowStockReport()
{
    Report report;
    report.title = "Product Stock Report";
    report.body = "";

    for (Product *curr = productHead; curr != nullptr; curr = curr->next)
    {
        report.body += "Product ID: " + curr->getProductId() + " | Name: " + curr->getName() + " | Category: " + curr->getCategory() + " | Stock: " + to_string(curr->getStockQuantity()) + "\n";
    }

    if (report.body.empty())
    {
        report.body = "No products found.\n";
    }

    return report;
}

bool CatalogManager::saveProducts()
{
    ofstream outFile(productsFile);
    if (!outFile)
    {
        cerr << "ERROR OPENING FILE: " << productsFile << '\n';
        return false;
    }

    for (Product *curr = productHead; curr != nullptr; curr = curr->next)
    {
        string specs;
        map<string, string> productSpecs = curr->getSpecifications();
        for (pair<string, string> entry : productSpecs)
        {
            if (!specs.empty())
            {
                specs += ';';
            }
            specs += entry.first + "=" + entry.second;
        }
        string images;
        vector<string> paths = curr->getImgsPaths();
        for (size_t i = 0; i < paths.size(); i++)
        {
            if (i > 0)
            {
                images += ',';
            }
            images += paths[i];
        }
        outFile << curr->getProductId() << '|'
                << curr->getName() << '|'
                << curr->getCategory() << '|'
                << curr->getUnitPrice() << '|'
                << curr->getStockQuantity() << '|'
                << specs << '|'
                << images << '\n';
    }

    cout << "PRODUCTS SAVED SUCCESSFULLY" << endl;
    return true;
}

bool CatalogManager::loadProducts()
{
    ifstream inFile(productsFile);
    if (!inFile)
    {
        cerr << "ERROR OPENING FILE: " << productsFile << '\n';
        return false;
    }
    string line;
    while (getline(inFile, line))
    {
        stringstream fields(line);
        string id, name, category, price, stock, specs, images;
        if (!getline(fields, id, '|') || !getline(fields, name, '|') ||
            !getline(fields, category, '|') ||
            !getline(fields, price, '|') ||
            !getline(fields, stock, '|') ||
            !getline(fields, specs, '|'))
        {

            cerr << "product data is not full" << endl;
            continue;
        }
        else
        {

            stringstream fieldSpec(specs);
            string entry;
            map<string, string> Productspecs;
            while (getline(fieldSpec, entry, ';'))
            {
                size_t pos = entry.find('=');
                string key = entry.substr(0, pos);
                string value = entry.substr(pos + 1);
                Productspecs.insert_or_assign(key, value);
            }
            getline(fields, images);
            vector<string> imagePaths;
            stringstream imageList(images);
            string path;
            while (getline(imageList, path, ','))
            {
                if (!path.empty())
                {
                    imagePaths.push_back(path);
                }
            }

            Product p(
                id, name, category, stod(price), stoi(stock), Productspecs, imagePaths);
            this->addProduct(p);
        }
    }
    return true;
}

bool CatalogManager::validateProduct(const Product &details)
{
    return !details.getName().empty() && !details.getCategory().empty() && !details.getProductId().empty() && details.getStockQuantity() >= 0 && details.getUnitPrice() >= 0;
};