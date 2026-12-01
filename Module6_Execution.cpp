#include "Module6_Execution.h"

// Transfers ownership of a confirmed PickingPlan into an active execution record
ActiveAssignmentNode::ActiveAssignmentNode(const std::string& oid, PickingPlan& srcPlan, ActiveAssignmentNode* nxt)
    : orderId(oid), nextTripIndex(1), next(nxt) {
    plan.orderId = srcPlan.orderId;
    plan.robotId = srcPlan.robotId;
    plan.tripCount = srcPlan.tripCount;
    plan.totalDistance = srcPlan.totalDistance;
    plan.totalEstimatedBattery = srcPlan.totalEstimatedBattery;
    plan.tripsHead = srcPlan.tripsHead;

    srcPlan.tripsHead = nullptr;
    srcPlan.tripCount = 0;
    srcPlan.totalDistance = 0;
    srcPlan.totalEstimatedBattery = 0.0;
}

ExecutionManager::ExecutionManager() : activeHead(nullptr) {}

// Frees all active assignment records on program exit
ExecutionManager::~ExecutionManager() {
    while (activeHead) {
        ActiveAssignmentNode* temp = activeHead;
        activeHead = activeHead->next;
        delete temp;
    }
}

// Finds a specific trip node by its 1-based trip number
PickingTripNode* ExecutionManager::getTripByNumber(PickingPlan& plan, int tripNum) const {
    PickingTripNode* curr = plan.tripsHead;
    while (curr) {
        if (curr->tripNumber == tripNum) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

// Verifies every edge in a stop's saved path is still OPEN
bool ExecutionManager::isPlannedRouteStillOpen(const PlanStopNode* stop, const WarehouseLayout& layout) const {
    if (!stop || !stop->routeSeq || stop->routeLen <= 1) {
        return true;
    }
    for (int i = 0; i + 1 < stop->routeLen; ++i) {
        if (!layout.isPathwayOpen(stop->routeSeq[i], stop->routeSeq[i + 1])) {
            return false;
        }
    }
    return true;
}

// Looks up an active assignment by Order ID
ActiveAssignmentNode* ExecutionManager::findAssignment(const std::string& orderId) const {
    ActiveAssignmentNode* curr = activeHead;
    while (curr) {
        if (curr->orderId == orderId) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

// Adds a new active assignment to the execution list
void ExecutionManager::registerAssignment(const std::string& orderId, PickingPlan& plan) {
    ActiveAssignmentNode* node = new ActiveAssignmentNode(orderId, plan, activeHead);
    activeHead = node;
}

// Removes and deletes an active assignment record once completed or cancelled
void ExecutionManager::removeAssignment(const std::string& orderId) {
    ActiveAssignmentNode* curr = activeHead;
    ActiveAssignmentNode* prev = nullptr;
    while (curr) {
        if (curr->orderId == orderId) {
            if (prev) {
                prev->next = curr->next;
            }
            else {
                activeHead = curr->next;
            }
            delete curr;
            return;
        }
        prev = curr;
        curr = curr->next;
    }
}

// Re-runs Dijkstra across remaining stops; leaves existing routes untouched if any stop is unreachable
bool ExecutionManager::recalculateRoutes(ActiveAssignmentNode* assignment, const WarehouseLayout& layout,
    const Robot* robot, std::string& outMessage) const {
    if (!assignment || !robot) {
        outMessage = "Invalid assignment or robot.";
        return false;
    }

    // First check that every remaining stop can still be reached before modifying anything
    PickingTripNode* checkTrip = assignment->plan.tripsHead;
    while (checkTrip) {
        if (checkTrip->tripNumber < assignment->nextTripIndex) {
            checkTrip = checkTrip->next;
            continue;
        }
        std::string checkLoc = (checkTrip->tripNumber == assignment->nextTripIndex)
            ? robot->getLocationId()
            : checkTrip->startLocationId;
        PlanStopNode* checkStop = checkTrip->stopsHead;
        while (checkStop) {
            if (!checkStop->collected) {
                std::string* tempPath = nullptr;
                int tempLen = 0;
                int tempDist = 0;
                if (!layout.findShortestRoute(checkLoc, checkStop->locationId, tempPath, tempLen, tempDist)) {
                    outMessage = "Rack/station " + checkStop->locationId + " is no longer reachable.";
                    return false;
                }
                delete[] tempPath;
                checkLoc = checkStop->locationId;
            }
            checkStop = checkStop->next;
        }
        checkTrip = checkTrip->next;
    }

    // All stops are reachable, so update routes, distances, and battery estimates
    PickingTripNode* trip = assignment->plan.tripsHead;
    while (trip) {
        if (trip->tripNumber < assignment->nextTripIndex) {
            trip = trip->next;
            continue;
        }

        std::string currLoc = (trip->tripNumber == assignment->nextTripIndex)
            ? robot->getLocationId()
            : trip->startLocationId;
        trip->startLocationId = currLoc;
        trip->totalDistance = 0;
        trip->estimatedBattery = 0.0;
        double runningWeight = 0.0;

        PlanStopNode* stop = trip->stopsHead;
        while (stop) {
            if (stop->collected) {
                stop = stop->next;
                continue;
            }
            std::string* newPath = nullptr;
            int newLen = 0;
            int newDist = 0;
            layout.findShortestRoute(currLoc, stop->locationId, newPath, newLen, newDist);

            delete[] stop->routeSeq;
            stop->routeSeq = newPath;
            stop->routeLen = newLen;
            stop->legDistance = newDist;
            stop->legBatteryCost = calculateLegConsumption(newDist, robot->getType(),
                runningWeight, robot->getMaxCapacity());
            trip->totalDistance += newDist;
            trip->estimatedBattery += stop->legBatteryCost;

            if (!stop->isPackingStop) {
                runningWeight += stop->unitWeight * static_cast<double>(stop->quantity);
            }
            currLoc = stop->locationId;
            stop = stop->next;
        }
        trip->totalWeight = runningWeight;
        trip = trip->next;
    }

    outMessage = "Routes recalculated successfully.";
    return true;
}

// Executes the next trip of an assigned plan using validate-first, apply-second rules
bool ExecutionManager::executeNextTrip(const std::string& orderId, WarehouseLayout& layout, InventoryManager& inventory,
    OrderManager& orders, RobotFleetManager& fleet, PickingPlanner& planner,
    std::string& outStatusMsg) {
    outStatusMsg = "";
    ActiveAssignmentNode* assignment = findAssignment(orderId);
    if (!assignment) {
        outStatusMsg = "No active assignment found for order " + orderId;
        return false;
    }

    CustomerOrderNode* order = orders.findOrder(orderId);
    Robot* robot = fleet.findRobot(assignment->plan.robotId);
    if (!order || !robot) {
        outStatusMsg = "Order or assigned robot missing.";
        return false;
    }

    PickingTripNode* trip = getTripByNumber(assignment->plan, assignment->nextTripIndex);
    if (!trip) {
        outStatusMsg = "All planned trips have already been executed.";
        return false;
    }

    // Validation phase: verify pathways, capacity, stock/reservations, and battery before changing data
    double simulatedWeight = 0.0;
    PlanStopNode* st = trip->stopsHead;
    while (st) {
        if (!st->collected) {
            if (!isPlannedRouteStillOpen(st, layout)) {
                outStatusMsg = "Validation failed: A pathway on the planned route is BLOCKED. Recalculate route.";
                return false;
            }
            if (!st->isPackingStop) {
                simulatedWeight += st->unitWeight * static_cast<double>(st->quantity);
                if (simulatedWeight > robot->getMaxCapacity() + 1e-9) {
                    outStatusMsg = "Validation failed: Trip weight exceeds robot capacity.";
                    return false;
                }
                ProductAvlNode* prod = inventory.findProduct(st->productId);
                RackStockNode* rack = inventory.findRackNode(prod, st->rackId);
                if (!prod || !rack || rack->totalQty < st->quantity || rack->reservedQty < st->quantity) {
                    outStatusMsg = "Validation failed: Insufficient rack stock/reservation for " + st->productId;
                    return false;
                }
            }
        }
        st = st->next;
    }

    if (!hasSufficientBatteryWithReserve(robot->getBattery(), trip->estimatedBattery)) {
        outStatusMsg = "Validation failed: Robot battery insufficient for trip + 10% safety reserve.";
        return false;
    }

    // Execution phase: move robot, deduct battery, pick from racks, and record deliveries at packing station
    double carriedWeight = 0.0;
    st = trip->stopsHead;
    while (st) {
        if (!st->collected) {
            double legCost = calculateLegConsumption(st->legDistance, robot->getType(),
                carriedWeight, robot->getMaxCapacity());
            robot->setBattery(robot->getBattery() - legCost);
            robot->setLocationId(st->locationId);

            if (!st->isPackingStop) {
                inventory.collectReservedStock(orderId, st->productId, st->rackId, st->quantity);
                st->collected = true;
                carriedWeight += st->unitWeight * static_cast<double>(st->quantity);
            }
            else {
                st->collected = true;
                PlanStopNode* prevPick = trip->stopsHead;
                while (prevPick && prevPick != st) {
                    if (!prevPick->isPackingStop) {
                        OrderItemNode* ordItem = orders.findOrderItem(order, prevPick->productId);
                        if (ordItem) {
                            ordItem->deliveredQty += prevPick->quantity;
                        }
                    }
                    prevPick = prevPick->next;
                }
                carriedWeight = 0.0;
            }
        }
        st = st->next;
    }

    orders.refreshDeliveryStatus(order);
    ++assignment->nextTripIndex;

    if (assignment->nextTripIndex > assignment->plan.tripCount) {
        bool needsCharge = false;
        fleet.releaseRobotAfterTask(robot->getId(), needsCharge);
        removeAssignment(orderId);
        outStatusMsg = "Final trip executed. Robot " + robot->getId() + " released" +
            (needsCharge ? " (Battery < 20%: needs charging)." : ".");
    }
    else {
        outStatusMsg = "Trip " + std::to_string(trip->tripNumber) + " executed successfully.";
    }

    (void)planner;
    return true;
}

// Cancels an active assignment (including Partially Fulfilled), frees robot, and returns order to queue front
bool ExecutionManager::cancelAssignment(const std::string& orderId, InventoryManager& inventory,
    OrderManager& orders, RobotFleetManager& fleet, PickingPlanner& planner) {
    ActiveAssignmentNode* assignment = findAssignment(orderId);
    CustomerOrderNode* order = orders.findOrder(orderId);
    if (!assignment || !order) return false;

    // Only refuse if the entire order is already Completed
    if (order->status == ORDER_COMPLETED) {
        return false;
    }

    planner.releaseUncollectedReservationsForOrder(assignment->plan, orderId, inventory);

    Robot* robot = fleet.findRobot(assignment->plan.robotId);
    if (robot) {
        bool unused = false;
        fleet.releaseRobotAfterTask(robot->getId(), unused);
    }

    removeAssignment(orderId);
    orders.pushOrderToFrontOfQueue(order);
    return true;
}

// Interactive console menu for executing trips, recalculating routes, or cancelling an assignment
void ExecutionManager::runExecutionConsole(const std::string& orderId, WarehouseLayout& layout,
    InventoryManager& inventory, OrderManager& orders,
    RobotFleetManager& fleet, PickingPlanner& planner) {
    ActiveAssignmentNode* assignment = findAssignment(orderId);
    if (!assignment) {
        std::cout << "No active picking plan found for order '" << orderId << "'.\n";
        return;
    }

    while (true) {
        assignment = findAssignment(orderId);
        if (!assignment) {
            std::cout << "Order '" << orderId << "' assignment has finished or been cancelled.\n";
            break;
        }

        planner.displayPickingPlan(assignment->plan);
        std::cout << "\nEXECUTE PICKING TASK (Next Trip: " << assignment->nextTripIndex << ")\n"
            << "1. Execute Trip\n"
            << "2. Recalculate Route\n"
            << "3. Cancel Assignment\n"
            << "4. Assign but not execute now\n";
        int opt = readValidatedInt("Select option: ", 1, 4);

        if (opt == 1) {
            std::string msg;
            bool ok = executeNextTrip(orderId, layout, inventory, orders, fleet, planner, msg);
            std::cout << msg << "\n";
            if (!ok && msg.find("BLOCKED") != std::string::npos) {
                std::cout << "Tip: Choose option 2 to Recalculate Route or option 3 to Cancel Assignment.\n";
            }
        }
        else if (opt == 2) {
            Robot* r = fleet.findRobot(assignment->plan.robotId);
            std::string msg;
            if (recalculateRoutes(assignment, layout, r, msg)) {
                std::cout << msg << "\n";
            }
            else {
                std::cout << "Recalculation failed: " << msg << "\n";
                std::cout << "1. Cancel Assignment  2. Keep Waiting\n";
                if (readValidatedInt("Choice: ", 1, 2) == 1) {
                    cancelAssignment(orderId, inventory, orders, fleet, planner);
                    break;
                }
            }
        }
        else if (opt == 3) {
            if (cancelAssignment(orderId, inventory, orders, fleet, planner)) {
                std::cout << "Assignment cancelled. Uncollected reservations released and order returned to queue front.\n";
                break;
            }
            else {
                std::cout << "Cannot cancel assignment.\n";
            }
        }
        else if (opt == 4) {
            std::cout << "Plan remains assigned for later execution.\n";
            break;
        }
    }
}