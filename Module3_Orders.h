#ifndef MODULE3_ORDERS_H
#define MODULE3_ORDERS_H

#include "WarehouseCommon.h"
#include "Module2_Inventory.h"

// Node inside an order's linked list of requested items
struct OrderItemNode {
    std::string productId;
    int orderedQty;
    int deliveredQty;
    OrderItemNode* next;

    OrderItemNode(const std::string& pid, int reqQty, int delivQty = 0, OrderItemNode* nxt = nullptr);
};

// Main customer order record stored in a singly linked list
struct CustomerOrderNode {
    std::string orderId;
    std::string customerId;
    OrderStatus status;
    std::string assignedRobotId;
    OrderItemNode* itemsHead;
    CustomerOrderNode* next;

    CustomerOrderNode(const std::string& oid, const std::string& cid, OrderStatus st = ORDER_PENDING,
        CustomerOrderNode* nxt = nullptr);
};

// FIFO queue node holding pointers to Pending orders in arrival order
struct OrderQueueNode {
    CustomerOrderNode* orderPtr;
    OrderQueueNode* next;

    OrderQueueNode(CustomerOrderNode* ord, OrderQueueNode* nxt = nullptr);
};

class OrderManager {
private:
    CustomerOrderNode* ordersHead;
    OrderQueueNode* queueFront;
    OrderQueueNode* queueRear;
    int queueSize;

    // Appends a newly created order to the main linked list
    void appendToMainList(CustomerOrderNode* newOrder);
    // Frees all item nodes belonging to a single order
    void clearOrderItems(OrderItemNode* head);

public:
    OrderManager();
    ~OrderManager();

    // Converts an OrderStatus enum into readable text
    static std::string orderStatusToString(OrderStatus st);

    // Search helpers for orders, order items, and queue membership
    CustomerOrderNode* findOrder(const std::string& orderId) const;
    OrderItemNode* findOrderItem(CustomerOrderNode* order, const std::string& productId) const;
    bool isInQueue(const std::string& orderId) const;

    // Queue management operations (FCFS order)
    bool enqueuePendingOrder(CustomerOrderNode* order);
    bool pushOrderToFrontOfQueue(CustomerOrderNode* order);
    bool removeOrderFromQueue(const std::string& orderId);

    CustomerOrderNode* peekFrontOrder() const;
    // Returns the front node pointer so callers can traverse the queue without removing skipped orders
    OrderQueueNode* getQueueFront() const { return queueFront; }
    int getQueueSize() const;

    // Order creation, item merging, and weight calculations
    CustomerOrderNode* createOrder(const std::string& orderId, const std::string& customerId,
        bool autoEnqueue = true);
    bool addItemToOrder(const std::string& orderId, const std::string& productId, int quantity,
        const InventoryManager& inventory);

    double calculateOrderTotalWeight(const CustomerOrderNode* order, const InventoryManager& inventory) const;
    double getHeaviestUnitWeightInOrder(const CustomerOrderNode* order, const InventoryManager& inventory) const;

    // Loads orders and their items from orders.txt
    bool loadOrdersFromFile(const std::string& filename, const InventoryManager& inventory);

    // Display and delivery status updates
    void displayPendingQueue() const;
    void displayOrdersByFilter(bool showCompleted, bool showPending) const;
    void refreshDeliveryStatus(CustomerOrderNode* order);

    void runMenu(const InventoryManager& inventory);
};

#endif