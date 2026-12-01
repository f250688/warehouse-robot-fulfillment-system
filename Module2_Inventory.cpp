#include "Module2_Inventory.h"

// Struct Constructors
ReservationRecord::ReservationRecord(const std::string& oid, int qty, ReservationRecord* nxt)
    : orderId(oid), quantity(qty), next(nxt) {
}

RackStockNode::RackStockNode(const std::string& rid, int total, int reserved, RackStockNode* nxt)
    : rackId(rid), totalQty(total), reservedQty(reserved), reservationsHead(nullptr), next(nxt) {
}

int RackStockNode::availableQty() const {
    return totalQty - reservedQty;
}

ProductAvlNode::ProductAvlNode(const std::string& pid, const std::string& pname, double weight, int reorder)
    : productId(pid), name(pname), unitWeight(weight), reorderLevel(reorder),
    height(1), racksHead(nullptr), left(nullptr), right(nullptr) {
}

RackLocationMapNode::RackLocationMapNode(const std::string& rid, const std::string& lid, RackLocationMapNode* nxt)
    : rackId(rid), locationId(lid), next(nxt) {
}

// Constructor & Destructor
InventoryManager::InventoryManager() : root(nullptr), rackMapHead(nullptr) {}

InventoryManager::~InventoryManager() {
    destroyAvl(root);
    root = nullptr;

    RackLocationMapNode* mCurr = rackMapHead;
    while (mCurr) {
        RackLocationMapNode* nextM = mCurr->next;
        delete mCurr;
        mCurr = nextM;
    }
    rackMapHead = nullptr;
}

// AVL Private Helpers
int InventoryManager::getHeight(ProductAvlNode* node) const {
    return node ? node->height : 0;
}

int InventoryManager::getBalanceFactor(ProductAvlNode* node) const {
    return node ? (getHeight(node->left) - getHeight(node->right)) : 0;
}

void InventoryManager::updateHeight(ProductAvlNode* node) {
    if (!node) return;
    int lh = getHeight(node->left);
    int rh = getHeight(node->right);
    node->height = 1 + (lh > rh ? lh : rh);
}

ProductAvlNode* InventoryManager::rotateRight(ProductAvlNode* y) {
    ProductAvlNode* x = y->left;
    ProductAvlNode* T2 = x->right;
    x->right = y;
    y->left = T2;
    updateHeight(y);
    updateHeight(x);
    return x;
}

ProductAvlNode* InventoryManager::rotateLeft(ProductAvlNode* x) {
    ProductAvlNode* y = x->right;
    ProductAvlNode* T2 = y->left;
    y->left = x;
    x->right = T2;
    updateHeight(x);
    updateHeight(y);
    return y;
}

ProductAvlNode* InventoryManager::balanceNode(ProductAvlNode* node) {
    if (!node) return nullptr;
    updateHeight(node);
    int bf = getBalanceFactor(node);

    if (bf > 1) {
        if (getBalanceFactor(node->left) < 0) {
            node->left = rotateLeft(node->left);
        }
        return rotateRight(node);
    }
    if (bf < -1) {
        if (getBalanceFactor(node->right) > 0) {
            node->right = rotateRight(node->right);
        }
        return rotateLeft(node);
    }
    return node;
}

ProductAvlNode* InventoryManager::findMinNode(ProductAvlNode* node) const {
    ProductAvlNode* curr = node;
    while (curr && curr->left) curr = curr->left;
    return curr;
}

ProductAvlNode* InventoryManager::insertAvl(ProductAvlNode* node, const std::string& pid, const std::string& pname,
    double weight, int reorder, bool& inserted) {
    if (!node) {
        inserted = true;
        return new ProductAvlNode(pid, pname, weight, reorder);
    }
    if (pid < node->productId) {
        node->left = insertAvl(node->left, pid, pname, weight, reorder, inserted);
    }
    else if (pid > node->productId) {
        node->right = insertAvl(node->right, pid, pname, weight, reorder, inserted);
    }
    else {
        inserted = false;
        return node;
    }
    return balanceNode(node);
}

void InventoryManager::clearRackList(RackStockNode* head) {
    while (head) {
        ReservationRecord* res = head->reservationsHead;
        while (res) {
            ReservationRecord* nextRes = res->next;
            delete res;
            res = nextRes;
        }
        RackStockNode* nextRack = head->next;
        delete head;
        head = nextRack;
    }
}

bool InventoryManager::hasAnyReservation(RackStockNode* rackHead) const {
    RackStockNode* r = rackHead;
    while (r) {
        if (r->reservedQty > 0 || r->reservationsHead != nullptr) return true;
        r = r->next;
    }
    return false;
}

ProductAvlNode* InventoryManager::deleteAvl(ProductAvlNode* node, const std::string& pid, bool& deleted, const char*& failReason) {
    if (!node) {
        deleted = false;
        failReason = "Product not found.";
        return nullptr;
    }
    if (pid < node->productId) {
        node->left = deleteAvl(node->left, pid, deleted, failReason);
    }
    else if (pid > node->productId) {
        node->right = deleteAvl(node->right, pid, deleted, failReason);
    }
    else {
        if (hasAnyReservation(node->racksHead)) {
            deleted = false;
            failReason = "Cannot delete product while active reservations exist.";
            return node;
        }

        deleted = true;
        if (!node->left || !node->right) {
            ProductAvlNode* child = node->left ? node->left : node->right;
            clearRackList(node->racksHead);
            delete node;
            return child;
        }

        ProductAvlNode* successor = findMinNode(node->right);
        std::string succId = successor->productId;
        std::string succName = successor->name;
        double succWeight = successor->unitWeight;
        int succReorder = successor->reorderLevel;
        RackStockNode* succRacks = successor->racksHead;

        successor->productId = node->productId;
        successor->name = node->name;
        successor->unitWeight = node->unitWeight;
        successor->reorderLevel = node->reorderLevel;
        successor->racksHead = node->racksHead;

        node->productId = succId;
        node->name = succName;
        node->unitWeight = succWeight;
        node->reorderLevel = succReorder;
        node->racksHead = succRacks;

        node->right = deleteAvl(node->right, pid, deleted, failReason);
    }
    return balanceNode(node);
}

void InventoryManager::destroyAvl(ProductAvlNode* node) {
    if (!node) return;
    destroyAvl(node->left);
    destroyAvl(node->right);
    clearRackList(node->racksHead);
    delete node;
}

void InventoryManager::sumStockRecursive(ProductAvlNode* node, int& totalStock, int& availableStock) const {
    if (!node) return;
    sumStockRecursive(node->left, totalStock, availableStock);
    RackStockNode* r = node->racksHead;
    while (r) {
        totalStock += r->totalQty;
        availableStock += r->availableQty();
        r = r->next;
    }
    sumStockRecursive(node->right, totalStock, availableStock);
}

void InventoryManager::displayLowStockRecursive(ProductAvlNode* node, int& count) const {
    if (!node) return;
    displayLowStockRecursive(node->left, count);
    int avail = getAvailableStockForProduct(node->productId);
    if (avail < node->reorderLevel) {
        std::cout << "  - [" << node->productId << "] " << node->name
            << " | Available: " << avail
            << " | Reorder Level: " << node->reorderLevel << "\n";
        ++count;
    }
    displayLowStockRecursive(node->right, count);
}

void InventoryManager::displayAllProductsRecursive(ProductAvlNode* node) const {
    if (!node) return;
    displayAllProductsRecursive(node->left);
    std::cout << "  [" << node->productId << "] " << node->name
        << " | Weight: " << node->unitWeight << " kg"
        << " | Reorder: " << node->reorderLevel
        << " | Avail: " << getAvailableStockForProduct(node->productId) << "\n";
    displayAllProductsRecursive(node->right);
}

void InventoryManager::addReservationRecord(RackStockNode* rack, const std::string& orderId, int qty) {
    if (!rack || qty <= 0) return;
    ReservationRecord* curr = rack->reservationsHead;
    while (curr) {
        if (curr->orderId == orderId) {
            curr->quantity += qty;
            rack->reservedQty += qty;
            return;
        }
        curr = curr->next;
    }
    rack->reservationsHead = new ReservationRecord(orderId, qty, rack->reservationsHead);
    rack->reservedQty += qty;
}

// Public Inventory Operations
bool InventoryManager::registerRackMapping(const std::string& rackId, const std::string& locationId, const WarehouseLayout& layout) {
    if (rackId.empty() || locationId.empty()) return false;
    LocationNode* loc = layout.findLocation(locationId);
    if (!loc || loc->type != LOC_RACK) return false;

    RackLocationMapNode* curr = rackMapHead;
    while (curr) {
        if (curr->rackId == rackId) return false;
        curr = curr->next;
    }
    rackMapHead = new RackLocationMapNode(rackId, locationId, rackMapHead);
    return true;
}

std::string InventoryManager::getRackLocationId(const std::string& rackId) const {
    RackLocationMapNode* curr = rackMapHead;
    while (curr) {
        if (curr->rackId == rackId) return curr->locationId;
        curr = curr->next;
    }
    return "";
}

bool InventoryManager::doesRackExist(const std::string& rackId) const {
    return !getRackLocationId(rackId).empty();
}

bool InventoryManager::loadRacksFromFile(const std::string& filename, const WarehouseLayout& layout) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open racks file '" << filename << "'.\n";
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        std::istringstream iss(trimmed);
        std::string rid, lid;
        if (!(iss >> rid >> lid)) continue;
        if (!registerRackMapping(rid, lid, layout)) {
            std::cerr << "Warning: Skipped invalid/duplicate rack '" << rid << "' at '" << lid << "'.\n";
        }
    }
    file.close();
    return true;
}

bool InventoryManager::loadProductsFromFile(const std::string& filename) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open products file '" << filename << "'.\n";
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        std::istringstream iss(trimmed);
        std::string pid, name;
        double weight = 0.0;
        int reorder = 0;
        if (!(iss >> pid >> weight >> reorder)) continue;
        std::getline(iss, name);
        name = trimWhitespace(name);
        if (name.empty()) name = pid;
        if (!insertProduct(pid, name, weight, reorder)) {
            std::cerr << "Warning: Skipped duplicate/invalid product '" << pid << "'.\n";
        }
    }
    file.close();
    return true;
}

bool InventoryManager::loadInventoryFromFile(const std::string& filename) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open inventory file '" << filename << "'.\n";
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        std::istringstream iss(trimmed);
        std::string pid, rid;
        int totalQty = 0;
        if (!(iss >> pid >> rid >> totalQty)) continue;
        if (!addRackEntry(pid, rid, totalQty)) {
            std::cerr << "Warning: Skipped inventory entry " << pid << " @ " << rid << ".\n";
        }
    }
    file.close();
    return true;
}

bool InventoryManager::insertProduct(const std::string& pid, const std::string& name, double unitWeight, int reorderLevel) {
    if (pid.empty() || unitWeight <= 0.0 || reorderLevel < 0) return false;
    bool inserted = false;
    root = insertAvl(root, pid, name, unitWeight, reorderLevel, inserted);
    return inserted;
}

bool InventoryManager::deleteProduct(const std::string& pid, const char*& outReason) {
    bool deleted = false;
    outReason = nullptr;
    root = deleteAvl(root, pid, deleted, outReason);
    return deleted;
}

ProductAvlNode* InventoryManager::findProduct(const std::string& pid) const {
    ProductAvlNode* curr = root;
    while (curr) {
        if (pid == curr->productId) return curr;
        curr = (pid < curr->productId) ? curr->left : curr->right;
    }
    return nullptr;
}

RackStockNode* InventoryManager::findRackNode(ProductAvlNode* prod, const std::string& rackId) const {
    if (!prod) return nullptr;
    RackStockNode* curr = prod->racksHead;
    while (curr) {
        if (curr->rackId == rackId) return curr;
        curr = curr->next;
    }
    return nullptr;
}

bool InventoryManager::addRackEntry(const std::string& pid, const std::string& rackId, int initialTotalQty) {
    if (initialTotalQty < 0 || !doesRackExist(rackId)) return false;
    ProductAvlNode* prod = findProduct(pid);
    if (!prod || findRackNode(prod, rackId) != nullptr) return false;
    prod->racksHead = new RackStockNode(rackId, initialTotalQty, 0, prod->racksHead);
    return true;
}

bool InventoryManager::updateRackQuantity(const std::string& pid, const std::string& rackId, int newTotalQty,
    int* outOldTotal) {
    ProductAvlNode* prod = findProduct(pid);
    RackStockNode* rack = findRackNode(prod, rackId);
    if (!prod || !rack) return false;
    if (newTotalQty < 0 || newTotalQty < rack->reservedQty) return false;
    if (outOldTotal) *outOldTotal = rack->totalQty;
    rack->totalQty = newTotalQty;
    return true;
}

bool InventoryManager::removeRackEntry(const std::string& pid, const std::string& rackId) {
    ProductAvlNode* prod = findProduct(pid);
    if (!prod || !prod->racksHead) return false;

    RackStockNode* curr = prod->racksHead;
    RackStockNode* prev = nullptr;
    while (curr) {
        if (curr->rackId == rackId) {
            if (curr->totalQty != 0 || curr->reservedQty != 0) return false;
            if (prev) prev->next = curr->next;
            else prod->racksHead = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void InventoryManager::displayProductRacks(const std::string& pid) const {
    ProductAvlNode* prod = findProduct(pid);
    if (!prod) {
        std::cout << "Product '" << pid << "' not found.\n";
        return;
    }
    std::cout << "Product [" << prod->productId << "] " << prod->name
        << " (Unit Weight: " << prod->unitWeight << " kg, Reorder Level: " << prod->reorderLevel << ")\n";
    RackStockNode* r = prod->racksHead;
    if (!r) {
        std::cout << "  No racks assigned to this product.\n";
        return;
    }
    while (r) {
        std::cout << "  Rack " << r->rackId << " (" << getRackLocationId(r->rackId) << ")"
            << " -> Total: " << r->totalQty
            << ", Reserved: " << r->reservedQty
            << ", Available: " << r->availableQty() << "\n";
        r = r->next;
    }
}

int InventoryManager::getTotalStockForProduct(const std::string& pid) const {
    ProductAvlNode* prod = findProduct(pid);
    if (!prod) return 0;
    int sum = 0;
    RackStockNode* r = prod->racksHead;
    while (r) {
        sum += r->totalQty;
        r = r->next;
    }
    return sum;
}

int InventoryManager::getAvailableStockForProduct(const std::string& pid) const {
    ProductAvlNode* prod = findProduct(pid);
    if (!prod) return 0;
    int sum = 0;
    RackStockNode* r = prod->racksHead;
    while (r) {
        sum += r->availableQty();
        r = r->next;
    }
    return sum;
}

void InventoryManager::displayWarehouseStockSummary() const {
    int totalStock = 0;
    int availableStock = 0;
    sumStockRecursive(root, totalStock, availableStock);
    std::cout << "Total Warehouse Stock: " << totalStock << " units\n"
        << "Total Available Stock: " << availableStock << " units\n";
}

void InventoryManager::displayProductsBelowReorderLevel() const {
    std::cout << "\n--- PRODUCTS BELOW REORDER LEVEL ---\n";
    int count = 0;
    displayLowStockRecursive(root, count);
    if (count == 0) {
        std::cout << "All products are at or above their reorder level.\n";
    }
}

bool InventoryManager::allocateProductFromRacks(const std::string& pid, int requestedQty,
    const std::string& referenceLocationId,
    const WarehouseLayout& layout,
    RackAllocationItem*& outAllocations, int& outCount) const {
    outAllocations = nullptr;
    outCount = 0;

    if (requestedQty <= 0) return true;
    ProductAvlNode* prod = findProduct(pid);
    if (!prod) return false;
    if (getAvailableStockForProduct(pid) < requestedQty) return false;

    int rackCount = 0;
    RackStockNode* rCurr = prod->racksHead;
    while (rCurr) { ++rackCount; rCurr = rCurr->next; }
    if (rackCount == 0) return false;

    std::string* candRackId = new std::string[rackCount];
    std::string* candLocId = new std::string[rackCount];
    int* candAvail = new int[rackCount];
    int* candDist = new int[rackCount];
    bool* candUsed = new bool[rackCount];
    int validCount = 0;

    rCurr = prod->racksHead;
    while (rCurr) {
        int avail = rCurr->availableQty();
        std::string locId = getRackLocationId(rCurr->rackId);
        std::string* path = nullptr;
        int pathLen = 0;
        int dist = 0;
        if (avail > 0 && !locId.empty() &&
            layout.findShortestRoute(referenceLocationId, locId, path, pathLen, dist)) {
            delete[] path;
            candRackId[validCount] = rCurr->rackId;
            candLocId[validCount] = locId;
            candAvail[validCount] = avail;
            candDist[validCount] = dist;
            candUsed[validCount] = false;
            ++validCount;
        }
        rCurr = rCurr->next;
    }

    int remaining = requestedQty;
    outAllocations = new RackAllocationItem[validCount];

    while (remaining > 0) {
        bool anyFullSupplier = false;
        for (int i = 0; i < validCount; ++i) {
            if (!candUsed[i] && candAvail[i] >= remaining) {
                anyFullSupplier = true;
                break;
            }
        }

        int bestIdx = -1;
        for (int i = 0; i < validCount; ++i) {
            if (candUsed[i]) continue;
            if (anyFullSupplier && candAvail[i] < remaining) continue;

            if (bestIdx == -1) {
                bestIdx = i;
            }
            else if (candDist[i] < candDist[bestIdx]) {
                bestIdx = i;
            }
            else if (candDist[i] == candDist[bestIdx]) {
                if (candAvail[i] > candAvail[bestIdx]) {
                    bestIdx = i;
                }
                else if (candAvail[i] == candAvail[bestIdx] && candRackId[i] < candRackId[bestIdx]) {
                    bestIdx = i;
                }
            }
        }

        if (bestIdx == -1) {
            delete[] candRackId;
            delete[] candLocId;
            delete[] candAvail;
            delete[] candDist;
            delete[] candUsed;
            delete[] outAllocations;
            outAllocations = nullptr;
            outCount = 0;
            return false;
        }

        int takeQty = (candAvail[bestIdx] < remaining) ? candAvail[bestIdx] : remaining;
        outAllocations[outCount].rackId = candRackId[bestIdx];
        outAllocations[outCount].locationId = candLocId[bestIdx];
        outAllocations[outCount].allocatedQty = takeQty;
        outAllocations[outCount].distanceFromRef = candDist[bestIdx];
        ++outCount;

        candUsed[bestIdx] = true;
        remaining -= takeQty;
    }

    delete[] candRackId;
    delete[] candLocId;
    delete[] candAvail;
    delete[] candDist;
    delete[] candUsed;
    return true;
}

bool InventoryManager::reserveStock(const std::string& orderId, const std::string& pid, const std::string& rackId, int qty) {
    if (qty <= 0) return false;
    ProductAvlNode* prod = findProduct(pid);
    RackStockNode* rack = findRackNode(prod, rackId);
    if (!prod || !rack || rack->availableQty() < qty) return false;
    addReservationRecord(rack, orderId, qty);
    return true;
}

bool InventoryManager::releaseReservationForOrder(const std::string& orderId, const std::string& pid, const std::string& rackId) {
    ProductAvlNode* prod = findProduct(pid);
    RackStockNode* rack = findRackNode(prod, rackId);
    if (!prod || !rack) return false;

    ReservationRecord* curr = rack->reservationsHead;
    ReservationRecord* prev = nullptr;
    while (curr) {
        if (curr->orderId == orderId) {
            rack->reservedQty -= curr->quantity;
            if (rack->reservedQty < 0) rack->reservedQty = 0;
            if (prev) prev->next = curr->next;
            else rack->reservationsHead = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

bool InventoryManager::collectReservedStock(const std::string& orderId, const std::string& pid, const std::string& rackId, int qty) {
    if (qty <= 0) return false;
    ProductAvlNode* prod = findProduct(pid);
    RackStockNode* rack = findRackNode(prod, rackId);
    if (!prod || !rack || rack->totalQty < qty || rack->reservedQty < qty) return false;

    ReservationRecord* curr = rack->reservationsHead;
    ReservationRecord* prev = nullptr;
    while (curr) {
        if (curr->orderId == orderId) {
            if (curr->quantity < qty) return false;
            curr->quantity -= qty;
            rack->reservedQty -= qty;
            rack->totalQty -= qty;
            if (curr->quantity == 0) {
                if (prev) prev->next = curr->next;
                else rack->reservationsHead = curr->next;
                delete curr;
            }
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void InventoryManager::runMenu() {
    while (true) {
        std::cout << "\n=== MODULE 2: PRODUCT INVENTORY & RACKS ===\n"
            << "1. Display all products\n"
            << "2. Insert a new product\n"
            << "3. Delete a product\n"
            << "4. Search product & view racks\n"
            << "5. Add rack entry to product\n"
            << "6. Manual rack quantity update\n"
            << "7. Remove empty rack entry\n"
            << "8. Warehouse stock totals\n"
            << "9. Products below reorder level\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 9);
        if (choice == 0) break;

        if (choice == 1) {
            std::cout << "\n--- CATALOG (IN-ORDER AVL) ---\n";
            displayAllProductsRecursive(root);
        }
        else if (choice == 2) {
            std::string pid = readValidatedString("Product ID (e.g., P101): ");
            std::string name = readValidatedString("Product Name: ");
            double w = 0.0;
            std::cout << "Unit Weight (kg, > 0): ";
            while (!(std::cin >> w) || w <= 0.0) {
                std::cout << "Enter a positive weight: ";
                std::cin.clear();
                std::cin.ignore(10000, '\n');
            }
            std::cin.ignore(10000, '\n');
            int reorder = readValidatedInt("Reorder Level (>= 0): ", 0, 1000000);
            std::cout << (insertProduct(pid, name, w, reorder) ? "Product inserted.\n" : "Insert failed (duplicate/invalid).\n");
        }
        else if (choice == 3) {
            std::string pid = readValidatedString("Product ID to delete: ");
            const char* reason = nullptr;
            if (deleteProduct(pid, reason)) std::cout << "Product deleted.\n";
            else std::cout << "Delete failed: " << (reason ? reason : "Error") << "\n";
        }
        else if (choice == 4) {
            std::string pid = readValidatedString("Product ID: ");
            displayProductRacks(pid);
        }
        else if (choice == 5) {
            std::string pid = readValidatedString("Product ID: ");
            std::string rid = readValidatedString("Rack ID (e.g., RK01): ");
            int qty = readValidatedInt("Initial Total Quantity (>= 0): ", 0, 1000000);
            std::cout << (addRackEntry(pid, rid, qty) ? "Rack entry added.\n" : "Failed (check rack in racks.txt / duplicate).\n");
        }
        else if (choice == 6) {
            std::string pid = readValidatedString("Product ID: ");
            std::string rid = readValidatedString("Rack ID: ");
            int newQty = readValidatedInt("New Total Quantity: ", 0, 1000000);
            std::cout << (updateRackQuantity(pid, rid, newQty) ? "Quantity updated.\n" : "Update failed (check reserved qty).\n");
        }
        else if (choice == 7) {
            std::string pid = readValidatedString("Product ID: ");
            std::string rid = readValidatedString("Rack ID: ");
            std::cout << (removeRackEntry(pid, rid) ? "Rack entry removed.\n" : "Remove failed (total & reserved must be 0).\n");
        }
        else if (choice == 8) {
            displayWarehouseStockSummary();
        }
        else if (choice == 9) {
            displayProductsBelowReorderLevel();
        }
    }
}