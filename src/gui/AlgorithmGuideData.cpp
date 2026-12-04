#include "AlgorithmGuideData.h"

const QVector<AlgoGuide> &algorithmGuides()
{
    static const QVector<AlgoGuide> guides = {
        {
            AlgorithmType::BFS,
            QStringLiteral("BFS"),
            QStringLiteral("Breadth-First Search (BFS)"),
            QStringLiteral("Explore the maze in rings, nearest cells first."),
            QStringLiteral("Queue"),
            QStringLiteral("Yes, for moves (not for weighted cost)"),
            QStringLiteral("O(V + E)"),
            QStringLiteral("O(V)"),
            QStringLiteral(
                "BFS starts at the Source and visits every cell one move away, then every cell two "
                "moves away, and so on. It uses a FIFO queue, so cells discovered earlier are always "
                "expanded earlier. The first time BFS reaches the Destination, it has used the fewest "
                "possible moves. Each cell remembers its parent so the route can be traced back."
            ),
            QStringLiteral(
                "BFS counts moves, not terrain cost. It ignores Difficult and Hazard cells, so its "
                "path can be cheaper in moves but costlier in weight (sample maze: 12 moves, cost 20)."
            ),
            QStringLiteral(":/images/bfs.png"),
            QStringLiteral(
                "BFS expands nodes level by level (Level 1 -> Level 2 -> Level 3) using a FIFO queue, "
                "ensuring the first time Goal G is reached it is at the shallowest level."
            ),
            QStringLiteral(R"(BFS(source, destination):
  1. Create an empty queue; push source; mark source visited
  2. While the queue is not empty:
       a. cell = pop front of queue
       b. If cell == destination: stop
       c. For each walkable neighbor of cell (up, down, left, right):
            If neighbor is not visited:
               mark visited
               parent[neighbor] = cell
               push neighbor to the back of the queue
  3. If destination was reached:
       walk back through parent[] from destination to source
       reverse it to get the path
     Else: report "no path")")
        },
        {
            AlgorithmType::Dijkstra,
            QStringLiteral("Dijkstra"),
            QStringLiteral("Dijkstra's Algorithm"),
            QStringLiteral("Always expand the cheapest-so-far cell."),
            QStringLiteral("Min-heap (priority queue)"),
            QStringLiteral("Yes, for weighted cost"),
            QStringLiteral("O((V + E) log V)"),
            QStringLiteral("O(V)"),
            QStringLiteral(
                "Dijkstra tracks the lowest known total cost from the Source to each cell. A min-heap "
                "always gives the unfinished cell with the smallest cost. When a cell is taken out, "
                "its cost is final. Then each neighbor is checked: if going through this cell is "
                "cheaper than the neighbor's current best, the neighbor's cost and parent are updated. "
                "This is called relaxation."
            ),
            QStringLiteral(
                "It uses terrain costs (Normal 1, Difficult 2, Hazard 5), so it will detour around "
                "hazards when that is cheaper (sample maze: 16 moves, cost 18)."
            ),
            QStringLiteral(":/images/dijkstra.png"),
            QStringLiteral(
                "Comparing weighted routes from node 1 to 9: Dijkstra tracks cumulative edge weights "
                "and selects the lowest-cost path [1, 2, 3, 8, 9] with total cost 6."
            ),
            QStringLiteral(R"(Dijkstra(source, destination):
  1. dist[all cells] = infinity; dist[source] = 0
  2. Push (0, source) into a min-heap
  3. While the heap is not empty:
       a. (d, cell) = pop the smallest entry
       b. If d > dist[cell]: skip (stale entry)
       c. If cell == destination: stop
       d. For each walkable neighbor:
            newCost = dist[cell] + terrainCost(neighbor)
            If newCost < dist[neighbor]:
               dist[neighbor] = newCost
               parent[neighbor] = cell
               push (newCost, neighbor) into the heap
  4. Rebuild the path from parent[] (or report "no path"))")
        },
        {
            AlgorithmType::DFS,
            QStringLiteral("DFS"),
            QStringLiteral("Depth-First Search (DFS)"),
            QStringLiteral("Go as deep as possible, then backtrack."),
            QStringLiteral("Stack (recursion call stack)"),
            QStringLiteral("No"),
            QStringLiteral("O(V + E)"),
            QStringLiteral("O(V)"),
            QStringLiteral(
                "DFS picks a direction and keeps walking until it hits a wall or a visited cell. It "
                "then backtracks to the last cell with an unexplored neighbor and tries another "
                "direction. This is recursive backtracking. It finds a path if one exists, but the "
                "path depends on neighbor order and is usually long and winding."
            ),
            QStringLiteral(
                "Its path is rarely the shortest or cheapest. It shows what happens when you don't "
                "plan for optimality."
            ),
            QStringLiteral(":/images/dfs.png"),
            QStringLiteral(
                "DFS follows one branch deeply (0 -> 1 -> 2 -> 3) using visited[] tracking and the "
                "recursion call stack before backtracking to unvisited neighbors like 4."
            ),
            QStringLiteral(R"(DFS(cell):
  1. Mark cell visited; add cell to current path
  2. If cell == destination: return FOUND
  3. For each walkable, unvisited neighbor of cell:
       If DFS(neighbor) returns FOUND: return FOUND
  4. Remove cell from current path (backtrack)
  5. Return NOT FOUND

Start: DFS(source))")
        },
        {
            AlgorithmType::AStar,
            QStringLiteral("A*"),
            QStringLiteral("A* Search"),
            QStringLiteral("Dijkstra with a sense of direction."),
            QStringLiteral("Min-heap ordered by f = g + h"),
            QStringLiteral("Yes, with an admissible heuristic"),
            QStringLiteral("O(E log V) worst case, usually much faster"),
            QStringLiteral("O(V)"),
            QStringLiteral(
                "A* ranks each cell by f = g + h. Here g is the actual cost so far from the Source, "
                "and h is a guess of the remaining distance to the Destination (Manhattan distance: "
                "|row difference| + |column difference|). Cells that look closer to the goal are "
                "expanded first, so A* usually explores far fewer cells than Dijkstra. Because the "
                "Manhattan estimate never overestimates the real remaining cost (minimum terrain cost "
                "is 1), the result is still optimal."
            ),
            QStringLiteral(
                "It finds the same minimum cost as Dijkstra (sample maze: cost 18) while visiting "
                "fewer cells."
            ),
            QStringLiteral(":/images/astar.png"),
            QStringLiteral(
                "Guided by f = g + h, A* routes around blocked cells from Source to Target by pruning "
                "less promising steps (marked with red crosses) at each decision."
            ),
            QStringLiteral(R"(AStar(source, destination):
  1. g[all] = infinity; g[source] = 0
  2. f[source] = h(source)      where h(c) = |c.row - dest.row| + |c.col - dest.col|
  3. Push source into a min-heap keyed by f
  4. While the heap is not empty:
       a. cell = pop the entry with the smallest f
       b. If cell == destination: stop
       c. For each walkable neighbor:
            tentative = g[cell] + terrainCost(neighbor)
            If tentative < g[neighbor]:
               g[neighbor] = tentative
               parent[neighbor] = cell
               f[neighbor] = tentative + h(neighbor)
               push neighbor into the heap
  5. Rebuild the path from parent[] (or report "no path"))")
        },
        {
            AlgorithmType::GreedyBestFirst,
            QStringLiteral("Greedy Best-First"),
            QStringLiteral("Greedy Best-First Search"),
            QStringLiteral("Always head toward the goal and ignore the cost so far."),
            QStringLiteral("Min-heap ordered by h only"),
            QStringLiteral("No"),
            QStringLiteral("O(E log V) worst case"),
            QStringLiteral("O(V)"),
            QStringLiteral(
                "Greedy Best-First uses only the heuristic h (Manhattan distance to the Destination) "
                "as the priority. It rushes toward the goal and is often very fast. But it never "
                "considers the cost already paid, so it can walk through expensive terrain or get "
                "lured into dead ends near the goal. It finds a path quickly, but not necessarily "
                "the best one."
            ),
            QStringLiteral(
                "It tends to visit very few cells, but its path cost can be higher than A* or Dijkstra."
            ),
            QStringLiteral(":/images/greedy.png"),
            QStringLiteral(
                "At each step, Greedy Best-First picks only the frontier node with the smallest heuristic "
                "h (choosing D with h = 5 over B and C) to follow A -> D -> G -> M."
            ),
            QStringLiteral(R"(GreedyBestFirst(source, destination):
  1. Push source into a min-heap keyed by h(source); mark source visited
  2. While the heap is not empty:
       a. cell = pop the entry with the smallest h
       b. If cell == destination: stop
       c. For each walkable, unvisited neighbor:
            mark visited
            parent[neighbor] = cell
            push neighbor into the heap with priority h(neighbor)
  3. Rebuild the path from parent[] (or report "no path"))")
        },
        {
            AlgorithmType::BellmanFord,
            QStringLiteral("Bellman-Ford"),
            QStringLiteral("Bellman-Ford"),
            QStringLiteral("Relax every edge, over and over, until nothing improves."),
            QStringLiteral("Distance array + edge list"),
            QStringLiteral("Yes, for weighted cost"),
            QStringLiteral("O(V \u00B7 E)"),
            QStringLiteral("O(V)"),
            QStringLiteral(
                "Bellman-Ford doesn't use a queue or heap. Each pass goes through every directed "
                "edge (u \u2192 v) and checks whether dist[u] + cost(v) is better than dist[v]. "
                "A shortest path has at most V \u2212 1 edges, so V \u2212 1 passes are enough. "
                "If a full pass changes nothing, the algorithm stops early. It is slower than "
                "Dijkstra, but it also handles negative edge weights, which Dijkstra cannot."
            ),
            QStringLiteral(
                "It gives the same optimal cost as Dijkstra (sample maze: cost 18), but it does "
                "much more work."
            ),
            QStringLiteral(":/images/bellman_ford.png"),
            QStringLiteral(
                "Bellman-Ford updates a Cost and Previous table by relaxing directed edges across "
                "passes—supporting even negative edge weights that Dijkstra cannot handle."
            ),
            QStringLiteral(R"(BellmanFord(source, destination):
  1. dist[all] = infinity; dist[source] = 0
  2. Repeat up to (V - 1) times:
       changed = false
       For every directed edge (u -> v):
          If dist[u] is not infinity AND dist[u] + terrainCost(v) < dist[v]:
             dist[v] = dist[u] + terrainCost(v)
             parent[v] = u
             changed = true
       If changed == false: break (early exit)
  3. If dist[destination] is infinity: report "no path"
     Else rebuild the path from parent[])")
        },
        {
            AlgorithmType::IDDFS,
            QStringLiteral("IDDFS"),
            QStringLiteral("Iterative Deepening DFS (IDDFS)"),
            QStringLiteral("DFS's low memory with BFS's shortest-path guarantee."),
            QStringLiteral("Recursion stack with a depth limit"),
            QStringLiteral("Yes, for moves"),
            QStringLiteral("O(b^d)"),
            QStringLiteral("O(d)"),
            QStringLiteral(
                "IDDFS runs a depth-limited DFS with limit 0, then 1, then 2, and so on. Each round "
                "explores only up to the current depth, so the first time the Destination is found, "
                "it is at the shallowest possible depth. That makes the path equal to BFS in moves. "
                "It uses little memory (only the current path), at the cost of re-exploring shallow "
                "cells in every round. Within a round, a cell is revisited only if reached at a "
                "strictly smaller depth. The search stops when no deeper cells can be reached."
            ),
            QStringLiteral(
                "Same move count as BFS (sample maze: 12 moves), with many more repeated visits."
            ),
            QStringLiteral(":/images/iddfs.png"),
            QStringLiteral(
                "IDDFS performs depth-bounded searches up to a threshold before increasing the limit, "
                "combining DFS's low stack memory with level-by-level completeness."
            ),
            QStringLiteral(R"(IDDFS(source, destination):
  1. For limit = 0, 1, 2, 3, ...:
       a. Clear the visited-depth record
       b. result = DepthLimitedDFS(source, 0, limit)
       c. If result == FOUND: return the path
       d. If no cell was cut off by the limit: return "no path"

DepthLimitedDFS(cell, depth, limit):
  1. If cell == destination: return FOUND
  2. If depth == limit: note "cut off"; return NOT FOUND
  3. Record bestDepth[cell] = depth
  4. For each walkable neighbor:
       If neighbor is unseen OR depth + 1 < bestDepth[neighbor]:
          If DepthLimitedDFS(neighbor, depth + 1, limit) == FOUND:
             return FOUND
  5. Return NOT FOUND)")
        },
        {
            AlgorithmType::BidirectionalBFS,
            QStringLiteral("Bidirectional BFS"),
            QStringLiteral("Bidirectional BFS"),
            QStringLiteral("Search from both ends and meet in the middle."),
            QStringLiteral("Two queues + two parent maps"),
            QStringLiteral("Yes, for moves"),
            QStringLiteral("O(b^(d/2))"),
            QStringLiteral("O(b^(d/2))"),
            QStringLiteral(
                "Two BFS searches run at once, one from the Source and one from the Destination. "
                "Each expands one full level at a time. When the two searches touch the same cell, "
                "a path is found. Two small search circles of radius d/2 cover much less area than "
                "one big circle of radius d. The current level must be finished before picking the "
                "best meeting cell, which guarantees the shortest move count. The path is the "
                "forward half joined to the reversed backward half."
            ),
            QStringLiteral(
                "Same move count as BFS (sample maze: 12 moves), usually with fewer cells visited."
            ),
            QStringLiteral(":/images/bidirectional_bfs.png"),
            QStringLiteral(
                "Two BFS frontiers expand simultaneously from start A and goal O and meet in the "
                "middle at node H, covering far less area than a single-source search."
            ),
            QStringLiteral(R"(BidirectionalBFS(source, destination):
  1. Forward queue = [source]; Backward queue = [destination]
     Mark source in forwardVisited, destination in backwardVisited
  2. While both queues are not empty:
       a. Expand one full level of the smaller queue:
            For each cell in that level:
               For each walkable neighbor:
                  If not visited by this side:
                     mark visited; set parent; add to the next level
                  If visited by the OTHER side: record as a meeting cell
       b. If any meeting cell was recorded:
            choose the one with the fewest total moves; stop
  3. Path = source -> meeting cell (via forward parents)
          + meeting cell -> destination (via backward parents)
  4. If no meeting cell: report "no path")")
        }
    };
    return guides;
}

int guideIndexForAlgorithm(AlgorithmType algo)
{
    const auto &guides = algorithmGuides();
    for (int i = 0; i < guides.size(); ++i)
    {
        if (guides[i].type == algo)
            return i;
    }
    return 0;
}
