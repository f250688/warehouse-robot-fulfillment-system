#ifndef MODULE7_CHARGING_H
#define MODULE7_CHARGING_H

#include "WarehouseCommon.h"
#include "Module1_Layout.h"
#include "Module4_Robots.h"

// Node in a charging station's FIFO waiting queue
struct ChargingQueueNode {
    Robot* robot;
    ChargingQueueNode* next;

    ChargingQueueNode(Robot* r, ChargingQueueNode* nxt = nullptr);
};

// Represents a charging station installed at a CHARGING location with a fixed slot count
struct ChargingStationNode {
    std::string stationId;
    std::string locationId;
    int totalSlots;
    int activeCount;
    Robot** activeRobots;
    ChargingQueueNode* waitFront;
    ChargingQueueNode* waitRear;
    int waitCount;
    ChargingStationNode* next;

    ChargingStationNode(const std::string& sid, const std::string& locId, int slots,
        ChargingStationNode* nxt = nullptr);
    ~ChargingStationNode();

    int freeSlots() const;
};

class ChargingManager {
private:
    ChargingStationNode* stationsHead;

    bool removeFromStationQueue(ChargingStationNode* st, Robot* targetRobot);
    Robot* popFrontFromStationQueue(ChargingStationNode* st);
    bool occupySlot(ChargingStationNode* st, Robot* robot);

public:
    ChargingManager();
    ~ChargingManager();

    ChargingStationNode* findStationById(const std::string& stationId) const;
    bool registerStation(const std::string& stationId, const std::string& locationId,
        int totalSlots, const WarehouseLayout& layout);
    bool loadChargersFromFile(const std::string& filename, const WarehouseLayout& layout);

    void displayAllStations() const;
    void displayRobotsNeedingCharging(const RobotFleetManager& fleet) const;

    ChargingStationNode* findBestStationForRobot(const Robot* robot, const WarehouseLayout& layout,
        bool& outHasFreeSlot, int& outTravelDist) const;

    bool requestChargingForRobot(Robot* robot, const WarehouseLayout& layout, std::string& outMessage);
    bool completeCharging(const std::string& stationId, const std::string& robotId, std::string& outMessage);
    bool removeRobotFromQueue(const std::string& stationId, const std::string& robotId, RobotFleetManager& fleet);

    void runMenu(const WarehouseLayout& layout, RobotFleetManager& fleet);
};

#endif