#include <iostream>
#include <queue>
#include <vector>
#include <algorithm>
#include <functional>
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
