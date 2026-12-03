# Maze Path Finder & Rescue Planning System (V2)

A Data Structures and Algorithms (DSA) desktop application developed in modern **C++ (C++17)** and **Qt6 Widgets**, modeling a maze as a graph to demonstrate fundamental data structures, graph traversals, shortest-path algorithms, hashing, tree lookups, and divide-and-conquer sorting through an interactive, visual interface.

---

## 📌 Project Overview

**Maze Path Finder & Rescue Planning System V2** transforms a terminal-based coursework application into a desktop application. It preserves all coursework DSA implementations in pure C++, separating core data structures and graph algorithms from presentation, and connects them to a desktop GUI that animates and inspects algorithm execution in real time.

### Core DSA Topics Demonstrated:
* **2D Grid & Graph Modeling**: Converts grid terrain into a 4-directional Adjacency List.
* **Breadth-First Search (BFS)**: Unweighted shortest-path algorithm ($O(V + E)$) using a FIFO queue to minimize hop count.
* **Dijkstra's Algorithm**: Weighted minimum-cost routing ($O((V + E) \log V)$) using a priority queue (min-heap) to navigate varied movement costs (normal = 1, difficult = 2, hazard = 5).
* **Depth-First Search (DFS)**: Recursive exploration with backtracking ($O(V + E)$).
* **Route History (Singly Linked List)**: Dynamic node-based history tracking with deep-copy and cleanup semantics.
* **Route Search via Hash Table**: Fixed 10-slot hash table ($Key \pmod{10}$) with linear probing collision resolution.
* **Route Search via Binary Search Tree (BST)**: Dynamic tree structured by route ID with in-order traversal and search path highlighting.
* **Route Sorting (Merge Sort & Quick Sort)**: Coursework Merge Sort ($O(n \log n)$ by total cost) and Quick Sort (average $O(n \log n)$ by moves).

---

## 🏗️ Architecture

The system decouples the algorithm/data layer from the GUI:

```
+---------------------------------------------------------------------------+
|                          Qt6 Desktop GUI Layer                            |
|  MainWindow | MazeWidget | ControlPanel | ResultsPanel | DSA Tab Panels   |
+-------------------------------------+-------------------------------------+
                                      |
                              (Events / Calls)
                                      v
+---------------------------------------------------------------------------+
|                              C++ Core Library                             |
|  Maze            - 2D grid, terrain costs, boundary checks, cell markers   |
|  Graph           - Adjacency list, safe rebuild, neighbor queries         |
|  Algorithms      - DFS, BFS, Dijkstra returning structured results/events |
|  RouteHistory    - Singly linked list with node cleanup and snapshots     |
|  RouteHash       - 10-slot hash table with linear probing and probing info|
|  RouteBST        - Binary search tree with node hierarchy and search path |
|  RouteSorter     - Custom Merge Sort (by cost) & Quick Sort (by moves)    |
+---------------------------------------------------------------------------+
```

### Decoupling Rules Enforced:
1. **Zero GUI Dependencies in Core**: The `core_lib` target compiles completely independently of Qt.
2. **Typed Structured Results**: Algorithms return `AlgorithmResult` structs containing path vectors, visited orders, move counts, costs, and typed `AlgorithmEvent` sequences.
3. **No Console Parsing**: The GUI interacts purely with typed C++ APIs.
4. **Clean Result State**: Every algorithm execution resets previous routes and costs to avoid stale data.
5. **Safe Memory Management**: All dynamic node-owning classes (`RouteHistory`, `RouteBST`) implement proper destructors and deep copy semantics (Rule of Three).

---

## 🗺️ Maze Model & Cell Encoding

| Cell Value | Type | Movement Cost | Visual Treatment | Meaning |
|:---:|:---|:---:|:---|:---|
| `0` | Normal Path | 1 | Light gray/ivory cell | Walkable normal terrain |
| `1` | Wall | Impassable | Dark charcoal `#` | Impassable obstacle |
| `2` | Source (`S`) | 1 | Emerald green circular badge | Starting position |
| `3` | Destination (`D`) | 1 | Crimson red circular badge | Goal / Target location |
| `4` | Checkpoint (`C`) | 1 | Deep blue square badge | Waypoint / Rescue point |
| `6` | Difficult Terrain | 2 | Amber cell with `$2` | Rough terrain (2x move penalty) |
| `7` | Hazardous Terrain | 5 | Coral red cell with `$5` | High-risk hazard (5x move penalty) |

---

## ⚙️ Features & DSA Panels

### 1. Interactive Maze Canvas (`MazeWidget`)
* Renders the 2D grid with distinct colors, cell boundaries, and legible symbols.
* Distinguishes **unvisited cells**, **visited/explored cells** (soft cyan), **current exploration frontier** (gold border highlight), and **final reconstructed route** (bold emerald green overlay with route path polyline).
* Interactive cell clicking: Click any cell on the maze to immediately view its vertex ID, coordinate, terrain, entry cost, and connected neighbors in the Graph panel.

### 2. Playback & Algorithm Controls (`ControlPanel`)
* **Algorithm Selector**: Switch between BFS, Dijkstra, and DFS.
* **Execution Modes**:
  * `Run (Instant)`: Computes and displays results immediately.
  * `Animate`: Plays back step-by-step exploration using a non-blocking `QTimer`.
  * `Step`: Advances the algorithm event queue by a single step.
  * `Pause`, `Stop`, `Reset`: Full playback lifecycle management.
* **Speed Slider**: Real-time adjustment from 10 ms to 300 ms per step.
* **Maze Presets**:
  * *Sample 7×7 Maze (Coursework Baseline)*
  * *Cost Challenge 7×7 (Demonstrates Dijkstra detouring around high-cost hazards)*
  * *Open 8×8 Grid (Multiple open paths)*
  * *Unsolvable Maze (No path demonstration with clean error reporting)*

### 3. BFS vs. Dijkstra Comparison Panel (`ComparisonPanel`)
* Runs BFS and Dijkstra on the identical maze configuration.
* Displays a comparison table with Moves, Total Cost, Explored Cells, and Strategy.
* Sample maze baseline verification:
  * **BFS**: 12 moves, total cost 20 (minimizes edge count).
  * **Dijkstra**: 16 moves, total cost 18 (minimizes weighted terrain cost).
* Explains why the route with fewer moves is not necessarily the lowest cost.
* One-click route overlay buttons to preview either path directly on the canvas.

### 4. Graph & Adjacency List Panel (`GraphPanel`)
* **Vertex Inspector**: Select any vertex to inspect its coordinates, terrain, entry cost, and its exact outgoing edges and neighbor costs.
* **Full Adjacency List**: Searchable table displaying every vertex $0 \dots V-1$, degree, and connected adjacent vertices.

### 5. Route History Panel (`HistoryPanel`)
* Displays routes saved into the custom **Singly Linked List**.
* Displays a visual pointer chain diagram: `HEAD -> [Node 1] ---> [Node 2] ---> NULL`.
* Complete table showing Route ID, Algorithm, Moves, Cost, and Vertex traversal sequence.
* Button to overlay any historical route onto the maze canvas.

### 6. Hash Table Panel (`HashTablePanel`)
* Displays the fixed **10-slot hash table** ($Key \pmod{10}$) with linear probing.
* Table shows Slot Index, State (Occupied/Empty), Route ID, Algorithm, Stored Cost, Expected Slot, and Collision Probing Status.
* **Interactive Search**: Enter any Route ID to test linear probing lookup, reporting slot index and probe count.
* Capacity indicator: Displays percentage occupancy and handles table-full conditions gracefully.

### 7. Binary Search Tree Panel (`BSTPanel`)
* Custom canvas rendering the hierarchical **Binary Search Tree** structure (root, left children, right children, connecting edges).
* In-Order Traversal table verifying the BST sorted invariant ($Left < Root < Right$).
* **Interactive Search**: Enter a Route ID to highlight the exact search path traversed down the tree (e.g., `#5 ➔ #2 ➔ #3`).

### 8. Route Sorter Panel (`SortingPanel`)
* Demonstrates sorting stored routes using coursework algorithms:
  * **Merge Sort**: Sorts routes by **Total Weighted Cost** ($O(n \log n)$).
  * **Quick Sort**: Sorts routes by **Move Count** (Average $O(n \log n)$).
  * **Reset**: Restores original insertion order.

### 9. Project Statistics & Complexity (`StatisticsPanel`)
* Dynamic metrics computed from current maze and graph: grid dimensions, walkable cells, wall obstacles, terrain breakdown, total vertices, and directed edges.
* Comprehensive theoretical time and space complexity table for all algorithms and data structures.

---

## 📊 Complexity Analysis

| Algorithm / Operation | Time (Average) | Time (Worst Case) | Space Complexity |
|---|:---:|:---:|:---:|
| **BFS Traversal** | $O(V + E)$ | $O(V + E)$ | $O(V)$ |
| **Dijkstra's Algorithm** | $O((V + E) \log V)$ | $O((V + E) \log V)$ | $O(V)$ |
| **DFS Traversal** | $O(V + E)$ | $O(V + E)$ | $O(V)$ |
| **Hash Table Lookup** | $O(1)$ | $O(N)$ | $O(\text{Capacity})$ |
| **BST Search** | $O(\log N)$ | $O(N)$ | $O(N)$ |
| **Merge Sort (by Cost)** | $O(N \log N)$ | $O(N \log N)$ | $O(N)$ |
| **Quick Sort (by Moves)** | $O(N \log N)$ | $O(N^2)$ | $O(\log N)$ |

Where $V$ = number of graph vertices, $E$ = number of graph edges, and $N$ = number of stored routes.

---

## 🛠️ Build and Setup Instructions

### Prerequisites
* **C++ Compiler**: GCC (MinGW-w64 on Windows), Clang, or MSVC supporting **C++17**.
* **CMake**: Version 3.16 or higher.
* **Ninja** or **Make**: Build generator.
* **Qt6** (or Qt5): `Qt6::Widgets` package.

### Step 1: Clone Repository
```bash
git clone https://github.com/rajas2007/Maze-Path-Finder.git
cd Maze-Path-Finder
```

### Step 2: Configure with CMake
```bash
cmake -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release
```
*(On Windows with MinGW Makefiles, replace `-G "Ninja"` with `-G "MinGW Makefiles"` if Ninja is not installed. If CMake cannot find Qt automatically, pass `-DCMAKE_PREFIX_PATH="<path-to-qt>"`, e.g. `C:/msys64/mingw64` or `C:/Qt/6.x/mingw_64`.)*

### Step 3: Build the Targets
```bash
cmake --build build
```

This compiles:
1. `core_lib`: The C++ core library (independent of Qt).
2. `core_tests.exe`: The automated unit test suite.
3. `maze_gui.exe`: The Qt6 desktop GUI application.
4. `maze_cli.exe`: The legacy terminal menu application.

---

## 🧪 Running the Tests

To execute the core test suite:

```bash
ctest --test-dir build --output-on-failure
```

Or run the test binary directly:
```powershell
.\build\core_tests.exe
```

### Test Coverage (109/109 Assertions Passed):
* BFS finding valid route on sample maze (12 moves, cost 20).
* Dijkstra finding minimum weighted-cost route (16 moves, cost 18).
* DFS traversal and route reconstruction.
* Unreachable destination handling.
* State cleanup: Successful run followed by an unsuccessful run resets paths and costs.
* Graph rebuilding without duplicate edges.
* Exact move and terrain weighted-cost calculations.
* Hash table collision resolution via linear probing.
* Hash table capacity exhaustion (graceful rejection when full).
* BST insertion, in-order sorted traversal, and key search path verification.
* Singly linked list route history and copy-constructor deep copy.
* Merge Sort ascending by cost.
* Quick Sort ascending by moves.

---

## 🚀 Launching the Applications

### Launch the Desktop GUI:
```powershell
.\build\maze_gui.exe
```

### Launch the Terminal CLI:
```powershell
.\build\maze_cli.exe
```

---

## 📁 Repository Structure

```text
Maze-Path-Finder/
├── CMakeLists.txt                                  # Main CMake build configuration
├── README.md                                       # Comprehensive documentation
├── .gitignore                                      # Build and temporary files exclusion
├── Maze_Path_Finder_V2_Repository_Specific_Decision.md # Implementation specification
│
├── src/
│   ├── MazeTypes.h                                 # CellType, EventType, AlgorithmResult definitions
│   ├── Maze.h / Maze.cpp                           # 2D grid model, cell costs, boundaries
│   ├── Graph.h / Graph.cpp                         # Adjacency list, DFS, BFS, Dijkstra, neighbor queries
│   ├── RouteHistory.h / RouteHistory.cpp           # Singly linked list with deep copy & cleanup
│   ├── RouteHash.h / RouteHash.cpp                 # 10-slot hash table with linear probing
│   ├── RouteBST.h / RouteBST.cpp                   # Binary Search Tree keyed by Route ID
│   ├── RouteSorter.h / RouteSorter.cpp             # Merge Sort (cost) & Quick Sort (moves)
│   ├── main.cpp                                    # Terminal CLI entry point
│   │
│   └── gui/
│       ├── main.cpp                                # Qt6 GUI application entry point
│       ├── MainWindow.h / MainWindow.cpp           # Primary desktop window & controller
│       ├── MazeWidget.h / MazeWidget.cpp           # Custom painted interactive maze grid
│       ├── ControlPanel.h / ControlPanel.cpp       # Playback, speed, preset & algorithm controls
│       ├── ResultsPanel.h / ResultsPanel.cpp       # Output metrics, explanation, visual legend
│       ├── resources.qrc                           # Qt resource bundle
│       ├── styles/theme.qss                        # External dark theme stylesheet
│       │
│       └── panels/
│           ├── ComparisonPanel.h / .cpp            # BFS vs Dijkstra comparative analysis
│           ├── GraphPanel.h / .cpp                 # Vertex neighbor inspector & adjacency list
│           ├── HistoryPanel.h / .cpp               # Linked list route history visualizer
│           ├── HashTablePanel.h / .cpp             # 10-slot hash table explorer & search
│           ├── BSTPanel.h / .cpp                   # Tree visualizer & search path tracer
│           ├── SortingPanel.h / .cpp               # Merge/Quick sort route tables
│           └── StatisticsPanel.h / .cpp            # Maze, graph, and complexity metrics
│
└── tests/
    └── test_core.cpp                               # Automated test suite (109 assertions)
```

---

## 🔍 Verified Baseline Results (Regression Check)

On the standard 7×7 coursework maze:

| Algorithm | Number of Moves | Total Weighted Cost |
|---|:---:|:---:|
| **BFS** | 12 | 20 |
| **Dijkstra** | 16 | 18 |

Both values are computed dynamically from the core C++ algorithms without any hard-coding.

---

## 👨‍💻 Project Information

* **Course**: Data Structures-I
* **Language**: C++ (C++17)
* **GUI Framework**: Qt6 Widgets
* **Build System**: CMake 3.16+ with Ninja / Make
* **Project Status**: Version 2.0 fully implemented and verified.
