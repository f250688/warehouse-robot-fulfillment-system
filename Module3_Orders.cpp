#include "Module3_Orders.h"
#include <cstdlib>

// Struct Constructors
OrderItemNode::OrderItemNode(const std::string& pid, int reqQty, int delivQty, OrderItemNode* nxt)
    : productId(pid), orderedQty(reqQty), deliveredQty(delivQty), next(nxt) {
}

CustomerOrderNode::CustomerOrderNode(const std::string& oid, const std::string& cid, OrderStatus st,
    CustomerOrderNode* nxt)
    : orderId(oid), customerId(cid), status(st), assignedRobotId(""), itemsHead(nullptr), next(nxt) {
}

OrderQueueNode::OrderQueueNode(CustomerOrderNode* ord, OrderQueueNode* nxt)
    : orderPtr(ord), next(nxt) {
}

// Constructor & Destructor
OrderManager::OrderManager() : ordersHead(nullptr), queueFront(nullptr), queueRear(nullptr), queueSize(0) {}

OrderManager::~OrderManager() {
    while (queueFront) {
        OrderQueueNode* qTemp = queueFront;
        queueFront = queueFront->next;
        delete qTemp;
    }
    queueRear = nullptr;
    queueSize = 0;

    while (ordersHead) {
        clearOrderItems(ordersHead->itemsHead);
        CustomerOrderNode* oTemp = ordersHead;
        ordersHead = ordersHead->next;
        delete oTemp;
    }
}

// Private Helpers
void OrderManager::appendToMainList(CustomerOrderNode* newOrder) {
    if (!ordersHead) {
        ordersHead = newOrder;
        return;
    }
    CustomerOrderNode* curr = ordersHead;
    while (curr->next) {
        curr = curr->next;
    }
    curr->next = newOrder;
}

void OrderManager::clearOrderItems(OrderItemNode* head) {
    while (head) {
        OrderItemNode* nextItem = head->next;
        delete head;
        head = nextItem;
    }
}

// Static Helpers
std::string OrderManager::orderStatusToString(OrderStatus st) {
    switch (st) {
    case ORDER_PENDING:             return "Pending";
    case ORDER_RESERVED:            return "Reserved";
    case ORDER_ASSIGNED:            return "Assigned";
    case ORDER_PARTIALLY_FULFILLED: return "Partially Fulfilled";
    case ORDER_COMPLETED:           return "Completed";
    case ORDER_CANCELLED:           return "Cancelled";
    default:                        return "Unknown";
    }
}

// Lookup & Queue Operations
CustomerOrderNode* OrderManager::findOrder(const std::string& orderId) const {
    CustomerOrderNode* curr = ordersHead;
    while (curr) {
        if (curr->orderId == orderId) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

OrderItemNode* OrderManager::findOrderItem(CustomerOrderNode* order, const std::string& productId) const {
    if (!order) return nullptr;
    OrderItemNode* curr = order->itemsHead;
    while (curr) {
        if (curr->productId == productId) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

bool OrderManager::isInQueue(const std::string& orderId) const {
    OrderQueueNode* curr = queueFront;
    while (curr) {
        if (curr->orderPtr && curr->orderPtr->orderId == orderId) {
            return true;
        }
        curr = curr->next;
    }
    return false;
}

bool OrderManager::enqueuePendingOrder(CustomerOrderNode* order) {
    if (!order || order->status != ORDER_PENDING || isInQueue(order->orderId)) {
        return false;
    }
    OrderQueueNode* qNode = new OrderQueueNode(order, nullptr);
    if (!queueRear) {
        queueFront = queueRear = qNode;
    }
    else {
        queueRear->next = qNode;
        queueRear = qNode;
    }
    ++queueSize;
    return true;
}

bool OrderManager::pushOrderToFrontOfQueue(CustomerOrderNode* order) {
    if (!order || isInQueue(order->orderId)) {
        return false;
    }
    order->status = ORDER_PENDING;
    order->assignedRobotId = "";
    OrderQueueNode* qNode = new OrderQueueNode(order, queueFront);
    queueFront = qNode;
    if (!queueRear) {
        queueRear = qNode;
    }
    ++queueSize;
    return true;
}

bool OrderManager::removeOrderFromQueue(const std::string& orderId) {
    OrderQueueNode* curr = queueFront;
    OrderQueueNode* prev = nullptr;
    while (curr) {
        if (curr->orderPtr && curr->orderPtr->orderId == orderId) {
            if (prev) {
                prev->next = curr->next;
            }
            else {
                queueFront = curr->next;
            }
            if (curr == queueRear) {
                queueRear = prev;
            }
            delete curr;
            --queueSize;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

CustomerOrderNode* OrderManager::peekFrontOrder() const {
    return queueFront ? queueFront->orderPtr : nullptr;
}

int OrderManager::getQueueSize() const {
    return queueSize;
}

// Order Creation, Items & Weight Calculations
CustomerOrderNode* OrderManager::createOrder(const std::string& orderId, const std::string& customerId,
    bool autoEnqueue) {
    if (orderId.empty() || customerId.empty() || findOrder(orderId) != nullptr) {
        return nullptr;
    }
    CustomerOrderNode* newOrder = new CustomerOrderNode(orderId, customerId, ORDER_PENDING, nullptr);
    appendToMainList(newOrder);
    if (autoEnqueue) {
        enqueuePendingOrder(newOrder);
    }
    return newOrder;
}

bool OrderManager::addItemToOrder(const std::string& orderId, const std::string& productId, int quantity,
    const InventoryManager& inventory) {
    if (quantity <= 0) return false;
    CustomerOrderNode* order = findOrder(orderId);
    if (!order || order->status != ORDER_PENDING) {
        return false;
    }
    if (inventory.findProduct(productId) == nullptr) {
        return false;
    }

    OrderItemNode* existing = findOrderItem(order, productId);
    if (existing) {
        existing->orderedQty += quantity;
        return true;
    }

    order->itemsHead = new OrderItemNode(productId, quantity, 0, order->itemsHead);
    return true;
}

double OrderManager::calculateOrderTotalWeight(const CustomerOrderNode* order, const InventoryManager& inventory) const {
    if (!order) return 0.0;
    double totalWeight = 0.0;
    OrderItemNode* item = order->itemsHead;
    while (item) {
        ProductAvlNode* prod = inventory.findProduct(item->productId);
        if (prod) {
            totalWeight += prod->unitWeight * static_cast<double>(item->orderedQty);
        }
        item = item->next;
    }
    return totalWeight;
}

double OrderManager::getHeaviestUnitWeightInOrder(const CustomerOrderNode* order, const InventoryManager& inventory) const {
    if (!order) return 0.0;
    double maxUnitWeight = 0.0;
    OrderItemNode* item = order->itemsHead;
    while (item) {
        ProductAvlNode* prod = inventory.findProduct(item->productId);
        if (prod && prod->unitWeight > maxUnitWeight) {
            maxUnitWeight = prod->unitWeight;
        }
        item = item->next;
    }
    return maxUnitWeight;
}

bool OrderManager::loadOrdersFromFile(const std::string& filename, const InventoryManager& inventory) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open orders file '" << filename << "'.\n";
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::istringstream iss(trimmed);
        std::string oid, cid;
        if (!(iss >> oid >> cid)) continue;

        CustomerOrderNode* ord = createOrder(oid, cid, true);
        if (!ord) {
            std::cerr << "Warning: Skipped duplicate or invalid order '" << oid << "'.\n";
            continue;
        }

        std::string token;
        while (iss >> token) {
            size_t colonPos = token.find(':');
            if (colonPos == std::string::npos) continue;
            std::string pid = token.substr(0, colonPos);
            std::string qtyStr = token.substr(colonPos + 1);
            int qty = std::atoi(qtyStr.c_str());
            if (!addItemToOrder(oid, pid, qty, inventory)) {
                std::cerr << "Warning: Skipped item " << token << " in order " << oid << ".\n";
            }
        }
    }
    file.close();
    return true;
}

// Display & Status Helpers
void OrderManager::displayPendingQueue() const {
    std::cout << "\n--- PENDING ORDER QUEUE (FRONT -> REAR, Size: " << queueSize << ") ---\n";
    if (!queueFront) {
        std::cout << "Queue is empty.\n";
        return;
    }
    int pos = 1;
    OrderQueueNode* curr = queueFront;
    while (curr) {
        CustomerOrderNode* ord = curr->orderPtr;
        if (ord) {
            std::cout << pos << ". Order " << ord->orderId << " (Customer: " << ord->customerId << ") -> ";
            OrderItemNode* item = ord->itemsHead;
            while (item) {
                std::cout << item->productId << " x" << item->orderedQty;
                if (item->next) std::cout << ", ";
                item = item->next;
            }
            std::cout << "\n";
            ++pos;
        }
        curr = curr->next;
    }
}

void OrderManager::displayOrdersByFilter(bool showCompleted, bool showPending) const {
    std::cout << "\n--- ORDERS LIST ---\n";
    CustomerOrderNode* curr = ordersHead;
    bool any = false;
    while (curr) {
        bool match = (showCompleted && curr->status == ORDER_COMPLETED) ||
            (showPending && curr->status == ORDER_PENDING) ||
            (!showCompleted && !showPending);
        if (match) {
            any = true;
            std::cout << "[" << curr->orderId << "] Customer: " << curr->customerId
                << " | Status: " << orderStatusToString(curr->status);
            if (!curr->assignedRobotId.empty()) {
                std::cout << " | Robot: " << curr->assignedRobotId;
            }
            std::cout << "\n";
            OrderItemNode* item = curr->itemsHead;
            while (item) {
                std::cout << "    - " << item->productId << ": Ordered " << item->orderedQty
                    << ", Delivered " << item->deliveredQty << "\n";
                item = item->next;
            }
        }
        curr = curr->next;
    }
    if (!any) {
        std::cout << "No matching orders found.\n";
    }
}

void OrderManager::refreshDeliveryStatus(CustomerOrderNode* order) {
    if (!order) return;
    bool anyDelivered = false;
    bool allCompleted = true;

    OrderItemNode* item = order->itemsHead;
    while (item) {
        if (item->deliveredQty > 0) {
            anyDelivered = true;
        }
        if (item->deliveredQty < item->orderedQty) {
            allCompleted = false;
        }
        item = item->next;
    }

    if (allCompleted && order->itemsHead != nullptr) {
        order->status = ORDER_COMPLETED;
        order->assignedRobotId = "";
    }
    else if (anyDelivered) {
        order->status = ORDER_PARTIALLY_FULFILLED;
    }
}

void OrderManager::runMenu(const InventoryManager& inventory) {
    while (true) {
        std::cout << "\n=== MODULE 3: CUSTOMER ORDERS ===\n"
            << "1. Create a new customer order\n"
            << "2. Add item(s) to a Pending order\n"
            << "3. Search order by ID\n"
            << "4. Display pending queue (front to rear)\n"
            << "5. Peek front order & queue size\n"
            << "6. Display completed orders\n"
            << "7. Display all orders\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 7);
        if (choice == 0) break;

        if (choice == 1) {
            std::string oid = readValidatedString("Order ID (e.g., O105): ");
            std::string cid = readValidatedString("Customer ID (e.g., CU01): ");
            CustomerOrderNode* created = createOrder(oid, cid, true);
            std::cout << (created ? "Order created and added to pending queue.\n" : "Failed (duplicate ID or invalid input).\n");
        }
        else if (choice == 2) {
            std::string oid = readValidatedString("Order ID: ");
            std::string pid = readValidatedString("Product ID: ");
            int qty = readValidatedInt("Quantity (> 0): ", 1, 100000);
            std::cout << (addItemToOrder(oid, pid, qty, inventory) ? "Item added/merged.\n" : "Failed (check order status or product ID).\n");
        }
        else if (choice == 3) {
            std::string oid = readValidatedString("Order ID: ");
            CustomerOrderNode* ord = findOrder(oid);
            if (!ord) {
                std::cout << "Order not found.\n";
            }
            else {
                std::cout << "Order [" << ord->orderId << "] Customer: " << ord->customerId
                    << " | Status: " << orderStatusToString(ord->status) << "\n";
                OrderItemNode* item = ord->itemsHead;
                while (item) {
                    std::cout << "  - " << item->productId << ": Ordered " << item->orderedQty
                        << ", Delivered " << item->deliveredQty << "\n";
                    item = item->next;
                }
            }
        }
        else if (choice == 4) {
            displayPendingQueue();
        }
        else if (choice == 5) {
            CustomerOrderNode* frontOrd = peekFrontOrder();
            std::cout << "Queue Size: " << queueSize << "\n";
            if (frontOrd) {
                std::cout << "Front Order: " << frontOrd->orderId << " (Customer: " << frontOrd->customerId << ")\n";
            }
            else {
                std::cout << "Front Order: None\n";
            }
        }
        else if (choice == 6) {
            displayOrdersByFilter(true, false);
        }
        else if (choice == 7) {
            displayOrdersByFilter(false, false);
        }
    }
}