#include "StatisticsPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QHeaderView>

StatisticsPanel::StatisticsPanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    QLabel *header = new QLabel("Statistics & Complexity Analysis", this);
    header->setProperty("role", "panelTitle");
    mainLayout->addWidget(header);

    QHBoxLayout *topRow = new QHBoxLayout();
    topRow->setSpacing(14);

    // 1. Maze Metrics
    QGroupBox *mazeGroup = new QGroupBox("Maze Metrics", this);
    QGridLayout *mGrid = new QGridLayout(mazeGroup);
    mGrid->setContentsMargins(12, 16, 12, 12);
    mGrid->setHorizontalSpacing(12);
    mGrid->setVerticalSpacing(6);

    auto makeLabel = [this](const QString &text) {
        QLabel *lbl = new QLabel(text, this);
        lbl->setProperty("role", "caption");
        return lbl;
    };

    mGrid->addWidget(makeLabel("Maze Dimensions:"), 0, 0);
    dimensionsLabel = new QLabel("-", this);
    dimensionsLabel->setProperty("role", "value");
    mGrid->addWidget(dimensionsLabel, 0, 1);

    mGrid->addWidget(makeLabel("Total Grid Cells:"), 1, 0);
    totalCellsLabel = new QLabel("-", this);
    totalCellsLabel->setProperty("role", "value");
    mGrid->addWidget(totalCellsLabel, 1, 1);

    mGrid->addWidget(makeLabel("Open / Walkable:"), 2, 0);
    openCellsLabel = new QLabel("-", this);
    openCellsLabel->setProperty("role", "value");
    mGrid->addWidget(openCellsLabel, 2, 1);

    mGrid->addWidget(makeLabel("Wall Obstacles:"), 3, 0);
    wallCellsLabel = new QLabel("-", this);
    wallCellsLabel->setProperty("role", "value");
    mGrid->addWidget(wallCellsLabel, 3, 1);

    mGrid->addWidget(makeLabel("Difficult Terrain (Cost 2):"), 4, 0);
    difficultCellsLabel = new QLabel("-", this);
    difficultCellsLabel->setProperty("role", "value");
    mGrid->addWidget(difficultCellsLabel, 4, 1);

    mGrid->addWidget(makeLabel("Hazardous Terrain (Cost 5):"), 5, 0);
    hazardCellsLabel = new QLabel("-", this);
    hazardCellsLabel->setProperty("role", "value");
    mGrid->addWidget(hazardCellsLabel, 5, 1);

    mGrid->addWidget(makeLabel("Endpoints:"), 6, 0);
    endpointsLabel = new QLabel("-", this);
    endpointsLabel->setProperty("role", "value");
    mGrid->addWidget(endpointsLabel, 6, 1);

    topRow->addWidget(mazeGroup);

    // 2. Graph & Data Structure Metrics
    QGroupBox *graphGroup = new QGroupBox("Graph & Storage State", this);
    QGridLayout *gGrid = new QGridLayout(graphGroup);
    gGrid->setContentsMargins(12, 16, 12, 12);
    gGrid->setHorizontalSpacing(12);
    gGrid->setVerticalSpacing(6);

    gGrid->addWidget(makeLabel("Graph Representation:"), 0, 0);
    QLabel *repLabel = new QLabel("Adjacency List (std::vector<vector<int>>)", this);
    repLabel->setProperty("role", "value");
    gGrid->addWidget(repLabel, 0, 1);

    gGrid->addWidget(makeLabel("Total Vertices (V):"), 1, 0);
    graphVerticesLabel = new QLabel("-", this);
    graphVerticesLabel->setProperty("role", "value");
    gGrid->addWidget(graphVerticesLabel, 1, 1);

    gGrid->addWidget(makeLabel("Directed Edges (E):"), 2, 0);
    graphEdgesLabel = new QLabel("-", this);
    graphEdgesLabel->setProperty("role", "value");
    gGrid->addWidget(graphEdgesLabel, 2, 1);

    gGrid->addWidget(makeLabel("Stored Routes:"), 3, 0);
    storedRoutesLabel = new QLabel("-", this);
    storedRoutesLabel->setProperty("role", "value");
    gGrid->addWidget(storedRoutesLabel, 3, 1);

    gGrid->addWidget(makeLabel("Data Structures:"), 4, 0);
    QLabel *dsaList = new QLabel("Adjacency List, Linked List, Min-Heap, Merge/Quick Sort", this);
    dsaList->setProperty("role", "caption");
    gGrid->addWidget(dsaList, 4, 1);

    topRow->addWidget(graphGroup);
    mainLayout->addLayout(topRow);

    // 3. Complexity Table
    QGroupBox *compGroup = new QGroupBox("Theoretical Complexity", this);
    QVBoxLayout *compLayout = new QVBoxLayout(compGroup);
    compLayout->setContentsMargins(12, 16, 12, 12);

    complexityTable = new QTableWidget(this);
    complexityTable->setColumnCount(4);
    complexityTable->setHorizontalHeaderLabels({"Algorithm / Structure", "Time (Best / Avg)", "Time (Worst)", "Space Complexity"});
    complexityTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    complexityTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    complexityTable->setColumnWidth(0, 270);
    complexityTable->verticalHeader()->setVisible(false);
    complexityTable->verticalHeader()->setMinimumSectionSize(38);
    complexityTable->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    complexityTable->setShowGrid(true);
    complexityTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    complexityTable->setAlternatingRowColors(true);
    compLayout->addWidget(complexityTable);

    mainLayout->addWidget(compGroup);

    populateComplexityTable();
}

void StatisticsPanel::updateStatistics(const Maze &maze, const Graph &graph, int storedRoutesCount)
{
    int rows = maze.getRows();
    int cols = maze.getCols();
    int totalCells = rows * cols;

    int walls = 0;
    int normals = 0;
    int difficults = 0;
    int hazards = 0;

    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            int val = maze.getCell(r, c);
            if (val == 1) walls++;
            else if (val == 6) difficults++;
            else if (val == 7) hazards++;
            else normals++;
        }
    }

    dimensionsLabel->setText(QString("%1 × %2").arg(rows).arg(cols));
    totalCellsLabel->setText(QString::number(totalCells));
    openCellsLabel->setText(QString::number(totalCells - walls));
    wallCellsLabel->setText(QString::number(walls));
    difficultCellsLabel->setText(QString::number(difficults));
    hazardCellsLabel->setText(QString::number(hazards));

    Point src = maze.getSource();
    Point dst = maze.getDestination();
    endpointsLabel->setText(QString("S: (%1, %2) -> D: (%3, %4)").arg(src.row).arg(src.col).arg(dst.row).arg(dst.col));

    int totalV = graph.getVertices();
    graphVerticesLabel->setText(QString::number(totalV));

    int totalEdges = 0;
    for (int v = 0; v < totalV; ++v)
    {
        totalEdges += static_cast<int>(graph.getNeighbors(v).size());
    }
    graphEdgesLabel->setText(QString("%1 directed edges (%2 undirected)")
                                .arg(totalEdges).arg(totalEdges / 2));

    storedRoutesLabel->setText(QString("%1 route record(s)").arg(storedRoutesCount));
}

void StatisticsPanel::populateComplexityTable()
{
    struct CompRow {
        const char* name;
        const char* avgTime;
        const char* worstTime;
        const char* space;
    };

    CompRow rows[] = {
        {"Breadth-First Search (BFS)", "O(V + E)", "O(V + E)", "O(V)"},
        {"Dijkstra's Algorithm (Min-Heap)", "O((V + E) log V)", "O((V + E) log V)", "O(V)"},
        {"Depth-First Search (DFS)", "O(V + E)", "O(V + E)", "O(V)"},
        {"A* Search (f = g + h)", "O((V + E) log V)", "O((V + E) log V)", "O(V)"},
        {"Greedy Best-First (h only)", "O((V + E) log V)", "O((V + E) log V)", "O(V)"},
        {"Bellman-Ford (Edge Relaxation)", "O(V + E) early", "O(V * E)", "O(V)"},
        {"Iterative Deepening DFS (IDDFS)", "O(b^d)", "O(V * (V + E))", "O(V)"},
        {"Bidirectional BFS", "O(b^(d/2))", "O(V + E)", "O(V)"},
        {"Merge Sort (by Cost in History)", "O(N log N)", "O(N log N)", "O(N)"},
        {"Quick Sort (by Moves in History)", "O(N log N)", "O(N²)", "O(log N)"},
        {"Adjacency List Graph", "O(1) insert", "O(V + E) scan", "O(V + E)"}
    };

    int count = sizeof(rows) / sizeof(rows[0]);
    complexityTable->setRowCount(count);

    for (int i = 0; i < count; ++i)
    {
        complexityTable->setItem(i, 0, new QTableWidgetItem(rows[i].name));
        complexityTable->setItem(i, 1, new QTableWidgetItem(rows[i].avgTime));
        complexityTable->setItem(i, 2, new QTableWidgetItem(rows[i].worstTime));
        complexityTable->setItem(i, 3, new QTableWidgetItem(rows[i].space));
    }
}
