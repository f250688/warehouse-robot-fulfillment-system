#ifndef MODULE5_PLANNING_H
#define MODULE5_PLANNING_H

#include "WarehouseCommon.h"
#include "Module1_Layout.h"
#include "Module2_Inventory.h"
#include "Module3_Orders.h"
#include "Module4_Robots.h"

// A single stop inside a planned trip (either visiting a rack to pick units or unloading at a packing station)
struct PlanStopNode {
    bool isPackingStop;
    std::string rackId;
    std::string locationId;
    std::string productId;
    int quantity;
    double unitWeight;
    bool collected;
    std::string* routeSeq;
    int routeLen;
    int legDistance;
    double legBatteryCost;
    PlanStopNode* next;

    PlanStopNode(bool packing, const std::string& rId, const std::string& locId,
        const std::string& pId, int qty, double w, PlanStopNode* nxt = nullptr);
    ~PlanStopNode();
};

// Represents one trip within a picking plan
struct PickingTripNode {
    int tripNumber;
    std::string startLocationId;
    std::string packingStationId;
    int totalDistance;
    double totalWeight;
    double estimatedBattery;
    PlanStopNode* stopsHead;
    PickingTripNode* next;

    PickingTripNode(int num, const std::string& startLoc, PickingTripNode* nxt = nullptr);
    ~PickingTripNode();
};

// Complete generated picking plan for a candidate order and robot
struct PickingPlan {
    std::string orderId;
    std::string robotId;
    int tripCount;
    int totalDistance;
    double totalEstimatedBattery;
    PickingTripNode* tripsHead;

    PickingPlan(const std::string& oid = "", const std::string& rid = "");
    ~PickingPlan();

    void clear();
    void appendTrip(PickingTripNode* trip);
};

// Internal unit-level task entry generated from Module 2 rack allocations before splitting into trips
struct PlannedUnitTask {
    std::string rackId;
    std::string locationId;
    std::string productId;
    int remainingQty;
    double unitWeight;
};

class PickingPlanner {
private:
    bool findNearestPackingUsingLayout(const std::string& fromLocId, const WarehouseLayout& layout,
        std::string& outPackingId, std::string*& outRoute,
        int& outRouteLen, int& outDist) const;
    void appendStop(PickingTripNode* trip, PlanStopNode* stop) const;
    bool finalizeTripToPacking(PickingTripNode* trip, const std::string& currLoc, double currentLoadKg,
        const Robot* robot, const WarehouseLayout& layout) const;

public:
    bool checkOrderStockAvailability(const CustomerOrderNode* order, const InventoryManager& inventory,
        std::string& outShortageReason) const;

    bool buildPlanForRobot(const CustomerOrderNode* order, const Robot* robot,
        const InventoryManager& inventory, const WarehouseLayout& layout,
        PickingPlan& outPlan, std::string& outFailReason) const;

    void displayPickingPlan(const PickingPlan& plan) const;

    bool commitPlanAndAssign(PickingPlan& plan, CustomerOrderNode* order, RobotFleetManager& fleet,
        InventoryManager& inventory);

    void releaseUncollectedReservationsForOrder(const PickingPlan& plan, const std::string& orderId,
        InventoryManager& inventory) const;
};

#endif