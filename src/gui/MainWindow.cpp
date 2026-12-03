#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QMessageBox>
#include <QStatusBar>
#include <QLabel>
#include <QPushButton>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      maze(7, 7),
      graph(49),
      nextRouteId(1),
      currentEventIndex(0),
      isAnimating(false),
      isPaused(false),
      currentResultSaved(false),
      lastSavedRouteId(-1)
{
    maze.createSampleMaze();
    graph.buildGraph(maze);

    animTimer = new QTimer(this);
    connect(animTimer, &QTimer::timeout, this, &MainWindow::onAnimationTimerTick);

    setupUi();

    loadPreset(0);
}

MainWindow::~MainWindow()
{
    if (animTimer->isActive())
        animTimer->stop();
}

void MainWindow::setupUi()
{
    setWindowTitle("Maze Path Finder & Rescue Planning System V2 — DSA Visualizer");
    resize(1280, 880);
    setMinimumSize(1024, 700);

    QWidget *centralWidget = new QWidget(this);
    centralWidget->setObjectName("centralWidget");
    QVBoxLayout *rootLayout = new QVBoxLayout(centralWidget);
    rootLayout->setContentsMargins(14, 12, 14, 10);
    rootLayout->setSpacing(10);

    // --- Header Banner ---
    QWidget *headerBanner = new QWidget(centralWidget);
    headerBanner->setObjectName("headerBanner");
    QHBoxLayout *headerLayout = new QHBoxLayout(headerBanner);
    headerLayout->setContentsMargins(14, 10, 14, 10);

    QLabel *titleLabel = new QLabel("Maze Path Finder & Rescue Planning System", headerBanner);
    titleLabel->setObjectName("appTitle");

    QLabel *subLabel = new QLabel("Data Structures & Algorithms Visualizer | C++17 Core & Qt Widgets", headerBanner);
    subLabel->setObjectName("appSubtitle");

    headerLayout->addWidget(titleLabel);
    headerLayout->addWidget(subLabel);
    headerLayout->addStretch();

    QPushButton *btnHelp = new QPushButton("About", headerBanner);
    btnHelp->setProperty("variant", "subtle");
    connect(btnHelp, &QPushButton::clicked, this, &MainWindow::onHelpClicked);
    headerLayout->addWidget(btnHelp);

    rootLayout->addWidget(headerBanner);

    // --- Main Vertical Splitter ---
    QSplitter *vertSplitter = new QSplitter(Qt::Vertical, this);
    vertSplitter->setHandleWidth(5);

    // Upper Half: Left: Controls, Center: Maze Canvas, Right: Results & Legend
    QWidget *upperWidget = new QWidget(vertSplitter);
    QHBoxLayout *upperLayout = new QHBoxLayout(upperWidget);
    upperLayout->setContentsMargins(0, 0, 0, 0);
    upperLayout->setSpacing(12);

    controlPanel = new ControlPanel(upperWidget);
    controlPanel->setFixedWidth(298);
    upperLayout->addWidget(controlPanel);

    mazeWidget = new MazeWidget(upperWidget);
    upperLayout->addWidget(mazeWidget, 1);

    resultsPanel = new ResultsPanel(upperWidget);
    resultsPanel->setFixedWidth(298);
    upperLayout->addWidget(resultsPanel);

    vertSplitter->addWidget(upperWidget);

    // Lower Half: Multi-tab Data Structure Inspector
    tabWidget = new QTabWidget(vertSplitter);

    comparisonPanel = new ComparisonPanel(tabWidget);
    tabWidget->addTab(comparisonPanel, "Comparison");

    graphPanel = new GraphPanel(tabWidget);
    tabWidget->addTab(graphPanel, "Graph Adjacency");

    historyPanel = new HistoryPanel(tabWidget);
    tabWidget->addTab(historyPanel, "Route History");

    hashTablePanel = new HashTablePanel(tabWidget);
    tabWidget->addTab(hashTablePanel, "Hash Table");

    bstPanel = new BSTPanel(tabWidget);
    tabWidget->addTab(bstPanel, "Binary Search Tree");

    sortingPanel = new SortingPanel(tabWidget);
    tabWidget->addTab(sortingPanel, "Route Sorter");

    statisticsPanel = new StatisticsPanel(tabWidget);
    tabWidget->addTab(statisticsPanel, "Statistics & Complexity");

    vertSplitter->addWidget(tabWidget);
    vertSplitter->setStretchFactor(0, 5);
    vertSplitter->setStretchFactor(1, 2);
    vertSplitter->setSizes({550, 260});

    rootLayout->addWidget(vertSplitter);
    setCentralWidget(centralWidget);

    // Status bar
    statusBar()->showMessage("Ready. Select an algorithm and click Run or Animate.");

    // Signal connections
    connect(controlPanel, &ControlPanel::runRequested, this, &MainWindow::onRunRequested);
    connect(controlPanel, &ControlPanel::animateRequested, this, &MainWindow::onAnimateRequested);
    connect(controlPanel, &ControlPanel::stepRequested, this, &MainWindow::onStepRequested);
    connect(controlPanel, &ControlPanel::pauseRequested, this, &MainWindow::onPauseRequested);
    connect(controlPanel, &ControlPanel::stopRequested, this, &MainWindow::onStopRequested);
    connect(controlPanel, &ControlPanel::resetRequested, this, &MainWindow::onResetRequested);
    connect(controlPanel, &ControlPanel::speedChanged, this, &MainWindow::onSpeedChanged);
    connect(controlPanel, &ControlPanel::algorithmChanged, this, &MainWindow::onAlgorithmChanged);
    connect(controlPanel, &ControlPanel::mazePresetChanged, this, &MainWindow::onMazePresetChanged);
    connect(controlPanel, &ControlPanel::saveRouteRequested, this, &MainWindow::onSaveRouteRequested);

    connect(mazeWidget, &MazeWidget::cellClicked, this, &MainWindow::onCellClicked);
    connect(comparisonPanel, &ComparisonPanel::showRouteRequested, this, &MainWindow::onShowRouteFromComparison);
    connect(historyPanel, &HistoryPanel::replayRouteRequested, this, &MainWindow::onReplayRouteFromHistory);
}

void MainWindow::loadPreset(int presetIndex)
{
    onStopRequested();
    activeResult.clear();
    currentResultSaved = false;
    lastSavedRouteId = -1;

    // Clear stored route history and auxiliary indices on preset switch
    // to prevent cross-preset coordinate/vertex mismatches during replay.
    routeHistory.clear();
    routeHash.clear();
    routeBST.clear();
    routeRecords.clear();
    nextRouteId = 1;

    if (presetIndex == 0)
    {
        maze = Maze(7, 7);
        maze.createSampleMaze();
    }
    else if (presetIndex == 1)
    {
        maze = Maze(7, 7);
        std::vector<std::vector<int>> grid = {
            {2, 7, 7, 1, 0, 0, 0},
            {0, 1, 7, 1, 0, 1, 0},
            {0, 0, 0, 0, 6, 1, 0},
            {1, 1, 1, 0, 6, 1, 0},
            {0, 0, 0, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 0},
            {0, 0, 0, 0, 0, 0, 3}
        };
        maze.setGrid(grid, {0, 0}, {6, 6});
    }
    else if (presetIndex == 2)
    {
        maze = Maze(8, 8);
        std::vector<std::vector<int>> grid(8, std::vector<int>(8, 0));
        grid[0][0] = 2;
        grid[7][7] = 3;
        grid[2][2] = 1; grid[2][3] = 1; grid[2][4] = 1; grid[2][5] = 1;
        grid[5][2] = 1; grid[5][3] = 1; grid[5][4] = 1; grid[5][5] = 1;
        grid[3][2] = 6; grid[4][2] = 6;
        grid[3][5] = 7; grid[4][5] = 7;
        maze.setGrid(grid, {0, 0}, {7, 7});
    }
    else if (presetIndex == 3)
    {
        maze = Maze(6, 6);
        std::vector<std::vector<int>> grid(6, std::vector<int>(6, 0));
        grid[0][0] = 2;
        grid[5][5] = 3;
        grid[4][5] = 1;
        grid[5][4] = 1;
        grid[4][4] = 1;
        maze.setGrid(grid, {0, 0}, {5, 5});
    }

    graph.buildGraph(maze);
    mazeWidget->setMaze(maze);
    resultsPanel->reset();
    resultsPanel->setSelectedAlgorithm(controlPanel->getSelectedAlgorithm());

    syncAllPanels();
    statusBar()->showMessage(QString("Loaded maze preset %1. Graph rebuilt (%2 vertices).")
                                 .arg(presetIndex + 1).arg(graph.getVertices()));
}

void MainWindow::syncAllPanels()
{
    comparisonPanel->updateComparison(maze, graph);
    graphPanel->setGraphData(maze, graph);
    historyPanel->updateHistory(routeHistory);
    hashTablePanel->updateHashTable(routeHash);
    bstPanel->updateBST(routeBST);
    sortingPanel->setRoutes(routeRecords);
    statisticsPanel->updateStatistics(maze, graph, routeHistory.getCount());
}

void MainWindow::onAlgorithmChanged(AlgorithmType algo)
{
    bool wasAnimating = isAnimating;
    onStopRequested();
    if (wasAnimating)
    {
        activeResult.clear();
        currentResultSaved = false;
        lastSavedRouteId = -1;
        resultsPanel->reset();
    }
    resultsPanel->setSelectedAlgorithm(algo);
    mazeWidget->clearAnimationState();
    statusBar()->showMessage(QString("Selected algorithm: %1 (Ready to run)").arg(getAlgorithmName(algo)));
}

void MainWindow::onMazePresetChanged(int presetIndex)
{
    loadPreset(presetIndex);
}

void MainWindow::onSpeedChanged(int intervalMs)
{
    if (animTimer->isActive())
    {
        animTimer->setInterval(intervalMs);
    }
}

void MainWindow::onRunRequested()
{
    onStopRequested();
    mazeWidget->clearAnimationState();
    currentResultSaved = false;
    lastSavedRouteId = -1;

    AlgorithmType algo = controlPanel->getSelectedAlgorithm();
    resultsPanel->setSelectedAlgorithm(algo);
    statusBar()->showMessage(QString("Executing %1...").arg(getAlgorithmName(algo)));

    if (algo == AlgorithmType::BFS)
    {
        activeResult = graph.runBFS(maze);
    }
    else if (algo == AlgorithmType::Dijkstra)
    {
        activeResult = graph.runDijkstra(maze);
    }
    else
    {
        activeResult = graph.runDFS(maze);
    }

    mazeWidget->setVisitedCells(activeResult.visitedOrder);

    if (algo == AlgorithmType::Dijkstra)
    {
        for (const auto &ev : activeResult.events)
        {
            if (ev.type == EventType::DistanceUpdated)
                mazeWidget->setCellDistance(ev.vertex, ev.distance);
        }
    }

    if (activeResult.found)
    {
        mazeWidget->setFinalPath(activeResult.path);
        bool hashOk = true;
        saveCurrentRoute(&hashOk);
        resultsPanel->displayResult(activeResult, lastSavedRouteId);
        if (hashOk)
        {
            statusBar()->showMessage(QString("%1 route found: %2 moves, cost %3.")
                                         .arg(getAlgorithmName(algo)).arg(activeResult.moves).arg(activeResult.totalCost));
        }
    }
    else
    {
        resultsPanel->displayResult(activeResult, -1);
        statusBar()->showMessage(QString("%1: No reachable path to destination.").arg(getAlgorithmName(algo)));
    }

    controlPanel->setPlaybackState(false, false);
}

void MainWindow::onAnimateRequested()
{
    if (isPaused)
    {
        isPaused = false;
        animTimer->start(controlPanel->getAnimationIntervalMs());
        controlPanel->setPlaybackState(true, false);
        statusBar()->showMessage("Animation resumed.");
        return;
    }

    mazeWidget->clearAnimationState();
    currentResultSaved = false;
    lastSavedRouteId = -1;
    AlgorithmType algo = controlPanel->getSelectedAlgorithm();

    if (algo == AlgorithmType::BFS)
    {
        activeResult = graph.runBFS(maze);
    }
    else if (algo == AlgorithmType::Dijkstra)
    {
        activeResult = graph.runDijkstra(maze);
    }
    else
    {
        activeResult = graph.runDFS(maze);
    }

    currentEventIndex = 0;
    isAnimating = true;
    isPaused = false;

    resultsPanel->setSelectedAlgorithm(algo);
    resultsPanel->setRunningStatus(algo);
    controlPanel->setPlaybackState(true, false);

    animTimer->start(controlPanel->getAnimationIntervalMs());
    statusBar()->showMessage(QString("Animating %1...").arg(getAlgorithmName(algo)));
}

void MainWindow::onStepRequested()
{
    if (!isAnimating)
    {
        mazeWidget->clearAnimationState();
        currentResultSaved = false;
        lastSavedRouteId = -1;
        AlgorithmType algo = controlPanel->getSelectedAlgorithm();
        if (algo == AlgorithmType::BFS) activeResult = graph.runBFS(maze);
        else if (algo == AlgorithmType::Dijkstra) activeResult = graph.runDijkstra(maze);
        else activeResult = graph.runDFS(maze);

        currentEventIndex = 0;
        isAnimating = true;
        isPaused = true;
        resultsPanel->setSelectedAlgorithm(algo);
        resultsPanel->setRunningStatus(algo);
        controlPanel->setPlaybackState(true, true);
    }

    if (currentEventIndex < activeResult.events.size())
    {
        processAlgorithmEvent(activeResult.events[currentEventIndex]);
        currentEventIndex++;
    }

    if (currentEventIndex >= activeResult.events.size())
    {
        finalizeCompletedRun();
    }
}

void MainWindow::onPauseRequested()
{
    if (isAnimating && !isPaused)
    {
        animTimer->stop();
        isPaused = true;
        controlPanel->setPlaybackState(true, true);
        statusBar()->showMessage("Animation paused.");
    }
}

void MainWindow::onStopRequested()
{
    if (animTimer->isActive())
        animTimer->stop();

    isAnimating = false;
    isPaused = false;
    currentEventIndex = 0;
    controlPanel->setPlaybackState(false, false);
}

void MainWindow::onResetRequested()
{
    onStopRequested();
    activeResult.clear();
    currentResultSaved = false;
    lastSavedRouteId = -1;
    mazeWidget->clearAnimationState();
    resultsPanel->reset();
    statusBar()->showMessage("Maze visual state reset.");
}

void MainWindow::onAnimationTimerTick()
{
    if (currentEventIndex < activeResult.events.size())
    {
        processAlgorithmEvent(activeResult.events[currentEventIndex]);
        currentEventIndex++;
        if (currentEventIndex >= activeResult.events.size())
        {
            finalizeCompletedRun();
        }
    }
    else
    {
        finalizeCompletedRun();
    }
}

void MainWindow::finalizeCompletedRun()
{
    onStopRequested();

    if (activeResult.found)
    {
        mazeWidget->setFinalPath(activeResult.path);
        bool hashOk = true;
        saveCurrentRoute(&hashOk);
        resultsPanel->displayResult(activeResult, lastSavedRouteId);
        if (hashOk)
        {
            statusBar()->showMessage(QString("%1 completed. Route found: %2 moves, cost %3.")
                                         .arg(getAlgorithmName(activeResult.algorithm))
                                         .arg(activeResult.moves)
                                         .arg(activeResult.totalCost));
        }
    }
    else
    {
        resultsPanel->displayResult(activeResult, -1);
        statusBar()->showMessage(QString("%1 completed. Destination unreachable.")
                                     .arg(getAlgorithmName(activeResult.algorithm)));
    }
}

void MainWindow::processAlgorithmEvent(const AlgorithmEvent &ev)
{
    switch (ev.type)
    {
        case EventType::AlgorithmStarted:
        case EventType::AlgorithmFinished:
            statusBar()->showMessage(QString::fromStdString(ev.message));
            break;

        case EventType::CellVisited:
            mazeWidget->addVisitedCell(ev.vertex);
            statusBar()->showMessage(QString::fromStdString(ev.message));
            break;

        case EventType::CellDiscovered:
            mazeWidget->setCurrentCell(ev.vertex);
            break;

        case EventType::DistanceUpdated:
            mazeWidget->setCellDistance(ev.vertex, ev.distance);
            statusBar()->showMessage(QString("Distance updated: vertex %1 = %2").arg(ev.vertex).arg(ev.distance));
            break;

        case EventType::CellBacktracked:
            mazeWidget->setCurrentCell(ev.vertex);
            break;

        case EventType::PathReconstructed:
            mazeWidget->setFinalPath(activeResult.path);
            break;

        case EventType::NoPathFound:
            statusBar()->showMessage("Destination is unreachable.");
            break;

        default:
            break;
    }
}

void MainWindow::onSaveRouteRequested()
{
    if (isAnimating)
    {
        statusBar()->showMessage("Finish or stop execution before saving the route.");
        return;
    }

    if (currentResultSaved)
    {
        statusBar()->showMessage(QString("Route #%1 is already saved to History, Hash Table, and BST.")
                                     .arg(lastSavedRouteId));
        return;
    }

    if (activeResult.found && !activeResult.path.empty())
    {
        bool hashOk = true;
        saveCurrentRoute(&hashOk);
        resultsPanel->displayResult(activeResult, lastSavedRouteId);
        if (hashOk)
        {
            statusBar()->showMessage(QString("Route #%1 saved to Linked List, Hash Table, and BST.")
                                         .arg(lastSavedRouteId));
        }
    }
    else
    {
        statusBar()->showMessage("No valid route available to save.");
    }
}

bool MainWindow::saveCurrentRoute(bool *hashInsertedOut)
{
    if (currentResultSaved || !activeResult.found || activeResult.path.empty())
        return false;

    int rId = nextRouteId++;
    std::string algoName = getAlgorithmName(activeResult.algorithm);

    routeHistory.addRoute(rId, activeResult.path, activeResult.moves, activeResult.totalCost, algoName);
    bool hashOk = routeHash.insert(rId, algoName, activeResult.totalCost);
    routeBST.insert(rId, activeResult.totalCost, algoName);

    RouteRecord rec;
    rec.routeId = rId;
    rec.algorithm = algoName;
    rec.moves = activeResult.moves;
    rec.cost = activeResult.totalCost;
    routeRecords.push_back(rec);

    currentResultSaved = true;
    lastSavedRouteId = rId;

    if (hashInsertedOut)
        *hashInsertedOut = hashOk;

    syncAllPanels();

    if (!hashOk)
    {
        statusBar()->showMessage(
            QString("Route #%1 saved to History & BST (Hash Table is full at %2/%2 slots).")
                .arg(rId)
                .arg(routeHash.getCapacity()));
    }

    return true;
}

void MainWindow::onCellClicked(int vertex, int /*row*/, int /*col*/)
{
    tabWidget->setCurrentWidget(graphPanel);
    graphPanel->selectVertex(vertex);
    statusBar()->showMessage(QString("Inspecting Vertex %1 in Graph Adjacency List.").arg(vertex));
}

void MainWindow::onShowRouteFromComparison(const AlgorithmResult &result)
{
    onStopRequested();
    mazeWidget->clearAnimationState();
    mazeWidget->setFinalPath(result.path);

    activeResult = result;
    currentResultSaved = false;
    lastSavedRouteId = -1;

    resultsPanel->displayResult(result, -1);
    statusBar()->showMessage(QString("Displaying %1 route from comparison (%2 moves, cost %3).")
                                 .arg(getAlgorithmName(result.algorithm))
                                 .arg(result.moves)
                                 .arg(result.totalCost));
}

void MainWindow::onReplayRouteFromHistory(const RouteSnapshot &snapshot)
{
    onStopRequested();
    mazeWidget->clearAnimationState();
    mazeWidget->setFinalPath(snapshot.path);

    activeResult.clear();
    if (snapshot.algorithm == "Dijkstra") activeResult.algorithm = AlgorithmType::Dijkstra;
    else if (snapshot.algorithm == "DFS") activeResult.algorithm = AlgorithmType::DFS;
    else activeResult.algorithm = AlgorithmType::BFS;

    activeResult.found = !snapshot.path.empty();
    activeResult.path = snapshot.path;
    activeResult.moves = snapshot.moves;
    activeResult.totalCost = snapshot.totalCost;
    activeResult.exploredCount = -1;
    activeResult.statusMessage = QString("Replaying stored Route #%1 (%2, %3 moves, cost %4) from Route History.")
                                     .arg(snapshot.routeId)
                                     .arg(QString::fromStdString(snapshot.algorithm))
                                     .arg(snapshot.moves)
                                     .arg(snapshot.totalCost)
                                     .toStdString();

    currentResultSaved = true;
    lastSavedRouteId = snapshot.routeId;

    resultsPanel->displayResult(activeResult, snapshot.routeId);
    statusBar()->showMessage(QString("Displaying Route #%1 (%2: %3 moves, cost %4) from history.")
                                 .arg(snapshot.routeId)
                                 .arg(QString::fromStdString(snapshot.algorithm))
                                 .arg(snapshot.moves)
                                 .arg(snapshot.totalCost));
}

void MainWindow::onHelpClicked()
{
    QMessageBox::about(this, "About Maze Path Finder V2",
        "<h3>Maze Path Finder & Rescue Planning System V2</h3>"
        "<p><b>Course:</b> Data Structures-I</p>"
        "<p><b>Technologies:</b> C++17, Qt6 Widgets, CMake</p>"
        "<p><b>Data Structures & Algorithms Demonstrated:</b></p>"
        "<ul>"
        "<li><b>Maze Graph:</b> 2D Grid mapped to 4-directional Adjacency List.</li>"
        "<li><b>BFS:</b> Unweighted shortest path (minimizes moves) using a queue.</li>"
        "<li><b>Dijkstra:</b> Weighted minimum-cost path using a priority queue (min-heap).</li>"
        "<li><b>DFS:</b> Depth-first exploration with recursive traversal and backtracking.</li>"
        "<li><b>Route History:</b> Stored using a custom singly linked list with deep copy.</li>"
        "<li><b>Hash Table:</b> 10-slot hash table with linear probing collision resolution.</li>"
        "<li><b>Binary Search Tree:</b> Keyed by route ID with in-order traversal and search path highlighting.</li>"
        "<li><b>Sorting:</b> Merge Sort (by cost) and Quick Sort (by moves).</li>"
        "</ul>"
    );
}
