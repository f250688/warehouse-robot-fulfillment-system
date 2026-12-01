#include "Module7_Charging.h"

// Node in a charging station's FIFO waiting queue
ChargingQueueNode::ChargingQueueNode(Robot* r, ChargingQueueNode* nxt)
    : robot(r), next(nxt) {
}

// Initializes a charging station and allocates its fixed slot array
ChargingStationNode::ChargingStationNode(const std::string& sid, const std::string& locId, int slots,
    ChargingStationNode* nxt)
    : stationId(sid), locationId(locId), totalSlots(slots > 0 ? slots : 1),
    activeCount(0), activeRobots(nullptr), waitFront(nullptr), waitRear(nullptr),
    waitCount(0), next(nxt) {
    activeRobots = new Robot * [totalSlots];
    for (int i = 0; i < totalSlots; ++i) {
        activeRobots[i] = nullptr;
    }
}

// Frees all waiting queue nodes and the slot pointer array
ChargingStationNode::~ChargingStationNode() {
    while (waitFront) {
        ChargingQueueNode* temp = waitFront;
        waitFront = waitFront->next;
        delete temp;
    }
    waitRear = nullptr;
    delete[] activeRobots;
    activeRobots = nullptr;
}

int ChargingStationNode::freeSlots() const {
    return totalSlots - activeCount;
}

ChargingManager::ChargingManager() : stationsHead(nullptr) {}

// Deletes every charging station node on shutdown
ChargingManager::~ChargingManager() {
    while (stationsHead) {
        ChargingStationNode* temp = stationsHead;
        stationsHead = stationsHead->next;
        delete temp;
    }
}

// Removes a specific robot from a station's waiting queue
bool ChargingManager::removeFromStationQueue(ChargingStationNode* st, Robot* targetRobot) {
    if (!st || !targetRobot) return false;
    ChargingQueueNode* curr = st->waitFront;
    ChargingQueueNode* prev = nullptr;
    while (curr) {
        if (curr->robot == targetRobot) {
            if (prev) {
                prev->next = curr->next;
            }
            else {
                st->waitFront = curr->next;
            }
            if (curr == st->waitRear) {
                st->waitRear = prev;
            }
            delete curr;
            --st->waitCount;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

// Pops and returns the robot at the front of a station's FIFO waiting queue
Robot* ChargingManager::popFrontFromStationQueue(ChargingStationNode* st) {
    if (!st || !st->waitFront) return nullptr;
    ChargingQueueNode* temp = st->waitFront;
    Robot* r = temp->robot;
    st->waitFront = st->waitFront->next;
    if (!st->waitFront) {
        st->waitRear = nullptr;
    }
    delete temp;
    --st->waitCount;
    return r;
}

// Places a robot into an open charging slot and sets its status to Charging
bool ChargingManager::occupySlot(ChargingStationNode* st, Robot* robot) {
    if (!st || !robot || st->freeSlots() <= 0) return false;
    for (int i = 0; i < st->totalSlots; ++i) {
        if (st->activeRobots[i] == nullptr) {
            st->activeRobots[i] = robot;
            ++st->activeCount;
            robot->setLocationId(st->locationId);
            robot->setStatus(ROBOT_CHARGING);
            robot->setAssignedTaskId("");
            return true;
        }
    }
    return false;
}

// Searches the station linked list by Station ID
ChargingStationNode* ChargingManager::findStationById(const std::string& stationId) const {
    ChargingStationNode* curr = stationsHead;
    while (curr) {
        if (curr->stationId == stationId) {
            return curr;
        }
        curr = curr->next;
    }
    return nullptr;
}

// Registers a new charging station at a valid CHARGING location
bool ChargingManager::registerStation(const std::string& stationId, const std::string& locationId,
    int totalSlots, const WarehouseLayout& layout) {
    if (stationId.empty() || totalSlots <= 0 || findStationById(stationId) != nullptr) {
        return false;
    }
    LocationNode* loc = layout.findLocation(locationId);
    if (!loc || loc->type != LOC_CHARGING) {
        return false;
    }
    stationsHead = new ChargingStationNode(stationId, locationId, totalSlots, stationsHead);
    return true;
}

// Loads charging stations and slot counts from chargers.txt
bool ChargingManager::loadChargersFromFile(const std::string& filename, const WarehouseLayout& layout) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open chargers file '" << filename << "'.\n";
        return false;
    }
    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        std::istringstream iss(trimmed);
        std::string sid, locId;
        int slots = 0;
        if (!(iss >> sid >> locId >> slots)) continue;
        if (!registerStation(sid, locId, slots, layout)) {
            std::cerr << "Warning: Skipped invalid/duplicate charger '" << sid << "'.\n";
        }
    }
    file.close();
    return true;
}

// Prints every charging station's slot usage, active robots, and FIFO waiting queue
void ChargingManager::displayAllStations() const {
    std::cout << "\n--- CHARGING STATIONS ---\n";
    if (!stationsHead) {
        std::cout << "No charging stations registered.\n";
        return;
    }
    ChargingStationNode* curr = stationsHead;
    while (curr) {
        std::cout << "[" << curr->stationId << "] Location: " << curr->locationId
            << " | Slots: " << curr->activeCount << "/" << curr->totalSlots << " used"
            << " (" << curr->freeSlots() << " free)\n";
        std::cout << "  Charging Now: ";
        bool anyCharging = false;
        for (int i = 0; i < curr->totalSlots; ++i) {
            if (curr->activeRobots[i] != nullptr) {
                if (anyCharging) std::cout << ", ";
                std::cout << curr->activeRobots[i]->getId() << " ("
                    << std::fixed << std::setprecision(1)
                    << curr->activeRobots[i]->getBattery() << "%)";
                anyCharging = true;
            }
        }
        if (!anyCharging) std::cout << "None";
        std::cout << "\n  Waiting Queue (Front -> Rear): ";
        if (!curr->waitFront) {
            std::cout << "Empty\n";
        }
        else {
            ChargingQueueNode* q = curr->waitFront;
            while (q) {
                std::cout << q->robot->getId();
                if (q->next) std::cout << " -> ";
                q = q->next;
            }
            std::cout << " -> NULL\n";
        }
        curr = curr->next;
    }
}

// Lists all robots whose battery is currently below 20%
void ChargingManager::displayRobotsNeedingCharging(const RobotFleetManager& fleet) const {
    std::cout << "\n--- ROBOTS NEEDING CHARGING (< 20%) ---\n";
    bool any = false;
    RobotListNode* curr = fleet.getHead();
    while (curr) {
        Robot* r = curr->robot;
        if (r && r->needsCharging()) {
            any = true;
            std::cout << "  - [" << r->getId() << "] Battery: "
                << std::fixed << std::setprecision(1) << r->getBattery() << "%"
                << " | Loc: " << r->getLocationId()
                << " | Status: " << RobotFleetManager::robotStatusToString(r->getStatus()) << "\n";
        }
        curr = curr->next;
    }
    if (!any) {
        std::cout << "No robots currently have battery below 20%.\n";
    }
}

// Finds nearest reachable station with a free slot, or nearest reachable station to queue at
ChargingStationNode* ChargingManager::findBestStationForRobot(const Robot* robot, const WarehouseLayout& layout,
    bool& outHasFreeSlot, int& outTravelDist) const {
    outHasFreeSlot = false;
    outTravelDist = INT_MAX;
    if (!robot || !stationsHead) return nullptr;

    ChargingStationNode* bestFreeStation = nullptr;
    int bestFreeDist = INT_MAX;

    ChargingStationNode* bestQueueStation = nullptr;
    int bestQueueDist = INT_MAX;

    ChargingStationNode* curr = stationsHead;
    while (curr) {
        std::string* path = nullptr;
        int pLen = 0;
        int dist = 0;
        if (layout.findShortestRoute(robot->getLocationId(), curr->locationId, path, pLen, dist)) {
            delete[] path;
            double travelCost = calculateLegConsumption(dist, robot->getType(), 0.0, robot->getMaxCapacity());
            if (robot->getBattery() >= travelCost) {
                if (curr->freeSlots() > 0) {
                    bool betterFree = (bestFreeStation == nullptr) ||
                        (dist < bestFreeDist) ||
                        (dist == bestFreeDist && curr->stationId < bestFreeStation->stationId);
                    if (betterFree) {
                        bestFreeStation = curr;
                        bestFreeDist = dist;
                    }
                }
                else {
                    bool betterQueue = (bestQueueStation == nullptr) ||
                        (dist < bestQueueDist) ||
                        (dist == bestQueueDist && curr->stationId < bestQueueStation->stationId);
                    if (betterQueue) {
                        bestQueueStation = curr;
                        bestQueueDist = dist;
                    }
                }
            }
        }
        curr = curr->next;
    }

    if (bestFreeStation) {
        outHasFreeSlot = true;
        outTravelDist = bestFreeDist;
        return bestFreeStation;
    }
    if (bestQueueStation) {
        outHasFreeSlot = false;
        outTravelDist = bestQueueDist;
        return bestQueueStation;
    }
    return nullptr;
}

// Routes a robot to a free charging slot or adds it to the station's FIFO waiting queue
bool ChargingManager::requestChargingForRobot(Robot* robot, const WarehouseLayout& layout, std::string& outMessage) {
    outMessage = "";
    if (!robot) {
        outMessage = "Robot not found.";
        return false;
    }
    if (robot->getStatus() != ROBOT_AVAILABLE && robot->getStatus() != ROBOT_WAITING_FOR_CHARGING) {
        outMessage = "Robot cannot charge while assigned, charging, or unavailable.";
        return false;
    }

    bool hasFreeSlot = false;
    int travelDist = 0;
    ChargingStationNode* station = findBestStationForRobot(robot, layout, hasFreeSlot, travelDist);
    if (!station) {
        robot->setStatus(ROBOT_UNAVAILABLE);
        outMessage = "Cannot reach any charging station with current battery. Robot set to Unavailable.";
        return false;
    }

    double travelCost = calculateLegConsumption(travelDist, robot->getType(), 0.0, robot->getMaxCapacity());
    robot->setBattery(robot->getBattery() - travelCost);
    robot->setLocationId(station->locationId);

    if (hasFreeSlot) {
        // Remove the robot from any waiting queue before placing it into an active slot
        ChargingStationNode* stCurr = stationsHead;
        while (stCurr) {
            removeFromStationQueue(stCurr, robot);
            stCurr = stCurr->next;
        }
        occupySlot(station, robot);
        outMessage = "Started charging robot " + robot->getId() + " at station " + station->stationId + ".";
        return true;
    }

    ChargingQueueNode* q = station->waitFront;
    while (q) {
        if (q->robot == robot) {
            outMessage = "Robot " + robot->getId() + " is already in waiting queue for " + station->stationId + ".";
            return true;
        }
        q = q->next;
    }

    ChargingQueueNode* newNode = new ChargingQueueNode(robot, nullptr);
    if (!station->waitRear) {
        station->waitFront = station->waitRear = newNode;
    }
    else {
        station->waitRear->next = newNode;
        station->waitRear = newNode;
    }
    ++station->waitCount;
    robot->setStatus(ROBOT_WAITING_FOR_CHARGING);
    outMessage = "No free slot at " + station->stationId + ". Robot " + robot->getId() +
        " added to waiting queue.";
    return true;
}

// Finishes charging a robot to 100%, frees its slot, and starts the next queued robot (FIFO)
bool ChargingManager::completeCharging(const std::string& stationId, const std::string& robotId, std::string& outMessage) {
    outMessage = "";
    ChargingStationNode* st = findStationById(stationId);
    if (!st) {
        outMessage = "Charging station not found.";
        return false;
    }

    for (int i = 0; i < st->totalSlots; ++i) {
        if (st->activeRobots[i] != nullptr && st->activeRobots[i]->getId() == robotId) {
            Robot* doneRobot = st->activeRobots[i];
            doneRobot->setBattery(100.0);
            doneRobot->setStatus(ROBOT_AVAILABLE);
            doneRobot->setLocationId(st->locationId);
            st->activeRobots[i] = nullptr;
            --st->activeCount;

            outMessage = "Robot " + doneRobot->getId() + " charged to 100% and returned to Available.";

            Robot* nextRobot = popFrontFromStationQueue(st);
            if (nextRobot) {
                occupySlot(st, nextRobot);
                outMessage += " Next in queue (" + nextRobot->getId() + ") started charging.";
            }
            return true;
        }
    }

    outMessage = "Robot " + robotId + " is not currently charging at station " + stationId + ".";
    return false;
}

// Removes a waiting robot from a station queue and returns its status to Available
bool ChargingManager::removeRobotFromQueue(const std::string& stationId, const std::string& robotId, RobotFleetManager& fleet) {
    ChargingStationNode* st = findStationById(stationId);
    Robot* r = fleet.findRobot(robotId);
    if (!st || !r) return false;
    if (removeFromStationQueue(st, r)) {
        r->setStatus(ROBOT_AVAILABLE);
        return true;
    }
    return false;
}

void ChargingManager::runMenu(const WarehouseLayout& layout, RobotFleetManager& fleet) {
    while (true) {
        std::cout << "\n=== MODULE 7: BATTERY & CHARGING MANAGEMENT ===\n"
            << "1. Display all charging stations & queues\n"
            << "2. Display robots needing charging (< 20%)\n"
            << "3. Send robot to charge / join queue\n"
            << "4. Complete charging for a robot\n"
            << "5. Update robot battery level\n"
            << "6. Remove robot from waiting queue\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 6);
        if (choice == 0) break;

        if (choice == 1) {
            displayAllStations();
        }
        else if (choice == 2) {
            displayRobotsNeedingCharging(fleet);
        }
        else if (choice == 3) {
            std::string rid = readValidatedString("Robot ID: ");
            Robot* r = fleet.findRobot(rid);
            std::string msg;
            requestChargingForRobot(r, layout, msg);
            std::cout << msg << "\n";
        }
        else if (choice == 4) {
            std::string sid = readValidatedString("Charging Station ID (e.g., C01): ");
            std::string rid = readValidatedString("Robot ID currently charging: ");
            std::string msg;
            completeCharging(sid, rid, msg);
            std::cout << msg << "\n";
        }
        else if (choice == 5) {
            std::string rid = readValidatedString("Robot ID: ");
            double bat = 0.0;
            std::cout << "New Battery (0-100): ";
            if (std::cin >> bat && bat >= 0.0 && bat <= 100.0) {
                std::cin.ignore(10000, '\n');
                std::cout << (fleet.updateBatteryLevel(rid, bat) ? "Battery updated.\n" : "Update failed.\n");
            }
            else {
                std::cout << "Invalid battery input.\n";
                std::cin.clear();
                std::cin.ignore(10000, '\n');
            }
        }
        else if (choice == 6) {
            std::string sid = readValidatedString("Station ID: ");
            std::string rid = readValidatedString("Robot ID: ");
            std::cout << (removeRobotFromQueue(sid, rid, fleet)
                ? "Removed from queue and set Available.\n"
                : "Not found in station queue.\n");
        }
    }
}