#ifndef MODULE8_UNDO_H
#define MODULE8_UNDO_H

#include "WarehouseCommon.h"
#include "Module1_Layout.h"
#include "Module2_Inventory.h"
#include "Module4_Robots.h"

// Node in the manual LIFO Undo stack
struct UndoStackNode {
    UndoActionType actionType;

    // Fields for manual quantity update (Module 2)
    std::string productId;
    std::string rackId;
    int oldQuantity;
    int newQuantity;

    // Fields for block pathway (Module 1)
    std::string locA;
    std::string locB;
    PathwayStatus oldPathStatus;

    // Fields for robot maintenance change (Module 4)
    std::string robotId;
    RobotStatus oldRobotStatus;

    UndoStackNode* next;

    UndoStackNode(UndoActionType type, UndoStackNode* nxt = nullptr);
};

class UndoManager {
private:
    UndoStackNode* top;

    void printNodeSummary(const UndoStackNode* node) const;

public:
    UndoManager();
    ~UndoManager();

    bool isEmpty() const;

    void recordQuantityUpdate(const std::string& pid, const std::string& rid, int oldQty, int newQty);
    void recordBlockPathway(const std::string& a, const std::string& b, PathwayStatus oldSt);
    void recordMaintenanceChange(const std::string& rid, RobotStatus oldSt);

    void displayTopOperation() const;
    bool discardTopOperation();
    bool undoTopOperation(WarehouseLayout& layout, InventoryManager& inventory,
        RobotFleetManager& fleet, std::string& outMessage);

    void runMenu(WarehouseLayout& layout, InventoryManager& inventory, RobotFleetManager& fleet);
};

#endif