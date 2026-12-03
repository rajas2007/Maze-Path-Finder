# Maze Path Finder V2 — Repository-Specific Code Audit & Implementation Decision

**Repository reviewed:** `ritdhamgoyal/Maze-Path-Finder-`  
**Project:** Maze Path Finder & Rescue Planning System  
**Course:** Data Structures-I  
**Decision:** Preserve and refactor the existing C++ core; add a C++ desktop GUI around it.  
**Review basis:** The uploaded repository ZIP, including `README.md` and the files in `src/`.

---

## 1. Executive Decision

The existing project is a useful starting point. It has separate source/header files for the maze, graph, route history, hash table, BST, and sorting. The core sample-maze run works: the repository compiled with `g++ -std=c++17`, and a smoke run of BFS followed by Dijkstra produced the expected sample results documented by the project:

- BFS: 12 moves, total cost 20
- Dijkstra: 16 moves, total cost 18

**Do not rewrite the project from scratch.** The main task is to separate the algorithm/data layer from terminal output, expose structured results, and build the GUI around that C++ core.

### Selected direction

- **Language:** C++ for the GUI integration and DSA implementation.
- **Preferred GUI:** Qt Widgets.
- **Build system:** Add CMake.
- **Core strategy:** Refactor existing classes incrementally; preserve working algorithm logic where practical.
- **UI strategy:** Make the maze and algorithm visualisation the primary screen, with separate panels for comparison and DSA structures.
- **Out of scope for this release:** Web frontend, API server, accounts, cloud database, AI, or a rewrite of the algorithms in another language.

Qt is the recommendation, not a dependency currently present in the repository. The repository has no GUI framework or build configuration yet.

---

## 2. Repository Inventory

The ZIP contains:

```text
Maze-Path-Finder--main/
├── .gitignore
├── README.md
└── src/
    ├── main.cpp
    ├── Maze.cpp
    ├── Maze.h
    ├── Graph.cpp
    ├── Graph.h
    ├── RouteHistory.cpp
    ├── RouteHistory.h
    ├── RouteHash.cpp
    ├── RouteHash.h
    ├── RouteBST.cpp
    ├── RouteBST.h
    ├── RouteSorter.cpp
    └── RouteSorter.h
```

The ZIP does **not** include a test directory, `CMakeLists.txt`, a GUI, a maze data directory, or screenshots.

### Current responsibilities

| File | Current responsibility | V2 decision |
|---|---|---|
| `src/main.cpp` | Terminal menu, runs algorithms, calculates BFS cost, saves routes, prints stats/comparison | Replace terminal-menu entry point with GUI startup; move reusable application/workflow logic into a non-GUI controller/service |
| `src/Maze.h/.cpp` | Grid, source/destination, cell costs, terminal maze rendering, BFS path overlay | Preserve grid model; add safe accessors and remove rendering responsibility from core |
| `src/Graph.h/.cpp` | Adjacency list, DFS, BFS, Dijkstra, path reconstruction, terminal progress output | Preserve algorithm logic, but return structured results/events instead of printing from algorithms |
| `src/RouteHistory.h/.cpp` | Custom singly linked list and terminal display | Preserve linked-list concept; add safe read-only route access and cleanup/destructor |
| `src/RouteHash.h/.cpp` | Fixed-size 10-slot hash table with linear probing and terminal search/display | Preserve for DSA demonstration; add structured search/slot access and explicit insertion status |
| `src/RouteBST.h/.cpp` | BST keyed by route ID, terminal search/display | Preserve BST; expose traversal/search results and add cleanup/destructor |
| `src/RouteSorter.h/.cpp` | `RouteRecord`, Merge Sort by cost, Quick Sort by moves, terminal display | Preserve algorithms; return/use sorted records in GUI tables instead of printing |
| `README.md` | Project overview, algorithms, build instructions, sample results | Update after GUI and build system are implemented |

---

## 3. Findings From the Actual Code

### 3.1 What is already in good shape

1. **The code is split across classes.** This is better than having all algorithms in one source file.
2. **The maze is a `vector<vector<int>>`.** This can be rendered easily by a GUI.
3. **The graph uses an adjacency list.** Vertex IDs are currently calculated as `row * cols + col`.
4. **BFS reconstructs a path** using a parent array.
5. **Dijkstra uses a priority queue** and cell-entry costs.
6. **Route history, hash table, BST, Merge Sort, and Quick Sort exist as separate implementations.**
7. The current sample build succeeded with a C++17 compiler, and BFS/Dijkstra ran successfully in a terminal smoke test.

### 3.2 Important issues to address before GUI integration

#### A. Core algorithm functions print directly to the terminal

`Graph.cpp` prints visited vertices, Dijkstra distance updates, path results, and status messages using `cout`. `Maze.cpp` prints the maze. Route history, hash table, BST, and sorting classes also print their results.

**Why this matters:** A GUI cannot reliably consume terminal text as application state. Do not build the GUI by parsing `cout` output.

**Decision:** Core classes should return typed results and/or produce typed visualisation events. The GUI is responsible for rendering them.

#### B. DFS has no structured result or stored path

`Graph::DFS` returns a `bool` and prints each visited vertex. `startDFS` only reports whether the destination was found. Unlike BFS and Dijkstra, DFS does not expose a traversal sequence or reconstructed path.

**Decision:** Add a `DFSResult` containing at least `found`, `visitedOrder`, and optionally `path`. Use a parent array if the GUI should highlight a DFS-discovered route. DFS should not be described as a shortest-path algorithm.

#### C. BFS/Dijkstra can retain stale results after an unsuccessful run

`lastBFSPath` and `lastDijkstraPath` are only updated when a path is found. If a future editable maze is unsolvable after a previous successful run, old stored results may remain unless explicitly cleared. Dijkstra's stored cost can also remain from a previous successful run.

**Decision:** Clear result state at the start of every run and return a fresh result object for every attempt, including failures.

#### D. The graph is built once and has no rebuild/reset interface

`Graph::buildGraph` appends neighbours into `adjacencyList`, but does not clear existing lists first. The current sample builds it once, so this is not a blocker for the fixed maze. It becomes a correctness issue if the GUI allows maze edits or rebuilding.

**Decision:** Make graph construction clear/reinitialise its adjacency list and ensure vertex count matches the current maze dimensions. Add tests for rebuilding after a maze change.

#### E. The GUI cannot inspect the graph structure directly

`Graph` exposes `getVertices()` but not the adjacency list or a safe neighbour accessor. The only current way to view adjacency data is `displayGraph()`, which prints to the terminal.

**Decision:** Add a read-only neighbour accessor or a graph snapshot API so the graph panel can show actual edges/neighbours without parsing console output.

#### F. The maze model mixes state and terminal rendering

`Maze` owns `pathOverlay` and has `display()` that prints `S`, `D`, `#`, `*`, and terrain symbols. A GUI needs more detailed visual states (visited, current frontier, final path, current cell) than the existing single overlay.

**Decision:** Keep the grid/source/destination/cost model in `Maze`, but move drawing to a Qt `MazeWidget`. Store algorithm animation state in the visualisation/controller layer rather than treating the final path overlay as the entire visual state.

#### G. Cell values are resolved by the implementation; document them consistently

The actual `Maze.cpp` sample uses:

- `0`: normal path, cost 1
- `1`: wall
- `2`: source, cost 1
- `3`: destination, cost 1
- `4`: checkpoint, cost 1
- `6`: difficult terrain, cost 2
- `7`: hazard terrain, cost 5

The implementation is clearer than the earlier README example, which mixes the source marker and terrain notation in a confusing way. In the actual grid, `2` is the source code; `6` is difficult terrain.

**Decision:** Define named cell types/constants (preferably `enum class CellType` plus explicit conversion/serialization) and update the README legend. Do not infer cell type from arbitrary display characters.

#### H. Route-history and data-structure APIs are console-only

`RouteHistory` has `addRoute()` and `getCount()`, but no safe way to retrieve route entries for a GUI table. `RouteHash` and `RouteBST` expose `search()` and `display()` that print rather than return data. `RouteSorter::display()` prints records.

**Decision:** Add read-only data/query APIs for the UI:
- Route history snapshot as a vector of route records, while retaining the custom linked list as the storage implementation.
- Hash lookup returning an optional/result object, slot snapshot, and insertion success/failure.
- BST search returning route data and an in-order snapshot for display.
- Sorted vectors from Merge Sort / Quick Sort for Qt table models.

Do not replace the linked list, hash table, BST, Merge Sort, or Quick Sort with standard-library containers as the underlying implementation if the project is expected to demonstrate those DSA topics. Standard containers can be used for UI presentation snapshots.

#### I. Hash table has a fixed capacity and minimal status reporting

`RouteHash` has 10 slots. `insert()` prints a message when full and returns no status. A GUI cannot reliably tell whether an insertion succeeded.

**Decision:** Keep the capacity of 10 for now if it is part of the DSA demonstration, but return an insertion status and show “Hash table full” in the UI. Add tests for collisions and capacity exhaustion. Do not silently imply every route was inserted.

#### J. Dynamic memory cleanup is missing

`RouteHistory` allocates `RouteNode` objects and `RouteBST` allocates `BSTNode` objects, but neither class currently declares a destructor to release the allocated nodes. This is unlikely to stop a short single-run demo, but it is a real resource-management issue.

**Decision:** Implement destructors and appropriate copy/move policy, or implement safe ownership. Do not accidentally shallow-copy these owning pointer-based classes.

#### K. Input validation in the terminal menu is incomplete

The main menu handles non-numeric menu input, but route-search inputs (`cin >> id`) do not have the same validation. The GUI should validate route IDs and show a message instead of attempting invalid searches.

#### L. The project lacks a repeatable build/test setup

The README compiles all `.cpp` files in one `g++` command. There is no `CMakeLists.txt` or test folder in the uploaded repository.

**Decision:** Add CMake for the core and Qt application. Add a lightweight core test suite. Keep the GUI target separate from the core library so algorithm tests can run without a GUI.

---

## 4. Verified Sample Behaviour

I compiled the uploaded source with:

```bash
g++ -std=c++17 src/main.cpp src/Maze.cpp src/Graph.cpp src/RouteHistory.cpp src/RouteHash.cpp src/RouteBST.cpp src/RouteSorter.cpp -o maze
```

The build succeeded. A terminal smoke run executing BFS and Dijkstra then exiting also completed successfully.

For the current sample maze, the run returned:

| Algorithm | Moves | Weighted cost |
|---|---:|---:|
| BFS | 12 | 20 |
| Dijkstra | 16 | 18 |

This is useful for the first GUI comparison test. The GUI should calculate these values from the algorithms, not hard-code them. Any later changes to the maze may change the values.

**Scope of verification:** This was a build and sample-run smoke test, not a complete correctness audit of every edge case or a formal automated test suite.

---

## 5. Recommended Architecture

Use one C++ core library with a GUI layer on top:

```text
+-------------------------------------------------------+
|                 Qt Widgets GUI                        |
| MainWindow | MazeWidget | Results | DSA panels        |
+---------------------------+---------------------------+
                            |
                            v
+-------------------------------------------------------+
|             Application Controller / Service          |
| Run algorithm | Save route | Compare | Reset | Events |
+---------------------------+---------------------------+
                            |
                            v
+-------------------------------------------------------+
|                    C++ DSA Core                       |
| Maze | Graph | DFS/BFS/Dijkstra | History             |
| Hash Table | BST | Merge Sort | Quick Sort            |
+-------------------------------------------------------+
```

### Rules

1. `core` must not include Qt headers.
2. The GUI must not parse terminal output.
3. Algorithms must return structured results and emit or collect typed events.
4. The controller coordinates algorithm runs and stores successful routes.
5. The GUI renders the current maze and events.
6. Route history/hash/BST/sort panels must show the actual C++ structures' data.
7. Keep the existing terminal app available during development if convenient, but do not let terminal UI code remain a dependency of the GUI core.

---

## 6. Concrete C++ API Changes

These are interface targets, not instructions to blindly replace all current code in one commit.

### 6.1 Shared types

Create `src/core/MazeTypes.h` (or adapt the current file layout):

```cpp
enum class CellType {
    Normal,
    Wall,
    Source,
    Destination,
    Checkpoint,
    Difficult,
    Hazard
};

enum class AlgorithmType {
    DFS,
    BFS,
    Dijkstra
};

struct AlgorithmEvent {
    // Event kind, cell/vertex ID, optional distance/cost, etc.
};

struct AlgorithmResult {
    bool found = false;
    std::vector<int> path;
    std::vector<int> visitedOrder;
    int moves = 0;
    int totalCost = 0;
    // Optional: explored count, distance snapshots, status message.
};
```

The exact event fields should be chosen by the developer based on the actual algorithms. Use an enum for event kinds (for example, `CellVisited`, `DistanceUpdated`, `AlgorithmFinished`) rather than parsing strings.

### 6.2 Graph/algorithm interface

Target a callable interface along these lines:

```cpp
AlgorithmResult runDFS(Maze& maze, /* optional event collector */);
AlgorithmResult runBFS(Maze& maze, /* optional event collector */);
AlgorithmResult runDijkstra(Maze& maze, /* optional event collector */);

const std::vector<int>& getNeighbors(int vertex) const;
```

The existing `Graph` can keep its adjacency-list implementation. These names are illustrative; the team may adapt them to the current class design.

### 6.3 Maze interface

Add:
- `const` accessors where appropriate.
- Bounds checks or safe validation for cell access.
- A clearly defined mapping from grid values to cell type and cost.
- A method to reset/rebuild the grid if editable mazes are supported.

Do not put Qt painting code in `Maze.cpp`.

### 6.4 DSA structures

Add APIs that return data, not just print:
- `RouteHistory`: route snapshot, count, destructor.
- `RouteHash`: `insert()` status, `find()` result, slot snapshot.
- `RouteBST`: `find()` result, in-order snapshot, destructor.
- `RouteSorter`: sort a vector of `RouteRecord` and pass the result to the UI; retain the project's own Merge Sort and Quick Sort implementations.

---

## 7. GUI Design Decision

### Main workspace

```text
+---------------------------------------------------------------------+
| Maze Path Finder & Rescue Planning System        [Reset] [Help]     |
+-------------------+--------------------------------+----------------+
| CONTROLS          | MAZE CANVAS                    | RESULTS        |
| Algorithm [BFS v] |                                | Status         |
| [Run] [Step]      |  Visual grid                   | Moves          |
| [Animate] [Pause] |  Walls / terrain / visited     | Total cost     |
| [Stop] [Reset]    |  Final route                   | Explored cells |
| Speed slider      |                                | Algorithm      |
| Sample maze [v]   |                                | Route ID       |
+-------------------+--------------------------------+----------------+
| Overview | Compare | Graph | History | Hash | BST | Sorting | Stats |
+---------------------------------------------------------------------+
| Status: Ready                                                        |
+---------------------------------------------------------------------+
```

### Maze visual language

| State | Visual treatment |
|---|---|
| Wall | Dark cell / wall marker |
| Normal terrain | Neutral cell |
| Difficult terrain | Amber/orange plus label or icon |
| Hazard terrain | Red-toned plus warning marker |
| Source | `S` label and clear outline |
| Destination | `D` label and clear outline |
| Checkpoint | `C` label |
| Discovered/visited | Distinct overlay |
| Current exploration cell | Bright outline |
| Final route | Green route overlay, distinct from visited cells |

Use colour plus symbols/labels; colour alone should not carry all meaning.

### Required controls

- Algorithm selector: DFS, BFS, Dijkstra
- Run
- Step
- Animate
- Pause
- Stop
- Reset
- Animation speed
- Sample-maze selector

### Results panel

Show:
- Path found / no path
- Moves
- Weighted cost
- Number of visited cells
- Route ID when stored
- Optional execution time, with a note that tiny-maze timings are noisy

---

## 8. Animation Design

The GUI must replay actual events produced by the C++ algorithms. It must not invent a separate visual search unrelated to the core.

Suggested event types:
- `CellDiscovered`
- `CellVisited`
- `DistanceUpdated`
- `PathReconstructed`
- `AlgorithmFinished`
- `NoPathFound`

For the first implementation, the core may compute an event sequence and Qt may replay it with a `QTimer`. This is simpler than multithreading and appropriate for the small sample maze. Avoid `sleep()` loops in GUI event handlers because they freeze the interface.

### Algorithm-specific visualisation

- **DFS:** Show traversal order; optionally show backtracking. Do not label it a shortest-path algorithm.
- **BFS:** Show frontier/queue or level-by-level exploration. Explain that it minimises moves in an unweighted graph, not weighted terrain cost.
- **Dijkstra:** Show best-known distance updates and final minimum-cost route for non-negative cell costs.

Keep “visited cells” and “final path” as separate states. Reset must clear both.

---

## 9. How to Visualise the Existing DSA Topics

| Existing implementation | GUI representation |
|---|---|
| `Maze` 2D grid | Main maze canvas |
| `Graph` adjacency list | Select a vertex/cell and display its neighbours |
| Recursive DFS | Exploration order and optional backtracking |
| BFS queue | Queue/frontier snapshot or event log |
| Dijkstra priority queue | Distance updates and optional heap snapshot |
| `RouteHistory` linked list | Route cards/nodes with `next` links |
| `RouteHash` | Ten indexed slots, collisions/probing, search result |
| `RouteBST` | Tree nodes and links, plus search path |
| `RouteSorter` Merge Sort | Route table ordered by total cost |
| `RouteSorter` Quick Sort | Route table ordered by moves |
| Statistics in `main.cpp` | Summary cards/table computed from current maze and route store |

A table plus a short operation log is acceptable for the first version. A visualisation must reflect real internal data, not a decorative mock-up.

---

## 10. Exact Implementation Order

### Phase 0 — Protect and document the baseline
1. Create a branch such as `feature/gui-v2`.
2. Verify the current build on the developer's machine.
3. Record the sample BFS/Dijkstra results.
4. Resolve and document cell-type constants.
5. Do not remove the existing terminal version yet.

**Done when:** The existing project still builds and the baseline behaviour is recorded.

### Phase 1 — Refactor core output into data
1. Refactor `Graph.cpp` so algorithms return results instead of relying on `cout`.
2. Add a DFS traversal result and path reconstruction if desired.
3. Clear previous results before each run.
4. Make `buildGraph()` safe to call more than once.
5. Add read-only neighbour access.
6. Add structured APIs to history, hash table, BST, and sorter.
7. Add destructors/ownership rules for linked-list and BST nodes.
8. Add basic tests for path found, no path, path cost, hash collision/full table, BST lookup, and sorting.

**Done when:** The core can be tested and queried without a GUI or console parsing.

### Phase 2 — Build system and GUI shell
1. Add CMake.
2. Create a core target independent of Qt.
3. Add a Qt Widgets executable target.
4. Create the main window and panels.
5. Render the fixed 7×7 sample maze and legend.
6. Add a reset button.

**Done when:** The app launches as a desktop window and draws the correct maze.

### Phase 3 — Connect algorithms
1. Add the algorithm selector.
2. Connect Run to DFS/BFS/Dijkstra core functions.
3. Render the actual final path.
4. Display moves, cost, visited count, and found/no-path status.
5. Verify the sample BFS/Dijkstra numbers are calculated, not hard-coded.

**Done when:** GUI results match the C++ core.

### Phase 4 — Add animation
1. Add structured visualisation events.
2. Implement Step and Animate using `QTimer`.
3. Add Pause, Stop, Reset, and speed control.
4. Keep current-cell, visited, and final-route states separate.
5. Add Dijkstra distance-update visuals.

**Done when:** At least BFS and Dijkstra can be shown step by step without freezing the window; add DFS as well.

### Phase 5 — Add DSA panels
Implement in this order:
1. BFS vs Dijkstra comparison
2. Route history
3. Statistics and complexity
4. Graph/neighbours
5. Hash table
6. BST
7. Sorting

**Done when:** Every panel reads from the real C++ core.

### Phase 6 — Submission polish
1. Improve spacing, labels, tooltips, empty states, and error messages.
2. Test reset, repeated runs, and unsolvable maze handling.
3. Update README with Qt/CMake setup and screenshots.
4. Confirm the app can be built on the presentation machine.
5. Prepare a short demonstration sequence.

---

## 11. Acceptance Criteria

### Core correctness
- [ ] Core builds without Qt.
- [ ] DFS, BFS, and Dijkstra return structured results.
- [ ] Unreachable destinations do not leave stale paths/costs.
- [ ] Graph rebuilds do not duplicate edges.
- [ ] Path costs are calculated consistently.
- [ ] Hash insertion reports collisions/capacity failure correctly.
- [ ] BST and linked-list allocations are cleaned up.
- [ ] Existing Merge Sort and Quick Sort remain the algorithms used for the coursework.
- [ ] Basic automated tests run from the build setup.

### GUI
- [ ] Desktop app opens to a usable workspace.
- [ ] Maze and legend are visible.
- [ ] DFS, BFS, and Dijkstra can be selected and run.
- [ ] Final route is based on the actual algorithm result.
- [ ] Visited cells and final route are distinguishable.
- [ ] Step, Animate, Pause, Stop, and Reset work.
- [ ] Results show found status, moves, weighted cost, and explored count.
- [ ] Comparison is computed from the selected maze.
- [ ] History, hash, BST, sorting, and statistics panels show actual data.
- [ ] Invalid input and no-path cases are handled gracefully.

### Presentation
- [ ] No placeholder panels or fake result numbers remain.
- [ ] README has build/run instructions and screenshots.
- [ ] A clean build works on the target presentation machine.

---

## 12. Must-Have vs Later

### Must-have
- Qt desktop GUI
- Maze rendering and legend
- DFS/BFS/Dijkstra integration
- Actual path overlay
- Step/animation for BFS and Dijkstra
- Results panel
- BFS-vs-Dijkstra comparison
- Route history and statistics
- CMake build and README instructions

### After core GUI works
- Graph/neighbour panel
- Hash table panel
- BST tree view
- Sorting table
- Interactive maze editor
- Load maze from file
- Detailed heap/queue animation

### Out of scope for this version
- Web or mobile frontend
- Backend/API/database/cloud deployment
- Login or user accounts
- AI pathfinding
- A* or multiple-rescuer features
- Elaborate animations before core features work

---

## 13. Suggested Demo (3–5 Minutes)

1. Introduce the grid and its graph representation.
2. Run BFS and show its minimum-move route.
3. Run Dijkstra and show distance updates and the lower-cost route.
4. Compare moves and costs: the sample should show BFS at 12 moves/cost 20 and Dijkstra at 16 moves/cost 18 if the sample maze remains unchanged.
5. Show DFS exploration and explain its purpose.
6. Open route history, hash table, BST, sorting, and statistics panels.
7. Summarise how each visual maps to a DSA topic.

Do not hard-code the expected sample values into the GUI.

---

## 14. Final Instruction to the Developer

**Upgrade the existing repository; do not start a fresh implementation.**

First make the core return reliable structured data. Then create a Qt desktop shell that displays the existing maze. Connect the algorithms, add animation, and only then implement the DSA panels. Keep all coursework algorithms in C++ and make every visual reflect the real implementation.

A smaller complete app with correct algorithm visualisation is better than a larger UI full of fake data or unfinished panels.
