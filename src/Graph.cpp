#include <iostream>
#include <queue>
#include <vector>
#include <algorithm>
#include <functional>
#include <tuple>
#include <cstdlib>
#include "Graph.h"

using namespace std;

Graph::Graph(int v)
{
    vertices = (v > 0) ? v : 49;
    adjacencyList.resize(vertices);
    lastDijkstraCost = 0;
}

void Graph::buildGraph(Maze &maze)
{
    int rows = maze.getRows();
    int cols = maze.getCols();
    vertices = rows * cols;

    adjacencyList.clear();
    adjacencyList.resize(vertices);

    int directions[4][2] =
    {
        {-1, 0},
        {1, 0},
        {0, -1},
        {0, 1}
    };

    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            if (maze.getCell(i, j) == 1) // Wall
                continue;

            int current = i * cols + j;

            for (int d = 0; d < 4; d++)
            {
                int newRow = i + directions[d][0];
                int newCol = j + directions[d][1];

                if (newRow >= 0 && newRow < rows &&
                    newCol >= 0 && newCol < cols)
                {
                    if (maze.getCell(newRow, newCol) != 1)
                    {
                        int neighbor = newRow * cols + newCol;
                        adjacencyList[current].push_back(neighbor);
                    }
                }
            }
        }
    }
}

void Graph::displayGraph() const
{
    cout << endl;
    cout << "========== GRAPH ADJACENCY LIST ==========" << endl;

    for (int i = 0; i < vertices; i++)
    {
        if (!adjacencyList[i].empty())
        {
            cout << "Vertex " << i << " -> ";

            for (int neighbor : adjacencyList[i])
            {
                cout << neighbor << " ";
            }

            cout << endl;
        }
    }
}

int Graph::getVertices() const
{
    return vertices;
}

const vector<int>& Graph::getNeighbors(int vertex) const
{
    static const vector<int> emptyVec;
    if (vertex >= 0 && vertex < vertices)
    {
        return adjacencyList[vertex];
    }
    return emptyVec;
}

const vector<vector<int>>& Graph::getAdjacencyList() const
{
    return adjacencyList;
}

int Graph::calculateCost(const vector<int> &path, const Maze &maze) const
{
    if (path.size() <= 1)
        return 0;

    int totalCost = 0;
    int cols = maze.getCols();

    for (size_t i = 1; i < path.size(); i++)
    {
        int row = path[i] / cols;
        int col = path[i] % cols;
        totalCost += maze.getCellCost(row, col);
    }

    return totalCost;
}

bool Graph::dfsRecursive(int current, int destination,
                         vector<bool> &visited,
                         vector<int> &parent,
                         vector<int> &visitedOrder,
                         vector<AlgorithmEvent> &events,
                         const Maze &maze)
{
    visited[current] = true;
    visitedOrder.push_back(current);

    int cols = maze.getCols();
    AlgorithmEvent ev;
    ev.type = EventType::CellVisited;
    ev.vertex = current;
    ev.row = current / cols;
    ev.col = current % cols;
    ev.parentVertex = parent[current];
    ev.message = "DFS visited vertex " + to_string(current);
    events.push_back(ev);

    if (current == destination)
    {
        return true;
    }

    for (int neighbor : adjacencyList[current])
    {
        if (!visited[neighbor])
        {
            parent[neighbor] = current;

            AlgorithmEvent discEv;
            discEv.type = EventType::CellDiscovered;
            discEv.vertex = neighbor;
            discEv.row = neighbor / cols;
            discEv.col = neighbor % cols;
            discEv.parentVertex = current;
            discEv.message = "DFS discovered vertex " + to_string(neighbor);
            events.push_back(discEv);

            if (dfsRecursive(neighbor, destination, visited, parent, visitedOrder, events, maze))
            {
                return true;
            }

            AlgorithmEvent backEv;
            backEv.type = EventType::CellBacktracked;
            backEv.vertex = current;
            backEv.row = current / cols;
            backEv.col = current % cols;
            backEv.message = "DFS backtracked to vertex " + to_string(current);
            events.push_back(backEv);
        }
    }

    return false;
}

AlgorithmResult Graph::runDFS(Maze &maze)
{
    AlgorithmResult result;
    result.algorithm = AlgorithmType::DFS;

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    vector<bool> visited(vertices, false);
    vector<int> parent(vertices, -1);

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.message = "Started DFS";
    result.events.push_back(startEv);

    bool found = dfsRecursive(start, end, visited, parent, result.visitedOrder, result.events, maze);

    result.found = found;
    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (found)
    {
        vector<int> path;
        int curr = end;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());

        result.path = path;
        result.moves = static_cast<int>(path.size()) - 1;
        result.totalCost = calculateCost(path, maze);
        result.statusMessage = "DFS found a route (exploration order, does not guarantee shortest path).";

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.message = "Route reconstructed with " + to_string(result.moves) + " moves.";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "DFS completed.";
        result.events.push_back(finishEv);
    }
    else
    {
        result.statusMessage = "Destination cannot be reached using DFS.";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

AlgorithmResult Graph::runBFS(Maze &maze)
{
    AlgorithmResult result;
    result.algorithm = AlgorithmType::BFS;

    // Clear previous state
    lastBFSPath.clear();

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    vector<bool> visited(vertices, false);
    vector<int> parent(vertices, -1);
    queue<int> q;

    q.push(start);
    visited[start] = true;
    parent[start] = -1;

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.message = "Started BFS";
    result.events.push_back(startEv);

    bool found = false;

    while (!q.empty())
    {
        int current = q.front();
        q.pop();

        result.visitedOrder.push_back(current);

        AlgorithmEvent visitEv;
        visitEv.type = EventType::CellVisited;
        visitEv.vertex = current;
        visitEv.row = current / cols;
        visitEv.col = current % cols;
        visitEv.parentVertex = parent[current];
        visitEv.message = "BFS visited vertex " + to_string(current);
        result.events.push_back(visitEv);

        if (current == end)
        {
            found = true;
            break;
        }

        for (int neighbor : adjacencyList[current])
        {
            if (!visited[neighbor])
            {
                visited[neighbor] = true;
                parent[neighbor] = current;
                q.push(neighbor);

                AlgorithmEvent discEv;
                discEv.type = EventType::CellDiscovered;
                discEv.vertex = neighbor;
                discEv.row = neighbor / cols;
                discEv.col = neighbor % cols;
                discEv.parentVertex = current;
                discEv.message = "BFS queued neighbor " + to_string(neighbor);
                result.events.push_back(discEv);
            }
        }
    }

    result.found = found;
    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (found)
    {
        vector<int> path;
        int curr = end;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());

        result.path = path;
        result.moves = static_cast<int>(path.size()) - 1;
        result.totalCost = calculateCost(path, maze);
        result.statusMessage = "BFS found shortest path by moves (" + to_string(result.moves) + " moves, cost " + to_string(result.totalCost) + ").";

        lastBFSPath = path;

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.message = "Route reconstructed with " + to_string(result.moves) + " moves.";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "BFS completed.";
        result.events.push_back(finishEv);
    }
    else
    {
        result.statusMessage = "Destination cannot be reached using BFS.";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

AlgorithmResult Graph::runDijkstra(Maze &maze)
{
    AlgorithmResult result;
    result.algorithm = AlgorithmType::Dijkstra;

    // Clear previous state
    lastDijkstraPath.clear();
    lastDijkstraCost = 0;

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    const int INF = 1000000000;
    vector<int> distance(vertices, INF);
    vector<int> parent(vertices, -1);
    vector<bool> settled(vertices, false);

    priority_queue<pair<int, int>,
                   vector<pair<int, int>>,
                   greater<pair<int, int>>> pq;

    distance[start] = 0;
    pq.push({0, start});

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.distance = 0;
    startEv.message = "Started Dijkstra";
    result.events.push_back(startEv);

    bool reachedDestination = false;

    while (!pq.empty())
    {
        int currentDistance = pq.top().first;
        int current = pq.top().second;
        pq.pop();

        if (currentDistance > distance[current])
            continue;

        if (!settled[current])
        {
            settled[current] = true;
            result.visitedOrder.push_back(current);

            AlgorithmEvent visitEv;
            visitEv.type = EventType::CellVisited;
            visitEv.vertex = current;
            visitEv.row = current / cols;
            visitEv.col = current % cols;
            visitEv.distance = currentDistance;
            visitEv.parentVertex = parent[current];
            visitEv.message = "Dijkstra settled vertex " + to_string(current) + " at cost " + to_string(currentDistance);
            result.events.push_back(visitEv);
        }

        if (current == end)
        {
            reachedDestination = true;
            break;
        }

        for (int neighbor : adjacencyList[current])
        {
            int row = neighbor / cols;
            int col = neighbor % cols;
            int movementCost = maze.getCellCost(row, col);
            int newDistance = currentDistance + movementCost;

            if (newDistance < distance[neighbor])
            {
                distance[neighbor] = newDistance;
                parent[neighbor] = current;
                pq.push({newDistance, neighbor});

                AlgorithmEvent distEv;
                distEv.type = EventType::DistanceUpdated;
                distEv.vertex = neighbor;
                distEv.row = row;
                distEv.col = col;
                distEv.distance = newDistance;
                distEv.parentVertex = current;
                distEv.message = "Updated vertex " + to_string(neighbor) + " distance to " + to_string(newDistance);
                result.events.push_back(distEv);
            }
        }
    }

    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (reachedDestination && distance[end] < INF)
    {
        result.found = true;

        vector<int> path;
        int curr = end;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());

        result.path = path;
        result.moves = static_cast<int>(path.size()) - 1;
        result.totalCost = distance[end];
        result.statusMessage = "Dijkstra found minimum weighted-cost route (" + to_string(result.moves) + " moves, cost " + to_string(result.totalCost) + ").";

        lastDijkstraPath = path;
        lastDijkstraCost = distance[end];

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.distance = distance[end];
        pathEv.message = "Route reconstructed with minimum cost " + to_string(result.totalCost) + ".";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "Dijkstra completed.";
        result.events.push_back(finishEv);
    }
    else
    {
        result.found = false;
        result.statusMessage = "Destination cannot be reached using Dijkstra.";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

AlgorithmResult Graph::runAStarWeighted(Maze &maze, int heuristicWeight, AlgorithmType algoType)
{
    AlgorithmResult result;
    result.algorithm = algoType;
    const string algoName = getAlgorithmName(algoType);

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    auto manhattan = [&](int vertex) {
        int r = vertex / cols;
        int c = vertex % cols;
        return std::abs(r - destination.row) + std::abs(c - destination.col);
    };

    const int INF = 1000000000;
    vector<int> gScore(vertices, INF);
    vector<int> parent(vertices, -1);
    vector<bool> closed(vertices, false);

    // Min-heap ordered by (f = g + w*h, h, vertex)
    using PQEntry = tuple<int, int, int>;
    priority_queue<PQEntry, vector<PQEntry>, greater<PQEntry>> pq;

    int hStart = manhattan(start);
    gScore[start] = 0;
    pq.push(make_tuple(heuristicWeight * hStart, hStart, start));

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.distance = 0;
    startEv.message = "Started " + algoName + " (f = g + " +
                      (heuristicWeight == 1 ? string("h") : to_string(heuristicWeight) + "*h") +
                      ", Manhattan heuristic)";
    result.events.push_back(startEv);

    bool reachedDestination = false;

    while (!pq.empty())
    {
        int fCurr = get<0>(pq.top());
        int hCurr = get<1>(pq.top());
        int current = get<2>(pq.top());
        pq.pop();

        int currentG = fCurr - heuristicWeight * hCurr;
        if (currentG > gScore[current] || closed[current])
            continue;

        closed[current] = true;
        result.visitedOrder.push_back(current);

        AlgorithmEvent visitEv;
        visitEv.type = EventType::CellVisited;
        visitEv.vertex = current;
        visitEv.row = current / cols;
        visitEv.col = current % cols;
        visitEv.distance = currentG;
        visitEv.parentVertex = parent[current];
        visitEv.message = algoName + " settled vertex " + to_string(current) +
                          " (g=" + to_string(currentG) +
                          ", h=" + to_string(hCurr) +
                          ", f=" + to_string(fCurr) + ")";
        result.events.push_back(visitEv);

        if (current == end)
        {
            reachedDestination = true;
            break;
        }

        for (int neighbor : adjacencyList[current])
        {
            if (closed[neighbor])
                continue;

            int row = neighbor / cols;
            int col = neighbor % cols;
            int movementCost = maze.getCellCost(row, col);
            int tentativeG = currentG + movementCost;

            if (tentativeG < gScore[neighbor])
            {
                gScore[neighbor] = tentativeG;
                parent[neighbor] = current;
                int hNeighbor = manhattan(neighbor);
                int fNeighbor = tentativeG + heuristicWeight * hNeighbor;
                pq.push(make_tuple(fNeighbor, hNeighbor, neighbor));

                AlgorithmEvent distEv;
                distEv.type = EventType::DistanceUpdated;
                distEv.vertex = neighbor;
                distEv.row = row;
                distEv.col = col;
                distEv.distance = tentativeG;
                distEv.parentVertex = current;
                distEv.message = algoName + " updated vertex " + to_string(neighbor) +
                                 " (g=" + to_string(tentativeG) + ", f=" + to_string(fNeighbor) + ")";
                result.events.push_back(distEv);
            }
        }
    }

    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (reachedDestination && gScore[end] < INF)
    {
        result.found = true;

        vector<int> path;
        int curr = end;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());

        result.path = path;
        result.moves = static_cast<int>(path.size()) - 1;
        result.totalCost = gScore[end];
        result.statusMessage = algoName + " found route (" + to_string(result.moves) +
                               " moves, cost " + to_string(result.totalCost) + ").";

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.distance = gScore[end];
        pathEv.message = "Route reconstructed with cost " + to_string(result.totalCost) + ".";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = algoName + " completed.";
        result.events.push_back(finishEv);
    }
    else
    {
        result.found = false;
        result.statusMessage = "Destination cannot be reached using " + algoName + ".";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

AlgorithmResult Graph::runAStar(Maze &maze)
{
    return runAStarWeighted(maze, 1, AlgorithmType::AStar);
}

AlgorithmResult Graph::runBellmanFord(Maze &maze)
{
    AlgorithmResult result;
    result.algorithm = AlgorithmType::BellmanFord;

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    const int INF = 1000000000;
    vector<int> distance(vertices, INF);
    vector<int> parent(vertices, -1);
    vector<bool> recordedVisited(vertices, false);

    distance[start] = 0;
    recordedVisited[start] = true;
    result.visitedOrder.push_back(start);

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.distance = 0;
    startEv.message = "Started Bellman-Ford (up to V-1 edge relaxation passes)";
    result.events.push_back(startEv);

    AlgorithmEvent startVisitEv;
    startVisitEv.type = EventType::CellVisited;
    startVisitEv.vertex = start;
    startVisitEv.row = source.row;
    startVisitEv.col = source.col;
    startVisitEv.distance = 0;
    startVisitEv.message = "Bellman-Ford initialized source vertex " + to_string(start);
    result.events.push_back(startVisitEv);

    int passesUsed = 0;
    for (int iter = 0; iter < vertices - 1; ++iter)
    {
        bool changed = false;
        for (int u = 0; u < vertices; ++u)
        {
            if (distance[u] == INF)
                continue;

            for (int v : adjacencyList[u])
            {
                int row = v / cols;
                int col = v % cols;
                int weight = maze.getCellCost(row, col);
                int newDist = distance[u] + weight;

                if (newDist < distance[v])
                {
                    distance[v] = newDist;
                    parent[v] = u;
                    changed = true;

                    if (!recordedVisited[v])
                    {
                        recordedVisited[v] = true;
                        result.visitedOrder.push_back(v);

                        AlgorithmEvent visitEv;
                        visitEv.type = EventType::CellVisited;
                        visitEv.vertex = v;
                        visitEv.row = row;
                        visitEv.col = col;
                        visitEv.distance = newDist;
                        visitEv.parentVertex = u;
                        visitEv.message = "Bellman-Ford reached vertex " + to_string(v) +
                                          " (pass " + to_string(iter + 1) + ", cost=" + to_string(newDist) + ")";
                        result.events.push_back(visitEv);
                    }

                    AlgorithmEvent distEv;
                    distEv.type = EventType::DistanceUpdated;
                    distEv.vertex = v;
                    distEv.row = row;
                    distEv.col = col;
                    distEv.distance = newDist;
                    distEv.parentVertex = u;
                    distEv.message = "Bellman-Ford relaxed vertex " + to_string(v) +
                                     " to cost " + to_string(newDist) + " (pass " + to_string(iter + 1) + ")";
                    result.events.push_back(distEv);
                }
            }
        }
        passesUsed = iter + 1;
        if (!changed)
            break;
    }

    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (distance[end] < INF)
    {
        result.found = true;

        vector<int> path;
        int curr = end;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());

        result.path = path;
        result.moves = static_cast<int>(path.size()) - 1;
        result.totalCost = distance[end];
        result.statusMessage = "Bellman-Ford found minimum weighted-cost route in " +
                               to_string(passesUsed) + " pass(es) (" +
                               to_string(result.moves) + " moves, cost " + to_string(result.totalCost) + ").";

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.distance = distance[end];
        pathEv.message = "Route reconstructed with minimum cost " + to_string(result.totalCost) + ".";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "Bellman-Ford completed in " + to_string(passesUsed) + " pass(es).";
        result.events.push_back(finishEv);
    }
    else
    {
        result.found = false;
        result.statusMessage = "Destination cannot be reached using Bellman-Ford.";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

bool Graph::iddfsRecursive(int current, int destination, int depth, int depthLimit,
                           vector<int> &bestDepth,
                           vector<int> &parent,
                           vector<bool> &everVisited,
                           vector<int> &visitedOrder,
                           vector<AlgorithmEvent> &events,
                           const Maze &maze,
                           bool &anyCutoff)
{
    if (!everVisited[current])
    {
        everVisited[current] = true;
        visitedOrder.push_back(current);
    }

    int cols = maze.getCols();
    AlgorithmEvent visitEv;
    visitEv.type = EventType::CellVisited;
    visitEv.vertex = current;
    visitEv.row = current / cols;
    visitEv.col = current % cols;
    visitEv.parentVertex = parent[current];
    visitEv.message = "IDDFS (limit " + to_string(depthLimit) + ") visited vertex " +
                      to_string(current) + " at depth " + to_string(depth);
    events.push_back(visitEv);

    if (current == destination)
        return true;

    if (depth >= depthLimit)
    {
        for (int neighbor : adjacencyList[current])
        {
            if (depth + 1 < bestDepth[neighbor])
            {
                anyCutoff = true;
                break;
            }
        }
        return false;
    }

    for (int neighbor : adjacencyList[current])
    {
        if (depth + 1 < bestDepth[neighbor])
        {
            bestDepth[neighbor] = depth + 1;
            parent[neighbor] = current;

            AlgorithmEvent discEv;
            discEv.type = EventType::CellDiscovered;
            discEv.vertex = neighbor;
            discEv.row = neighbor / cols;
            discEv.col = neighbor % cols;
            discEv.parentVertex = current;
            discEv.message = "IDDFS discovered vertex " + to_string(neighbor) +
                             " at depth " + to_string(depth + 1);
            events.push_back(discEv);

            if (iddfsRecursive(neighbor, destination, depth + 1, depthLimit,
                               bestDepth, parent, everVisited, visitedOrder,
                               events, maze, anyCutoff))
            {
                return true;
            }

            AlgorithmEvent backEv;
            backEv.type = EventType::CellBacktracked;
            backEv.vertex = current;
            backEv.row = current / cols;
            backEv.col = current % cols;
            backEv.message = "IDDFS backtracked to vertex " + to_string(current);
            events.push_back(backEv);
        }
    }

    return false;
}

AlgorithmResult Graph::runIDDFS(Maze &maze)
{
    AlgorithmResult result;
    result.algorithm = AlgorithmType::IDDFS;

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.message = "Started Iterative Deepening DFS (IDDFS)";
    result.events.push_back(startEv);

    const int INF = 1000000000;
    vector<int> bestDepth(vertices, INF);
    vector<int> parent(vertices, -1);
    vector<bool> everVisited(vertices, false);

    bool found = false;
    int foundDepth = 0;

    for (int depthLimit = 0; depthLimit < vertices; ++depthLimit)
    {
        fill(bestDepth.begin(), bestDepth.end(), INF);
        fill(parent.begin(), parent.end(), -1);
        bestDepth[start] = 0;

        bool anyCutoff = false;
        if (iddfsRecursive(start, end, 0, depthLimit, bestDepth, parent,
                           everVisited, result.visitedOrder, result.events,
                           maze, anyCutoff))
        {
            found = true;
            foundDepth = depthLimit;
            break;
        }

        if (!anyCutoff)
            break;
    }

    result.found = found;
    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (found)
    {
        vector<int> path;
        int curr = end;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());

        result.path = path;
        result.moves = static_cast<int>(path.size()) - 1;
        result.totalCost = calculateCost(path, maze);
        result.statusMessage = "IDDFS found shortest path by moves at depth limit " +
                               to_string(foundDepth) + " (" + to_string(result.moves) +
                               " moves, cost " + to_string(result.totalCost) + ").";

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.message = "Route reconstructed with " + to_string(result.moves) + " moves.";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "IDDFS completed.";
        result.events.push_back(finishEv);
    }
    else
    {
        result.statusMessage = "Destination cannot be reached using IDDFS.";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

AlgorithmResult Graph::runBidirectionalBFS(Maze &maze)
{
    AlgorithmResult result;
    result.algorithm = AlgorithmType::BidirectionalBFS;

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.message = "Started Bidirectional BFS";
    result.events.push_back(startEv);

    if (start == end)
    {
        result.found = true;
        result.path = {start};
        result.visitedOrder = {start};
        result.moves = 0;
        result.totalCost = 0;
        result.exploredCount = 1;
        result.statusMessage = "Bidirectional BFS found shortest path by moves (0 moves, cost 0).";

        AlgorithmEvent visitEv;
        visitEv.type = EventType::CellVisited;
        visitEv.vertex = start;
        visitEv.row = source.row;
        visitEv.col = source.col;
        visitEv.message = "Source equals destination at vertex " + to_string(start);
        result.events.push_back(visitEv);

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.message = "Route reconstructed with 0 moves.";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "Bidirectional BFS completed.";
        result.events.push_back(finishEv);
        return result;
    }

    vector<int> distF(vertices, -1);
    vector<int> distB(vertices, -1);
    vector<int> parentF(vertices, -1);
    vector<int> parentB(vertices, -1);
    vector<bool> everVisited(vertices, false);

    queue<int> qF;
    queue<int> qB;

    distF[start] = 0;
    qF.push(start);
    distB[end] = 0;
    qB.push(end);

    auto recordVisit = [&](int v, int parentV, const string &side) {
        if (!everVisited[v])
        {
            everVisited[v] = true;
            result.visitedOrder.push_back(v);
        }
        AlgorithmEvent visitEv;
        visitEv.type = EventType::CellVisited;
        visitEv.vertex = v;
        visitEv.row = v / cols;
        visitEv.col = v % cols;
        visitEv.parentVertex = parentV;
        visitEv.message = "Bidirectional BFS (" + side + ") visited vertex " + to_string(v);
        result.events.push_back(visitEv);
    };

    auto expandLevel = [&](queue<int> &q,
                           vector<int> &distSelf,
                           vector<int> &parentSelf,
                           const vector<int> &distOther,
                           const string &side,
                           vector<int> &meetingCandidates) {
        size_t levelCount = q.size();
        for (size_t i = 0; i < levelCount; ++i)
        {
            int current = q.front();
            q.pop();

            recordVisit(current, parentSelf[current], side);

            for (int neighbor : adjacencyList[current])
            {
                if (distSelf[neighbor] == -1)
                {
                    distSelf[neighbor] = distSelf[current] + 1;
                    parentSelf[neighbor] = current;
                    q.push(neighbor);

                    AlgorithmEvent discEv;
                    discEv.type = EventType::CellDiscovered;
                    discEv.vertex = neighbor;
                    discEv.row = neighbor / cols;
                    discEv.col = neighbor % cols;
                    discEv.parentVertex = current;
                    discEv.message = "Bidirectional BFS (" + side + ") discovered vertex " + to_string(neighbor);
                    result.events.push_back(discEv);

                    if (distOther[neighbor] != -1)
                    {
                        meetingCandidates.push_back(neighbor);
                    }
                }
            }
        }
    };

    int bestMeet = -1;
    int bestMoves = 1000000000;
    int bestCost = 1000000000;

    auto buildPathFromMeet = [&](int meet) {
        vector<int> fwd;
        int c = meet;
        while (c != -1)
        {
            fwd.push_back(c);
            c = parentF[c];
        }
        reverse(fwd.begin(), fwd.end());

        c = parentB[meet];
        while (c != -1)
        {
            fwd.push_back(c);
            c = parentB[c];
        }
        return fwd;
    };

    while (!qF.empty() && !qB.empty())
    {
        vector<int> candidates;
        if (qF.size() <= qB.size())
        {
            expandLevel(qF, distF, parentF, distB, "forward", candidates);
        }
        else
        {
            expandLevel(qB, distB, parentB, distF, "backward", candidates);
        }

        // Also scan all candidates after finishing the full level
        if (!candidates.empty())
        {
            for (int v : candidates)
            {
                if (distF[v] != -1 && distB[v] != -1)
                {
                    int totalMoves = distF[v] + distB[v];
                    vector<int> candidatePath = buildPathFromMeet(v);
                    int candidateCost = calculateCost(candidatePath, maze);
                    if (totalMoves < bestMoves ||
                        (totalMoves == bestMoves && candidateCost < bestCost))
                    {
                        bestMoves = totalMoves;
                        bestCost = candidateCost;
                        bestMeet = v;
                    }
                }
            }
            if (bestMeet != -1)
                break;
        }
    }

    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (bestMeet != -1)
    {
        result.found = true;
        result.path = buildPathFromMeet(bestMeet);
        result.moves = static_cast<int>(result.path.size()) - 1;
        result.totalCost = calculateCost(result.path, maze);
        result.statusMessage = "Bidirectional BFS met at vertex " + to_string(bestMeet) +
                               " (" + to_string(result.moves) + " moves, cost " +
                               to_string(result.totalCost) + ").";

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = bestMeet;
        pathEv.message = "Route reconstructed through meeting vertex " + to_string(bestMeet) +
                         " with " + to_string(result.moves) + " moves.";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "Bidirectional BFS completed.";
        result.events.push_back(finishEv);
    }
    else
    {
        result.found = false;
        result.statusMessage = "Destination cannot be reached using Bidirectional BFS.";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

AlgorithmResult Graph::runGreedyBestFirst(Maze &maze)
{
    AlgorithmResult result;
    result.algorithm = AlgorithmType::GreedyBestFirst;

    int cols = maze.getCols();
    Point source = maze.getSource();
    Point destination = maze.getDestination();

    if (!maze.isValid(source.row, source.col) || !maze.isValid(destination.row, destination.col) ||
        maze.getCell(source.row, source.col) == 1 || maze.getCell(destination.row, destination.col) == 1)
    {
        result.found = false;
        result.statusMessage = "Invalid source or destination";
        return result;
    }

    int start = source.row * cols + source.col;
    int end = destination.row * cols + destination.col;

    auto manhattan = [&](int vertex) {
        int r = vertex / cols;
        int c = vertex % cols;
        return std::abs(r - destination.row) + std::abs(c - destination.col);
    };

    vector<bool> visited(vertices, false);
    vector<int> parent(vertices, -1);

    // Min-heap ordered strictly by heuristic h (tie-broken by vertex ID)
    using PQEntry = pair<int, int>;
    priority_queue<PQEntry, vector<PQEntry>, greater<PQEntry>> pq;

    visited[start] = true;
    pq.push({manhattan(start), start});

    AlgorithmEvent startEv;
    startEv.type = EventType::AlgorithmStarted;
    startEv.vertex = start;
    startEv.row = source.row;
    startEv.col = source.col;
    startEv.message = "Started Greedy Best-First Search (priority = h)";
    result.events.push_back(startEv);

    bool found = false;

    while (!pq.empty())
    {
        int hCurr = pq.top().first;
        int current = pq.top().second;
        pq.pop();

        result.visitedOrder.push_back(current);

        AlgorithmEvent visitEv;
        visitEv.type = EventType::CellVisited;
        visitEv.vertex = current;
        visitEv.row = current / cols;
        visitEv.col = current % cols;
        visitEv.parentVertex = parent[current];
        visitEv.message = "Greedy visited vertex " + to_string(current) + " (h=" + to_string(hCurr) + ")";
        result.events.push_back(visitEv);

        if (current == end)
        {
            found = true;
            break;
        }

        for (int neighbor : adjacencyList[current])
        {
            if (!visited[neighbor])
            {
                visited[neighbor] = true;
                parent[neighbor] = current;
                int hNeighbor = manhattan(neighbor);
                pq.push({hNeighbor, neighbor});

                AlgorithmEvent discEv;
                discEv.type = EventType::CellDiscovered;
                discEv.vertex = neighbor;
                discEv.row = neighbor / cols;
                discEv.col = neighbor % cols;
                discEv.parentVertex = current;
                discEv.message = "Greedy queued vertex " + to_string(neighbor) + " (h=" + to_string(hNeighbor) + ")";
                result.events.push_back(discEv);
            }
        }
    }

    result.found = found;
    result.exploredCount = static_cast<int>(result.visitedOrder.size());

    if (found)
    {
        vector<int> path;
        int curr = end;
        while (curr != -1)
        {
            path.push_back(curr);
            curr = parent[curr];
        }
        reverse(path.begin(), path.end());

        result.path = path;
        result.moves = static_cast<int>(path.size()) - 1;
        result.totalCost = calculateCost(path, maze);
        result.statusMessage = "Greedy Best-First found a route (" + to_string(result.moves) +
                               " moves, cost " + to_string(result.totalCost) + ", optimality not guaranteed).";

        AlgorithmEvent pathEv;
        pathEv.type = EventType::PathReconstructed;
        pathEv.vertex = end;
        pathEv.message = "Route reconstructed with " + to_string(result.moves) + " moves.";
        result.events.push_back(pathEv);

        AlgorithmEvent finishEv;
        finishEv.type = EventType::AlgorithmFinished;
        finishEv.message = "Greedy Best-First completed.";
        result.events.push_back(finishEv);
    }
    else
    {
        result.statusMessage = "Destination cannot be reached using Greedy Best-First.";
        AlgorithmEvent noPathEv;
        noPathEv.type = EventType::NoPathFound;
        noPathEv.message = "No path found to destination.";
        result.events.push_back(noPathEv);
    }

    return result;
}

// Legacy console methods for compatibility
bool Graph::DFS(int current, int destination, vector<bool> &visited)
{
    visited[current] = true;
    cout << "Visiting vertex: " << current << endl;

    if (current == destination)
        return true;

    for (int neighbor : adjacencyList[current])
    {
        if (!visited[neighbor])
        {
            if (DFS(neighbor, destination, visited))
                return true;
        }
    }
    return false;
}

void Graph::startDFS(Maze &maze)
{
    AlgorithmResult res = runDFS(maze);

    cout << endl;
    cout << "========== DFS TRAVERSAL ==========" << endl;
    for (int v : res.visitedOrder)
    {
        cout << "Visiting vertex: " << v << endl;
    }
    cout << endl;

    if (res.found)
        cout << "Destination found using DFS!" << endl;
    else
        cout << "Destination cannot be reached using DFS." << endl;
}

bool Graph::BFS(int start, int destination,
                vector<bool> &visited,
                vector<int> &parent)
{
    queue<int> q;
    q.push(start);
    visited[start] = true;
    parent[start] = -1;

    while (!q.empty())
    {
        int current = q.front();
        q.pop();

        cout << "Visiting vertex: " << current << endl;

        if (current == destination)
            return true;

        for (int neighbor : adjacencyList[current])
        {
            if (!visited[neighbor])
            {
                visited[neighbor] = true;
                parent[neighbor] = current;
                q.push(neighbor);
            }
        }
    }
    return false;
}

void Graph::displayPath(int /*start*/, int destination,
                        vector<int> &parent, Maze &maze)
{
    vector<int> path;
    int current = destination;
    while (current != -1)
    {
        path.push_back(current);
        current = parent[current];
    }
    reverse(path.begin(), path.end());
    lastBFSPath = path;

    cout << endl;
    cout << "========== BFS PATH ==========" << endl;
    for (size_t i = 0; i < path.size(); i++)
    {
        cout << path[i];
        if (i != path.size() - 1)
            cout << " -> ";
    }
    cout << endl;
    cout << "Number of vertices in path: " << path.size() << endl;
    cout << "Number of moves: " << path.size() - 1 << endl;

    maze.markPath(path);
    cout << endl;
    cout << "========== MAZE WITH BFS PATH ==========" << endl;
    maze.display();
}

void Graph::startBFS(Maze &maze)
{
    AlgorithmResult res = runBFS(maze);

    cout << endl;
    cout << "========== BFS TRAVERSAL ==========" << endl;
    for (int v : res.visitedOrder)
    {
        cout << "Visiting vertex: " << v << endl;
    }
    cout << endl;

    if (res.found)
    {
        cout << "Destination found using BFS!" << endl;
        cout << endl;
        cout << "========== BFS PATH ==========" << endl;
        for (size_t i = 0; i < res.path.size(); i++)
        {
            cout << res.path[i];
            if (i != res.path.size() - 1)
                cout << " -> ";
        }
        cout << endl;
        cout << "Number of vertices in path: " << res.path.size() << endl;
        cout << "Number of moves: " << res.moves << endl;

        maze.markPath(res.path);
        cout << endl;
        cout << "========== MAZE WITH BFS PATH ==========" << endl;
        maze.display();
    }
    else
    {
        cout << "Destination cannot be reached using BFS." << endl;
    }
}

void Graph::displayDijkstraPath(int /*start*/, int destination,
                                vector<int> &parent,
                                Maze &maze)
{
    vector<int> path;
    int current = destination;
    while (current != -1)
    {
        path.push_back(current);
        current = parent[current];
    }
    reverse(path.begin(), path.end());
    lastDijkstraPath = path;

    cout << endl;
    cout << "========== DIJKSTRA PATH ==========" << endl;
    for (size_t i = 0; i < path.size(); i++)
    {
        cout << path[i];
        if (i != path.size() - 1)
            cout << " -> ";
    }
    cout << endl;
    cout << "Number of vertices in path: " << path.size() << endl;
    cout << "Number of moves: " << path.size() - 1 << endl;

    int totalCost = calculateCost(path, maze);
    lastDijkstraCost = totalCost;
    cout << "Total Path Cost: " << totalCost << endl;
}

void Graph::dijkstra(Maze &maze)
{
    AlgorithmResult res = runDijkstra(maze);

    cout << endl;
    cout << "========== DIJKSTRA ALGORITHM ==========" << endl;
    for (const auto &ev : res.events)
    {
        if (ev.type == EventType::CellVisited)
        {
            cout << "Processing vertex: " << ev.vertex
                 << " | Current Cost: " << ev.distance << endl;
        }
    }

    if (!res.found)
    {
        cout << endl;
        cout << "Destination cannot be reached using Dijkstra." << endl;
        return;
    }

    cout << endl;
    cout << "Destination found using Dijkstra!" << endl;
    cout << "Minimum Cost: " << res.totalCost << endl;

    cout << endl;
    cout << "========== DIJKSTRA PATH ==========" << endl;
    for (size_t i = 0; i < res.path.size(); i++)
    {
        cout << res.path[i];
        if (i != res.path.size() - 1)
            cout << " -> ";
    }
    cout << endl;
    cout << "Number of vertices in path: " << res.path.size() << endl;
    cout << "Number of moves: " << res.moves << endl;
    cout << "Total Path Cost: " << res.totalCost << endl;
}

vector<int> Graph::getLastBFSPath() const
{
    return lastBFSPath;
}

vector<int> Graph::getLastDijkstraPath() const
{
    return lastDijkstraPath;
}

int Graph::getLastDijkstraCost() const
{
    return lastDijkstraCost;
}
