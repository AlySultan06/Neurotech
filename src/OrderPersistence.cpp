#include "OrderPersistence.h"
#include "CatalogManager.h"
#include "Report.h"
#include "models/Order.h"
#include "models/Product.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>

// removing the last character from a line if we want .. to prevent reading a non needed character
static void stripCR(std::string& line) {
    if (!line.empty() && line.back() == '\r') { // if line not emptu and at the same time ending in a \r
        line.pop_back(); // removing the last character
    }
}

// this takes a full line seperated by this | .. tokenizes it and returns a vector with each part in a separate place
static std::vector<std::string> splitByPipe(const std::string& line) {
    std::vector<std::string> parts;
    std::string token;
    std::stringstream ss(line);

    while (std::getline(ss, token, '|')) {
        parts.push_back(token);
    }
    if (!line.empty() && line.back() == '|') {
        parts.push_back("");
    }
    return parts;
}

static std::string sanitizeField(const std::string& value) {
    std::string clean = value;
    for (size_t i = 0; i < clean.size(); ++i) {
        if (clean[i] == '|' || clean[i] == '\r' || clean[i] == '\n') {
            clean[i] = ' ';
        }
    }
    return clean;
}

static int extractOrderNumber(const std::string& orderId) {
    size_t pos = orderId.size(); // start at the last character
    while (pos > 0 && std::isdigit(static_cast<unsigned char>(orderId[pos - 1]))) {
        --pos;
    }
    if (pos == orderId.size()) {
        return 0;
    }
    try {
        return std::stoi(orderId.substr(pos)); // convet the part we need of the string to integer 
    } catch (const std::exception&) {
        return 0;
    }
}

OrderPersistence::OrderPersistence(CatalogManager& catalog)
    : orderHead(nullptr),
      nextOrderId(1),
      catalog(catalog),
      ordersFile("data/orders.dat") {}

OrderPersistence::~OrderPersistence() {
    while (orderHead != nullptr) {
        Order* next = orderHead->next;
        delete orderHead;
        orderHead = next;
    }
}

std::vector<std::string> OrderPersistence::getOrderIds(std::string customerId) const {
    std::vector<std::string> ids;
    for (const Order* current = orderHead; current != nullptr; current = current->next) {
        if (current->getCustomerId() == customerId) {
            ids.push_back(current->getOrderId());
        }
    }
    return ids;
}

std::string OrderPersistence::recordOrder(std::string customerId, const std::vector<OrderItem>& items) { // create a new Order node
    if (customerId.empty() || items.empty()) { // check if id or list of items are empty and stop at the begining
        return "";
    }

    for (size_t i = 0; i < items.size(); i++) { // loop over each item and check if all these parameters are valid or not
        if (items[i].getProductId().empty() || items[i].getQuantity() <= 0 || items[i].getUnitPriceAtPurchase() < 0.0) {
            return "";
        }
    }

    while (findOrder("O" + std::to_string(nextOrderId)) != nullptr) { // try to find the first free place
        ++nextOrderId;
    }
    std::string orderId = "O" + std::to_string(nextOrderId++); // orderId now has O and number beside it, then the varible incremnts

    Order* newOrder = new Order(orderId, customerId); // make a new object with these new parameters
    for (size_t i = 0; i < items.size(); ++i) {
        if (!newOrder->addItem(items[i])) {
            delete newOrder; // free the order place if any faliure happens
            return "";
        }
    }

    if (orderHead == nullptr) { // if its empty make it the haed
        orderHead = newOrder;
    } else {
        Order* current = orderHead;
        while (current->next != nullptr) {
            current = current->next; 
        }
        current->next = newOrder; // else append it to the end
    }

    return orderId; // return the id finally
}

Order* OrderPersistence::findOrder(std::string orderId) { // returns the order pointer which corresponds this orderId
    if (orderId.empty()) { 
        return nullptr;
    }

    Order* current = orderHead;
    while (current != nullptr) {
        if (current->getOrderId() == orderId) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

bool OrderPersistence::returnProduct(std::string customerId, std::string orderId, std::string productId, int qty) {
    if (customerId.empty() || orderId.empty() || productId.empty() || qty <= 0) {
        return false;
    }

    Order* order = findOrder(orderId);
    if (order == nullptr || order->getCustomerId() != customerId) {
        return false;
    }

    bool canReturn = false;
    const std::vector<OrderItem>& items = order->getOrderItems();
    for (size_t i = 0; i < items.size(); ++i) {
        if (items[i].getProductId() == productId) {
            if (items[i].getRemainingQuantity() >= qty) { // we can onlyu return if we have equal to or more quantity than we want to return
                canReturn = true;
            }
            break;
        }
    }

    if (!canReturn) {
        return false;
    }

    Product* product = catalog.findProduct(productId);
    if (product == nullptr || !catalog.updateStock(productId, product->getStockQuantity() + qty)) {
        return false;
    }

    return order->returnItem(productId, qty);
}

Report OrderPersistence::getReceipt(std::string customerId) const {
    Report report;
    report.title = "Customer Receipt " + customerId;

    if (customerId.empty()) {
        report.body = "Invalid customer ID.\n";
        return report;
    }

    struct OrderStackNode { // i will make a node that holds order, next which is a pointer to the next one
        const Order* order;
        OrderStackNode* next;
    };

    struct OrderStack { 
        OrderStackNode* top; // this points to the top of the stack

        OrderStack() : top(nullptr) {} // the constructor

        ~OrderStack() { 
            while (top != nullptr) {
                OrderStackNode* temp = top;
                top = top->next;
                delete temp;
            }
        }

        void push(const Order* order) {
            OrderStackNode* node = new OrderStackNode;
            node->order = order;
            node->next = top;
            top = node;
        }

        const Order* pop() {
            if (top == nullptr) { // if empty
                return nullptr; 
            }
            OrderStackNode* temp = top;
            const Order* order = temp->order;
            top = top->next;
            delete temp;
            return order;
        }

        bool isEmpty() const {
            return top == nullptr;
        }
    };

    // move through the linkedlist and push the oldest ones to the bottom 
    OrderStack matchingOrders;
    const Order* current = orderHead;
    while (current != nullptr) {
        if (current->getCustomerId() == customerId) { // i only put the ones related to the customer we are working with now
            matchingOrders.push(current);
        }
        current = current->next;
    }

    if (matchingOrders.isEmpty()) { // if he has no orders there
        report.body = "No orders found for customer " + customerId + ".\n";
        return report;
    }

    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2); // thiss sets all the values to have 2 decimals
    double grandTotal = 0.0;

    // we output the newest orders first, that is whyy i used a stack
    while (!matchingOrders.isEmpty()) { // loop till it is empty
        const Order* order = matchingOrders.pop();
        
        // used ai here to format it to look better and more readable
        oss << "Order ID: " << order->getOrderId()
            << " | Status: " << order->getStatus() << "\n";

        double orderTotal = 0.0;
        const std::vector<OrderItem>& items = order->getOrderItems();
        for (size_t i = 0; i < items.size(); ++i) {
            int remaining = items[i].getRemainingQuantity();
            double subtotal = remaining * items[i].getUnitPriceAtPurchase();
            orderTotal += subtotal;
            
            oss << "  - " << items[i].getProductId()
                << " | " << items[i].getProductNameAtPurchase()
                << " | Unit: " << items[i].getUnitPriceAtPurchase()
                << " | Qty: " << items[i].getQuantity()
                << " | Returned: " << items[i].getReturnedQuantity()
                << " | Remaining: " << remaining
                << " | Subtotal: " << subtotal << "\n";
        }

        oss << "  Order Total: " << orderTotal << "\n\n";
        grandTotal += orderTotal;
    }

    oss << "Grand Total (Active Items): " << grandTotal << "\n";
    report.body = oss.str();
    return report;
}

int OrderPersistence::countOrders(std::string customerId) {
    if (customerId.empty()) {
        return 0;
    }

    int count = 0;
    Order* current = orderHead;
    while (current != nullptr) {
        if (current->getCustomerId() == customerId) {
            ++count;
        }
        current = current->next;
    }
    return count;
}

bool OrderPersistence::hasReturnableOrders(std::string productId) { // see if product has returnable oredrs
    if (productId.empty()) {
        return false; // return false when empty ids 
    }

    Order* current = orderHead;
    while (current != nullptr) {
        const std::vector<OrderItem>& items = current->getOrderItems();
        for (size_t i = 0; i < items.size(); i++) {
            if (items[i].getProductId() == productId && items[i].getRemainingQuantity() > 0) {
                return true;
            }
        }
        current = current->next;
    }
    return false;
}

bool OrderPersistence::loadOrders() {
    std::ifstream in(ordersFile);
    if (!in.is_open()) { // if file is not opened (not created) .. treat it as empty and return true to not crash
        return true;
    }

    Order* current = orderHead;
    while (current != nullptr) { // delete the old memory to prevent duplicates in daat
        Order* next = current->next;
        delete current;
        current = next;
    }
    orderHead = nullptr;
    nextOrderId = 1;

    Order* tail = nullptr; // to make reaching the last node faster as O(1) instead of traversing till the end each time
    Order* currentOrder = nullptr; 
    int fileNextId = 1; // the nextId read from the file
    int maxIdSeen = 0;

    std::string line;
    // used stripCR(), splitByPipe() to make sure a correct line will be processed [i also wrote how do they work in comment on top of each one]
    while (std::getline(in, line)) { 
        stripCR(line);
        if (line.empty()) { // skip empty lines
            continue;
        }

        std::vector<std::string> parts = splitByPipe(line); // parts here receives the tokenized line
        if (parts.empty()) { // skip 
            continue;
        }

        if (parts[0] == "NEXT_ID" && parts.size() >= 2) { // making sure it is the correct header .. because
            try { // because if its legit it will have 2 fields (nextId and the id itself)
                // convert the string to integer to be able to compare next
                int parsed = std::stoi(parts[1]); // skip the word "nextid" .. store the id itself
                if (parsed > fileNextId) { // to prevent skippig ids or returning back to smaller ids
                    fileNextId = parsed;
                }
            } catch (const std::exception&) { // to prevent a crash
                continue;
            }
        } else if (parts[0] == "ORDER" && parts.size() >= 3) { // because if its legit it will have 3 fields (order and the other details)
            std::string ordId = parts[1];
            std::string custId = parts[2];
            // findOrder(ordId) is nullptr when it is empty or the order is not found
            if (ordId.empty() || custId.empty() || findOrder(ordId) != nullptr) { //if any field of these is empty or findorder() is not null .. skip this cycle
                currentOrder = nullptr; // prevent changing old valid one
                continue;
            }

            Order* newOrder = new Order(ordId, custId); // creating a new order obj with the read data from the file
            if (orderHead == nullptr) { // if empty
                orderHead = newOrder;
            } else {
                tail->next = newOrder;
            }
            tail = newOrder;
            currentOrder = newOrder;

            int num = extractOrderNumber(ordId); // num now has the correct integer id
            if (num > maxIdSeen) {
                maxIdSeen = num; // we update the maxIdSeen if the num is bigger than it
            }
        } else if (parts[0] == "ITEM" && parts.size() >= 6 && currentOrder != nullptr) {
            try { // i use try here because we will be converting many strings to manythings .. so to prevent crash
                std::string prodId = parts[1];
                std::string prodName = parts[2];
                double price = std::stod(parts[3]);
                int qty = std::stoi(parts[4]);
                int returnedQty = std::stoi(parts[5]);

                if (prodId.empty() || qty <= 0 || price < 0.0 || returnedQty < 0 || returnedQty > qty) { // to skip the invalid lines
                    continue;
                }

                OrderItem item(prodId, prodName, price, qty); // finally making a new item object using the read values
                if (returnedQty > 0) {
                    item.returnQuantity(returnedQty);
                }
                currentOrder->addItem(item); // add the created item to the order
            } catch (const std::exception&) {
                continue;
            }
        }
    }


    // minNextFromOrders : we calculate from the maxIdSeen +1 .. so it depends on the final id seen
    // fileNextId : // the nextId read from the top of the file, so sometimes it can be corrupt or not correct or not found
    int minNextFromOrders = maxIdSeen + 1; // takes the value of maxIdSeen + 1 to be used for the next time

    if (fileNextId > minNextFromOrders) // we choose the greater id
        nextOrderId = fileNextId;
    else
        nextOrderId = minNextFromOrders;

    if (nextOrderId < 1) //if ir is smaller than one we assign it to 1
        nextOrderId = 1;
    return true;
}

bool OrderPersistence::saveOrders() {
    std::ofstream out(ordersFile);
    if (!out.is_open()) { // if file is not opened correctly
        return false;
    }

    out << std::fixed << std::setprecision(2); // any number entered will have 2 decimal digits
    out << "NEXT_ID|" << nextOrderId << "\n";

    const Order* current = orderHead;
    while (current != nullptr) { 
        out << "ORDER|" << sanitizeField(current->getOrderId()) // outputting the order details
            << "|" << sanitizeField(current->getCustomerId())
            << "|" << sanitizeField(current->getStatus()) << "\n";

        const std::vector<OrderItem>& items = current->getOrderItems();
        for (size_t i = 0; i < items.size(); i++) { // outputting the items themselves
            out << "ITEM|" << sanitizeField(items[i].getProductId())
                << "|" << sanitizeField(items[i].getProductNameAtPurchase())
                << "|" << items[i].getUnitPriceAtPurchase()
                << "|" << items[i].getQuantity()
                << "|" << items[i].getReturnedQuantity() << "\n";
        }

        current = current->next;
    }

    out.flush();
    bool ok = out.good(); // checks if any error has happened and stored in boolean ok .. this boolean is returned
    out.close();
    return ok;
}