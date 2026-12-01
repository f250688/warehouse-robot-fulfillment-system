#ifndef WAREHOUSE_COMMON_H
#define WAREHOUSE_COMMON_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <cmath>
#include <climits>

// Location types supported by the warehouse graph
enum LocationType {
    LOC_RACK,
    LOC_PACKING,
    LOC_CHARGING
};

// Status of a pathway edge between two locations
enum PathwayStatus {
    PATH_OPEN,
    PATH_BLOCKED
};

// Lifecycle status of a customer order
enum OrderStatus {
    ORDER_PENDING,
    ORDER_RESERVED,
    ORDER_ASSIGNED,
    ORDER_PARTIALLY_FULFILLED,
    ORDER_COMPLETED,
    ORDER_CANCELLED
};

// Robot categories with distinct capacity and battery rates
enum RobotType {
    ROBOT_PICKER,
    ROBOT_CARRIER,
    ROBOT_HEAVY_DUTY
};

// Operational status of a robot
enum RobotStatus {
    ROBOT_AVAILABLE,
    ROBOT_ASSIGNED,
    ROBOT_WAITING_FOR_CHARGING,
    ROBOT_CHARGING,
    ROBOT_UNAVAILABLE
};

// Types of reversible administrative actions stored in the Undo stack
enum UndoActionType {
    UNDO_QUANTITY_UPDATE,
    UNDO_BLOCK_PATHWAY,
    UNDO_MAINTENANCE_CHANGE
};

// Trims leading and trailing whitespace from lines read from text files
std::string trimWhitespace(const std::string& str);

// Reads a validated integer from standard input without crashing on bad input
int readValidatedInt(const std::string& prompt, int minVal, int maxVal);

// Reads a non-empty string token from standard input
std::string readValidatedString(const std::string& prompt);

// Returns battery percentage points consumed per unit distance for a robot type
double getBatteryRate(RobotType type);

// Formula for a single leg: distance * rate * (1 + 0.5 * carriedWeight / maxCapacity)
double calculateLegConsumption(int distance, RobotType type, double carriedWeight, double maxCapacity);

// Checks whether a robot has enough battery to cover estimated consumption + 10% safety reserve
bool hasSufficientBatteryWithReserve(double currentBattery, double totalEstimatedConsumption);

#endif