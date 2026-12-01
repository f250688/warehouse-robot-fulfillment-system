#include "WarehouseCommon.h"
#include "Module1_Layout.h"
#include "Module2_Inventory.h"
#include "Module3_Orders.h"
#include "Module4_Robots.h"
#include "Module5_Planning.h"
#include "Module6_Execution.h"
#include "Module7_Charging.h"
#include "Module8_Undo.h"

// Reads a validated double without letting bad text input break cin
static double readValidatedDouble(const std::string& prompt, double minVal, double maxVal) {
    double value = 0.0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            std::cin.ignore(10000, '\n');
            return value;
        }
        std::cout << "Invalid input. Please enter a value between " << minVal << " and " << maxVal << ".\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
    }
}

// Wraps Module 1 menu and records pathway blocks in the Undo stack
static void runLayoutWithUndo(WarehouseLayout& layout, UndoManager& undoMgr) {
    while (true) {
        std::cout << "\n=== MODULE 1: WAREHOUSE LAYOUT & PATHWAYS ===\n"
            << "1. Display all locations and pathways\n"
            << "2. Add a new location\n"
            << "3. Add a pathway\n"
            << "4. Remove a pathway\n"
            << "5. Block a pathway (Undoable)\n"
            << "6. Reopen a blocked pathway\n"
            << "7. Search location by ID\n"
            << "8. Check connectivity (BFS)\n"
            << "9. Find shortest route (Dijkstra)\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 9);
        if (choice == 0) break;

        if (choice == 1) {
            layout.displayAllLocations();
        }
        else if (choice == 2) {
            std::string id = readValidatedString("Location ID (e.g., L17): ");
            int t = readValidatedInt("Type (1=RACK, 2=PACKING, 3=CHARGING): ", 1, 3);
            std::string name = readValidatedString("Location Name: ");
            LocationType type = (t == 1) ? LOC_RACK : ((t == 2) ? LOC_PACKING : LOC_CHARGING);
            std::cout << (layout.addLocation(id, type, name) ? "Location added.\n" : "Failed.\n");
        }
        else if (choice == 3) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            int dist = readValidatedInt("Distance (> 0): ", 1, 100000);
            std::cout << (layout.addPathway(a, b, dist, PATH_OPEN) ? "Pathway added.\n" : "Failed.\n");
        }
        else if (choice == 4) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            std::cout << (layout.removePathway(a, b) ? "Pathway removed.\n" : "Pathway not found.\n");
        }
        else if (choice == 5) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            bool wasOpen = layout.isPathwayOpen(a, b);
            if (layout.setPathwayStatus(a, b, PATH_BLOCKED)) {
                undoMgr.recordBlockPathway(a, b, wasOpen ? PATH_OPEN : PATH_BLOCKED);
                std::cout << "Pathway blocked and recorded in Undo history.\n";
            }
            else {
                std::cout << "Pathway not found.\n";
            }
        }
        else if (choice == 6) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            std::cout << (layout.reopenPathway(a, b) ? "Pathway reopened.\n" : "Pathway not found.\n");
        }
        else if (choice == 7) {
            std::string id = readValidatedString("Location ID: ");
            layout.searchLocationById(id);
        }
        else if (choice == 8) {
            std::string a = readValidatedString("Start Location ID: ");
            std::string b = readValidatedString("End Location ID: ");
            std::cout << (layout.areConnectedBFS(a, b) ? "Locations ARE connected via open paths.\n"
                : "Locations are NOT connected via open paths.\n");
        }
        else if (choice == 9) {
            std::string a = readValidatedString("Start Location ID: ");
            std::string b = readValidatedString("End Location ID: ");
            layout.displayShortestRoute(a, b);
        }
    }
}

// Wraps Module 2 menu and records manual rack quantity updates in the Undo stack
static void runInventoryWithUndo(InventoryManager& inventory, UndoManager& undoMgr) {
    while (true) {
        std::cout << "\n=== MODULE 2: PRODUCT INVENTORY & RACKS ===\n"
            << "1. Display all products\n"
            << "2. Insert a new product\n"
            << "3. Delete a product\n"
            << "4. Search product & view racks\n"
            << "5. Add rack entry to product\n"
            << "6. Manual rack quantity update (Undoable)\n"
            << "7. Remove empty rack entry\n"
            << "8. Warehouse stock totals\n"
            << "9. Products below reorder level\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 9);
        if (choice == 0) break;

        if (choice == 1) {
            inventory.displayAllProducts();
        }
        else if (choice == 2) {
            std::string pid = readValidatedString("Product ID (e.g., P111): ");
            std::string name = readValidatedString("Product Name: ");
            double w = readValidatedDouble("Unit Weight (kg, > 0): ", 0.01, 10000.0);
            int reorder = readValidatedInt("Reorder Level (>= 0): ", 0, 1000000);
            std::cout << (inventory.insertProduct(pid, name, w, reorder) ? "Product inserted.\n" : "Insert failed.\n");
        }
        else if (choice == 3) {
            std::string pid = readValidatedString("Product ID to delete: ");
            const char* reason = nullptr;
            std::cout << (inventory.deleteProduct(pid, reason) ? "Product deleted.\n"
                : std::string("Delete failed: ") + (reason ? reason : "Error") + "\n");
        }
        else if (choice == 4) {
            std::string pid = readValidatedString("Product ID: ");
            inventory.displayProductRacks(pid);
        }
        else if (choice == 5) {
            std::string pid = readValidatedString("Product ID: ");
            std::string rid = readValidatedString("Rack ID: ");
            int qty = readValidatedInt("Initial Total Quantity (>= 0): ", 0, 1000000);
            std::cout << (inventory.addRackEntry(pid, rid, qty) ? "Rack entry added.\n" : "Failed.\n");
        }
        else if (choice == 6) {
            std::string pid = readValidatedString("Product ID: ");
            std::string rid = readValidatedString("Rack ID: ");
            int newQty = readValidatedInt("New Total Quantity: ", 0, 1000000);
            int oldQty = 0;
            if (inventory.updateRackQuantity(pid, rid, newQty, &oldQty)) {
                undoMgr.recordQuantityUpdate(pid, rid, oldQty, newQty);
                std::cout << "Quantity updated (" << oldQty << " -> " << newQty << ") and recorded in Undo history.\n";
            }
            else {
                std::cout << "Update failed (check reserved quantity or rack/product ID).\n";
            }
        }
        else if (choice == 7) {
            std::string pid = readValidatedString("Product ID: ");
            std::string rid = readValidatedString("Rack ID: ");
            std::cout << (inventory.removeRackEntry(pid, rid) ? "Rack entry removed.\n" : "Remove failed.\n");
        }
        else if (choice == 8) {
            inventory.displayWarehouseStockSummary();
        }
        else if (choice == 9) {
            inventory.displayProductsBelowReorderLevel();
        }
    }
}

// Wraps Module 3 menu and handles safe cancellation (releasing reservations & freeing robots)
static void runOrdersWithCancel(OrderManager& orders, InventoryManager& inventory,
    RobotFleetManager& fleet, ExecutionManager& executor,
    PickingPlanner& planner) {
    while (true) {
        std::cout << "\n=== MODULE 3: CUSTOMER ORDERS ===\n"
            << "1. Create a new customer order\n"
            << "2. Add item(s) to a Pending order\n"
            << "3. Search order by ID\n"
            << "4. Display pending queue (front to rear)\n"
            << "5. Peek front order & queue size\n"
            << "6. Cancel an order\n"
            << "7. Display completed orders\n"
            << "8. Display all orders\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 8);
        if (choice == 0) break;

        if (choice == 1) {
            std::string oid = readValidatedString("Order ID: ");
            std::string cid = readValidatedString("Customer ID: ");
            std::cout << (orders.createOrder(oid, cid, true) ? "Order created and enqueued.\n" : "Failed.\n");
        }
        else if (choice == 2) {
            std::string oid = readValidatedString("Order ID: ");
            std::string pid = readValidatedString("Product ID: ");
            int qty = readValidatedInt("Quantity (> 0): ", 1, 100000);
            std::cout << (orders.addItemToOrder(oid, pid, qty, inventory) ? "Item added/merged.\n" : "Failed.\n");
        }
        else if (choice == 3) {
            std::string oid = readValidatedString("Order ID: ");
            CustomerOrderNode* ord = orders.findOrder(oid);
            if (!ord) {
                std::cout << "Order not found.\n";
            }
            else {
                std::cout << "Order [" << ord->orderId << "] Customer: " << ord->customerId
                    << " | Status: " << OrderManager::orderStatusToString(ord->status) << "\n";
                OrderItemNode* item = ord->itemsHead;
                while (item) {
                    std::cout << "  - " << item->productId << ": Ordered " << item->orderedQty
                        << ", Delivered " << item->deliveredQty << "\n";
                    item = item->next;
                }
            }
        }
        else if (choice == 4) {
            orders.displayPendingQueue();
        }
        else if (choice == 5) {
            CustomerOrderNode* frontOrd = orders.peekFrontOrder();
            std::cout << "Queue Size: " << orders.getQueueSize() << "\n";
            if (frontOrd) {
                std::cout << "Front Order: " << frontOrd->orderId << " (Customer: " << frontOrd->customerId << ")\n";
            }
        }
        else if (choice == 6) {
            std::string oid = readValidatedString("Order ID to cancel: ");
            CustomerOrderNode* ord = orders.findOrder(oid);
            if (!ord) {
                std::cout << "Order not found.\n";
            }
            else if (ord->status == ORDER_PARTIALLY_FULFILLED || ord->status == ORDER_COMPLETED) {
                std::cout << "Cannot cancel order: already Partially Fulfilled or Completed.\n";
            }
            else if (ord->status == ORDER_ASSIGNED || ord->status == ORDER_RESERVED) {
                // Release uncollected stock reservations and free the assigned robot
                if (executor.cancelAssignment(oid, inventory, orders, fleet, planner)) {
                    orders.removeOrderFromQueue(oid);
                    ord->status = ORDER_CANCELLED;
                    std::cout << "Assigned/Reserved order " << oid
                        << " cancelled: reservations released and robot freed.\n";
                }
                else {
                    std::cout << "Could not cancel order " << oid << ".\n";
                }
            }
            else {
                orders.removeOrderFromQueue(oid);
                ord->status = ORDER_CANCELLED;
                std::cout << "Pending order " << oid << " cancelled and removed from queue.\n";
            }
        }
        else if (choice == 7) {
            orders.displayOrdersByFilter(true, false);
        }
        else if (choice == 8) {
            orders.displayOrdersByFilter(false, false);
        }
    }
}

// Wraps Module 4 menu and records maintenance toggles in the Undo stack
static void runFleetWithUndo(RobotFleetManager& fleet, const WarehouseLayout& layout, UndoManager& undoMgr) {
    while (true) {
        std::cout << "\n=== MODULE 4: ROBOT FLEET MANAGEMENT ===\n"
            << "1. Display all robots\n"
            << "2. Display available robots\n"
            << "3. Register a new robot\n"
            << "4. Search robot by ID\n"
            << "5. Update robot battery level\n"
            << "6. Toggle maintenance (Undoable)\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 6);
        if (choice == 0) break;

        if (choice == 1) {
            fleet.displayRobots(false);
        }
        else if (choice == 2) {
            fleet.displayRobots(true);
        }
        else if (choice == 3) {
            std::string rid = readValidatedString("Robot ID (e.g., RB06): ");
            int t = readValidatedInt("Type (1=Picker, 2=Carrier, 3=Heavy-duty): ", 1, 3);
            std::string loc = readValidatedString("Starting Location ID: ");
            double bat = readValidatedDouble("Battery (0-100): ", 0.0, 100.0);
            double cap = readValidatedDouble("Max Capacity (kg, > 0): ", 0.1, 60.0);
            RobotType rType = (t == 1) ? ROBOT_PICKER : ((t == 2) ? ROBOT_CARRIER : ROBOT_HEAVY_DUTY);
            std::cout << (fleet.registerRobot(rid, rType, loc, bat, cap, layout)
                ? "Robot registered.\n"
                : "Registration failed.\n");
        }
        else if (choice == 4) {
            std::string rid = readValidatedString("Robot ID: ");
            Robot* r = fleet.findRobot(rid);
            if (!r) {
                std::cout << "Robot not found.\n";
            }
            else {
                std::cout << "Robot [" << r->getId() << "] " << r->getTypeName()
                    << " | Loc: " << r->getLocationId()
                    << " | Battery: " << std::fixed << std::setprecision(1) << r->getBattery() << "%"
                    << " | Cap: " << r->getMaxCapacity() << " kg"
                    << " | Status: " << RobotFleetManager::robotStatusToString(r->getStatus()) << "\n";
            }
        }
        else if (choice == 5) {
            std::string rid = readValidatedString("Robot ID: ");
            double bat = readValidatedDouble("New Battery (0-100): ", 0.0, 100.0);
            std::cout << (fleet.updateBatteryLevel(rid, bat) ? "Battery updated.\n" : "Update failed.\n");
        }
        else if (choice == 6) {
            std::string rid = readValidatedString("Robot ID: ");
            RobotStatus oldSt = ROBOT_AVAILABLE;
            if (fleet.toggleMaintenanceStatus(rid, &oldSt)) {
                undoMgr.recordMaintenanceChange(rid, oldSt);
                std::cout << "Maintenance status toggled and recorded in Undo history.\n";
            }
            else {
                std::cout << "Cannot toggle maintenance while assigned, charging, or waiting in queue.\n";
            }
        }
    }
}

// Walks pending orders in FCFS order without moving skipped orders to the rear
static void processNextEligibleOrder(WarehouseLayout& layout, InventoryManager& inventory,
    OrderManager& orders, RobotFleetManager& fleet,
    PickingPlanner& planner, ExecutionManager& executor) {
    if (orders.getQueueSize() == 0) {
        std::cout << "No pending orders in queue.\n";
        return;
    }

    // Walk the queue from front to rear using a pointer so skipped orders keep their exact position
    OrderQueueNode* qNode = orders.getQueueFront();
    while (qNode) {
        CustomerOrderNode* candidate = qNode->orderPtr;
        OrderQueueNode* nextQNode = qNode->next;
        if (!candidate) {
            qNode = nextQNode;
            continue;
        }

        // Check if enough stock is available before generating robot plans
        std::string shortageReason;
        if (!planner.checkOrderStockAvailability(candidate, inventory, shortageReason)) {
            std::cout << "Order " << candidate->orderId << " skipped: " << shortageReason << "\n";
            std::cout << "1. Leave Pending (try next order)\n"
                << "2. Check available stock for this order (stays Pending)\n";
            int opt = readValidatedInt("Select choice: ", 1, 2);
            if (opt == 2) {
                OrderItemNode* item = candidate->itemsHead;
                while (item) {
                    int needed = item->orderedQty - item->deliveredQty;
                    int avail = inventory.getAvailableStockForProduct(item->productId);
                    std::cout << "  - " << item->productId << ": Needed " << needed
                        << ", Available " << avail << "\n";
                    item = item->next;
                }
                std::cout << "Order " << candidate->orderId << " remains Pending in its queue position.\n";
            }
            qNode = nextQNode;
            continue;
        }

        // Evaluate all Available robots and pick the best plan (fewest trips -> shortest distance -> smallest ID)
        bool foundAnyPlan = false;
        PickingPlan bestPlan;
        std::string lastFailReason = "No available robot.";

        RobotListNode* rNode = fleet.getHead();
        while (rNode) {
            Robot* r = rNode->robot;
            if (r && r->getStatus() == ROBOT_AVAILABLE) {
                PickingPlan candidatePlan;
                std::string failReason;
                if (planner.buildPlanForRobot(candidate, r, inventory, layout, candidatePlan, failReason)) {
                    bool better = false;
                    if (!foundAnyPlan) {
                        better = true;
                    }
                    else if (candidatePlan.tripCount < bestPlan.tripCount) {
                        better = true;
                    }
                    else if (candidatePlan.tripCount == bestPlan.tripCount) {
                        if (candidatePlan.totalDistance < bestPlan.totalDistance) {
                            better = true;
                        }
                        else if (candidatePlan.totalDistance == bestPlan.totalDistance &&
                            candidatePlan.robotId < bestPlan.robotId) {
                            better = true;
                        }
                    }
                    if (better) {
                        bestPlan.clear();
                        bestPlan.orderId = candidatePlan.orderId;
                        bestPlan.robotId = candidatePlan.robotId;
                        bestPlan.tripCount = candidatePlan.tripCount;
                        bestPlan.totalDistance = candidatePlan.totalDistance;
                        bestPlan.totalEstimatedBattery = candidatePlan.totalEstimatedBattery;
                        bestPlan.tripsHead = candidatePlan.tripsHead;

                        candidatePlan.tripsHead = nullptr;
                        candidatePlan.tripCount = 0;
                        candidatePlan.totalDistance = 0;
                        candidatePlan.totalEstimatedBattery = 0.0;
                        foundAnyPlan = true;
                    }
                }
                else {
                    lastFailReason = failReason;
                }
            }
            rNode = rNode->next;
        }

        // If no robot can carry or afford the battery for this order, skip without moving it in the queue
        if (!foundAnyPlan) {
            std::cout << "Order " << candidate->orderId << " could not be assigned: " << lastFailReason << "\n";
            qNode = nextQNode;
            continue;
        }

        // Show the best plan and ask the user to confirm before reserving stock and assigning the robot
        planner.displayPickingPlan(bestPlan);
        int confirm = readValidatedInt("Confirm and reserve inventory for this plan? (1 = Yes, 0 = No): ", 0, 1);
        if (confirm == 1) {
            orders.removeOrderFromQueue(candidate->orderId);
            if (planner.commitPlanAndAssign(bestPlan, candidate, fleet, inventory)) {
                executor.registerAssignment(candidate->orderId, bestPlan);
                std::cout << "Order " << candidate->orderId << " assigned to robot " << candidate->assignedRobotId << ".\n";
                executor.runExecutionConsole(candidate->orderId, layout, inventory, orders, fleet, planner);
            }
            else {
                std::cout << "Failed to commit reservation; order returned to queue.\n";
                orders.pushOrderToFrontOfQueue(candidate);
            }
        }
        else {
            std::cout << "Plan not confirmed; order keeps its position in queue.\n";
        }
        return;
    }

    std::cout << "No pending order in the queue could currently be fulfilled and assigned.\n";
}

int main() {
    WarehouseLayout layout;
    InventoryManager inventory;
    OrderManager orders;
    RobotFleetManager fleet;
    PickingPlanner planner;
    ExecutionManager executor;
    ChargingManager charging;
    UndoManager undoMgr;

    // Load all initial warehouse data from external text files
    layout.loadLocationsFromFile("locations.txt");
    layout.loadPathwaysFromFile("pathways.txt");
    inventory.loadRacksFromFile("racks.txt", layout);
    inventory.loadProductsFromFile("products.txt");
    inventory.loadInventoryFromFile("inventory.txt");
    charging.loadChargersFromFile("chargers.txt", layout);
    fleet.loadRobotsFromFile("robots.txt", layout);
    orders.loadOrdersFromFile("orders.txt", inventory);

    // Main console loop
    while (true) {
        std::cout << "\n======================================================\n"
            << "  INTELLIGENT WAREHOUSE ROBOT & FULFILLMENT SYSTEM\n"
            << "======================================================\n"
            << "1. Module 1: Warehouse Layout & Pathways\n"
            << "2. Module 2: Product Inventory & Racks\n"
            << "3. Module 3: Customer Orders\n"
            << "4. Module 4: Robot Fleet Management\n"
            << "5. Module 5 & 6: Plan Order, Assign Robot & Execute\n"
            << "6. Module 6: Open Execution Console for Assigned Order\n"
            << "7. Module 7: Battery & Charging Management\n"
            << "8. Module 8: Operation History & Undo\n"
            << "0. Exit\n";

        int choice = readValidatedInt("Enter choice: ", 0, 8);
        if (choice == 0) {
            std::cout << "Exiting system. Cleaning up memory...\n";
            break;
        }

        if (choice == 1) {
            runLayoutWithUndo(layout, undoMgr);
        }
        else if (choice == 2) {
            runInventoryWithUndo(inventory, undoMgr);
        }
        else if (choice == 3) {
            runOrdersWithCancel(orders, inventory, fleet, executor, planner);
        }
        else if (choice == 4) {
            runFleetWithUndo(fleet, layout, undoMgr);
        }
        else if (choice == 5) {
            processNextEligibleOrder(layout, inventory, orders, fleet, planner, executor);
        }
        else if (choice == 6) {
            std::string oid = readValidatedString("Enter Assigned Order ID: ");
            executor.runExecutionConsole(oid, layout, inventory, orders, fleet, planner);
        }
        else if (choice == 7) {
            charging.runMenu(layout, fleet);
        }
        else if (choice == 8) {
            undoMgr.runMenu(layout, inventory, fleet);
        }
    }

    return 0;
}