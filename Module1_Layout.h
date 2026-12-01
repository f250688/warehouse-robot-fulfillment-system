#ifndef MODULE1_LAYOUT_H
#define MODULE1_LAYOUT_H

#include "WarehouseCommon.h"

// Edge in the undirected weighted warehouse graph (adjacency list node)
struct PathwayEdge {
    std::string targetLocationId;
    int distance;
    PathwayStatus status;
    PathwayEdge* next;

    PathwayEdge(const std::string& targetId, int dist, PathwayStatus st = PATH_OPEN, PathwayEdge* nxt = nullptr);
};

// Vertex in the warehouse graph representing a location (RACK, PACKING, or CHARGING)
struct LocationNode {
    std::string id;
    LocationType type;
    std::string name;
    PathwayEdge* headEdge;
    LocationNode* next;

    LocationNode(const std::string& locId, LocationType locType, const std::string& locName, LocationNode* nxt = nullptr);
};

// Simple FIFO queue node used exclusively by BFS reachability traversal
struct BfsQueueNode {
    int index;
    BfsQueueNode* next;

    BfsQueueNode(int idx, BfsQueueNode* nxt = nullptr);
};

class WarehouseLayout {
private:
    LocationNode* headLocation;
    int locationCount;

    // Converts text tokens from input files into strongly typed enums
    bool parseLocationType(const std::string& token, LocationType& outType) const;
    bool parsePathwayStatus(const std::string& token, PathwayStatus& outStatus) const;

    // Directed edge helpers used to maintain symmetry on undirected pathways
    bool addDirectedEdge(LocationNode* fromNode, const std::string& toId, int distance, PathwayStatus status);
    bool removeDirectedEdge(LocationNode* fromNode, const std::string& toId);
    PathwayEdge* findDirectedEdge(LocationNode* fromNode, const std::string& toId) const;

    // Maps linked-list location nodes to dense indices [0 .. locationCount - 1] for BFS/Dijkstra arrays
    int getLocationIndex(const std::string& id) const;
    LocationNode* getLocationByIndex(int targetIdx) const;

public:
    WarehouseLayout();
    ~WarehouseLayout();

    static std::string locationTypeToString(LocationType type);
    static std::string pathwayStatusToString(PathwayStatus status);

    LocationNode* findLocation(const std::string& id) const;
    std::string findFirstLocationId() const;
    int getLocationCount() const;

    bool addLocation(const std::string& id, LocationType type, const std::string& name);
    bool addPathway(const std::string& locA, const std::string& locB, int distance, PathwayStatus status = PATH_OPEN);
    bool removePathway(const std::string& locA, const std::string& locB);
    bool setPathwayStatus(const std::string& locA, const std::string& locB, PathwayStatus newStatus);
    bool reopenPathway(const std::string& locA, const std::string& locB);
    bool isPathwayOpen(const std::string& locA, const std::string& locB) const;

    bool loadLocationsFromFile(const std::string& filename);
    bool loadPathwaysFromFile(const std::string& filename);

    void displayAllLocations() const;
    void searchLocationById(const std::string& id) const;
    bool areConnectedBFS(const std::string& startId, const std::string& endId) const;
    bool findShortestRoute(const std::string& startId, const std::string& endId,
        std::string*& outPath, int& outPathLen, int& outTotalDistance) const;

    // Searches actual graph nodes of type PACKING and picks the nearest reachable station
    bool findNearestPackingStation(const std::string& fromLocId, std::string& outPackingId,
        std::string*& outRoute, int& outRouteLen, int& outDist) const;

    void displayShortestRoute(const std::string& startId, const std::string& endId) const;
    void runMenu();
};

#endif