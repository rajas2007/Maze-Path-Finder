#ifndef GRAPH_H
#define GRAPH_H

#include <vector>
#include "Maze.h"
#include "MazeTypes.h"

class Graph
{
private:
    int vertices;
    std::vector<std::vector<int>> adjacencyList;

    std::vector<int> lastBFSPath;
    std::vector<int> lastDijkstraPath;
    int lastDijkstraCost;

    bool dfsRecursive(int current, int destination,
                      std::vector<bool> &visited,
                      std::vector<int> &parent,
                      std::vector<int> &visitedOrder,
                      std::vector<AlgorithmEvent> &events,
                      const Maze &maze);

public:
    explicit Graph(int v = 49);

    void buildGraph(Maze &maze);
    void displayGraph() const;

    int getVertices() const;
    const std::vector<int>& getNeighbors(int vertex) const;
    const std::vector<std::vector<int>>& getAdjacencyList() const;

    // Structured algorithm runners (return fresh result, record events)
    AlgorithmResult runDFS(Maze &maze);
    AlgorithmResult runBFS(Maze &maze);
    AlgorithmResult runDijkstra(Maze &maze);

    int calculateCost(const std::vector<int> &path, const Maze &maze) const;

    // Legacy terminal methods (kept for backward compatibility)
    bool DFS(int current, int destination, std::vector<bool> &visited);
    void startDFS(Maze &maze);

    bool BFS(int start, int destination, std::vector<bool> &visited, std::vector<int> &parent);
    void startBFS(Maze &maze);

    void dijkstra(Maze &maze);
    void displayDijkstraPath(int start, int destination, std::vector<int> &parent, Maze &maze);
    void displayPath(int start, int destination, std::vector<int> &parent, Maze &maze);

    std::vector<int> getLastBFSPath() const;
    std::vector<int> getLastDijkstraPath() const;
    int getLastDijkstraCost() const;
};

#endif // GRAPH_H
