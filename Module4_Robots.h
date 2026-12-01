#ifndef MODULE4_ROBOTS_H
#define MODULE4_ROBOTS_H

#include "WarehouseCommon.h"
#include "Module1_Layout.h"

// Base class representing any warehouse robot
class Robot {
protected:
    std::string robotId;
    RobotType type;
    std::string currentLocationId;
    double batteryLevel;
    double maxCapacity;
    RobotStatus status;
    std::string assignedTaskId;

public:
    Robot(const std::string& id, RobotType rType, const std::string& locId,
        double battery, double capacity);
    virtual ~Robot();

    std::string getId() const;
    RobotType getType() const;
    std::string getLocationId() const;
    double getBattery() const;
    double getMaxCapacity() const;
    RobotStatus getStatus() const;
    std::string getAssignedTaskId() const;

    void setLocationId(const std::string& locId);
    void setStatus(RobotStatus newStatus);
    void setAssignedTaskId(const std::string& taskId);
    void setBattery(double newBattery);

    double getRate() const;
    bool needsCharging() const;

    virtual std::string getTypeName() const = 0;
    virtual bool isEligibleForOrder(double heaviestUnitWeight, double totalOrderWeight) const = 0;
};

// Picker: capacity up to 15 kg, rate 0.20, cannot carry any product with unit weight > 5 kg
class PickerRobot : public Robot {
public:
    PickerRobot(const std::string& id, const std::string& locId, double battery, double capacity);
    std::string getTypeName() const override;
    bool isEligibleForOrder(double heaviestUnitWeight, double totalOrderWeight) const override;
};

// Carrier: capacity 15 to 30 kg, rate 0.25, no unit/order weight restriction beyond capacity
class CarrierRobot : public Robot {
public:
    CarrierRobot(const std::string& id, const std::string& locId, double battery, double capacity);
    std::string getTypeName() const override;
    bool isEligibleForOrder(double heaviestUnitWeight, double totalOrderWeight) const override;
};

// HeavyDuty: capacity up to 60 kg, rate 0.35, only for orders with total weight > 15 kg
// or containing a product with unit weight > 10 kg
class HeavyDutyRobot : public Robot {
public:
    HeavyDutyRobot(const std::string& id, const std::string& locId, double battery, double capacity);
    std::string getTypeName() const override;
    bool isEligibleForOrder(double heaviestUnitWeight, double totalOrderWeight) const override;
};

// Linked list node storing a Robot pointer
struct RobotListNode {
    Robot* robot;
    RobotListNode* next;

    RobotListNode(Robot* r, RobotListNode* nxt = nullptr);
};

class RobotFleetManager {
private:
    RobotListNode* head;

    static bool isValidCapacityForType(RobotType type, double capacity);
    static bool parseRobotType(const std::string& token, RobotType& outType);

public:
    RobotFleetManager();
    ~RobotFleetManager();

    static std::string robotStatusToString(RobotStatus st);

    RobotListNode* getHead() const;
    Robot* findRobot(const std::string& id) const;

    bool registerRobot(const std::string& id, RobotType type, const std::string& locationId,
        double battery, double capacity, const WarehouseLayout& layout);
    bool loadRobotsFromFile(const std::string& filename, const WarehouseLayout& layout);

    void displayRobots(bool onlyAvailable) const;
    bool updateBatteryLevel(const std::string& robotId, double newBattery);
    bool assignRobotToTask(const std::string& robotId, const std::string& taskId);
    bool releaseRobotAfterTask(const std::string& robotId, bool& outNeedsCharging);
    bool toggleMaintenanceStatus(const std::string& robotId, RobotStatus* outOldStatus = nullptr);

    void runMenu(const WarehouseLayout& layout);
};

#endif