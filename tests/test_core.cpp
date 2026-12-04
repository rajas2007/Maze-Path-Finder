#include <iostream>
#include <cassert>
#include <vector>
#include <string>
#include <algorithm>

#include "Maze.h"
#include "Graph.h"
#include "RouteHistory.h"
#include "RouteHash.h"
#include "RouteBST.h"
#include "RouteSorter.h"

using namespace std;

int testsPassed = 0;
int testsTotal = 0;

#define TEST_ASSERT(cond, msg) \
    do { \
        testsTotal++; \
        if (!(cond)) { \
            cerr << "[FAILED] " << msg << " (" << __FILE__ << ":" << __LINE__ << ")" << endl; \
            assert(cond); \
        } else { \
            testsPassed++; \
            cout << "  [PASS] " << msg << endl; \
        } \
    } while(0)

void testBFSFindingRoute()
{
    cout << "Testing: BFS finding a route on sample maze..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult result = graph.runBFS(maze);

    TEST_ASSERT(result.found == true, "BFS should find a route on the sample maze");
    TEST_ASSERT(result.moves == 12, "BFS move count should be 12 on sample maze");
    TEST_ASSERT(result.totalCost == 20, "BFS total cost should be 20 on sample maze");
    TEST_ASSERT(result.path.size() == 13, "BFS path should have 13 vertices");
    TEST_ASSERT(!result.visitedOrder.empty(), "BFS visited order should not be empty");
    TEST_ASSERT(!result.events.empty(), "BFS events sequence should not be empty");
}

void testDijkstraFindingMinimumWeightedCostRoute()
{
    cout << "Testing: Dijkstra finding minimum weighted-cost route..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult result = graph.runDijkstra(maze);

    TEST_ASSERT(result.found == true, "Dijkstra should find a route on sample maze");
    TEST_ASSERT(result.moves == 16, "Dijkstra moves should be 16 on sample maze");
    TEST_ASSERT(result.totalCost == 18, "Dijkstra total cost should be 18 on sample maze");
    TEST_ASSERT(result.totalCost < 20, "Dijkstra cost (18) should be strictly less than BFS cost (20)");
    TEST_ASSERT(!result.events.empty(), "Dijkstra events should not be empty");
}

void testDFSTraversalAndRouteReporting()
{
    cout << "Testing: DFS traversal and route reporting..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult result = graph.runDFS(maze);

    TEST_ASSERT(result.found == true, "DFS should reach the destination");
    TEST_ASSERT(!result.visitedOrder.empty(), "DFS should report a visited traversal order");
    TEST_ASSERT(!result.path.empty(), "DFS should report a reconstructed path");
    TEST_ASSERT(result.moves > 0, "DFS moves should be greater than 0");
    TEST_ASSERT(result.totalCost > 0, "DFS total cost should be calculated");
}

void testUnreachableDestination()
{
    cout << "Testing: Unreachable destination..." << endl;
    Maze maze(5, 5);
    // Create walled maze with no path
    vector<vector<int>> blockedGrid = {
        {2, 1, 0, 0, 0},
        {1, 1, 0, 0, 0},
        {0, 0, 0, 1, 1},
        {0, 0, 0, 1, 3},
        {0, 0, 0, 1, 1}
    };
    maze.setGrid(blockedGrid, {0, 0}, {3, 4});

    Graph graph(25);
    graph.buildGraph(maze);

    AlgorithmResult bfsRes = graph.runBFS(maze);
    TEST_ASSERT(bfsRes.found == false, "BFS should report not found for unreachable destination");
    TEST_ASSERT(bfsRes.path.empty(), "BFS path should be empty on failure");
    TEST_ASSERT(bfsRes.moves == 0, "BFS moves should be 0 on failure");
    TEST_ASSERT(bfsRes.totalCost == 0, "BFS cost should be 0 on failure");

    AlgorithmResult dijkstraRes = graph.runDijkstra(maze);
    TEST_ASSERT(dijkstraRes.found == false, "Dijkstra should report not found for unreachable destination");
    TEST_ASSERT(dijkstraRes.path.empty(), "Dijkstra path should be empty on failure");
    TEST_ASSERT(dijkstraRes.moves == 0, "Dijkstra moves should be 0 on failure");
    TEST_ASSERT(dijkstraRes.totalCost == 0, "Dijkstra cost should be 0 on failure");

    AlgorithmResult dfsRes = graph.runDFS(maze);
    TEST_ASSERT(dfsRes.found == false, "DFS should report not found for unreachable destination");
    TEST_ASSERT(dfsRes.path.empty(), "DFS path should be empty on failure");
}

void testSuccessfulRunFollowedByUnsuccessfulRun()
{
    cout << "Testing: Successful run followed by unsuccessful run..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    // Run 1: Successful
    AlgorithmResult r1 = graph.runBFS(maze);
    TEST_ASSERT(r1.found == true, "Run 1 BFS should succeed");
    TEST_ASSERT(graph.getLastBFSPath().size() == 13, "Last BFS path populated after Run 1");

    // Block destination
    maze.setCell(6, 6, 1); // Turn destination into wall
    graph.buildGraph(maze);

    // Run 2: Unsuccessful
    AlgorithmResult r2 = graph.runBFS(maze);
    TEST_ASSERT(r2.found == false, "Run 2 BFS should fail when destination is blocked");
    TEST_ASSERT(r2.path.empty(), "Run 2 result path must be empty");
    TEST_ASSERT(r2.moves == 0, "Run 2 result moves must be 0");
    TEST_ASSERT(r2.totalCost == 0, "Run 2 result cost must be 0");
    TEST_ASSERT(graph.getLastBFSPath().empty(), "Graph stored BFS path must be cleared on failure");

    // Test Dijkstra clean state as well
    maze.createSampleMaze();
    graph.buildGraph(maze);
    AlgorithmResult d1 = graph.runDijkstra(maze);
    TEST_ASSERT(d1.found == true, "Run 1 Dijkstra should succeed");
    TEST_ASSERT(graph.getLastDijkstraCost() == 18, "Stored Dijkstra cost is 18");

    maze.setCell(6, 6, 1);
    graph.buildGraph(maze);
    AlgorithmResult d2 = graph.runDijkstra(maze);
    TEST_ASSERT(d2.found == false, "Run 2 Dijkstra should fail");
    TEST_ASSERT(d2.path.empty(), "Run 2 Dijkstra path must be empty");
    TEST_ASSERT(graph.getLastDijkstraPath().empty(), "Graph stored Dijkstra path cleared on failure");
    TEST_ASSERT(graph.getLastDijkstraCost() == 0, "Graph stored Dijkstra cost reset to 0 on failure");
}

void testGraphRebuildingWithoutDuplicatedEdges()
{
    cout << "Testing: Graph rebuilding without duplicated edges..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);
    int initialNeighborCount = static_cast<int>(graph.getNeighbors(0).size());

    // Rebuild multiple times
    graph.buildGraph(maze);
    graph.buildGraph(maze);
    int rebuiltNeighborCount = static_cast<int>(graph.getNeighbors(0).size());

    TEST_ASSERT(initialNeighborCount == rebuiltNeighborCount,
                "Neighbor count for vertex 0 must not change after repeated rebuilds");

    // Check all vertices for duplicates
    bool hasDuplicates = false;
    for (int v = 0; v < graph.getVertices(); v++)
    {
        const auto &neighbors = graph.getNeighbors(v);
        vector<int> sortedN = neighbors;
        sort(sortedN.begin(), sortedN.end());
        for (size_t i = 1; i < sortedN.size(); i++)
        {
            if (sortedN[i] == sortedN[i - 1])
            {
                hasDuplicates = true;
                break;
            }
        }
    }
    TEST_ASSERT(!hasDuplicates, "Graph should have no duplicate edges after rebuilding");
}

void testCorrectMoveAndWeightedCostCalculations()
{
    cout << "Testing: Correct move and weighted-cost calculations..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult bfsRes = graph.runBFS(maze);
    int calcBfsCost = graph.calculateCost(bfsRes.path, maze);
    TEST_ASSERT(bfsRes.totalCost == calcBfsCost, "BFS cost in result must equal manual path cost calculation");
    TEST_ASSERT(bfsRes.moves == static_cast<int>(bfsRes.path.size()) - 1, "BFS moves must equal path.size() - 1");

    AlgorithmResult dijkstraRes = graph.runDijkstra(maze);
    int calcDijkstraCost = graph.calculateCost(dijkstraRes.path, maze);
    TEST_ASSERT(dijkstraRes.totalCost == calcDijkstraCost, "Dijkstra cost must equal manual path cost calculation");
    TEST_ASSERT(dijkstraRes.moves == static_cast<int>(dijkstraRes.path.size()) - 1, "Dijkstra moves must equal path.size() - 1");
}

void testHashTableCollisionsAndCapacityExhaustion()
{
    cout << "Testing: Hash table collisions and capacity exhaustion..." << endl;
    RouteHash ht;

    // Keys that hash to the same bucket: 2, 12, 22 all have key % 10 == 2
    bool ins1 = ht.insert(2, "BFS", 20);
    bool ins2 = ht.insert(12, "Dijkstra", 18);
    bool ins3 = ht.insert(22, "DFS", 25);

    TEST_ASSERT(ins1 == true, "Insert key 2 succeeded");
    TEST_ASSERT(ins2 == true, "Insert key 12 succeeded (collision resolved)");
    TEST_ASSERT(ins3 == true, "Insert key 22 succeeded (collision resolved)");

    HashLookupResult r1 = ht.find(2);
    HashLookupResult r2 = ht.find(12);
    HashLookupResult r3 = ht.find(22);

    TEST_ASSERT(r1.found && r1.slotIndex == 2, "Key 2 found at slot 2");
    TEST_ASSERT(r2.found && r2.slotIndex == 3, "Key 12 found at slot 3 via linear probe");
    TEST_ASSERT(r3.found && r3.slotIndex == 4, "Key 22 found at slot 4 via linear probe");
    TEST_ASSERT(r2.probes > 1, "Key 12 search required > 1 probe due to collision");

    // Now fill the remaining 7 slots to exhaust capacity of 10
    for (int i = 0; i < 7; i++)
    {
        int key = 30 + i; // Will find available slots
        ht.insert(key, "BFS", 10 + i);
    }

    TEST_ASSERT(ht.getOccupiedCount() == 10, "Hash table should have all 10 slots filled");

    // 11th insertion should fail gracefully
    bool insOverflow = ht.insert(999, "Overflow", 99);
    TEST_ASSERT(insOverflow == false, "Insertion into full hash table must return false");
}

void testBSTInsertionAndLookup()
{
    cout << "Testing: BST insertion and lookup..." << endl;
    RouteBST bst;

    bst.insert(5, 50, "BFS");
    bst.insert(2, 20, "Dijkstra");
    bst.insert(8, 80, "BFS");
    bst.insert(1, 10, "DFS");
    bst.insert(3, 30, "Dijkstra");

    TEST_ASSERT(bst.getCount() == 5, "BST should have 5 nodes");

    BSTSearchResult s1 = bst.find(3);
    TEST_ASSERT(s1.found == true, "BST find existing key 3 should succeed");
    TEST_ASSERT(s1.cost == 30, "BST found node cost matches");
    TEST_ASSERT(s1.searchPath.size() == 3, "Search path for 3 should visit root(5), left(2), right(3)");
    TEST_ASSERT(s1.searchPath[0] == 5 && s1.searchPath[1] == 2 && s1.searchPath[2] == 3, "Search path vertices match");

    BSTSearchResult sNotFound = bst.find(99);
    TEST_ASSERT(sNotFound.found == false, "BST find non-existing key should return false");

    // In-order traversal must be sorted by routeId
    vector<BSTNodeData> inOrder = bst.getInOrder();
    TEST_ASSERT(inOrder.size() == 5, "In-order traversal should return 5 nodes");
    bool sorted = true;
    for (size_t i = 1; i < inOrder.size(); i++)
    {
        if (inOrder[i].routeId <= inOrder[i - 1].routeId)
            sorted = false;
    }
    TEST_ASSERT(sorted, "In-order traversal of BST must produce sorted route IDs");
}

void testLinkedListRouteHistory()
{
    cout << "Testing: Linked-list route history..." << endl;
    RouteHistory history;

    TEST_ASSERT(history.getCount() == 0, "Initial history count is 0");

    history.addRoute(1, {0, 1, 2}, 2, 5, "BFS");
    history.addRoute(2, {0, 7, 14}, 2, 4, "Dijkstra");

    TEST_ASSERT(history.getCount() == 2, "History count is 2 after two additions");

    vector<RouteSnapshot> snapshot = history.getSnapshot();
    TEST_ASSERT(snapshot.size() == 2, "Snapshot size is 2");
    TEST_ASSERT(snapshot[0].routeId == 1 && snapshot[0].algorithm == "BFS", "First route snapshot is correct");
    TEST_ASSERT(snapshot[1].routeId == 2 && snapshot[1].algorithm == "Dijkstra", "Second route snapshot is correct");

    // Test copy constructor (deep copy)
    {
        RouteHistory copyHist = history;
        TEST_ASSERT(copyHist.getCount() == 2, "Copied history has count 2");
        copyHist.addRoute(3, {1, 2, 3}, 2, 6, "DFS");
        TEST_ASSERT(copyHist.getCount() == 3, "Copied history modified to count 3");
        TEST_ASSERT(history.getCount() == 2, "Original history unmodified (deep copy confirmed)");
    }
}

void testMergeSortByCostAndQuickSortByMoves()
{
    cout << "Testing: Merge Sort by cost and Quick Sort by moves..." << endl;
    RouteSorter sorter;

    vector<RouteRecord> routes = {
        {1, "BFS", 12, 20},
        {2, "Dijkstra", 16, 18},
        {3, "DFS", 25, 30},
        {4, "Custom", 8, 25},
        {5, "Test", 10, 15}
    };

    // Test Merge Sort by Cost
    vector<RouteRecord> byCost = routes;
    sorter.sortByCost(byCost);

    TEST_ASSERT(byCost.size() == 5, "Merge sorted vector has correct size");
    bool costSorted = true;
    for (size_t i = 1; i < byCost.size(); i++)
    {
        if (byCost[i].cost < byCost[i - 1].cost)
            costSorted = false;
    }
    TEST_ASSERT(costSorted, "Routes correctly sorted by cost ascending via Merge Sort");
    TEST_ASSERT(byCost[0].cost == 15, "Minimum cost is 15");
    TEST_ASSERT(byCost[4].cost == 30, "Maximum cost is 30");

    // Test Quick Sort by Moves
    vector<RouteRecord> byMoves = routes;
    sorter.sortByMoves(byMoves);

    TEST_ASSERT(byMoves.size() == 5, "Quick sorted vector has correct size");
    bool movesSorted = true;
    for (size_t i = 1; i < byMoves.size(); i++)
    {
        if (byMoves[i].moves < byMoves[i - 1].moves)
            movesSorted = false;
    }
    TEST_ASSERT(movesSorted, "Routes correctly sorted by moves ascending via Quick Sort");
    TEST_ASSERT(byMoves[0].moves == 8, "Minimum moves is 8");
    TEST_ASSERT(byMoves[4].moves == 25, "Maximum moves is 25");
}

void testTerrainCostAndBoundarySafety()
{
    cout << "Testing: Terrain cost and boundary safety..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    // Verify cell types and costs on sample maze
    TEST_ASSERT(maze.getCellType(0, 0) == CellType::Source, "Cell (0,0) is Source");
    TEST_ASSERT(maze.getCellCost(0, 0) == 1, "Source cost is 1");
    TEST_ASSERT(maze.getCellType(6, 6) == CellType::Destination, "Cell (6,6) is Destination");
    TEST_ASSERT(maze.getCellCost(6, 6) == 1, "Destination cost is 1");
    TEST_ASSERT(maze.getCellType(0, 2) == CellType::Difficult, "Cell (0,2) is Difficult Terrain");
    TEST_ASSERT(maze.getCellCost(0, 2) == 2, "Difficult terrain cost is 2");
    TEST_ASSERT(maze.getCellType(4, 4) == CellType::Hazard, "Cell (4,4) is Hazard Terrain");
    TEST_ASSERT(maze.getCellCost(4, 4) == 5, "Hazard terrain cost is 5");
    TEST_ASSERT(maze.getCellType(0, 3) == CellType::Wall, "Cell (0,3) is Wall");
    TEST_ASSERT(!maze.isWalkable(0, 3), "Wall cell is not walkable");

    // Out of bounds safety
    TEST_ASSERT(!maze.isValid(-1, 0), "Negative row is invalid");
    TEST_ASSERT(!maze.isValid(0, 7), "Col >= cols is invalid");
    TEST_ASSERT(!maze.isWalkable(-1, -1), "Out of bounds is not walkable");
    TEST_ASSERT(maze.getCell(-1, 0) == 1, "Out of bounds treated safely as wall");
}

void testEmptyCollectionsAndEdgeCases()
{
    cout << "Testing: Empty collections and edge cases..." << endl;

    // Empty RouteHistory
    RouteHistory emptyHistory;
    TEST_ASSERT(emptyHistory.getCount() == 0, "Empty history count is 0");
    TEST_ASSERT(emptyHistory.getSnapshot().empty(), "Empty history snapshot is empty");

    // Empty RouteBST
    RouteBST emptyBST;
    TEST_ASSERT(emptyBST.getCount() == 0, "Empty BST count is 0");
    TEST_ASSERT(emptyBST.getInOrder().empty(), "Empty BST in-order is empty");
    BSTSearchResult emptySearch = emptyBST.find(1);
    TEST_ASSERT(!emptySearch.found, "Search on empty BST returns not found");
    TEST_ASSERT(emptySearch.searchPath.empty(), "Search path on empty BST is empty");

    // Empty RouteHash
    RouteHash emptyHash;
    TEST_ASSERT(emptyHash.getOccupiedCount() == 0, "Empty hash table count is 0");
    HashLookupResult emptyHashRes = emptyHash.find(5);
    TEST_ASSERT(!emptyHashRes.found, "Search on empty hash table returns not found");

    // Empty RouteSorter
    RouteSorter sorter;
    vector<RouteRecord> emptyRoutes;
    sorter.sortByCost(emptyRoutes);
    TEST_ASSERT(emptyRoutes.empty(), "Sorting empty routes by cost does not crash");
    sorter.sortByMoves(emptyRoutes);
    TEST_ASSERT(emptyRoutes.empty(), "Sorting empty routes by moves does not crash");

    // Single item RouteSorter
    vector<RouteRecord> singleRoute = {{1, "BFS", 5, 10}};
    sorter.sortByCost(singleRoute);
    TEST_ASSERT(singleRoute.size() == 1 && singleRoute[0].routeId == 1, "Single item sort by cost safe");
    sorter.sortByMoves(singleRoute);
    TEST_ASSERT(singleRoute.size() == 1 && singleRoute[0].routeId == 1, "Single item sort by moves safe");
}

void testDimensionChangeAndDynamicRebuild()
{
    cout << "Testing: Dimension change and dynamic rebuild..." << endl;
    Maze maze(8, 8);
    vector<vector<int>> grid(8, vector<int>(8, 0));
    grid[0][0] = 2; // Source
    grid[7][7] = 3; // Destination
    // Add horizontal wall with one opening
    for (int c = 0; c < 7; c++) grid[3][c] = 1;
    maze.setGrid(grid, {0, 0}, {7, 7});

    Graph graph(64);
    graph.buildGraph(maze);

    TEST_ASSERT(graph.getVertices() == 64, "Graph resized to 64 vertices for 8x8 maze");

    AlgorithmResult bfsRes = graph.runBFS(maze);
    TEST_ASSERT(bfsRes.found, "BFS finds route on dynamically rebuilt 8x8 maze");
    TEST_ASSERT(bfsRes.moves == 14, "BFS moves on 8x8 corridor maze is 14");

    AlgorithmResult dijkstraRes = graph.runDijkstra(maze);
    TEST_ASSERT(dijkstraRes.found, "Dijkstra finds route on dynamically rebuilt 8x8 maze");
    TEST_ASSERT(dijkstraRes.totalCost == 14, "Dijkstra cost is 14");
}

void testAStarAlgorithm()
{
    cout << "Testing: A* (f = g + h, Manhattan heuristic)..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult dijkstraRes = graph.runDijkstra(maze);
    AlgorithmResult astarRes = graph.runAStar(maze);

    TEST_ASSERT(astarRes.found == true, "A* should find a route on sample maze");
    TEST_ASSERT(astarRes.algorithm == AlgorithmType::AStar, "A* result algorithm should be AlgorithmType::AStar");
    TEST_ASSERT(astarRes.totalCost == dijkstraRes.totalCost, "A* cost must equal Dijkstra cost on sample maze");
    TEST_ASSERT(astarRes.moves == static_cast<int>(astarRes.path.size()) - 1, "A* moves must equal path.size() - 1");
    TEST_ASSERT(astarRes.totalCost == graph.calculateCost(astarRes.path, maze), "A* totalCost matches calculateCost");
    TEST_ASSERT(!astarRes.visitedOrder.empty(), "A* visitedOrder should not be empty");
    TEST_ASSERT(!astarRes.events.empty(), "A* events should not be empty");

    // Cost Challenge 7x7 maze
    Maze costMaze(7, 7);
    vector<vector<int>> costGrid = {
        {2, 7, 7, 1, 0, 0, 0},
        {0, 1, 7, 1, 0, 1, 0},
        {0, 0, 0, 0, 6, 1, 0},
        {1, 1, 1, 0, 6, 1, 0},
        {0, 0, 0, 0, 0, 0, 0},
        {0, 1, 1, 1, 1, 1, 0},
        {0, 0, 0, 0, 0, 0, 3}
    };
    costMaze.setGrid(costGrid, {0, 0}, {6, 6});
    graph.buildGraph(costMaze);
    TEST_ASSERT(graph.runAStar(costMaze).totalCost == graph.runDijkstra(costMaze).totalCost,
                "A* cost must equal Dijkstra cost on cost challenge maze");

    // Checkpoint handling (cell value 4, cost 1)
    Maze cpMaze(4, 4);
    vector<vector<int>> cpGrid = {
        {2, 0, 4, 0},
        {1, 1, 1, 0},
        {0, 4, 0, 0},
        {0, 0, 0, 3}
    };
    cpMaze.setGrid(cpGrid, {0, 0}, {3, 3});
    graph.buildGraph(cpMaze);
    AlgorithmResult cpRes = graph.runAStar(cpMaze);
    TEST_ASSERT(cpRes.found == true && cpRes.totalCost == graph.runDijkstra(cpMaze).totalCost,
                "A* handles checkpoints and matches Dijkstra cost");

    // source == destination
    Maze sameMaze(3, 3);
    vector<vector<int>> sameGrid = {
        {2, 0, 0},
        {0, 0, 0},
        {0, 0, 0}
    };
    sameMaze.setGrid(sameGrid, {0, 0}, {0, 0});
    graph.buildGraph(sameMaze);
    AlgorithmResult sameRes = graph.runAStar(sameMaze);
    TEST_ASSERT(sameRes.found == true && sameRes.moves == 0 && sameRes.totalCost == 0 && sameRes.path.size() == 1,
                "A* handles source == destination");

    // Unreachable destination & wall destination
    Maze blockedMaze(5, 5);
    vector<vector<int>> blockedGrid = {
        {2, 1, 0, 0, 0},
        {1, 1, 0, 0, 0},
        {0, 0, 0, 1, 1},
        {0, 0, 0, 1, 3},
        {0, 0, 0, 1, 1}
    };
    blockedMaze.setGrid(blockedGrid, {0, 0}, {3, 4});
    graph.buildGraph(blockedMaze);
    AlgorithmResult blockedRes = graph.runAStar(blockedMaze);
    TEST_ASSERT(blockedRes.found == false && blockedRes.path.empty() && blockedRes.moves == 0 && blockedRes.totalCost == 0,
                "A* handles unreachable destination");

    blockedMaze.setCell(3, 4, 1);
    graph.buildGraph(blockedMaze);
    TEST_ASSERT(graph.runAStar(blockedMaze).found == false, "A* rejects wall destination");
}

static bool isValidMazePath(const vector<int> &path, const Maze &maze)
{
    if (path.empty()) return false;
    int cols = maze.getCols();
    int startV = maze.getSource().row * cols + maze.getSource().col;
    int endV = maze.getDestination().row * cols + maze.getDestination().col;
    if (path.front() != startV || path.back() != endV) return false;

    for (size_t i = 0; i < path.size(); ++i)
    {
        int r = path[i] / cols;
        int c = path[i] % cols;
        if (!maze.isWalkable(r, c)) return false;
        if (i > 0)
        {
            int pr = path[i - 1] / cols;
            int pc = path[i - 1] % cols;
            if (abs(r - pr) + abs(c - pc) != 1) return false;
        }
    }
    return true;
}

void testGreedyBestFirstAlgorithm()
{
    cout << "Testing: Greedy Best-First Search (priority = h)..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult res = graph.runGreedyBestFirst(maze);
    TEST_ASSERT(res.found == true, "Greedy should find a route on sample maze");
    TEST_ASSERT(res.algorithm == AlgorithmType::GreedyBestFirst, "Greedy result algorithm matches");
    TEST_ASSERT(isValidMazePath(res.path, maze), "Greedy path on sample maze is valid and contiguous");
    TEST_ASSERT(res.moves == static_cast<int>(res.path.size()) - 1, "Greedy moves == path.size() - 1");
    TEST_ASSERT(res.totalCost == graph.calculateCost(res.path, maze), "Greedy totalCost matches calculateCost");
    TEST_ASSERT(!res.visitedOrder.empty() && !res.events.empty(), "Greedy records visitedOrder and events");

    // Open 8x8 grid with obstacles
    Maze openMaze(8, 8);
    vector<vector<int>> grid(8, vector<int>(8, 0));
    grid[0][0] = 2; grid[7][7] = 3;
    grid[2][2] = 1; grid[2][3] = 1; grid[2][4] = 1; grid[2][5] = 1;
    grid[5][2] = 1; grid[5][3] = 1; grid[5][4] = 1; grid[5][5] = 1;
    openMaze.setGrid(grid, {0, 0}, {7, 7});
    graph.buildGraph(openMaze);
    AlgorithmResult openRes = graph.runGreedyBestFirst(openMaze);
    TEST_ASSERT(openRes.found && isValidMazePath(openRes.path, openMaze), "Greedy finds valid path on 8x8 maze");

    // Checkpoints
    Maze cpMaze(4, 4);
    vector<vector<int>> cpGrid = {
        {2, 0, 4, 0},
        {1, 1, 1, 0},
        {0, 4, 0, 0},
        {0, 0, 0, 3}
    };
    cpMaze.setGrid(cpGrid, {0, 0}, {3, 3});
    graph.buildGraph(cpMaze);
    AlgorithmResult cpRes = graph.runGreedyBestFirst(cpMaze);
    TEST_ASSERT(cpRes.found && isValidMazePath(cpRes.path, cpMaze), "Greedy handles checkpoints");

    // source == destination
    Maze sameMaze(3, 3);
    sameMaze.setGrid({{2, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0}, {0, 0});
    graph.buildGraph(sameMaze);
    AlgorithmResult sameRes = graph.runGreedyBestFirst(sameMaze);
    TEST_ASSERT(sameRes.found && sameRes.moves == 0 && sameRes.totalCost == 0 && sameRes.path.size() == 1,
                "Greedy handles source == destination");

    // Unreachable destination & wall destination
    Maze blockedMaze(5, 5);
    blockedMaze.setGrid({
        {2, 1, 0, 0, 0},
        {1, 1, 0, 0, 0},
        {0, 0, 0, 1, 1},
        {0, 0, 0, 1, 3},
        {0, 0, 0, 1, 1}
    }, {0, 0}, {3, 4});
    graph.buildGraph(blockedMaze);
    AlgorithmResult blockedRes = graph.runGreedyBestFirst(blockedMaze);
    TEST_ASSERT(!blockedRes.found && blockedRes.path.empty() && blockedRes.moves == 0 && blockedRes.totalCost == 0,
                "Greedy handles unreachable destination");

    blockedMaze.setCell(3, 4, 1);
    graph.buildGraph(blockedMaze);
    TEST_ASSERT(!graph.runGreedyBestFirst(blockedMaze).found, "Greedy rejects wall destination");
}

void testBellmanFordAlgorithm()
{
    cout << "Testing: Bellman-Ford (edge relaxation with early exit)..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult dijRes = graph.runDijkstra(maze);
    AlgorithmResult bfRes = graph.runBellmanFord(maze);

    TEST_ASSERT(bfRes.found == true, "Bellman-Ford should find a route on sample maze");
    TEST_ASSERT(bfRes.algorithm == AlgorithmType::BellmanFord, "Bellman-Ford algorithm matches");
    TEST_ASSERT(isValidMazePath(bfRes.path, maze), "Bellman-Ford path is valid");
    TEST_ASSERT(bfRes.totalCost == dijRes.totalCost, "Bellman-Ford cost must equal Dijkstra cost on sample maze");
    TEST_ASSERT(bfRes.moves == static_cast<int>(bfRes.path.size()) - 1, "Bellman-Ford moves == path.size() - 1");
    TEST_ASSERT(bfRes.totalCost == graph.calculateCost(bfRes.path, maze), "Bellman-Ford totalCost matches calculateCost");

    // Cost Challenge 7x7 maze
    Maze costMaze(7, 7);
    costMaze.setGrid({
        {2, 7, 7, 1, 0, 0, 0},
        {0, 1, 7, 1, 0, 1, 0},
        {0, 0, 0, 0, 6, 1, 0},
        {1, 1, 1, 0, 6, 1, 0},
        {0, 0, 0, 0, 0, 0, 0},
        {0, 1, 1, 1, 1, 1, 0},
        {0, 0, 0, 0, 0, 0, 3}
    }, {0, 0}, {6, 6});
    graph.buildGraph(costMaze);
    TEST_ASSERT(graph.runBellmanFord(costMaze).totalCost == graph.runDijkstra(costMaze).totalCost,
                "Bellman-Ford cost must equal Dijkstra cost on cost challenge maze");

    // Checkpoints
    Maze cpMaze(4, 4);
    cpMaze.setGrid({
        {2, 0, 4, 0},
        {1, 1, 1, 0},
        {0, 4, 0, 0},
        {0, 0, 0, 3}
    }, {0, 0}, {3, 3});
    graph.buildGraph(cpMaze);
    AlgorithmResult cpRes = graph.runBellmanFord(cpMaze);
    TEST_ASSERT(cpRes.found && cpRes.totalCost == graph.runDijkstra(cpMaze).totalCost,
                "Bellman-Ford handles checkpoints and matches Dijkstra cost");

    // source == destination
    Maze sameMaze(3, 3);
    sameMaze.setGrid({{2, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0}, {0, 0});
    graph.buildGraph(sameMaze);
    AlgorithmResult sameRes = graph.runBellmanFord(sameMaze);
    TEST_ASSERT(sameRes.found && sameRes.moves == 0 && sameRes.totalCost == 0 && sameRes.path.size() == 1,
                "Bellman-Ford handles source == destination");

    // Unreachable & wall destination
    Maze blockedMaze(5, 5);
    blockedMaze.setGrid({
        {2, 1, 0, 0, 0},
        {1, 1, 0, 0, 0},
        {0, 0, 0, 1, 1},
        {0, 0, 0, 1, 3},
        {0, 0, 0, 1, 1}
    }, {0, 0}, {3, 4});
    graph.buildGraph(blockedMaze);
    AlgorithmResult blockedRes = graph.runBellmanFord(blockedMaze);
    TEST_ASSERT(!blockedRes.found && blockedRes.path.empty() && blockedRes.moves == 0 && blockedRes.totalCost == 0,
                "Bellman-Ford handles unreachable destination");

    blockedMaze.setCell(3, 4, 1);
    graph.buildGraph(blockedMaze);
    TEST_ASSERT(!graph.runBellmanFord(blockedMaze).found, "Bellman-Ford rejects wall destination");
}

void testIDDFSAlgorithm()
{
    cout << "Testing: Iterative Deepening DFS (IDDFS)..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult bfsRes = graph.runBFS(maze);
    AlgorithmResult iddfsRes = graph.runIDDFS(maze);

    TEST_ASSERT(iddfsRes.found == true, "IDDFS should find a route on sample maze");
    TEST_ASSERT(iddfsRes.algorithm == AlgorithmType::IDDFS, "IDDFS algorithm matches");
    TEST_ASSERT(isValidMazePath(iddfsRes.path, maze), "IDDFS path is valid");
    TEST_ASSERT(iddfsRes.moves == bfsRes.moves, "IDDFS move count must equal BFS move count on sample maze");
    TEST_ASSERT(iddfsRes.moves == static_cast<int>(iddfsRes.path.size()) - 1, "IDDFS moves == path.size() - 1");
    TEST_ASSERT(iddfsRes.totalCost == graph.calculateCost(iddfsRes.path, maze), "IDDFS totalCost matches calculateCost");

    // Open 8x8 grid with obstacles
    Maze openMaze(8, 8);
    vector<vector<int>> grid(8, vector<int>(8, 0));
    grid[0][0] = 2; grid[7][7] = 3;
    grid[2][2] = 1; grid[2][3] = 1; grid[2][4] = 1; grid[2][5] = 1;
    grid[5][2] = 1; grid[5][3] = 1; grid[5][4] = 1; grid[5][5] = 1;
    openMaze.setGrid(grid, {0, 0}, {7, 7});
    graph.buildGraph(openMaze);
    TEST_ASSERT(graph.runIDDFS(openMaze).moves == graph.runBFS(openMaze).moves,
                "IDDFS move count equals BFS move count on 8x8 maze");

    // Checkpoints
    Maze cpMaze(4, 4);
    cpMaze.setGrid({
        {2, 0, 4, 0},
        {1, 1, 1, 0},
        {0, 4, 0, 0},
        {0, 0, 0, 3}
    }, {0, 0}, {3, 3});
    graph.buildGraph(cpMaze);
    AlgorithmResult cpRes = graph.runIDDFS(cpMaze);
    TEST_ASSERT(cpRes.found && cpRes.moves == graph.runBFS(cpMaze).moves,
                "IDDFS handles checkpoints and matches BFS moves");

    // source == destination
    Maze sameMaze(3, 3);
    sameMaze.setGrid({{2, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0}, {0, 0});
    graph.buildGraph(sameMaze);
    AlgorithmResult sameRes = graph.runIDDFS(sameMaze);
    TEST_ASSERT(sameRes.found && sameRes.moves == 0 && sameRes.totalCost == 0 && sameRes.path.size() == 1,
                "IDDFS handles source == destination");

    // Unreachable & wall destination
    Maze blockedMaze(5, 5);
    blockedMaze.setGrid({
        {2, 1, 0, 0, 0},
        {1, 1, 0, 0, 0},
        {0, 0, 0, 1, 1},
        {0, 0, 0, 1, 3},
        {0, 0, 0, 1, 1}
    }, {0, 0}, {3, 4});
    graph.buildGraph(blockedMaze);
    AlgorithmResult blockedRes = graph.runIDDFS(blockedMaze);
    TEST_ASSERT(!blockedRes.found && blockedRes.path.empty() && blockedRes.moves == 0 && blockedRes.totalCost == 0,
                "IDDFS stops cleanly on unreachable destination");

    blockedMaze.setCell(3, 4, 1);
    graph.buildGraph(blockedMaze);
    TEST_ASSERT(!graph.runIDDFS(blockedMaze).found, "IDDFS rejects wall destination");
}

void testBidirectionalBFSAlgorithm()
{
    cout << "Testing: Bidirectional BFS..." << endl;
    Maze maze(7, 7);
    maze.createSampleMaze();

    Graph graph(49);
    graph.buildGraph(maze);

    AlgorithmResult bfsRes = graph.runBFS(maze);
    AlgorithmResult biRes = graph.runBidirectionalBFS(maze);

    TEST_ASSERT(biRes.found == true, "Bidirectional BFS should find a route on sample maze");
    TEST_ASSERT(biRes.algorithm == AlgorithmType::BidirectionalBFS, "Bidirectional BFS algorithm matches");
    TEST_ASSERT(isValidMazePath(biRes.path, maze), "Bidirectional BFS path is valid");
    TEST_ASSERT(biRes.moves == bfsRes.moves, "Bidirectional BFS move count must equal BFS move count on sample maze");
    TEST_ASSERT(biRes.moves == static_cast<int>(biRes.path.size()) - 1, "Bidirectional BFS moves == path.size() - 1");
    TEST_ASSERT(biRes.totalCost == graph.calculateCost(biRes.path, maze), "Bidirectional BFS totalCost matches calculateCost");

    // Open 8x8 grid with obstacles
    Maze openMaze(8, 8);
    vector<vector<int>> grid(8, vector<int>(8, 0));
    grid[0][0] = 2; grid[7][7] = 3;
    grid[2][2] = 1; grid[2][3] = 1; grid[2][4] = 1; grid[2][5] = 1;
    grid[5][2] = 1; grid[5][3] = 1; grid[5][4] = 1; grid[5][5] = 1;
    openMaze.setGrid(grid, {0, 0}, {7, 7});
    graph.buildGraph(openMaze);
    TEST_ASSERT(graph.runBidirectionalBFS(openMaze).moves == graph.runBFS(openMaze).moves,
                "Bidirectional BFS move count equals BFS move count on 8x8 maze");

    // Checkpoints
    Maze cpMaze(4, 4);
    cpMaze.setGrid({
        {2, 0, 4, 0},
        {1, 1, 1, 0},
        {0, 4, 0, 0},
        {0, 0, 0, 3}
    }, {0, 0}, {3, 3});
    graph.buildGraph(cpMaze);
    AlgorithmResult cpRes = graph.runBidirectionalBFS(cpMaze);
    TEST_ASSERT(cpRes.found && cpRes.moves == graph.runBFS(cpMaze).moves,
                "Bidirectional BFS handles checkpoints and matches BFS moves");

    // Adjacent source and destination (1 move)
    Maze adjMaze(2, 2);
    adjMaze.setGrid({{2, 3}, {0, 0}}, {0, 0}, {0, 1});
    graph.buildGraph(adjMaze);
    AlgorithmResult adjRes = graph.runBidirectionalBFS(adjMaze);
    TEST_ASSERT(adjRes.found && adjRes.moves == 1 && isValidMazePath(adjRes.path, adjMaze),
                "Bidirectional BFS handles adjacent source and destination");

    // source == destination
    Maze sameMaze(3, 3);
    sameMaze.setGrid({{2, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0}, {0, 0});
    graph.buildGraph(sameMaze);
    AlgorithmResult sameRes = graph.runBidirectionalBFS(sameMaze);
    TEST_ASSERT(sameRes.found && sameRes.moves == 0 && sameRes.totalCost == 0 && sameRes.path.size() == 1,
                "Bidirectional BFS handles source == destination");

    // Unreachable & wall destination
    Maze blockedMaze(5, 5);
    blockedMaze.setGrid({
        {2, 1, 0, 0, 0},
        {1, 1, 0, 0, 0},
        {0, 0, 0, 1, 1},
        {0, 0, 0, 1, 3},
        {0, 0, 0, 1, 1}
    }, {0, 0}, {3, 4});
    graph.buildGraph(blockedMaze);
    AlgorithmResult blockedRes = graph.runBidirectionalBFS(blockedMaze);
    TEST_ASSERT(!blockedRes.found && blockedRes.path.empty() && blockedRes.moves == 0 && blockedRes.totalCost == 0,
                "Bidirectional BFS handles unreachable destination");

    blockedMaze.setCell(3, 4, 1);
    graph.buildGraph(blockedMaze);
    TEST_ASSERT(!graph.runBidirectionalBFS(blockedMaze).found, "Bidirectional BFS rejects wall destination");
}

static vector<AlgorithmResult> rankAllOnMaze(Maze &maze)
{
    Graph g(maze.getRows() * maze.getCols());
    g.buildGraph(maze);
    vector<AlgorithmResult> results = {
        g.runBFS(maze),
        g.runDijkstra(maze),
        g.runDFS(maze),
        g.runAStar(maze),
        g.runGreedyBestFirst(maze),
        g.runBellmanFord(maze),
        g.runIDDFS(maze),
        g.runBidirectionalBFS(maze)
    };
    sort(results.begin(), results.end(), [](const AlgorithmResult &a, const AlgorithmResult &b) {
        if (a.found != b.found) return a.found > b.found;
        if (!a.found) return a.exploredCount < b.exploredCount;
        if (a.totalCost != b.totalCost) return a.totalCost < b.totalCost;
        if (a.moves != b.moves) return a.moves < b.moves;
        if (a.exploredCount != b.exploredCount) return a.exploredCount < b.exploredCount;
        return a.events.size() < b.events.size();
    });
    return results;
}

void testPerAlgorithmShowcaseMaps()
{
    cout << "Testing: Dedicated showcase maps rank their target algorithm best..." << endl;

    // 1. A* showcase (Preset 5)
    {
        Maze m(7, 8);
        m.setGrid({
            {0, 6, 6, 0, 1, 0, 0, 1},
            {1, 0, 0, 0, 1, 0, 0, 7},
            {1, 1, 7, 0, 7, 1, 0, 0},
            {0, 2, 0, 6, 0, 6, 7, 0},
            {7, 1, 1, 1, 0, 0, 0, 7},
            {6, 1, 6, 6, 0, 1, 3, 1},
            {6, 0, 6, 0, 1, 1, 0, 0}
        }, {3, 1}, {5, 6});
        auto ranked = rankAllOnMaze(m);
        TEST_ASSERT(ranked[0].found && ranked[0].algorithm == AlgorithmType::AStar,
                    "A* ranks #1 on A* Heuristic Detour showcase map");
    }

    // 2. Dijkstra showcase (Preset 6)
    {
        Maze m(7, 8);
        m.setGrid({
            {0, 1, 0, 7, 7, 7, 1, 1},
            {0, 2, 7, 7, 1, 0, 3, 7},
            {6, 0, 0, 1, 0, 0, 0, 1},
            {6, 0, 6, 0, 7, 1, 0, 1},
            {1, 6, 6, 0, 0, 6, 6, 6},
            {1, 1, 6, 0, 0, 0, 7, 0},
            {7, 1, 0, 0, 0, 0, 1, 0}
        }, {1, 1}, {1, 6});
        auto ranked = rankAllOnMaze(m);
        TEST_ASSERT(ranked[0].found && ranked[0].algorithm == AlgorithmType::Dijkstra,
                    "Dijkstra ranks #1 on Dijkstra Min-Heap Cost showcase map");
    }

    // 3. Bellman-Ford showcase (Preset 7)
    {
        Maze m(7, 8);
        m.setGrid({
            {1, 1, 1, 0, 7, 0, 1, 1},
            {1, 1, 0, 1, 6, 6, 0, 1},
            {0, 0, 6, 0, 7, 7, 3, 6},
            {0, 7, 7, 6, 6, 0, 0, 0},
            {0, 2, 1, 1, 7, 0, 0, 0},
            {0, 0, 7, 0, 0, 6, 0, 1},
            {0, 1, 0, 0, 0, 1, 6, 0}
        }, {4, 1}, {2, 6});
        auto ranked = rankAllOnMaze(m);
        TEST_ASSERT(ranked[0].found && ranked[0].algorithm == AlgorithmType::BellmanFord,
                    "Bellman-Ford ranks #1 on Pass-1 Relaxation showcase map");
    }

    // 4. Greedy Best-First showcase (Preset 8)
    {
        Maze m(7, 8);
        m.setGrid({
            {0, 0, 0, 0, 1, 7, 1, 0},
            {1, 2, 0, 0, 6, 1, 3, 1},
            {7, 0, 1, 6, 0, 1, 0, 6},
            {6, 0, 7, 1, 0, 0, 0, 7},
            {1, 7, 7, 0, 0, 0, 0, 1},
            {7, 0, 0, 0, 0, 7, 6, 6},
            {6, 1, 1, 0, 0, 1, 7, 6}
        }, {1, 1}, {1, 6});
        auto ranked = rankAllOnMaze(m);
        TEST_ASSERT(ranked[0].found && ranked[0].algorithm == AlgorithmType::GreedyBestFirst,
                    "Greedy Best-First ranks #1 on Greedy h-Sprint showcase map");
    }

    // 5. Bidirectional BFS showcase (Preset 9)
    {
        Maze m(7, 8);
        m.setGrid({
            {0, 0, 6, 7, 0, 0, 0, 1},
            {1, 2, 0, 1, 1, 6, 0, 0},
            {0, 0, 0, 0, 1, 0, 6, 6},
            {6, 0, 7, 1, 0, 0, 1, 0},
            {6, 6, 1, 1, 1, 6, 3, 1},
            {0, 0, 0, 0, 1, 1, 6, 0},
            {0, 1, 1, 0, 1, 6, 6, 1}
        }, {1, 1}, {4, 6});
        auto ranked = rankAllOnMaze(m);
        TEST_ASSERT(ranked[0].found && ranked[0].algorithm == AlgorithmType::BidirectionalBFS,
                    "Bidirectional BFS ranks #1 on Dual-End showcase map");
    }

    // 6. DFS showcase (Preset 10)
    {
        Maze m(7, 7);
        m.setGrid({
            {0, 0, 0, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 0},
            {0, 1, 0, 0, 0, 1, 0},
            {0, 1, 2, 1, 0, 1, 0},
            {0, 1, 0, 1, 0, 1, 0},
            {0, 1, 1, 1, 0, 1, 0},
            {0, 0, 3, 0, 0, 0, 0}
        }, {3, 2}, {6, 2});
        auto ranked = rankAllOnMaze(m);
        TEST_ASSERT(ranked[0].found && ranked[0].algorithm == AlgorithmType::DFS,
                    "DFS ranks #1 on Up-First Corridor showcase map");
    }

    // 7. BFS Level-Order showcase (Preset 11)
    {
        Maze m(7, 8);
        m.setGrid({
            {0, 0, 0, 0, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 1, 0},
            {0, 1, 0, 0, 0, 1, 0, 0},
            {0, 0, 2, 7, 7, 1, 3, 0},
            {0, 1, 0, 0, 0, 1, 0, 0},
            {0, 1, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 1, 1, 0, 0, 0}
        }, {3, 2}, {3, 6});
        Graph g(56);
        g.buildGraph(m);
        AlgorithmResult bfsRes = g.runBFS(m);
        AlgorithmResult greedyRes = g.runGreedyBestFirst(m);
        AlgorithmResult dfsRes = g.runDFS(m);
        TEST_ASSERT(bfsRes.found && bfsRes.moves == 8 && bfsRes.totalCost == 8,
                    "BFS finds 8-move optimal cost route on Level-Order Trap map");
        TEST_ASSERT(bfsRes.totalCost < greedyRes.totalCost && bfsRes.moves < dfsRes.moves,
                    "BFS avoids Greedy hazard trap and DFS long detour on Preset 11");
    }

    // 8. IDDFS Depth-Trap showcase (Preset 12)
    {
        Maze m(7, 8);
        m.setGrid({
            {0, 0, 0, 0, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 1, 0},
            {0, 1, 0, 0, 0, 0, 1, 0},
            {0, 1, 0, 0, 1, 0, 1, 0},
            {0, 0, 0, 1, 2, 0, 0, 0},
            {1, 1, 1, 1, 1, 1, 0, 0},
            {0, 0, 0, 0, 3, 0, 0, 0}
        }, {4, 4}, {6, 4});
        Graph g(56);
        g.buildGraph(m);
        AlgorithmResult iddfsRes = g.runIDDFS(m);
        AlgorithmResult dfsRes = g.runDFS(m);
        TEST_ASSERT(iddfsRes.found && iddfsRes.moves == 6 && iddfsRes.totalCost == 6,
                    "IDDFS finds 6-move optimal route on Depth-Trap Spiral map");
        TEST_ASSERT(iddfsRes.moves < dfsRes.moves,
                    "IDDFS escapes 30-move DFS spiral trap cleanly");
    }
}

int main()
{
    cout << "========================================" << endl;
    cout << "   RUNNING CORE DSA TESTS (PHASE ONE)" << endl;
    cout << "========================================" << endl;

    testBFSFindingRoute();
    testDijkstraFindingMinimumWeightedCostRoute();
    testDFSTraversalAndRouteReporting();
    testUnreachableDestination();
    testSuccessfulRunFollowedByUnsuccessfulRun();
    testGraphRebuildingWithoutDuplicatedEdges();
    testCorrectMoveAndWeightedCostCalculations();
    testHashTableCollisionsAndCapacityExhaustion();
    testBSTInsertionAndLookup();
    testLinkedListRouteHistory();
    testMergeSortByCostAndQuickSortByMoves();
    testTerrainCostAndBoundarySafety();
    testEmptyCollectionsAndEdgeCases();
    testDimensionChangeAndDynamicRebuild();
    testAStarAlgorithm();
    testGreedyBestFirstAlgorithm();
    testBellmanFordAlgorithm();
    testIDDFSAlgorithm();
    testBidirectionalBFSAlgorithm();
    testPerAlgorithmShowcaseMaps();

    cout << "========================================" << endl;
    cout << "RESULTS: " << testsPassed << " / " << testsTotal << " assertions passed." << endl;
    if (testsPassed == testsTotal)
    {
        cout << "[ALL TESTS PASSED SUCCESSFULLY]" << endl;
        return 0;
    }
    else
    {
        cout << "[SOME TESTS FAILED]" << endl;
        return 1;
    }
}
