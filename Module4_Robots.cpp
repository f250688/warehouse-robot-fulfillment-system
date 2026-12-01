#include "Module4_Robots.h"

// Initializes common attributes for any warehouse robot
Robot::Robot(const std::string& id, RobotType rType, const std::string& locId,
    double battery, double capacity)
    : robotId(id), type(rType), currentLocationId(locId),
    batteryLevel(battery), maxCapacity(capacity),
    status(ROBOT_AVAILABLE), assignedTaskId("") {
}

Robot::~Robot() {}

std::string Robot::getId() const { return robotId; }
RobotType Robot::getType() const { return type; }
std::string Robot::getLocationId() const { return currentLocationId; }
double Robot::getBattery() const { return batteryLevel; }
double Robot::getMaxCapacity() const { return maxCapacity; }
RobotStatus Robot::getStatus() const { return status; }
std::string Robot::getAssignedTaskId() const { return assignedTaskId; }

void Robot::setLocationId(const std::string& locId) { currentLocationId = locId; }
void Robot::setStatus(RobotStatus newStatus) { status = newStatus; }
void Robot::setAssignedTaskId(const std::string& taskId) { assignedTaskId = taskId; }

// Clamps battery level inside the valid [0, 100] range
void Robot::setBattery(double newBattery) {
    if (newBattery < 0.0) newBattery = 0.0;
    if (newBattery > 100.0) newBattery = 100.0;
    batteryLevel = newBattery;
}

double Robot::getRate() const {
    return getBatteryRate(type);
}

// Returns true when battery drops below the 20% charging threshold
bool Robot::needsCharging() const {
    return batteryLevel < 20.0;
}

// PickerRobot: up to 15 kg capacity, cannot carry items heavier than 5 kg
PickerRobot::PickerRobot(const std::string& id, const std::string& locId, double battery, double capacity)
    : Robot(id, ROBOT_PICKER, locId, battery, capacity) {
}

std::string PickerRobot::getTypeName() const {
    return "Picker";
}

bool PickerRobot::isEligibleForOrder(double heaviestUnitWeight, double /*totalOrderWeight*/) const {
    return heaviestUnitWeight <= 5.0;
}

// CarrierRobot: 15 to 30 kg capacity, eligible for any order
CarrierRobot::CarrierRobot(const std::string& id, const std::string& locId, double battery, double capacity)
    : Robot(id, ROBOT_CARRIER, locId, battery, capacity) {
}

std::string CarrierRobot::getTypeName() const {
    return "Carrier";
}

bool CarrierRobot::isEligibleForOrder(double /*heaviestUnitWeight*/, double /*totalOrderWeight*/) const {
    return true;
}

// HeavyDutyRobot: up to 60 kg capacity, only handles orders > 15 kg total or > 10 kg single unit
HeavyDutyRobot::HeavyDutyRobot(const std::string& id, const std::string& locId, double battery, double capacity)
    : Robot(id, ROBOT_HEAVY_DUTY, locId, battery, capacity) {
}

std::string HeavyDutyRobot::getTypeName() const {
    return "Heavy-duty";
}

bool HeavyDutyRobot::isEligibleForOrder(double heaviestUnitWeight, double totalOrderWeight) const {
    return (totalOrderWeight > 15.0) || (heaviestUnitWeight > 10.0);
}

// Linked list node wrapper for a Robot object
RobotListNode::RobotListNode(Robot* r, RobotListNode* nxt)
    : robot(r), next(nxt) {
}

RobotFleetManager::RobotFleetManager() : head(nullptr) {}

// Deletes every robot object and list node on shutdown
RobotFleetManager::~RobotFleetManager() {
    while (head) {
        RobotListNode* temp = head;
        head = head->next;
        delete temp->robot;
        delete temp;
    }
}

// Checks whether a robot's capacity falls within the allowed limit for its type
bool RobotFleetManager::isValidCapacityForType(RobotType type, double capacity) {
    if (type == ROBOT_PICKER) {
        return capacity > 0.0 && capacity <= 15.0;
    }
    if (type == ROBOT_CARRIER) {
        return capacity >= 15.0 && capacity <= 30.0;
    }
    if (type == ROBOT_HEAVY_DUTY) {
        return capacity > 0.0 && capacity <= 60.0;
    }
    return false;
}

// Converts text type labels from robots.txt into RobotType enum values
bool RobotFleetManager::parseRobotType(const std::string& token, RobotType& outType) {
    if (token == "PICKER" || token == "Picker") {
        outType = ROBOT_PICKER;
        return true;
    }
    if (token == "CARRIER" || token == "Carrier") {
        outType = ROBOT_CARRIER;
        return true;
    }
    if (token == "HEAVY_DUTY" || token == "HEAVY-DUTY" || token == "Heavy-duty" || token == "HeavyDuty") {
        outType = ROBOT_HEAVY_DUTY;
        return true;
    }
    return false;
}

// Converts RobotStatus enum into readable console text
std::string RobotFleetManager::robotStatusToString(RobotStatus st) {
    switch (st) {
    case ROBOT_AVAILABLE:            return "Available";
    case ROBOT_ASSIGNED:           return "Assigned";
    case ROBOT_WAITING_FOR_CHARGING: return "Waiting for Charging";
    case ROBOT_CHARGING:           return "Charging";
    case ROBOT_UNAVAILABLE:        return "Unavailable";
    default:                       return "Unknown";
    }
}

RobotListNode* RobotFleetManager::getHead() const {
    return head;
}

// Searches the robot linked list by ID
Robot* RobotFleetManager::findRobot(const std::string& id) const {
    RobotListNode* curr = head;
    while (curr) {
        if (curr->robot && curr->robot->getId() == id) {
            return curr->robot;
        }
        curr = curr->next;
    }
    return nullptr;
}

// Validates and registers a new robot into the fleet linked list
bool RobotFleetManager::registerRobot(const std::string& id, RobotType type, const std::string& locationId,
    double battery, double capacity, const WarehouseLayout& layout) {
    if (id.empty() || findRobot(id) != nullptr) {
        return false;
    }
    if (layout.findLocation(locationId) == nullptr) {
        return false;
    }
    if (battery < 0.0 || battery > 100.0 || !isValidCapacityForType(type, capacity)) {
        return false;
    }

    Robot* newRobot = nullptr;
    if (type == ROBOT_PICKER) {
        newRobot = new PickerRobot(id, locationId, battery, capacity);
    }
    else if (type == ROBOT_CARRIER) {
        newRobot = new CarrierRobot(id, locationId, battery, capacity);
    }
    else {
        newRobot = new HeavyDutyRobot(id, locationId, battery, capacity);
    }

    head = new RobotListNode(newRobot, head);
    return true;
}

// Reads robot definitions from robots.txt and rejects invalid capacities
bool RobotFleetManager::loadRobotsFromFile(const std::string& filename, const WarehouseLayout& layout) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open robots file '" << filename << "'.\n";
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        std::istringstream iss(trimmed);
        std::string rid, typeStr, locId;
        double battery = 0.0, capacity = 0.0;
        if (!(iss >> rid >> typeStr >> locId >> battery >> capacity)) continue;

        RobotType rType;
        if (!parseRobotType(typeStr, rType)) {
            std::cerr << "Warning: Skipped robot '" << rid << "' (invalid type '" << typeStr << "').\n";
            continue;
        }
        if (!registerRobot(rid, rType, locId, battery, capacity, layout)) {
            std::cerr << "Warning: Rejected/skipped robot '" << rid << "' (capacity/location/duplicate check).\n";
        }
    }
    file.close();
    return true;
}

// Displays either all robots or only currently available robots
void RobotFleetManager::displayRobots(bool onlyAvailable) const {
    std::cout << (onlyAvailable ? "\n--- AVAILABLE ROBOTS ---\n" : "\n--- ALL ROBOTS ---\n");
    RobotListNode* curr = head;
    bool any = false;
    while (curr) {
        Robot* r = curr->robot;
        if (r && (!onlyAvailable || r->getStatus() == ROBOT_AVAILABLE)) {
            any = true;
            std::cout << "[" << r->getId() << "] Type: " << r->getTypeName()
                << " | Loc: " << r->getLocationId()
                << " | Battery: " << std::fixed << std::setprecision(1) << r->getBattery() << "%"
                << " | Cap: " << r->getMaxCapacity() << " kg"
                << " | Status: " << robotStatusToString(r->getStatus());
            if (!r->getAssignedTaskId().empty()) {
                std::cout << " | Task: " << r->getAssignedTaskId();
            }
            if (r->needsCharging()) {
                std::cout << " [LOW BATTERY <20%]";
            }
            std::cout << "\n";
        }
        curr = curr->next;
    }
    if (!any) {
        std::cout << "No matching robots found.\n";
    }
}

// Updates a robot's battery percentage if within [0, 100]
bool RobotFleetManager::updateBatteryLevel(const std::string& robotId, double newBattery) {
    if (newBattery < 0.0 || newBattery > 100.0) return false;
    Robot* r = findRobot(robotId);
    if (!r) return false;
    r->setBattery(newBattery);
    return true;
}

// Marks an Available robot as Assigned to a specific order ID
bool RobotFleetManager::assignRobotToTask(const std::string& robotId, const std::string& taskId) {
    Robot* r = findRobot(robotId);
    if (!r || taskId.empty()) return false;
    if (r->getStatus() != ROBOT_AVAILABLE || !r->getAssignedTaskId().empty()) {
        return false;
    }
    r->setStatus(ROBOT_ASSIGNED);
    r->setAssignedTaskId(taskId);
    return true;
}

// Frees a robot after its order finishes or is cancelled and flags if battery < 20%
bool RobotFleetManager::releaseRobotAfterTask(const std::string& robotId, bool& outNeedsCharging) {
    outNeedsCharging = false;
    Robot* r = findRobot(robotId);
    if (!r) return false;
    r->setAssignedTaskId("");
    r->setStatus(ROBOT_AVAILABLE);
    if (r->needsCharging()) {
        outNeedsCharging = true;
    }
    return true;
}

// Toggles Unavailable/Available only when the robot is idle and not charging or queued
bool RobotFleetManager::toggleMaintenanceStatus(const std::string& robotId, RobotStatus* outOldStatus) {
    Robot* r = findRobot(robotId);
    if (!r) return false;
    if (!r->getAssignedTaskId().empty() ||
        r->getStatus() == ROBOT_ASSIGNED ||
        r->getStatus() == ROBOT_CHARGING ||
        r->getStatus() == ROBOT_WAITING_FOR_CHARGING) {
        return false;
    }

    if (outOldStatus) {
        *outOldStatus = r->getStatus();
    }

    if (r->getStatus() == ROBOT_UNAVAILABLE) {
        r->setStatus(ROBOT_AVAILABLE);
    }
    else {
        r->setStatus(ROBOT_UNAVAILABLE);
    }
    return true;
}

void RobotFleetManager::runMenu(const WarehouseLayout& layout) {
    while (true) {
        std::cout << "\n=== MODULE 4: ROBOT FLEET MANAGEMENT ===\n"
            << "1. Display all robots\n"
            << "2. Display available robots\n"
            << "3. Register a new robot\n"
            << "4. Search robot by ID\n"
            << "5. Update robot battery level\n"
            << "6. Toggle maintenance (Unavailable / Available)\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 6);
        if (choice == 0) break;

        if (choice == 1) {
            displayRobots(false);
        }
        else if (choice == 2) {
            displayRobots(true);
        }
        else if (choice == 3) {
            std::string rid = readValidatedString("Robot ID (e.g., RB06): ");
            int t = readValidatedInt("Type (1=Picker, 2=Carrier, 3=Heavy-duty): ", 1, 3);
            std::string loc = readValidatedString("Starting Location ID (e.g., L01): ");
            double bat = 0.0, cap = 0.0;
            std::cout << "Battery (0-100): ";
            std::cin >> bat;
            std::cout << "Max Capacity (kg): ";
            std::cin >> cap;
            std::cin.ignore(10000, '\n');
            RobotType rType = (t == 1) ? ROBOT_PICKER : ((t == 2) ? ROBOT_CARRIER : ROBOT_HEAVY_DUTY);
            std::cout << (registerRobot(rid, rType, loc, bat, cap, layout)
                ? "Robot registered.\n"
                : "Registration failed (check ID, location, or type capacity).\n");
        }
        else if (choice == 4) {
            std::string rid = readValidatedString("Robot ID: ");
            Robot* r = findRobot(rid);
            if (!r) {
                std::cout << "Robot not found.\n";
            }
            else {
                std::cout << "Robot [" << r->getId() << "] " << r->getTypeName()
                    << " | Loc: " << r->getLocationId()
                    << " | Battery: " << std::fixed << std::setprecision(1) << r->getBattery() << "%"
                    << " | Cap: " << r->getMaxCapacity() << " kg"
                    << " | Status: " << robotStatusToString(r->getStatus()) << "\n";
            }
        }
        else if (choice == 5) {
            std::string rid = readValidatedString("Robot ID: ");
            double bat = 0.0;
            std::cout << "New Battery (0-100): ";
            std::cin >> bat;
            std::cin.ignore(10000, '\n');
            std::cout << (updateBatteryLevel(rid, bat) ? "Battery updated.\n" : "Update failed.\n");
        }
        else if (choice == 6) {
            std::string rid = readValidatedString("Robot ID: ");
            std::cout << (toggleMaintenanceStatus(rid)
                ? "Maintenance status toggled.\n"
                : "Cannot toggle maintenance while assigned, charging, or queued.\n");
        }
    }
}