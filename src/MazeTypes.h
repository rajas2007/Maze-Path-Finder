#ifndef MAZE_TYPES_H
#define MAZE_TYPES_H

#include <vector>
#include <string>

// Cell type encoding
enum class CellType {
    Normal = 0,
    Wall = 1,
    Source = 2,
    Destination = 3,
    Checkpoint = 4,
    Difficult = 6,
    Hazard = 7
};

inline int getCellCostFromType(CellType type) {
    switch (type) {
        case CellType::Difficult: return 2;
        case CellType::Hazard: return 5;
        default: return 1;
    }
}

inline CellType intToCellType(int val) {
    switch (val) {
        case 1: return CellType::Wall;
        case 2: return CellType::Source;
        case 3: return CellType::Destination;
        case 4: return CellType::Checkpoint;
        case 6: return CellType::Difficult;
        case 7: return CellType::Hazard;
        default: return CellType::Normal;
    }
}

inline int cellTypeToInt(CellType type) {
    return static_cast<int>(type);
}

inline const char* getCellTypeName(CellType type) {
    switch (type) {
        case CellType::Wall: return "Wall";
        case CellType::Source: return "Source";
        case CellType::Destination: return "Destination";
        case CellType::Checkpoint: return "Checkpoint";
        case CellType::Difficult: return "Difficult Terrain (Cost 2)";
        case CellType::Hazard: return "Hazardous Terrain (Cost 5)";
        default: return "Normal Path (Cost 1)";
    }
}

enum class AlgorithmType {
    DFS,
    BFS,
    Dijkstra,
    AStar,
    GreedyBestFirst,
    BellmanFord,
    IDDFS,
    BidirectionalBFS
};

inline const char* getAlgorithmName(AlgorithmType algo) {
    switch (algo) {
        case AlgorithmType::DFS: return "DFS";
        case AlgorithmType::BFS: return "BFS";
        case AlgorithmType::Dijkstra: return "Dijkstra";
        case AlgorithmType::AStar: return "A*";
        case AlgorithmType::GreedyBestFirst: return "Greedy Best-First";
        case AlgorithmType::BellmanFord: return "Bellman-Ford";
        case AlgorithmType::IDDFS: return "IDDFS";
        case AlgorithmType::BidirectionalBFS: return "Bidirectional BFS";
        default: return "Unknown";
    }
}

enum class EventType {
    AlgorithmStarted,
    CellDiscovered,
    CellVisited,
    DistanceUpdated,
    CellBacktracked,
    PathReconstructed,
    AlgorithmFinished,
    NoPathFound
};

struct AlgorithmEvent {
    EventType type = EventType::AlgorithmStarted;
    int vertex = -1;
    int row = -1;
    int col = -1;
    int distance = 0;       // For Dijkstra distance updates
    int parentVertex = -1;  // For tracing parents / tree
    std::string message;
};

struct AlgorithmResult {
    AlgorithmType algorithm = AlgorithmType::BFS;
    bool found = false;
    std::vector<int> path;          // vertex IDs along path
    std::vector<int> visitedOrder;  // sequence of visited vertices
    int moves = 0;                  // path.size() - 1 if found, else 0
    int totalCost = 0;              // sum of entry costs along path
    int exploredCount = 0;          // number of explored vertices
    std::vector<AlgorithmEvent> events;
    std::string statusMessage;

    void clear() {
        algorithm = AlgorithmType::BFS;
        found = false;
        path.clear();
        visitedOrder.clear();
        moves = 0;
        totalCost = 0;
        exploredCount = 0;
        events.clear();
        statusMessage.clear();
    }
};

#endif // MAZE_TYPES_H
