#include "WarehouseCommon.h"

// Removes leading and trailing spaces, tabs, and newlines from a string
std::string trimWhitespace(const std::string& str) {
    size_t start = 0;
    while (start < str.size() && (str[start] == ' ' || str[start] == '\t' || str[start] == '\r' || str[start] == '\n')) {
        ++start;
    }
    size_t end = str.size();
    while (end > start && (str[end - 1] == ' ' || str[end - 1] == '\t' || str[end - 1] == '\r' || str[end - 1] == '\n')) {
        --end;
    }
    return str.substr(start, end - start);
}

// Keeps asking until the user enters a valid integer inside [minVal, maxVal]
int readValidatedInt(const std::string& prompt, int minVal, int maxVal) {
    int value = 0;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            std::cin.ignore(10000, '\n');
            return value;
        }
        std::cout << "Invalid input. Please enter a number between " << minVal << " and " << maxVal << ".\n";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
    }
}

// Reads a full non-empty line so names with spaces are not cut off
std::string readValidatedString(const std::string& prompt) {
    std::string input;
    while (true) {
        std::cout << prompt;
        if (std::getline(std::cin, input)) {
            input = trimWhitespace(input);
            if (!input.empty()) {
                return input;
            }
        }
        std::cout << "Invalid input. Please try again.\n";
    }
}

// Returns the battery drain rate per distance unit based on robot type
double getBatteryRate(RobotType type) {
    switch (type) {
    case ROBOT_PICKER:     return 0.20;
    case ROBOT_CARRIER:    return 0.25;
    case ROBOT_HEAVY_DUTY: return 0.35;
    default:               return 0.25;
    }
}

// Computes battery percentage used for a single leg using the project formula
double calculateLegConsumption(int distance, RobotType type, double carriedWeight, double maxCapacity) {
    if (distance <= 0 || maxCapacity <= 0.0) {
        return 0.0;
    }
    double rate = getBatteryRate(type);
    double loadFactor = 1.0 + 0.5 * (carriedWeight / maxCapacity);
    return static_cast<double>(distance) * rate * loadFactor;
}

// Verifies the robot has enough battery for the trip plus the 10% safety margin
bool hasSufficientBatteryWithReserve(double currentBattery, double totalEstimatedConsumption) {
    return currentBattery >= (totalEstimatedConsumption + 10.0);
}