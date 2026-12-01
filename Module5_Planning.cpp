#include "Module5_Planning.h"

// Initializes a single rack pickup stop or packing station unload stop
PlanStopNode::PlanStopNode(bool packing, const std::string& rId, const std::string& locId,
    const std::string& pId, int qty, double w, PlanStopNode* nxt)
    : isPackingStop(packing), rackId(rId), locationId(locId), productId(pId),
    quantity(qty), unitWeight(w), collected(false),
    routeSeq(nullptr), routeLen(0), legDistance(0), legBatteryCost(0.0), next(nxt) {
}

PlanStopNode::~PlanStopNode() {
    delete[] routeSeq;
    routeSeq = nullptr;
}

// Initializes a single trip inside a multi-trip picking plan
PickingTripNode::PickingTripNode(int num, const std::string& startLoc, PickingTripNode* nxt)
    : tripNumber(num), startLocationId(startLoc), packingStationId(""),
    totalDistance(0), totalWeight(0.0), estimatedBattery(0.0),
    stopsHead(nullptr), next(nxt) {
}

// Frees all stops belonging to this trip
PickingTripNode::~PickingTripNode() {
    PlanStopNode* curr = stopsHead;
    while (curr) {
        PlanStopNode* temp = curr;
        curr = curr->next;
        delete temp;
    }
    stopsHead = nullptr;
}

PickingPlan::PickingPlan(const std::string& oid, const std::string& rid)
    : orderId(oid), robotId(rid), tripCount(0), totalDistance(0),
    totalEstimatedBattery(0.0), tripsHead(nullptr) {
}

PickingPlan::~PickingPlan() {
    clear();
}

// Deletes all trips in the plan and resets summary counters
void PickingPlan::clear() {
    PickingTripNode* curr = tripsHead;
    while (curr) {
        PickingTripNode* temp = curr;
        curr = curr->next;
        delete temp;
    }
    tripsHead = nullptr;
    tripCount = 0;
    totalDistance = 0;
    totalEstimatedBattery = 0.0;
}

// Appends a trip node to the end of the plan's trip list
void PickingPlan::appendTrip(PickingTripNode* trip) {
    if (!tripsHead) {
        tripsHead = trip;
    }
    else {
        PickingTripNode* curr = tripsHead;
        while (curr->next) {
            curr = curr->next;
        }
        curr->next = trip;
    }
    ++tripCount;
}

// Finds the nearest reachable packing station using Dijkstra in WarehouseLayout
bool PickingPlanner::findNearestPackingUsingLayout(const std::string& fromLocId, const WarehouseLayout& layout,
    std::string& outPackingId, std::string*& outRoute,
    int& outRouteLen, int& outDist) const {
    return layout.findNearestPackingStation(fromLocId, outPackingId, outRoute, outRouteLen, outDist);
}

// Appends a stop to the end of a trip's stop list
void PickingPlanner::appendStop(PickingTripNode* trip, PlanStopNode* stop) const {
    if (!trip || !stop) return;
    if (!trip->stopsHead) {
        trip->stopsHead = stop;
    }
    else {
        PlanStopNode* curr = trip->stopsHead;
        while (curr->next) {
            curr = curr->next;
        }
        curr->next = stop;
    }
}

// Adds the final leg from the last picked rack to the nearest packing station
bool PickingPlanner::finalizeTripToPacking(PickingTripNode* trip, const std::string& currLoc, double currentLoadKg,
    const Robot* robot, const WarehouseLayout& layout) const {
    std::string packId;
    std::string* packRoute = nullptr;
    int packRouteLen = 0;
    int packDist = 0;

    if (!findNearestPackingUsingLayout(currLoc, layout, packId, packRoute, packRouteLen, packDist)) {
        return false;
    }

    PlanStopNode* packStop = new PlanStopNode(true, "", packId, "", 0, 0.0, nullptr);
    packStop->routeSeq = packRoute;
    packStop->routeLen = packRouteLen;
    packStop->legDistance = packDist;
    packStop->legBatteryCost = calculateLegConsumption(packDist, robot->getType(),
        currentLoadKg, robot->getMaxCapacity());
    appendStop(trip, packStop);

    trip->packingStationId = packId;
    trip->totalDistance += packDist;
    trip->totalWeight = currentLoadKg;
    trip->estimatedBattery += packStop->legBatteryCost;
    return true;
}

// Checks whether every remaining item in the order has enough available stock in the warehouse
bool PickingPlanner::checkOrderStockAvailability(const CustomerOrderNode* order, const InventoryManager& inventory,
    std::string& outShortageReason) const {
    outShortageReason = "";
    if (!order || !order->itemsHead) {
        outShortageReason = "Order has no items.";
        return false;
    }

    OrderItemNode* item = order->itemsHead;
    while (item) {
        ProductAvlNode* prod = inventory.findProduct(item->productId);
        if (!prod) {
            outShortageReason = "Product " + item->productId + " does not exist.";
            return false;
        }
        int needed = item->orderedQty - item->deliveredQty;
        int avail = inventory.getAvailableStockForProduct(item->productId);
        if (avail < needed) {
            std::ostringstream oss;
            oss << "Insufficient available stock for " << item->productId
                << " (needed: " << needed << ", available: " << avail << ").";
            outShortageReason = oss.str();
            return false;
        }
        item = item->next;
    }
    return true;
}

// Generates a complete picking plan for one candidate robot and verifies battery + safety reserve
bool PickingPlanner::buildPlanForRobot(const CustomerOrderNode* order, const Robot* robot,
    const InventoryManager& inventory, const WarehouseLayout& layout,
    PickingPlan& outPlan, std::string& outFailReason) const {
    outPlan.clear();
    outPlan.orderId = order ? order->orderId : "";
    outPlan.robotId = robot ? robot->getId() : "";
    outFailReason = "";

    if (!order || !robot) {
        outFailReason = "Invalid order or robot.";
        return false;
    }

    // Calculate total remaining weight and heaviest single unit in the order
    double remainingOrderWeight = 0.0;
    double heaviestUnit = 0.0;
    int itemCount = 0;

    OrderItemNode* it = order->itemsHead;
    while (it) {
        int remQty = it->orderedQty - it->deliveredQty;
        if (remQty > 0) {
            ProductAvlNode* p = inventory.findProduct(it->productId);
            if (!p) {
                outFailReason = "Missing product " + it->productId;
                return false;
            }
            remainingOrderWeight += p->unitWeight * static_cast<double>(remQty);
            if (p->unitWeight > heaviestUnit) {
                heaviestUnit = p->unitWeight;
            }
            ++itemCount;
        }
        it = it->next;
    }

    if (itemCount == 0) {
        outFailReason = "Order has no remaining items to pick.";
        return false;
    }

    // Check robot type eligibility and single-unit capacity rules
    if (!robot->isEligibleForOrder(heaviestUnit, remainingOrderWeight)) {
        outFailReason = "Robot type eligibility rule not satisfied for this order.";
        return false;
    }
    if (heaviestUnit > robot->getMaxCapacity()) {
        outFailReason = "Heaviest single item exceeds robot maximum capacity.";
        return false;
    }

    // Step 1: Allocate stock across racks for each item using Module 2 deterministic rule
    int taskCapacity = itemCount * 8 + 4;
    PlannedUnitTask* tasks = new PlannedUnitTask[taskCapacity];
    int taskCount = 0;
    std::string refLoc = robot->getLocationId();

    it = order->itemsHead;
    while (it) {
        int remQty = it->orderedQty - it->deliveredQty;
        if (remQty > 0) {
            ProductAvlNode* p = inventory.findProduct(it->productId);
            RackAllocationItem* allocs = nullptr;
            int allocCount = 0;
            if (!inventory.allocateProductFromRacks(it->productId, remQty, refLoc, layout, allocs, allocCount)) {
                delete[] tasks;
                outFailReason = "Cannot allocate reachable rack stock for " + it->productId;
                return false;
            }

            for (int a = 0; a < allocCount; ++a) {
                if (taskCount >= taskCapacity) {
                    int newCap = taskCapacity * 2;
                    PlannedUnitTask* bigger = new PlannedUnitTask[newCap];
                    for (int k = 0; k < taskCount; ++k) {
                        bigger[k] = tasks[k];
                    }
                    delete[] tasks;
                    tasks = bigger;
                    taskCapacity = newCap;
                }
                tasks[taskCount].rackId = allocs[a].rackId;
                tasks[taskCount].locationId = allocs[a].locationId;
                tasks[taskCount].productId = it->productId;
                tasks[taskCount].remainingQty = allocs[a].allocatedQty;
                tasks[taskCount].unitWeight = p->unitWeight;
                ++taskCount;
                refLoc = allocs[a].locationId;
            }
            delete[] allocs;
        }
        it = it->next;
    }

    // Step 2 & 3: Visit nearest reachable rack greedily and split by whole units into trips
    std::string currLoc = robot->getLocationId();
    int tripNum = 1;
    PickingTripNode* currentTrip = new PickingTripNode(tripNum, currLoc, nullptr);
    double currentTripWeight = 0.0;

    while (true) {
        int bestIdx = -1;
        int bestDist = INT_MAX;
        std::string* bestPath = nullptr;
        int bestPathLen = 0;

        for (int i = 0; i < taskCount; ++i) {
            if (tasks[i].remainingQty <= 0) continue;
            std::string* path = nullptr;
            int pLen = 0;
            int dist = 0;
            if (layout.findShortestRoute(currLoc, tasks[i].locationId, path, pLen, dist)) {
                bool better = false;
                if (bestIdx == -1 || dist < bestDist) {
                    better = true;
                }
                else if (dist == bestDist && tasks[i].rackId < tasks[bestIdx].rackId) {
                    better = true;
                }
                if (better) {
                    delete[] bestPath;
                    bestIdx = i;
                    bestDist = dist;
                    bestPath = path;
                    bestPathLen = pLen;
                }
                else {
                    delete[] path;
                }
            }
        }

        if (bestIdx == -1) {
            delete[] bestPath;
            break;
        }

        double unitW = tasks[bestIdx].unitWeight;
        int maxFitUnits = (unitW > 0.0)
            ? static_cast<int>(std::floor((robot->getMaxCapacity() - currentTripWeight + 1e-9) / unitW))
            : tasks[bestIdx].remainingQty;

        // If no more units fit on the current trip, unload at the nearest packing station and start a new trip
        if (maxFitUnits <= 0) {
            delete[] bestPath;
            if (!finalizeTripToPacking(currentTrip, currLoc, currentTripWeight, robot, layout)) {
                delete currentTrip;
                outPlan.clear();
                delete[] tasks;
                outFailReason = "No reachable packing station to unload trip.";
                return false;
            }
            outPlan.appendTrip(currentTrip);
            outPlan.totalDistance += currentTrip->totalDistance;
            outPlan.totalEstimatedBattery += currentTrip->estimatedBattery;

            currLoc = currentTrip->packingStationId;
            ++tripNum;
            currentTrip = new PickingTripNode(tripNum, currLoc, nullptr);
            currentTripWeight = 0.0;
            continue;
        }

        int takeUnits = (tasks[bestIdx].remainingQty < maxFitUnits) ? tasks[bestIdx].remainingQty : maxFitUnits;
        PlanStopNode* stop = new PlanStopNode(false, tasks[bestIdx].rackId, tasks[bestIdx].locationId,
            tasks[bestIdx].productId, takeUnits, unitW, nullptr);
        stop->routeSeq = bestPath;
        stop->routeLen = bestPathLen;
        stop->legDistance = bestDist;
        stop->legBatteryCost = calculateLegConsumption(bestDist, robot->getType(),
            currentTripWeight, robot->getMaxCapacity());
        appendStop(currentTrip, stop);

        currentTrip->totalDistance += bestDist;
        currentTrip->estimatedBattery += stop->legBatteryCost;
        currentTripWeight += unitW * static_cast<double>(takeUnits);
        tasks[bestIdx].remainingQty -= takeUnits;
        currLoc = tasks[bestIdx].locationId;
    }

    delete[] tasks;

    // Close the final trip by routing to the nearest packing station
    if (currentTrip->stopsHead != nullptr) {
        if (!finalizeTripToPacking(currentTrip, currLoc, currentTripWeight, robot, layout)) {
            delete currentTrip;
            outPlan.clear();
            outFailReason = "No reachable packing station at end of trip.";
            return false;
        }
        outPlan.appendTrip(currentTrip);
        outPlan.totalDistance += currentTrip->totalDistance;
        outPlan.totalEstimatedBattery += currentTrip->estimatedBattery;
    }
    else {
        delete currentTrip;
    }

    if (outPlan.tripCount == 0) {
        outFailReason = "Unable to generate a valid picking trip.";
        return false;
    }

    // Verify battery covers total estimated consumption plus 10% safety reserve
    if (!hasSufficientBatteryWithReserve(robot->getBattery(), outPlan.totalEstimatedBattery)) {
        std::ostringstream oss;
        oss << "Insufficient battery (" << std::fixed << std::setprecision(1) << robot->getBattery()
            << "%) for estimated consumption (" << outPlan.totalEstimatedBattery
            << "%) + 10% safety reserve. Suggest charging.";
        outFailReason = oss.str();
        outPlan.clear();
        return false;
    }

    return true;
}

// Prints every trip, stop, distance, weight, and battery estimate of a picking plan
void PickingPlanner::displayPickingPlan(const PickingPlan& plan) const {
    std::cout << "\n--- PICKING PLAN: Order " << plan.orderId << " | Robot " << plan.robotId << " ---\n";
    PickingTripNode* trip = plan.tripsHead;
    while (trip) {
        std::cout << "Trip " << trip->tripNumber << " (Start: " << trip->startLocationId
            << " -> Packing: " << trip->packingStationId << ")\n";
        PlanStopNode* st = trip->stopsHead;
        while (st) {
            if (!st->isPackingStop) {
                std::cout << "  - Visit Rack " << st->rackId << " (" << st->locationId << ")"
                    << " | Collect " << st->productId << " x" << st->quantity
                    << " | Leg Dist: " << st->legDistance << "\n";
            }
            else {
                std::cout << "  - Unload at Packing Station " << st->locationId
                    << " | Leg Dist: " << st->legDistance << "\n";
            }
            st = st->next;
        }
        std::cout << "  Trip Summary -> Dist: " << trip->totalDistance
            << " units | Weight: " << std::fixed << std::setprecision(1) << trip->totalWeight
            << " kg | Est. Battery: " << trip->estimatedBattery << "%\n";
        trip = trip->next;
    }
    std::cout << "TOTAL PLAN -> Trips: " << plan.tripCount
        << " | Total Distance: " << plan.totalDistance
        << " units | Total Est. Battery: " << std::fixed << std::setprecision(1)
        << plan.totalEstimatedBattery << "%\n";
}

// Atomically reserves all planned inventory and assigns the selected robot (rolls back if assignment fails)
bool PickingPlanner::commitPlanAndAssign(PickingPlan& plan, CustomerOrderNode* order, RobotFleetManager& fleet,
    InventoryManager& inventory) {
    if (!order || plan.tripsHead == nullptr) return false;

    Robot* robot = fleet.findRobot(plan.robotId);
    if (!robot || robot->getStatus() != ROBOT_AVAILABLE) return false;

    // Check all stops first before making any reservations
    PickingTripNode* trip = plan.tripsHead;
    while (trip) {
        PlanStopNode* st = trip->stopsHead;
        while (st) {
            if (!st->isPackingStop) {
                ProductAvlNode* prod = inventory.findProduct(st->productId);
                RackStockNode* rack = inventory.findRackNode(prod, st->rackId);
                if (!prod || !rack || rack->availableQty() < st->quantity) {
                    return false;
                }
            }
            st = st->next;
        }
        trip = trip->next;
    }

    // Reserve stock across every planned rack stop
    trip = plan.tripsHead;
    while (trip) {
        PlanStopNode* st = trip->stopsHead;
        while (st) {
            if (!st->isPackingStop) {
                inventory.reserveStock(order->orderId, st->productId, st->rackId, st->quantity);
            }
            st = st->next;
        }
        trip = trip->next;
    }

    order->status = ORDER_RESERVED;
    // If assigning the robot fails, release all reservations just made so nothing is leaked
    if (!fleet.assignRobotToTask(robot->getId(), order->orderId)) {
        releaseUncollectedReservationsForOrder(plan, order->orderId, inventory);
        order->status = ORDER_PENDING;
        return false;
    }
    order->status = ORDER_ASSIGNED;
    order->assignedRobotId = robot->getId();
    return true;
}

// Releases reservations for any stops in the plan that have not yet been collected
void PickingPlanner::releaseUncollectedReservationsForOrder(const PickingPlan& plan, const std::string& orderId,
    InventoryManager& inventory) const {
    PickingTripNode* trip = plan.tripsHead;
    while (trip) {
        PlanStopNode* st = trip->stopsHead;
        while (st) {
            if (!st->isPackingStop && !st->collected) {
                inventory.releaseReservationForOrder(orderId, st->productId, st->rackId);
            }
            st = st->next;
        }
        trip = trip->next;
    }
}