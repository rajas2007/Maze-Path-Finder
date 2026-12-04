# Maze Path Finder & Rescue Planning System (V2)

A Data Structures and Algorithms (DSA) desktop and CLI application developed in modern **C++17** and **Qt Widgets (Qt 5.15.2 / Qt6)**, modeling a 2D weighted terrain maze as a 4-directional graph to demonstrate **8 path-finding algorithms** and core data structures through an interactive visual studio.

---

## 📌 Project Overview

**Maze Path Finder & Rescue Planning System V2** decouples all pure C++17 graph modeling, path-finding algorithms, and data structures (`core_lib`) from the Qt desktop GUI (`maze_gui`) and terminal CLI (`maze_cli`).

### Path-Finding Algorithms (8 Implemented):
1. **Breadth-First Search (`BFS`)** — Unweighted shortest path ($O(V + E)$) using a FIFO queue to minimize move count.
2. **Dijkstra's Algorithm (`Dijkstra`)** — Weighted minimum-cost routing ($O((V + E) \log V)$) using a min-heap priority queue across terrain weights (normal = 1, difficult = 2, hazard = 5).
3. **Depth-First Search (`DFS`)** — Recursive exploration with backtracking ($O(V + E)$).
4. **A\* Search (`A*`)** — Informed minimum-cost routing ($f = g + h$) using terrain cost $g$ and admissible Manhattan heuristic $h$.
5. **Greedy Best-First Search (`Greedy Best-First`)** — Heuristic-only search (`priority = h`) expanding cells closest to the destination.
6. **Bellman-Ford (`Bellman-Ford`)** — Relaxes all directed edges up to $V - 1$ passes ($O(V \cdot E)$), stopping early when no distance improves.
7. **Iterative Deepening DFS (`IDDFS`)** — Increases the depth limit each round, revisiting a cell within a round only if reached at a strictly smaller depth, stopping when no deeper frontier is possible; matches BFS minimum move count.
8. **Bidirectional BFS (`Bidirectional BFS`)** — Expands level by level from both Source and Destination, finishing the current level before choosing the optimal meeting cell; matches BFS minimum move count.

### Supporting Data Structures (`core_lib`):
* **2D Grid & Graph (`Maze`, `Graph`)**: Converts grid terrain into a 4-directional adjacency list with safe rebuilds.
* **Route History (`RouteHistory`)**: Singly linked list with deep-copy and cleanup semantics (Rule of Three).
* **Route Sorting (`RouteSorter`)**: Custom **Merge Sort** ($O(N \log N)$ by total cost) and **Quick Sort** (average $O(N \log N)$ by move count).
* **CLI Auxiliary Indices (`RouteHash`, `RouteBST`)**: 10-slot linear-probing hash table and route-ID Binary Search Tree preserved for the terminal CLI and unit test suite.

---

## 🏗️ Architecture

```
+---------------------------------------------------------------------------+
|                         Qt Widgets Desktop GUI                            |
|  MainWindow | MazeWidget | ControlPanel | ResultsPanel | 5 Workspace Tabs |
+-------------------------------------+-------------------------------------+
                                      |
                           (Structured API Calls)
                                      v
+---------------------------------------------------------------------------+
|                              C++17 core_lib                               |
|  Maze            - 2D grid, terrain costs, boundary checks, cell markers   |
|  Graph           - Adjacency list + 8 algorithms returning events/results  |
|  RouteHistory    - Singly linked list with node cleanup and snapshots     |
|  RouteSorter     - Custom Merge Sort (by cost) & Quick Sort (by moves)    |
|  RouteHash / BST - Linear-probing hash table & BST (CLI + unit tests)     |
+---------------------------------------------------------------------------+
```

### Decoupling Rules Enforced:
1. **Zero GUI Dependencies in Core**: `core_lib` compiles independently of Qt.
2. **Typed Structured Results**: All 8 algorithms return `AlgorithmResult` structs with `path`, `visitedOrder`, `moves`, `totalCost`, `exploredCount`, and step-by-step `AlgorithmEvent` sequences.
3. **Uniform Edge-Case Handling**: Walls, unreachable destinations, `source == destination` (0 moves, cost 0), and walkable checkpoints (`CellType::Checkpoint`) are handled consistently across every algorithm.
4. **Safe Memory Management**: Dynamic node-owning classes (`RouteHistory`, `RouteBST`) implement clean destructors and deep-copy semantics.

---

## 🗺️ Maze Model & Cell Encoding

| Cell Value | Type | Movement Cost | Visual Treatment | Meaning |
|:---:|:---|:---:|:---|:---|
| `0` | Normal Path | 1 | Slate tile with vertex ID | Walkable normal terrain |
| `1` | Wall | Impassable | Hatched slate block `#` | Impassable obstacle |
| `2` | Source (`S`) | 1 | Emerald green circular badge | Starting position |
| `3` | Destination (`D`) | 1 | Crimson red circular badge | Goal / Target location |
| `4` | Checkpoint (`C`) | 1 | Cyan circular pill | Waypoint / Rescue point |
| `6` | Difficult Terrain | 2 | Amber tile (`2 / Cost 2`) | Rough terrain (2x move penalty) |
| `7` | Hazardous Terrain | 5 | Crimson tile (`5 / Cost 5`) | High-risk hazard (5x move penalty) |

---

## ⚙️ Desktop GUI Features

### Two-Zone Pathfinding Studio Layout (`MainWindow`)
* **Left Control Rail (`ControlPanel` + Side Maze Preview)**:
  * **Algorithm Selector**: Direct 4×2 selectable button grid for all 8 algorithms (no dropdown).
  * **Maze Presets**: *Sample 7×7 Maze*, *Cost Challenge 7×7*, *Open 8×8 Grid*, *Unsolvable Maze*, *Algorithm Showcase 9×9*, plus dedicated showcase maps for **A\***, **Dijkstra**, **Bellman-Ford**, **Greedy Best-First**, **Bidirectional BFS**, **DFS**, **BFS**, and **IDDFS**.
  * **Playback Controls**: `Run Instant`, `Animate` (non-blocking `QTimer`), `Step`, `Pause`, `Stop`, `Reset Board`, and speed slider (`10–300 ms/step`).
  * **Route Storage**: `Save Route to History`.
  * **Adaptive Compact Mode**: When switching away from the `Maze` tab, Algorithm and Playback shrink into compact single-row controls and a live synchronized **Maze Preview** appears below them on the left rail.

### 5 Workspace Tabs
1. **`Maze` (`MazeWidget` + `ResultsPanel`)**:
   * Full-height interactive 2D grid canvas with `R*`/`C*` coordinate rulers, cool-blue explored cells, electric-cyan active frontier, and an amber-gold glowing final route polyline.
   * Click any cell to jump to it in the Graph inspector.
   * Right telemetry panel with status pill, 2×2 color-accented KPI cards (`MOVES`, `TOTAL COST`, `VISITED`, `ROUTE ID`), algorithm explanation, map legend, and a live **Algorithm Ranking (Best → Worst)** breakdown for the active map.
2. **`Compare (8)` (`ComparisonPanel`)**:
   * Benchmarks all 8 algorithms on the current maze, highlighting minimum moves (cyan) and minimum cost (emerald).
   * Single-click any row to preview its exploration and route on the side Maze Preview; double-click (or click **View Selected Route on Maze**) to open it in the full `Maze` tab.
3. **`Graph` (`GraphPanel`)**:
   * Interactive Vertex Inspector (coordinates, terrain, entry cost, outgoing neighbors) and full Adjacency List table.
4. **`History` (`HistoryPanel`)**:
   * Displays saved routes as a singly linked list pointer chain (`HEAD -> ... -> NULL`) and table, with built-in **Sort by Cost** (Merge Sort), **Sort by Moves** (Quick Sort), **Insertion Order**, and route overlay replay onto the maze.
5. **`Complexity` (`StatisticsPanel`)**:
   * Live maze terrain/graph metrics ($V$, directed/undirected edges $E$) and theoretical time/space complexity table for all 8 path-finding algorithms, sorting algorithms, and graph representation.

---

## 📊 Complexity Analysis

| Algorithm / Operation | Time (Best / Avg) | Time (Worst Case) | Space Complexity |
|---|:---:|:---:|:---:|
| **BFS Traversal** | $O(V + E)$ | $O(V + E)$ | $O(V)$ |
| **Dijkstra's Algorithm** | $O((V + E) \log V)$ | $O((V + E) \log V)$ | $O(V)$ |
| **DFS Traversal** | $O(V + E)$ | $O(V + E)$ | $O(V)$ |
| **A\* Search ($f = g + h$)** | $O((V + E) \log V)$ | $O((V + E) \log V)$ | $O(V)$ |
| **Greedy Best-First ($h$ only)** | $O((V + E) \log V)$ | $O((V + E) \log V)$ | $O(V)$ |
| **Bellman-Ford** | $O(V + E)$ early | $O(V \cdot E)$ | $O(V)$ |
| **Iterative Deepening DFS (IDDFS)** | $O(b^d)$ | $O(V \cdot (V + E))$ | $O(V)$ |
| **Bidirectional BFS** | $O(b^{d/2})$ | $O(V + E)$ | $O(V)$ |
| **Merge Sort (by Cost)** | $O(N \log N)$ | $O(N \log N)$ | $O(N)$ |
| **Quick Sort (by Moves)** | $O(N \log N)$ | $O(N^2)$ | $O(\log N)$ |

---

## 🛠️ Build and Setup Instructions

### Prerequisites
* **C++ Compiler**: GCC (MinGW-w64 32-bit `8.1.0` or newer), Clang, or MSVC supporting **C++17**.
* **CMake**: Version 3.16 or higher.
* **Ninja** or **Make**: Build generator.
* **Qt5 (5.15.2)** or **Qt6**: `Widgets` component (`Qt5::Widgets` or `Qt6::Widgets`).

### Configure & Build with CMake + Ninja
```powershell
cmake -B build -G "Ninja" -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="<path-to-qt>"
cmake --build build
```
*(For example, `-DCMAKE_PREFIX_PATH="C:/Users/shravan/Qt32/5.15.2/mingw81_32"` for 32-bit MinGW Qt 5.15.2.)*

This compiles:
1. `core_lib` — Pure C++17 core library (Qt-free).
2. `core_tests.exe` — Automated unit test suite.
3. `maze_gui.exe` — Qt Widgets desktop GUI application.
4. `maze_cli.exe` — Terminal CLI menu application (options `1`–`19`).

---

## 🧪 Running the Tests

```powershell
ctest --test-dir build --output-on-failure
```

Or run the test binary directly:
```powershell
.\build\core_tests.exe
```

### Test Coverage (176 / 176 Assertions Passed):
* BFS (12 moves, cost 20) and Dijkstra (16 moves, cost 18) on the sample 7×7 maze.
* A\* and Bellman-Ford costs matching Dijkstra cost across sample, cost-challenge, and checkpoint mazes.
* IDDFS and Bidirectional BFS move counts matching BFS move count across sample, 8×8, adjacent, and checkpoint mazes.
* Greedy Best-First returning valid contiguous paths whenever reachable.
* Uniform handling of walls, unreachable destinations, `source == destination`, checkpoints, state cleanup, and dynamic grid rebuilds.
* Singly linked list `RouteHistory` (including deep copy), `RouteHash` linear probing & capacity exhaustion, `RouteBST` in-order traversal & search path, and `RouteSorter` Merge/Quick Sort.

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
├── CMakeLists.txt                                      # Main CMake build configuration
├── README.md                                           # Project documentation
├── .gitignore                                          # Build and temporary files exclusion
├── Maze_Path_Finder_V2_Repository_Specific_Decision.md # Initial V2 audit & design notes
│
├── src/
│   ├── MazeTypes.h                                     # CellType, AlgorithmType (8), Events, Results
│   ├── Maze.h / Maze.cpp                               # 2D grid model, cell costs, boundaries
│   ├── Graph.h / Graph.cpp                             # Adjacency list & 8 path-finding algorithms
│   ├── RouteHistory.h / RouteHistory.cpp               # Singly linked list with deep copy & cleanup
│   ├── RouteHash.h / RouteHash.cpp                     # 10-slot hash table (CLI & tests)
│   ├── RouteBST.h / RouteBST.cpp                       # Binary Search Tree keyed by Route ID (CLI & tests)
│   ├── RouteSorter.h / RouteSorter.cpp                 # Merge Sort (cost) & Quick Sort (moves)
│   ├── main.cpp                                        # Terminal CLI entry point (options 1-19)
│   │
│   └── gui/
│       ├── main.cpp                                    # Qt Widgets entry point (Fusion dark palette)
│       ├── MainWindow.h / MainWindow.cpp               # Two-zone studio window & 5-tab workspace
│       ├── MazeWidget.h / MazeWidget.cpp               # Custom painted grid (full + compact preview)
│       ├── ControlPanel.h / ControlPanel.cpp           # 4x2 algorithm chips, playback & compact mode
│       ├── ResultsPanel.h / ResultsPanel.cpp           # Telemetry KPI cards & map legend
│       ├── resources.qrc                               # Qt resource bundle
│       ├── styles/theme.qss                            # Dark slate stylesheet
│       │
│       └── panels/
│           ├── ComparisonPanel.h / .cpp                # 8-algorithm comparison & route preview
│           ├── GraphPanel.h / .cpp                     # Vertex neighbor inspector & adjacency list
│           ├── HistoryPanel.h / .cpp                   # Linked list history, sorting & route replay
│           └── StatisticsPanel.h / .cpp                # Maze, graph & complexity metrics
│
└── tests/
    └── test_core.cpp                                   # Automated test suite (176 assertions)
```
