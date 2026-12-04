#include "MainWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QSplitter>
#include <QMessageBox>
#include <QStatusBar>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QScrollArea>
#include <QResizeEvent>
#include <QIcon>
#include <QPixmap>
#include <QTabBar>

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
    setWindowTitle("Maze Path Finder — Pathfinding Studio");
    setWindowIcon(QIcon(QStringLiteral(":/images/logo.png")));
    resize(1400, 900);
    setMinimumSize(1120, 720);

    QWidget *centralWidget = new QWidget(this);
    centralWidget->setObjectName("centralWidget");
    centralWidget->setAttribute(Qt::WA_StyledBackground, true);
    QVBoxLayout *rootLayout = new QVBoxLayout(centralWidget);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(8);

    // --- Top Header Banner ---
    QFrame *headerBanner = new QFrame(centralWidget);
    headerBanner->setObjectName("headerBanner");
    QHBoxLayout *headerLayout = new QHBoxLayout(headerBanner);
    headerLayout->setContentsMargins(16, 8, 16, 8);
    headerLayout->setSpacing(12);

    QLabel *brandBadge = new QLabel(headerBanner);
    brandBadge->setObjectName("brandBadge");
    brandBadge->setFixedSize(36, 36);
    brandBadge->setAlignment(Qt::AlignCenter);
    QPixmap logoPix(QStringLiteral(":/images/logo.png"));
    if (!logoPix.isNull())
    {
        brandBadge->setPixmap(logoPix.scaled(36, 36, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    headerLayout->addWidget(brandBadge);

    QVBoxLayout *titleCol = new QVBoxLayout();
    titleCol->setContentsMargins(0, 0, 0, 0);
    titleCol->setSpacing(1);
    QLabel *titleLabel = new QLabel("Maze Path Finder", headerBanner);
    titleLabel->setObjectName("appTitle");
    QLabel *subLabel = new QLabel("Pathfinding & Data Structures Studio  |  C++17 & Qt5", headerBanner);
    subLabel->setObjectName("appSubtitle");
    titleCol->addWidget(titleLabel);
    titleCol->addWidget(subLabel);
    headerLayout->addLayout(titleCol);
    headerLayout->addStretch();

    QLabel *algoCountPill = new QLabel("8 Algorithms", headerBanner);
    algoCountPill->setProperty("role", "headerPill");
    headerLayout->addWidget(algoCountPill);

    gridInfoPill = new QLabel("7x7 · 49 vertices", headerBanner);
    gridInfoPill->setProperty("role", "headerPill");
    headerLayout->addWidget(gridInfoPill);

    QPushButton *btnHelp = new QPushButton("About", headerBanner);
    btnHelp->setProperty("variant", "subtle");
    connect(btnHelp, &QPushButton::clicked, this, &MainWindow::onHelpClicked);
    headerLayout->addWidget(btnHelp);

    rootLayout->addWidget(headerBanner);

    // --- Two-Zone Main Body: Left Control Rail + Spacious Workspace Tabs ---
    QWidget *bodyWidget = new QWidget(centralWidget);
    QHBoxLayout *bodyLayout = new QHBoxLayout(bodyWidget);
    bodyLayout->setContentsMargins(14, 2, 14, 10);
    bodyLayout->setSpacing(14);

    auto wrapSidebar = [](QWidget *parent, QWidget *content, int fixedWidth) {
        QScrollArea *scroll = new QScrollArea(parent);
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        scroll->setFixedWidth(fixedWidth);
        scroll->setWidget(content);
        return scroll;
    };

    controlPanel = new ControlPanel(bodyWidget);

    miniMazeCard = new QFrame(bodyWidget);
    miniMazeCard->setProperty("role", "card");
    QVBoxLayout *miniLayout = new QVBoxLayout(miniMazeCard);
    miniLayout->setContentsMargins(10, 8, 10, 8);
    miniLayout->setSpacing(6);

    QHBoxLayout *miniHdrRow = new QHBoxLayout();
    QLabel *miniTitle = new QLabel("MAZE PREVIEW", miniMazeCard);
    miniTitle->setProperty("role", "sectionHeader");
    QPushButton *btnExpandMaze = new QPushButton("Expand", miniMazeCard);
    btnExpandMaze->setProperty("variant", "subtle");
    connect(btnExpandMaze, &QPushButton::clicked, this, [this]() {
        tabWidget->setCurrentIndex(0);
    });
    miniHdrRow->addWidget(miniTitle);
    miniHdrRow->addStretch();
    miniHdrRow->addWidget(btnExpandMaze);
    miniLayout->addLayout(miniHdrRow);

    miniMazeWidget = new MazeWidget(miniMazeCard);
    miniMazeWidget->setCompactMode(true);
    miniMazeWidget->setFixedHeight(248);
    miniLayout->addWidget(miniMazeWidget);
    miniMazeCard->hide();

    QWidget *leftRailContainer = new QWidget(bodyWidget);
    QVBoxLayout *leftRailLayout = new QVBoxLayout(leftRailContainer);
    leftRailLayout->setContentsMargins(0, 0, 0, 0);
    leftRailLayout->setSpacing(10);
    leftRailLayout->addWidget(controlPanel);
    leftRailLayout->addWidget(miniMazeCard);
    leftRailLayout->addStretch();

    leftRailScroll = wrapSidebar(bodyWidget, leftRailContainer, 350);
    bodyLayout->addWidget(leftRailScroll);

    tabWidget = new QTabWidget(bodyWidget);
    QFont tabFont;
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
    tabFont.setFamilies({QStringLiteral("Chakra Petch"), QStringLiteral("Segoe UI"),
                         QStringLiteral("SF Pro Display"), QStringLiteral("sans-serif")});
#else
    tabFont.setFamily(QStringLiteral("Chakra Petch"));
#endif
    tabFont.setPointSize(10);
    tabFont.setWeight(QFont::DemiBold);
    tabWidget->tabBar()->setFont(tabFont);
    tabWidget->tabBar()->setExpanding(false);
    tabWidget->tabBar()->setUsesScrollButtons(false);
    tabWidget->tabBar()->setElideMode(Qt::ElideNone);

    // Tab 0: Hero Maze Visualizer (Large Maze Canvas + Telemetry/Legend Sidebar)
    QWidget *mazeTab = new QWidget(tabWidget);
    QHBoxLayout *mazeTabLayout = new QHBoxLayout(mazeTab);
    mazeTabLayout->setContentsMargins(14, 14, 14, 14);
    mazeTabLayout->setSpacing(14);

    mazeWidget = new MazeWidget(mazeTab);
    mazeTabLayout->addWidget(mazeWidget, 1);

    resultsPanel = new ResultsPanel(mazeTab);
    resultsScroll = wrapSidebar(mazeTab, resultsPanel, 360);
    mazeTabLayout->addWidget(resultsScroll);

    tabWidget->addTab(mazeTab, "Maze");

    // Tabs 1-4: Spacious Full-Height Inspector & Comparison Views
    comparisonPanel = new ComparisonPanel(tabWidget);
    tabWidget->addTab(comparisonPanel, "Compare (8)");

    graphPanel = new GraphPanel(tabWidget);
    tabWidget->addTab(graphPanel, "Graph");

    historyPanel = new HistoryPanel(tabWidget);
    tabWidget->addTab(historyPanel, "History");

    statisticsPanel = new StatisticsPanel(tabWidget);
    tabWidget->addTab(statisticsPanel, "Complexity");

    // Tab 5: Algorithm Guide ("Learn")
    algorithmGuidePanel = new AlgorithmGuidePanel(tabWidget);
    tabWidget->addTab(algorithmGuidePanel, "Learn");

    bodyLayout->addWidget(tabWidget, 1);
    rootLayout->addWidget(bodyWidget, 1);
    setCentralWidget(centralWidget);

    // Status bar
    statusBar()->showMessage("Ready. Select an algorithm and click Run or Animate.");

    // Signal connections
    connect(tabWidget, &QTabWidget::currentChanged, this, &MainWindow::onWorkspaceTabChanged);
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
    connect(miniMazeWidget, &MazeWidget::cellClicked, this, &MainWindow::onCellClicked);
    connect(comparisonPanel, &ComparisonPanel::showRouteRequested, this, &MainWindow::onShowRouteFromComparison);
    connect(comparisonPanel, &ComparisonPanel::previewRouteRequested, this, &MainWindow::onPreviewRouteFromComparison);
    connect(comparisonPanel, &ComparisonPanel::learnAlgorithmRequested, this,
            [this](AlgorithmType algo) {
                tabWidget->setCurrentWidget(algorithmGuidePanel);
                algorithmGuidePanel->showAlgorithm(algo);
            });
    connect(historyPanel, &HistoryPanel::replayRouteRequested, this, &MainWindow::onReplayRouteFromHistory);

    updateSidebarWidths();
}

void MainWindow::resizeEvent(QResizeEvent *event)
{
    QMainWindow::resizeEvent(event);
    updateSidebarWidths();
}

void MainWindow::updateSidebarWidths()
{
    if (!tabWidget || !leftRailScroll || !resultsScroll)
        return;

    if (tabWidget->currentIndex() != 0)
    {
        leftRailScroll->setFixedWidth(346);
        return;
    }

    const int estimatedMazeH = qMax(420, height() - 200);
    const int availSide = (width() - estimatedMazeH - 64) / 2;
    const int leftW = qBound(340, availSide, 430);
    const int rightW = qBound(350, availSide + 15, 450);

    leftRailScroll->setFixedWidth(leftW);
    resultsScroll->setFixedWidth(rightW);
}

void MainWindow::loadPreset(int presetIndex)
{
    onStopRequested();
    activeResult.clear();
    currentResultSaved = false;
    lastSavedRouteId = -1;

    // Clear stored route history on preset switch
    // to prevent cross-preset coordinate/vertex mismatches during replay.
    routeHistory.clear();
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
    else if (presetIndex == 4)
    {
        // 9x9 showcase map engineered to separate all 8 algorithms clearly:
        // - Center 5-hazard bridge (6 moves, cost 26): lures Greedy (7 explored)
        //   and reveals BFS (41 explored) vs Bidirectional BFS (20 explored) vs IDDFS.
        // - Upper/lower detours (10 moves, cost 10): A* explores 14 cells vs
        //   Dijkstra's 57 cells & Bellman-Ford's edge passes; DFS winds 36 moves.
        maze = Maze(9, 9);
        std::vector<std::vector<int>> grid = {
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 1, 0, 1, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 1, 1, 1, 1, 1, 0, 0},
            {0, 2, 7, 7, 7, 7, 7, 3, 0},
            {0, 0, 1, 1, 1, 1, 1, 0, 0},
            {0, 0, 0, 6, 6, 6, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 0, 0, 0, 0, 0, 0}
        };
        maze.setGrid(grid, {4, 1}, {4, 7});
    }
    else if (presetIndex == 5)
    {
        // Best for A*: lowest weighted cost (8) in 7 moves with minimal cells explored (8)
        maze = Maze(7, 8);
        std::vector<std::vector<int>> grid = {
            {0, 6, 6, 0, 1, 0, 0, 1},
            {1, 0, 0, 0, 1, 0, 0, 7},
            {1, 1, 7, 0, 7, 1, 0, 0},
            {0, 2, 0, 6, 0, 6, 7, 0},
            {7, 1, 1, 1, 0, 0, 0, 7},
            {6, 1, 6, 6, 0, 1, 3, 1},
            {6, 0, 6, 0, 1, 1, 0, 0}
        };
        maze.setGrid(grid, {3, 1}, {5, 6});
    }
    else if (presetIndex == 6)
    {
        // Best for Dijkstra: optimal cost (14) in 9 moves (fewer moves than A*'s 11 moves & Bellman-Ford's 42 explored)
        maze = Maze(7, 8);
        std::vector<std::vector<int>> grid = {
            {0, 1, 0, 7, 7, 7, 1, 1},
            {0, 2, 7, 7, 1, 0, 3, 7},
            {6, 0, 0, 1, 0, 0, 0, 1},
            {6, 0, 6, 0, 7, 1, 0, 1},
            {1, 6, 6, 0, 0, 6, 6, 6},
            {1, 1, 6, 0, 0, 0, 7, 0},
            {7, 1, 0, 0, 0, 0, 1, 0}
        };
        maze.setGrid(grid, {1, 1}, {1, 6});
    }
    else if (presetIndex == 7)
    {
        // Best for Bellman-Ford: row-order relaxation settles 9-move optimal path (cost 14) ahead of Dijkstra/A*'s 11 moves
        maze = Maze(7, 8);
        std::vector<std::vector<int>> grid = {
            {1, 1, 1, 0, 7, 0, 1, 1},
            {1, 1, 0, 1, 6, 6, 0, 1},
            {0, 0, 6, 0, 7, 7, 3, 6},
            {0, 7, 7, 6, 6, 0, 0, 0},
            {0, 2, 1, 1, 7, 0, 0, 0},
            {0, 0, 7, 0, 0, 6, 0, 1},
            {0, 1, 0, 0, 0, 1, 6, 0}
        };
        maze.setGrid(grid, {4, 1}, {2, 6});
    }
    else if (presetIndex == 8)
    {
        // Best for Greedy Best-First: achieves optimal cost (10) & moves (9) with only 12 explored cells
        maze = Maze(7, 8);
        std::vector<std::vector<int>> grid = {
            {0, 0, 0, 0, 1, 7, 1, 0},
            {1, 2, 0, 0, 6, 1, 3, 1},
            {7, 0, 1, 6, 0, 1, 0, 6},
            {6, 0, 7, 1, 0, 0, 0, 7},
            {1, 7, 7, 0, 0, 0, 0, 1},
            {7, 0, 0, 0, 0, 7, 6, 6},
            {6, 1, 1, 0, 0, 1, 7, 6}
        };
        maze.setGrid(grid, {1, 1}, {1, 6});
    }
    else if (presetIndex == 9)
    {
        // Best for Bidirectional BFS: dual frontiers meet cleanly with optimal cost (17), 10 moves, fewest explored (23)
        maze = Maze(7, 8);
        std::vector<std::vector<int>> grid = {
            {0, 0, 6, 7, 0, 0, 0, 1},
            {1, 2, 0, 1, 1, 6, 0, 0},
            {0, 0, 0, 0, 1, 0, 6, 6},
            {6, 0, 7, 1, 0, 0, 1, 0},
            {6, 6, 1, 1, 1, 6, 3, 1},
            {0, 0, 0, 0, 1, 1, 6, 0},
            {0, 1, 1, 0, 1, 6, 6, 1}
        };
        maze.setGrid(grid, {1, 1}, {4, 6});
    }
    else if (presetIndex == 10)
    {
        // Best for DFS: Up-first corridor hits D in 9 moves (cost 9, 10 explored) while Greedy/A* probe Down dead-end
        maze = Maze(7, 7);
        std::vector<std::vector<int>> grid = {
            {0, 0, 0, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 0},
            {0, 1, 0, 0, 0, 1, 0},
            {0, 1, 2, 1, 0, 1, 0},
            {0, 1, 0, 1, 0, 1, 0},
            {0, 1, 1, 1, 0, 1, 0},
            {0, 0, 3, 0, 0, 0, 0}
        };
        maze.setGrid(grid, {3, 2}, {6, 2});
    }
    else if (presetIndex == 11)
    {
        // BFS Level-Order Showcase: BFS avoids Greedy's hazard trap & DFS's 32-move detour in a single O(V+E) pass
        maze = Maze(7, 8);
        std::vector<std::vector<int>> grid = {
            {0, 0, 0, 0, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 1, 0},
            {0, 1, 0, 0, 0, 1, 0, 0},
            {0, 0, 2, 7, 7, 1, 3, 0},
            {0, 1, 0, 0, 0, 1, 0, 0},
            {0, 1, 0, 0, 0, 0, 0, 0},
            {0, 0, 0, 1, 1, 0, 0, 0}
        };
        maze.setGrid(grid, {3, 2}, {3, 6});
    }
    else if (presetIndex == 12)
    {
        // IDDFS Depth-Trap Showcase: escapes 30-move DFS spiral trap in 6 moves (cost 6) using O(d) depth-bounded stack
        maze = Maze(7, 8);
        std::vector<std::vector<int>> grid = {
            {0, 0, 0, 0, 0, 0, 0, 0},
            {0, 1, 1, 1, 1, 1, 1, 0},
            {0, 1, 0, 0, 0, 0, 1, 0},
            {0, 1, 0, 0, 1, 0, 1, 0},
            {0, 0, 0, 1, 2, 0, 0, 0},
            {1, 1, 1, 1, 1, 1, 0, 0},
            {0, 0, 0, 0, 3, 0, 0, 0}
        };
        maze.setGrid(grid, {4, 4}, {6, 4});
    }

    graph.buildGraph(maze);
    syncMazeWidgetsMaze(maze);
    resultsPanel->reset();
    resultsPanel->setSelectedAlgorithm(controlPanel->getSelectedAlgorithm());

    syncAllPanels();
    if (gridInfoPill)
    {
        gridInfoPill->setText(QString("%1x%2 · %3 vertices")
                                  .arg(maze.getRows()).arg(maze.getCols()).arg(graph.getVertices()));
    }
    statusBar()->showMessage(QString("Loaded maze preset %1. Graph rebuilt (%2 vertices).")
                                 .arg(presetIndex + 1).arg(graph.getVertices()));
}

void MainWindow::syncAllPanels()
{
    comparisonPanel->updateComparison(maze, graph);
    resultsPanel->updateRankings(comparisonPanel->getResults());
    graphPanel->setGraphData(maze, graph);
    historyPanel->updateHistory(routeHistory);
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
    clearMazeWidgetsAnimation();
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

AlgorithmResult MainWindow::executeAlgorithm(AlgorithmType algo)
{
    switch (algo)
    {
        case AlgorithmType::BFS:      return graph.runBFS(maze);
        case AlgorithmType::Dijkstra: return graph.runDijkstra(maze);
        case AlgorithmType::DFS:      return graph.runDFS(maze);
        case AlgorithmType::AStar:           return graph.runAStar(maze);
        case AlgorithmType::GreedyBestFirst: return graph.runGreedyBestFirst(maze);
        case AlgorithmType::BellmanFord:     return graph.runBellmanFord(maze);
        case AlgorithmType::IDDFS:            return graph.runIDDFS(maze);
        case AlgorithmType::BidirectionalBFS: return graph.runBidirectionalBFS(maze);
        default:                              return graph.runBFS(maze);
    }
}

AlgorithmType MainWindow::algorithmFromName(const std::string &name) const
{
    if (name == "Dijkstra") return AlgorithmType::Dijkstra;
    if (name == "DFS")      return AlgorithmType::DFS;
    if (name == "A*")                return AlgorithmType::AStar;
    if (name == "Greedy Best-First") return AlgorithmType::GreedyBestFirst;
    if (name == "Bellman-Ford")      return AlgorithmType::BellmanFord;
    if (name == "IDDFS")             return AlgorithmType::IDDFS;
    if (name == "Bidirectional BFS") return AlgorithmType::BidirectionalBFS;
    return AlgorithmType::BFS;
}

void MainWindow::syncMazeWidgetsMaze(const Maze &m)
{
    mazeWidget->setMaze(m);
    miniMazeWidget->setMaze(m);
}

void MainWindow::clearMazeWidgetsAnimation()
{
    mazeWidget->clearAnimationState();
    miniMazeWidget->clearAnimationState();
}

void MainWindow::setMazeWidgetsVisited(const std::vector<int> &visitedOrder)
{
    mazeWidget->setVisitedCells(visitedOrder);
    miniMazeWidget->setVisitedCells(visitedOrder);
}

void MainWindow::addMazeWidgetsVisited(int vertex)
{
    mazeWidget->addVisitedCell(vertex);
    miniMazeWidget->addVisitedCell(vertex);
}

void MainWindow::setMazeWidgetsCurrent(int vertex)
{
    mazeWidget->setCurrentCell(vertex);
    miniMazeWidget->setCurrentCell(vertex);
}

void MainWindow::setMazeWidgetsFinalPath(const std::vector<int> &path)
{
    mazeWidget->setFinalPath(path);
    miniMazeWidget->setFinalPath(path);
}

void MainWindow::setMazeWidgetsDistance(int vertex, int dist)
{
    mazeWidget->setCellDistance(vertex, dist);
    miniMazeWidget->setCellDistance(vertex, dist);
}

void MainWindow::onWorkspaceTabChanged(int index)
{
    bool showMini = (index != 0);
    miniMazeCard->setVisible(showMini);
    controlPanel->setCompactMode(showMini);

    if (tabWidget->widget(index) == algorithmGuidePanel)
    {
        algorithmGuidePanel->showAlgorithm(controlPanel->getSelectedAlgorithm());
    }

    updateSidebarWidths();
}

void MainWindow::onRunRequested()
{
    onStopRequested();
    tabWidget->setCurrentIndex(0);
    clearMazeWidgetsAnimation();
    currentResultSaved = false;
    lastSavedRouteId = -1;

    AlgorithmType algo = controlPanel->getSelectedAlgorithm();
    resultsPanel->setSelectedAlgorithm(algo);
    statusBar()->showMessage(QString("Executing %1...").arg(getAlgorithmName(algo)));

    activeResult = executeAlgorithm(algo);

    setMazeWidgetsVisited(activeResult.visitedOrder);

    for (const auto &ev : activeResult.events)
    {
        if (ev.type == EventType::DistanceUpdated)
            setMazeWidgetsDistance(ev.vertex, ev.distance);
    }

    if (activeResult.found)
    {
        setMazeWidgetsFinalPath(activeResult.path);
        saveCurrentRoute();
        resultsPanel->displayResult(activeResult, lastSavedRouteId);
        statusBar()->showMessage(QString("%1 route found: %2 moves, cost %3.")
                                     .arg(getAlgorithmName(algo)).arg(activeResult.moves).arg(activeResult.totalCost));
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
    tabWidget->setCurrentIndex(0);
    if (isPaused)
    {
        isPaused = false;
        animTimer->start(controlPanel->getAnimationIntervalMs());
        controlPanel->setPlaybackState(true, false);
        statusBar()->showMessage("Animation resumed.");
        return;
    }

    clearMazeWidgetsAnimation();
    currentResultSaved = false;
    lastSavedRouteId = -1;
    AlgorithmType algo = controlPanel->getSelectedAlgorithm();

    activeResult = executeAlgorithm(algo);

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
    tabWidget->setCurrentIndex(0);
    if (!isAnimating)
    {
        clearMazeWidgetsAnimation();
        currentResultSaved = false;
        lastSavedRouteId = -1;
        AlgorithmType algo = controlPanel->getSelectedAlgorithm();
        activeResult = executeAlgorithm(algo);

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
    clearMazeWidgetsAnimation();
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
        setMazeWidgetsFinalPath(activeResult.path);
        saveCurrentRoute();
        resultsPanel->displayResult(activeResult, lastSavedRouteId);
        statusBar()->showMessage(QString("%1 completed. Route found: %2 moves, cost %3.")
                                     .arg(getAlgorithmName(activeResult.algorithm))
                                     .arg(activeResult.moves)
                                     .arg(activeResult.totalCost));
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
            addMazeWidgetsVisited(ev.vertex);
            statusBar()->showMessage(QString::fromStdString(ev.message));
            break;

        case EventType::CellDiscovered:
            setMazeWidgetsCurrent(ev.vertex);
            break;

        case EventType::DistanceUpdated:
            setMazeWidgetsDistance(ev.vertex, ev.distance);
            statusBar()->showMessage(QString("Distance updated: vertex %1 = %2").arg(ev.vertex).arg(ev.distance));
            break;

        case EventType::CellBacktracked:
            setMazeWidgetsCurrent(ev.vertex);
            break;

        case EventType::PathReconstructed:
            setMazeWidgetsFinalPath(activeResult.path);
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
        statusBar()->showMessage(QString("Route #%1 is already saved to Route History.")
                                     .arg(lastSavedRouteId));
        return;
    }

    if (activeResult.found && !activeResult.path.empty())
    {
        saveCurrentRoute();
        resultsPanel->displayResult(activeResult, lastSavedRouteId);
        statusBar()->showMessage(QString("Route #%1 saved to Route History.")
                                     .arg(lastSavedRouteId));
    }
    else
    {
        statusBar()->showMessage("No valid route available to save.");
    }
}

bool MainWindow::saveCurrentRoute()
{
    if (currentResultSaved || !activeResult.found || activeResult.path.empty())
        return false;

    int rId = nextRouteId++;
    std::string algoName = getAlgorithmName(activeResult.algorithm);

    routeHistory.addRoute(rId, activeResult.path, activeResult.moves, activeResult.totalCost, algoName);

    currentResultSaved = true;
    lastSavedRouteId = rId;

    syncAllPanels();

    return true;
}

void MainWindow::onCellClicked(int vertex, int /*row*/, int /*col*/)
{
    tabWidget->setCurrentWidget(graphPanel);
    graphPanel->selectVertex(vertex);
    statusBar()->showMessage(QString("Inspecting Vertex %1 in Graph Adjacency List.").arg(vertex));
}

void MainWindow::onPreviewRouteFromComparison(const AlgorithmResult &result)
{
    onStopRequested();
    clearMazeWidgetsAnimation();
    setMazeWidgetsVisited(result.visitedOrder);
    setMazeWidgetsFinalPath(result.path);

    activeResult = result;
    currentResultSaved = false;
    lastSavedRouteId = -1;

    resultsPanel->displayResult(result, -1);
    statusBar()->showMessage(QString("Previewing %1 route (%2 moves, cost %3) in side Maze Preview.")
                                 .arg(getAlgorithmName(result.algorithm))
                                 .arg(result.moves)
                                 .arg(result.totalCost));
}

void MainWindow::onShowRouteFromComparison(const AlgorithmResult &result)
{
    onPreviewRouteFromComparison(result);
    tabWidget->setCurrentIndex(0);
}

void MainWindow::onReplayRouteFromHistory(const RouteSnapshot &snapshot)
{
    onStopRequested();
    tabWidget->setCurrentIndex(0);
    clearMazeWidgetsAnimation();
    setMazeWidgetsFinalPath(snapshot.path);

    activeResult.clear();
    activeResult.algorithm = algorithmFromName(snapshot.algorithm);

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
        "<li><b>A*:</b> Informed search using f = g + h with Manhattan heuristic.</li>"
        "<li><b>Greedy Best-First:</b> Heuristic-only search prioritized by Manhattan distance h.</li>"
        "<li><b>Bellman-Ford:</b> Iterative edge relaxation (up to V-1 passes, early exit).</li>"
        "<li><b>IDDFS:</b> Depth-limited DFS with increasing depth limits (min moves).</li>"
        "<li><b>Bidirectional BFS:</b> Simultaneous level-by-level BFS from Source and Destination.</li>"
        "<li><b>Route History:</b> Stored using a custom singly linked list with Merge/Quick Sort by cost or moves.</li>"
        "</ul>"
    );
}
