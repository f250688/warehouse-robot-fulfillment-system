#ifndef MODULE2_INVENTORY_H
#define MODULE2_INVENTORY_H

#include "WarehouseCommon.h"
#include "Module1_Layout.h"

// Tracks how many units of a product are reserved by a specific customer order
struct ReservationRecord {
    std::string orderId;
    int quantity;
    ReservationRecord* next;

    ReservationRecord(const std::string& oid, int qty, ReservationRecord* nxt = nullptr);
};

// Node in a product's linked list of storage racks
struct RackStockNode {
    std::string rackId;
    int totalQty;
    int reservedQty;
    ReservationRecord* reservationsHead;
    RackStockNode* next;

    RackStockNode(const std::string& rid, int total, int reserved = 0, RackStockNode* nxt = nullptr);
    int availableQty() const;
};

// AVL Tree node representing a unique product and pointing to its linked list of racks
struct ProductAvlNode {
    std::string productId;
    std::string name;
    double unitWeight;
    int reorderLevel;
    int height;
    RackStockNode* racksHead;
    ProductAvlNode* left;
    ProductAvlNode* right;

    ProductAvlNode(const std::string& pid, const std::string& pname, double weight, int reorder);
};

// Tracks rack-to-location mappings from racks.txt
struct RackLocationMapNode {
    std::string rackId;
    std::string locationId;
    RackLocationMapNode* next;

    RackLocationMapNode(const std::string& rid, const std::string& lid, RackLocationMapNode* nxt = nullptr);
};

// Output struct for deterministic rack allocation
struct RackAllocationItem {
    std::string rackId;
    std::string locationId;
    int allocatedQty;
    int distanceFromRef;
};

class InventoryManager {
private:
    ProductAvlNode* root;
    RackLocationMapNode* rackMapHead;

    // AVL balancing and memory cleanup helpers
    int getHeight(ProductAvlNode* node) const;
    int getBalanceFactor(ProductAvlNode* node) const;
    void updateHeight(ProductAvlNode* node);
    ProductAvlNode* rotateRight(ProductAvlNode* y);
    ProductAvlNode* rotateLeft(ProductAvlNode* x);
    ProductAvlNode* balanceNode(ProductAvlNode* node);
    ProductAvlNode* findMinNode(ProductAvlNode* node) const;

    ProductAvlNode* insertAvl(ProductAvlNode* node, const std::string& pid, const std::string& pname,
        double weight, int reorder, bool& inserted);
    void clearRackList(RackStockNode* head);
    bool hasAnyReservation(RackStockNode* rackHead) const;
    ProductAvlNode* deleteAvl(ProductAvlNode* node, const std::string& pid, bool& deleted, const char*& failReason);
    void destroyAvl(ProductAvlNode* node);

    // Recursive tree traversal helpers for stock totals, low stock, and catalog display
    void sumStockRecursive(ProductAvlNode* node, int& totalStock, int& availableStock) const;
    void displayLowStockRecursive(ProductAvlNode* node, int& count) const;
    void displayAllProductsRecursive(ProductAvlNode* node) const;
    void addReservationRecord(RackStockNode* rack, const std::string& orderId, int qty);

public:
    InventoryManager();
    ~InventoryManager();

    // Rack-to-location registration and lookup
    bool registerRackMapping(const std::string& rackId, const std::string& locationId, const WarehouseLayout& layout);
    std::string getRackLocationId(const std::string& rackId) const;
    bool doesRackExist(const std::string& rackId) const;

    // File loading routines
    bool loadRacksFromFile(const std::string& filename, const WarehouseLayout& layout);
    bool loadProductsFromFile(const std::string& filename);
    bool loadInventoryFromFile(const std::string& filename);

    // Product AVL and rack list management
    bool insertProduct(const std::string& pid, const std::string& name, double unitWeight, int reorderLevel);
    bool deleteProduct(const std::string& pid, const char*& outReason);
    ProductAvlNode* findProduct(const std::string& pid) const;
    RackStockNode* findRackNode(ProductAvlNode* prod, const std::string& rackId) const;

    bool addRackEntry(const std::string& pid, const std::string& rackId, int initialTotalQty = 0);
    bool updateRackQuantity(const std::string& pid, const std::string& rackId, int newTotalQty,
        int* outOldTotal = nullptr);
    bool removeRackEntry(const std::string& pid, const std::string& rackId);

    // Stock reporting and catalog display
    void displayProductRacks(const std::string& pid) const;
    int getTotalStockForProduct(const std::string& pid) const;
    int getAvailableStockForProduct(const std::string& pid) const;
    void displayWarehouseStockSummary() const;
    void displayProductsBelowReorderLevel() const;

    // Prints all products in sorted ProductID order using in-order AVL traversal
    void displayAllProducts() const {
        std::cout << "\n--- CATALOG (IN-ORDER AVL) ---\n";
        displayAllProductsRecursive(root);
    }

    // Deterministic rack allocation and order reservation operations
    bool allocateProductFromRacks(const std::string& pid, int requestedQty,
        const std::string& referenceLocationId,
        const WarehouseLayout& layout,
        RackAllocationItem*& outAllocations, int& outCount) const;

    bool reserveStock(const std::string& orderId, const std::string& pid, const std::string& rackId, int qty);
    bool releaseReservationForOrder(const std::string& orderId, const std::string& pid, const std::string& rackId);
    bool collectReservedStock(const std::string& orderId, const std::string& pid, const std::string& rackId, int qty);

    void runMenu();
};

#endif