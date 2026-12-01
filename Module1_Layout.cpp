#include "Module1_Layout.h"

PathwayEdge::PathwayEdge(const std::string& targetId, int dist, PathwayStatus st, PathwayEdge* nxt)
    : targetLocationId(targetId), distance(dist), status(st), next(nxt) {
}

LocationNode::LocationNode(const std::string& locId, LocationType locType, const std::string& locName, LocationNode* nxt)
    : id(locId), type(locType), name(locName), headEdge(nullptr), next(nxt) {
}

BfsQueueNode::BfsQueueNode(int idx, BfsQueueNode* nxt)
    : index(idx), next(nxt) {
}

WarehouseLayout::WarehouseLayout() : headLocation(nullptr), locationCount(0) {}

// Free every edge list and location node manually so no graph memory leaks
WarehouseLayout::~WarehouseLayout() {
    LocationNode* locCurr = headLocation;
    while (locCurr) {
        PathwayEdge* edgeCurr = locCurr->headEdge;
        while (edgeCurr) {
            PathwayEdge* nextEdge = edgeCurr->next;
            delete edgeCurr;
            edgeCurr = nextEdge;
        }
        LocationNode* nextLoc = locCurr->next;
        delete locCurr;
        locCurr = nextLoc;
    }
    headLocation = nullptr;
    locationCount = 0;
}

bool WarehouseLayout::parseLocationType(const std::string& token, LocationType& outType) const {
    if (token == "RACK") { outType = LOC_RACK; return true; }
    if (token == "PACKING") { outType = LOC_PACKING; return true; }
    if (token == "CHARGING") { outType = LOC_CHARGING; return true; }
    return false;
}

bool WarehouseLayout::parsePathwayStatus(const std::string& token, PathwayStatus& outStatus) const {
    if (token == "OPEN") { outStatus = PATH_OPEN; return true; }
    if (token == "BLOCKED") { outStatus = PATH_BLOCKED; return true; }
    return false;
}

bool WarehouseLayout::addDirectedEdge(LocationNode* fromNode, const std::string& toId, int distance, PathwayStatus status) {
    if (!fromNode || distance <= 0) return false;
    PathwayEdge* curr = fromNode->headEdge;
    while (curr) {
        if (curr->targetLocationId == toId) return false;
        curr = curr->next;
    }
    fromNode->headEdge = new PathwayEdge(toId, distance, status, fromNode->headEdge);
    return true;
}

bool WarehouseLayout::removeDirectedEdge(LocationNode* fromNode, const std::string& toId) {
    if (!fromNode) return false;
    PathwayEdge* curr = fromNode->headEdge;
    PathwayEdge* prev = nullptr;
    while (curr) {
        if (curr->targetLocationId == toId) {
            if (prev) prev->next = curr->next;
            else fromNode->headEdge = curr->next;
            delete curr;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

PathwayEdge* WarehouseLayout::findDirectedEdge(LocationNode* fromNode, const std::string& toId) const {
    if (!fromNode) return nullptr;
    PathwayEdge* curr = fromNode->headEdge;
    while (curr) {
        if (curr->targetLocationId == toId) return curr;
        curr = curr->next;
    }
    return nullptr;
}

int WarehouseLayout::getLocationIndex(const std::string& id) const {
    int idx = 0;
    LocationNode* curr = headLocation;
    while (curr) {
        if (curr->id == id) return idx;
        curr = curr->next;
        ++idx;
    }
    return -1;
}

LocationNode* WarehouseLayout::getLocationByIndex(int targetIdx) const {
    if (targetIdx < 0) return nullptr;
    int idx = 0;
    LocationNode* curr = headLocation;
    while (curr) {
        if (idx == targetIdx) return curr;
        curr = curr->next;
        ++idx;
    }
    return nullptr;
}

std::string WarehouseLayout::locationTypeToString(LocationType type) {
    switch (type) {
    case LOC_RACK:     return "RACK";
    case LOC_PACKING:  return "PACKING";
    case LOC_CHARGING: return "CHARGING";
    default:           return "UNKNOWN";
    }
}

std::string WarehouseLayout::pathwayStatusToString(PathwayStatus status) {
    return (status == PATH_OPEN) ? "OPEN" : "BLOCKED";
}

LocationNode* WarehouseLayout::findLocation(const std::string& id) const {
    LocationNode* curr = headLocation;
    while (curr) {
        if (curr->id == id) return curr;
        curr = curr->next;
    }
    return nullptr;
}

// Returns the first loaded location ID so callers do not have to hardcode location IDs
std::string WarehouseLayout::findFirstLocationId() const {
    return headLocation ? headLocation->id : "";
}

int WarehouseLayout::getLocationCount() const {
    return locationCount;
}

bool WarehouseLayout::addLocation(const std::string& id, LocationType type, const std::string& name) {
    if (id.empty() || name.empty() || findLocation(id) != nullptr) return false;
    headLocation = new LocationNode(id, type, name, headLocation);
    ++locationCount;
    return true;
}

// Adds an undirected pathway by inserting directed edges in both adjacency lists
bool WarehouseLayout::addPathway(const std::string& locA, const std::string& locB, int distance, PathwayStatus status) {
    if (locA == locB || distance <= 0) return false;
    LocationNode* nodeA = findLocation(locA);
    LocationNode* nodeB = findLocation(locB);
    if (!nodeA || !nodeB) return false;
    if (findDirectedEdge(nodeA, locB) != nullptr || findDirectedEdge(nodeB, locA) != nullptr) return false;

    bool okA = addDirectedEdge(nodeA, locB, distance, status);
    bool okB = addDirectedEdge(nodeB, locA, distance, status);
    return okA && okB;
}

bool WarehouseLayout::removePathway(const std::string& locA, const std::string& locB) {
    LocationNode* nodeA = findLocation(locA);
    LocationNode* nodeB = findLocation(locB);
    if (!nodeA || !nodeB) return false;
    bool r1 = removeDirectedEdge(nodeA, locB);
    bool r2 = removeDirectedEdge(nodeB, locA);
    return r1 && r2;
}

bool WarehouseLayout::setPathwayStatus(const std::string& locA, const std::string& locB, PathwayStatus newStatus) {
    LocationNode* nodeA = findLocation(locA);
    LocationNode* nodeB = findLocation(locB);
    if (!nodeA || !nodeB) return false;
    PathwayEdge* e1 = findDirectedEdge(nodeA, locB);
    PathwayEdge* e2 = findDirectedEdge(nodeB, locA);
    if (!e1 || !e2) return false;
    e1->status = newStatus;
    e2->status = newStatus;
    return true;
}

bool WarehouseLayout::reopenPathway(const std::string& locA, const std::string& locB) {
    return setPathwayStatus(locA, locB, PATH_OPEN);
}

bool WarehouseLayout::isPathwayOpen(const std::string& locA, const std::string& locB) const {
    LocationNode* nodeA = findLocation(locA);
    if (!nodeA) return false;
    PathwayEdge* edge = findDirectedEdge(nodeA, locB);
    return (edge != nullptr && edge->status == PATH_OPEN);
}

bool WarehouseLayout::loadLocationsFromFile(const std::string& filename) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open locations file '" << filename << "'.\n";
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        std::istringstream iss(trimmed);
        std::string id, typeStr, name;
        if (!(iss >> id >> typeStr)) continue;
        std::getline(iss, name);
        name = trimWhitespace(name);
        if (name.empty()) name = id;

        LocationType locType;
        if (!parseLocationType(typeStr, locType)) {
            std::cerr << "Warning: Skipped location '" << id << "' due to invalid type '" << typeStr << "'.\n";
            continue;
        }
        if (!addLocation(id, locType, name)) {
            std::cerr << "Warning: Skipped duplicate or invalid location '" << id << "'.\n";
        }
    }
    file.close();
    return true;
}

bool WarehouseLayout::loadPathwaysFromFile(const std::string& filename) {
    std::ifstream file(filename.c_str());
    if (!file.is_open()) {
        std::cerr << "Error: Could not open pathways file '" << filename << "'.\n";
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trimWhitespace(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;
        std::istringstream iss(trimmed);
        std::string locA, locB, statusStr;
        int distance = 0;
        if (!(iss >> locA >> locB >> distance >> statusStr)) continue;
        PathwayStatus st;
        if (!parsePathwayStatus(statusStr, st)) {
            std::cerr << "Warning: Invalid pathway status '" << statusStr << "' for " << locA << "-" << locB << ".\n";
            continue;
        }
        if (!addPathway(locA, locB, distance, st)) {
            std::cerr << "Warning: Skipped invalid/duplicate pathway " << locA << "-" << locB << ".\n";
        }
    }
    file.close();
    return true;
}

void WarehouseLayout::displayAllLocations() const {
    if (!headLocation) {
        std::cout << "No locations loaded in the warehouse.\n";
        return;
    }
    std::cout << "\n--- WAREHOUSE LOCATIONS & PATHWAYS ---\n";
    LocationNode* curr = headLocation;
    while (curr) {
        std::cout << "[" << curr->id << "] (" << locationTypeToString(curr->type) << ") - " << curr->name << "\n";
        PathwayEdge* edge = curr->headEdge;
        if (!edge) {
            std::cout << "   Connections: None\n";
        }
        else {
            std::cout << "   Connections: ";
            while (edge) {
                std::cout << edge->targetLocationId << " (dist: " << edge->distance;
                if (edge->status == PATH_BLOCKED) std::cout << ", [BLOCKED]";
                else std::cout << ", OPEN";
                std::cout << ")";
                if (edge->next) std::cout << " | ";
                edge = edge->next;
            }
            std::cout << "\n";
        }
        curr = curr->next;
    }
}

void WarehouseLayout::searchLocationById(const std::string& id) const {
    LocationNode* loc = findLocation(id);
    if (!loc) {
        std::cout << "Location '" << id << "' not found.\n";
        return;
    }
    std::cout << "Found Location -> ID: " << loc->id
        << ", Type: " << locationTypeToString(loc->type)
        << ", Name: " << loc->name << "\n";
    PathwayEdge* edge = loc->headEdge;
    while (edge) {
        std::cout << "  -> " << edge->targetLocationId
            << " | Distance: " << edge->distance
            << " | Status: " << pathwayStatusToString(edge->status) << "\n";
        edge = edge->next;
    }
}

// Checks reachability over OPEN pathways using a manual FIFO queue
bool WarehouseLayout::areConnectedBFS(const std::string& startId, const std::string& endId) const {
    int startIdx = getLocationIndex(startId);
    int endIdx = getLocationIndex(endId);
    if (startIdx < 0 || endIdx < 0 || locationCount <= 0) return false;
    if (startIdx == endIdx) return true;

    bool* visited = new bool[locationCount];
    for (int i = 0; i < locationCount; ++i) visited[i] = false;

    BfsQueueNode* front = new BfsQueueNode(startIdx, nullptr);
    BfsQueueNode* rear = front;
    visited[startIdx] = true;

    bool found = false;
    while (front != nullptr && !found) {
        int currIdx = front->index;
        BfsQueueNode* temp = front;
        front = front->next;
        if (front == nullptr) rear = nullptr;
        delete temp;

        LocationNode* currNode = getLocationByIndex(currIdx);
        PathwayEdge* edge = currNode ? currNode->headEdge : nullptr;
        while (edge) {
            if (edge->status == PATH_OPEN) {
                int nextIdx = getLocationIndex(edge->targetLocationId);
                if (nextIdx >= 0 && !visited[nextIdx]) {
                    if (nextIdx == endIdx) {
                        found = true;
                        break;
                    }
                    visited[nextIdx] = true;
                    BfsQueueNode* newNode = new BfsQueueNode(nextIdx, nullptr);
                    if (rear) {
                        rear->next = newNode;
                        rear = newNode;
                    }
                    else {
                        front = rear = newNode;
                    }
                }
            }
            edge = edge->next;
        }
    }

    while (front != nullptr) {
        BfsQueueNode* temp = front;
        front = front->next;
        delete temp;
    }
    delete[] visited;
    return found;
}

// Dijkstra shortest path over OPEN pathways with tie-breakers: fewer hops, then smaller ID
bool WarehouseLayout::findShortestRoute(const std::string& startId, const std::string& endId,
    std::string*& outPath, int& outPathLen, int& outTotalDistance) const {
    outPath = nullptr;
    outPathLen = 0;
    outTotalDistance = INT_MAX;

    int startIdx = getLocationIndex(startId);
    int endIdx = getLocationIndex(endId);
    if (startIdx < 0 || endIdx < 0 || locationCount <= 0) return false;

    if (startIdx == endIdx) {
        outPathLen = 1;
        outPath = new std::string[1];
        outPath[0] = startId;
        outTotalDistance = 0;
        return true;
    }

    int* dist = new int[locationCount];
    int* hopCount = new int[locationCount];
    int* parent = new int[locationCount];
    bool* settled = new bool[locationCount];

    for (int i = 0; i < locationCount; ++i) {
        dist[i] = INT_MAX;
        hopCount[i] = INT_MAX;
        parent[i] = -1;
        settled[i] = false;
    }

    dist[startIdx] = 0;
    hopCount[startIdx] = 0;

    for (int step = 0; step < locationCount; ++step) {
        int u = -1;
        for (int i = 0; i < locationCount; ++i) {
            if (!settled[i] && dist[i] != INT_MAX) {
                if (u == -1 || dist[i] < dist[u] ||
                    (dist[i] == dist[u] && hopCount[i] < hopCount[u])) {
                    u = i;
                }
            }
        }

        if (u == -1 || u == endIdx) break;
        settled[u] = true;

        LocationNode* uNode = getLocationByIndex(u);
        PathwayEdge* edge = uNode ? uNode->headEdge : nullptr;
        while (edge) {
            if (edge->status == PATH_OPEN) {
                int v = getLocationIndex(edge->targetLocationId);
                if (v >= 0 && !settled[v]) {
                    int newDist = dist[u] + edge->distance;
                    int newHops = hopCount[u] + 1;
                    bool better = false;
                    if (newDist < dist[v]) {
                        better = true;
                    }
                    else if (newDist == dist[v]) {
                        if (newHops < hopCount[v]) {
                            better = true;
                        }
                        else if (newHops == hopCount[v] && parent[v] != -1) {
                            LocationNode* prevParent = getLocationByIndex(parent[v]);
                            if (prevParent && uNode->id < prevParent->id) {
                                better = true;
                            }
                        }
                    }
                    if (better) {
                        dist[v] = newDist;
                        hopCount[v] = newHops;
                        parent[v] = u;
                    }
                }
            }
            edge = edge->next;
        }
    }

    if (dist[endIdx] == INT_MAX) {
        delete[] dist;
        delete[] hopCount;
        delete[] parent;
        delete[] settled;
        return false;
    }

    outTotalDistance = dist[endIdx];
    outPathLen = hopCount[endIdx] + 1;
    outPath = new std::string[outPathLen];

    int trace = endIdx;
    for (int i = outPathLen - 1; i >= 0; --i) {
        LocationNode* traceNode = getLocationByIndex(trace);
        outPath[i] = traceNode ? traceNode->id : "";
        trace = parent[trace];
    }

    delete[] dist;
    delete[] hopCount;
    delete[] parent;
    delete[] settled;
    return true;
}

// Walks every actual location node in the warehouse graph to find the nearest reachable PACKING node
bool WarehouseLayout::findNearestPackingStation(const std::string& fromLocId, std::string& outPackingId,
    std::string*& outRoute, int& outRouteLen, int& outDist) const {
    outPackingId = "";
    outRoute = nullptr;
    outRouteLen = 0;
    outDist = INT_MAX;

    bool foundAny = false;
    LocationNode* curr = headLocation;
    while (curr) {
        if (curr->type == LOC_PACKING) {
            std::string* candPath = nullptr;
            int candLen = 0;
            int candDist = 0;
            if (findShortestRoute(fromLocId, curr->id, candPath, candLen, candDist)) {
                bool better = (!foundAny) ||
                    (candDist < outDist) ||
                    (candDist == outDist && curr->id < outPackingId);
                if (better) {
                    delete[] outRoute;
                    outRoute = candPath;
                    outRouteLen = candLen;
                    outDist = candDist;
                    outPackingId = curr->id;
                    foundAny = true;
                }
                else {
                    delete[] candPath;
                }
            }
        }
        curr = curr->next;
    }
    return foundAny;
}

void WarehouseLayout::displayShortestRoute(const std::string& startId, const std::string& endId) const {
    if (!findLocation(startId) || !findLocation(endId)) {
        std::cout << "Route failed: Start or end location does not exist.\n";
        return;
    }
    std::string* path = nullptr;
    int pathLen = 0;
    int totalDist = 0;
    if (!findShortestRoute(startId, endId, path, pathLen, totalDist)) {
        std::cout << "No open route exists from " << startId << " to " << endId << ".\n";
        return;
    }
    std::cout << "Shortest Route (" << startId << " -> " << endId << "): ";
    for (int i = 0; i < pathLen; ++i) {
        std::cout << path[i];
        if (i + 1 < pathLen) std::cout << " -> ";
    }
    std::cout << " | Total Distance: " << totalDist << " units\n";
    delete[] path;
}

void WarehouseLayout::runMenu() {
    while (true) {
        std::cout << "\n=== MODULE 1: WAREHOUSE LAYOUT & PATHWAYS ===\n"
            << "1. Display all locations and pathways\n"
            << "2. Add a new location\n"
            << "3. Add a pathway\n"
            << "4. Remove a pathway\n"
            << "5. Block a pathway\n"
            << "6. Reopen a blocked pathway\n"
            << "7. Search location by ID\n"
            << "8. Check connectivity (BFS)\n"
            << "9. Find shortest route (Dijkstra)\n"
            << "0. Back to Main Menu\n";
        int choice = readValidatedInt("Enter choice: ", 0, 9);
        if (choice == 0) break;

        if (choice == 1) {
            displayAllLocations();
        }
        else if (choice == 2) {
            std::string id = readValidatedString("Location ID (e.g., L16): ");
            int t = readValidatedInt("Type (1=RACK, 2=PACKING, 3=CHARGING): ", 1, 3);
            std::string name = readValidatedString("Location Name: ");
            LocationType type = (t == 1) ? LOC_RACK : ((t == 2) ? LOC_PACKING : LOC_CHARGING);
            std::cout << (addLocation(id, type, name) ? "Location added.\n" : "Failed (duplicate ID or invalid input).\n");
        }
        else if (choice == 3) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            int dist = readValidatedInt("Distance (> 0): ", 1, 100000);
            std::cout << (addPathway(a, b, dist, PATH_OPEN) ? "Pathway added.\n" : "Failed to add pathway.\n");
        }
        else if (choice == 4) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            std::cout << (removePathway(a, b) ? "Pathway removed.\n" : "Pathway not found.\n");
        }
        else if (choice == 5) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            std::cout << (setPathwayStatus(a, b, PATH_BLOCKED) ? "Pathway blocked.\n" : "Pathway not found.\n");
        }
        else if (choice == 6) {
            std::string a = readValidatedString("Location A ID: ");
            std::string b = readValidatedString("Location B ID: ");
            std::cout << (reopenPathway(a, b) ? "Pathway reopened.\n" : "Pathway not found.\n");
        }
        else if (choice == 7) {
            std::string id = readValidatedString("Location ID: ");
            searchLocationById(id);
        }
        else if (choice == 8) {
            std::string a = readValidatedString("Start Location ID: ");
            std::string b = readValidatedString("End Location ID: ");
            std::cout << (areConnectedBFS(a, b) ? "Locations ARE connected via open paths.\n"
                : "Locations are NOT connected via open paths.\n");
        }
        else if (choice == 9) {
            std::string a = readValidatedString("Start Location ID: ");
            std::string b = readValidatedString("End Location ID: ");
            displayShortestRoute(a, b);
        }
    }
}