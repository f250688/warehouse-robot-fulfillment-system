#ifndef MODULE6_EXECUTION_H
#define MODULE6_EXECUTION_H

#include "WarehouseCommon.h"
#include "Module1_Layout.h"
#include "Module2_Inventory.h"
#include "Module3_Orders.h"
#include "Module4_Robots.h"
#include "Module5_Planning.h"

// Stored active assignment record so the user can execute trips one by one
struct ActiveAssignmentNode {
    std::string orderId;
    PickingPlan plan;
    int nextTripIndex;
    ActiveAssignmentNode* next;

    ActiveAssignmentNode(const std::string& oid, PickingPlan& srcPlan, ActiveAssignmentNode* nxt = nullptr);
};

class ExecutionManager {
private:
    ActiveAssignmentNode* activeHead;

    PickingTripNode* getTripByNumber(PickingPlan& plan, int tripNum) const;
    bool isPlannedRouteStillOpen(const PlanStopNode* stop, const WarehouseLayout& layout) const;

public:
    ExecutionManager();
    ~ExecutionManager();

    ActiveAssignmentNode* findAssignment(const std::string& orderId) const;
    void registerAssignment(const std::string& orderId, PickingPlan& plan);
    void removeAssignment(const std::string& orderId);

    bool recalculateRoutes(ActiveAssignmentNode* assignment, const WarehouseLayout& layout,
        const Robot* robot, std::string& outMessage) const;

    bool executeNextTrip(const std::string& orderId, WarehouseLayout& layout, InventoryManager& inventory,
        OrderManager& orders, RobotFleetManager& fleet, PickingPlanner& planner,
        std::string& outStatusMsg);

    bool cancelAssignment(const std::string& orderId, InventoryManager& inventory,
        OrderManager& orders, RobotFleetManager& fleet, PickingPlanner& planner);

    void runExecutionConsole(const std::string& orderId, WarehouseLayout& layout,
        InventoryManager& inventory, OrderManager& orders,
        RobotFleetManager& fleet, PickingPlanner& planner);
};

#endif