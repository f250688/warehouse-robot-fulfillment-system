#include "Module8_Undo.h"

// Initializes a reversible operation node for the LIFO undo stack
UndoStackNode::UndoStackNode(UndoActionType type, UndoStackNode* nxt)
    : actionType(type), oldQuantity(0), newQuantity(0),
    oldPathStatus(PATH_OPEN), oldRobotStatus(ROBOT_AVAILABLE), next(nxt) {
}

UndoManager::UndoManager() : top(nullptr) {}

// Frees every remaining undo record on program exit
UndoManager::~UndoManager() {
    while (top) {
        UndoStackNode* temp = top;
        top = top->next;
        delete temp;
    }
}

// Prints the details of a single undo stack entry
void UndoManager::printNodeSummary(const UndoStackNode* node) const {
    if (!node) {
        std::cout << "Undo stack is empty.\n";
        return;
    }
    if (node->actionType == UNDO_QUANTITY_UPDATE) {
        std::cout << "[Quantity Update] Product: " << node->productId
            << ", Rack: " << node->rackId
            << ", Old Qty: " << node->oldQuantity
            << ", New Qty: " << node->newQuantity << "\n";
    }
    else if (node->actionType == UNDO_BLOCK_PATHWAY) {
        std::cout << "[Block Pathway] Pathway: " << node->locA << " <-> " << node->locB
            << ", Previous Status: " << WarehouseLayout::pathwayStatusToString(node->oldPathStatus) << "\n";
    }
    else if (node->actionType == UNDO_MAINTENANCE_CHANGE) {
        std::cout << "[Robot Maintenance] Robot: " << node->robotId
            << ", Previous Status: " << RobotFleetManager::robotStatusToString(node->oldRobotStatus) << "\n";
    }
}

bool UndoManager::isEmpty() const {
    return top == nullptr;
}

// Pushes a manual rack quantity update onto the undo stack
void UndoManager::recordQuantityUpdate(const std::string& pid, const std::string& rid, int oldQty, int newQty) {
    UndoStackNode* node = new UndoStackNode(UNDO_QUANTITY_UPDATE, top);
    node->productId = pid;
    node->rackId = rid;
    node->oldQuantity = oldQty;
    node->newQuantity = newQty;
    top = node;
}

// Pushes a pathway block action onto the undo stack
void UndoManager::recordBlockPathway(const std::string& a, const std::string& b, PathwayStatus oldSt) {
    UndoStackNode* node = new UndoStackNode(UNDO_BLOCK_PATHWAY, top);
    node->locA = a;
    node->locB = b;
    node->oldPathStatus = oldSt;
    top = node;
}

// Pushes a robot maintenance toggle onto the undo stack
void UndoManager::recordMaintenanceChange(const std::string& rid, RobotStatus oldSt) {
    UndoStackNode* node = new UndoStackNode(UNDO_MAINTENANCE_CHANGE, top);
    node->robotId = rid;
    node->oldRobotStatus = oldSt;
    top = node;
}

// Shows the operation currently at the top of the undo stack
void UndoManager::displayTopOperation() const {
    std::cout << "\n--- MOST RECENT REVERSIBLE OPERATION ---\n";
    printNodeSummary(top);
}

// Pops and deletes the top undo entry without applying it
bool UndoManager::discardTopOperation() {
    if (!top) return false;
    UndoStackNode* temp = top;
    top = top->next;
    delete temp;
    return true;
}

// Reverts the most recent operation if safe, or keeps it on the stack when rejected
bool UndoManager::undoTopOperation(WarehouseLayout& layout, InventoryManager& inventory,
    RobotFleetManager& fleet, std::string& outMessage) {
    outMessage = "";
    if (!top) {
        outMessage = "Nothing to undo.";
        return false;
    }

    // Case 1: Restore rack quantity only if rack still exists and oldQty >= reservedQty
    if (top->actionType == UNDO_QUANTITY_UPDATE) {
        ProductAvlNode* prod = inventory.findProduct(top->productId);
        RackStockNode* rack = inventory.findRackNode(prod, top->rackId);
        if (!prod || !rack) {
            outMessage = "Undo rejected: Rack entry no longer exists.";
            return false;
        }
        if (top->oldQuantity < rack->reservedQty) {
            outMessage = "Undo rejected: Restoring quantity (" + std::to_string(top->oldQuantity) +
                ") would be lower than reserved quantity (" + std::to_string(rack->reservedQty) + ").";
            return false;
        }
        rack->totalQty = top->oldQuantity;
        UndoStackNode* popped = top;
        top = top->next;
        delete popped;
        outMessage = "Undid quantity update: restored " + prod->productId + " @ " +
            rack->rackId + " to " + std::to_string(rack->totalQty) + " units.";
        return true;
    }

    // Case 2: Restore pathway to its exact previous status (OPEN or BLOCKED)
    if (top->actionType == UNDO_BLOCK_PATHWAY) {
        if (!layout.setPathwayStatus(top->locA, top->locB, top->oldPathStatus)) {
            outMessage = "Undo rejected: Pathway could not be restored.";
            return false;
        }
        UndoStackNode* popped = top;
        top = top->next;
        std::string restoredA = popped->locA;
        std::string restoredB = popped->locB;
        PathwayStatus restoredSt = popped->oldPathStatus;
        delete popped;
        outMessage = "Undid pathway block: restored " + restoredA + "-" + restoredB +
            " to " + WarehouseLayout::pathwayStatusToString(restoredSt) + ".";
        return true;
    }

    // Case 3: Restore robot status only if the robot is not currently assigned or charging
    if (top->actionType == UNDO_MAINTENANCE_CHANGE) {
        Robot* r = fleet.findRobot(top->robotId);
        if (!r) {
            outMessage = "Undo rejected: Robot no longer exists.";
            return false;
        }
        if (!r->getAssignedTaskId().empty() ||
            r->getStatus() == ROBOT_ASSIGNED ||
            r->getStatus() == ROBOT_CHARGING) {
            outMessage = "Undo rejected: Robot currently has an active task or is charging.";
            return false;
        }
        r->setStatus(top->oldRobotStatus);
        UndoStackNode* popped = top;
        top = top->next;
        std::string restoredRobot = r->getId();
        delete popped;
        outMessage = "Undid robot maintenance change for " + restoredRobot + ".";
        return true;
    }

    outMessage = "Unknown operation type.";
    return false;
}

void UndoManager::runMenu(WarehouseLayout& layout, InventoryManager& inventory, RobotFleetManager& fleet) {
    while (true) {
        std::cout << "\n=== MODULE 8: OPERATION HISTORY & UNDO ===\n"
            << "1. View most recent operation\n"
            << "2. Undo most recent operation\n"
            << "3. Discard top undo entry\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 3);
        if (choice == 0) break;

        if (choice == 1) {
            displayTopOperation();
        }
        else if (choice == 2) {
            std::string msg;
            bool ok = undoTopOperation(layout, inventory, fleet, msg);
            std::cout << msg << "\n";
        }
        else if (choice == 3) {
            std::cout << (discardTopOperation() ? "Top undo entry discarded.\n" : "Undo stack is empty.\n");
        }
    }
}