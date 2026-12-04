#include "ComparisonPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>

ComparisonPanel::ComparisonPanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    QHBoxLayout *headerRow = new QHBoxLayout();
    headerRow->setSpacing(12);

    QLabel *headerLabel = new QLabel("Algorithm Comparison (All 8 Algorithms)", this);
    headerLabel->setProperty("role", "panelTitle");
    headerRow->addWidget(headerLabel);
    headerRow->addStretch();

    btnLearnSelected = new QPushButton("Learn This Algorithm", this);
    btnLearnSelected->setEnabled(false);
    btnLearnSelected->setCursor(Qt::PointingHandCursor);
    headerRow->addWidget(btnLearnSelected);

    btnShowSelected = new QPushButton("View Selected Route on Maze", this);
    btnShowSelected->setProperty("variant", "primary");
    btnShowSelected->setEnabled(false);
    headerRow->addWidget(btnShowSelected);

    mainLayout->addLayout(headerRow);

    table = new QTableWidget(this);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Algorithm", "Found", "Moves", "Total Cost", "Explored", "Strategy"});
    table->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    table->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    table->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    table->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    table->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Interactive);
    table->horizontalHeader()->setSectionResizeMode(5, QHeaderView::Stretch);
    table->setColumnWidth(0, 175);
    table->setColumnWidth(1, 90);
    table->setColumnWidth(2, 95);
    table->setColumnWidth(3, 115);
    table->setColumnWidth(4, 105);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setMinimumSectionSize(44);
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->setShowGrid(true);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setAlternatingRowColors(true);
    mainLayout->addWidget(table, 1);

    summaryLabel = new QLabel(this);
    summaryLabel->setWordWrap(true);
    summaryLabel->setProperty("role", "infoCard");
    mainLayout->addWidget(summaryLabel);

    connect(btnLearnSelected, &QPushButton::clicked, this, &ComparisonPanel::onLearnSelectedClicked);
    connect(btnShowSelected, &QPushButton::clicked, this, &ComparisonPanel::onShowSelectedClicked);
    connect(table, &QTableWidget::cellClicked, this, &ComparisonPanel::onRowClicked);
    connect(table, &QTableWidget::cellDoubleClicked, this, &ComparisonPanel::onRowDoubleClicked);
    connect(table, &QTableWidget::itemSelectionChanged, this, &ComparisonPanel::onSelectionChanged);
}

void ComparisonPanel::updateComparison(Maze &maze, Graph &graph)
{
    struct Entry {
        AlgorithmResult res;
        QString strategy;
    };

    std::vector<Entry> entries;
    entries.push_back({graph.runBFS(maze), "Unweighted shortest moves (FIFO queue)"});
    entries.push_back({graph.runDijkstra(maze), "Minimum weighted terrain cost (min-heap)"});
    entries.push_back({graph.runDFS(maze), "Depth-first recursive traversal"});
    entries.push_back({graph.runAStar(maze), "Informed optimal search (f = g + h, Manhattan)"});
    entries.push_back({graph.runGreedyBestFirst(maze), "Heuristic-only search (priority = h)"});
    entries.push_back({graph.runBellmanFord(maze), "Iterative edge relaxation (early stop)"});
    entries.push_back({graph.runIDDFS(maze), "Iterative depth-limited DFS (min moves)"});
    entries.push_back({graph.runBidirectionalBFS(maze), "Dual-frontier level BFS (min moves)"});

    results.clear();
    table->setRowCount(static_cast<int>(entries.size()));

    int minMoves = 1000000000;
    int minCost = 1000000000;
    for (const auto &entry : entries)
    {
        if (entry.res.found)
        {
            minMoves = std::min(minMoves, entry.res.moves);
            minCost = std::min(minCost, entry.res.totalCost);
        }
    }

    for (int row = 0; row < static_cast<int>(entries.size()); ++row)
    {
        const AlgorithmResult &res = entries[row].res;
        results.push_back(res);

        QTableWidgetItem *nameItem = new QTableWidgetItem(getAlgorithmName(res.algorithm));
        QFont boldFont = nameItem->font();
        boldFont.setBold(true);
        nameItem->setFont(boldFont);
        table->setItem(row, 0, nameItem);

        QTableWidgetItem *foundItem = new QTableWidgetItem(res.found ? "Yes" : "No");
        foundItem->setTextAlignment(Qt::AlignCenter);
        foundItem->setForeground(res.found ? QColor(166, 227, 161) : QColor(243, 139, 168));
        table->setItem(row, 1, foundItem);

        QTableWidgetItem *movesItem = new QTableWidgetItem(res.found ? QString::number(res.moves) : "N/A");
        movesItem->setTextAlignment(Qt::AlignCenter);
        if (res.found && res.moves == minMoves)
            movesItem->setForeground(QColor(137, 180, 250));
        table->setItem(row, 2, movesItem);

        QTableWidgetItem *costItem = new QTableWidgetItem(res.found ? QString::number(res.totalCost) : "N/A");
        costItem->setTextAlignment(Qt::AlignCenter);
        if (res.found && res.totalCost == minCost)
            costItem->setForeground(QColor(166, 227, 161));
        table->setItem(row, 3, costItem);

        QTableWidgetItem *expItem = new QTableWidgetItem(QString::number(res.exploredCount));
        expItem->setTextAlignment(Qt::AlignCenter);
        table->setItem(row, 4, expItem);

        table->setItem(row, 5, new QTableWidgetItem(entries[row].strategy));
    }

    if (!results.empty())
    {
        table->selectRow(0);
    }
    onSelectionChanged();

    const AlgorithmResult &bfsRes = results[0];
    const AlgorithmResult &dijkstraRes = results[1];
    const AlgorithmResult &astarRes = results[3];

    if (bfsRes.found && dijkstraRes.found)
    {
        summaryLabel->setText(
            QString("<b>Comparison Insight:</b> BFS found <b>%1 moves</b> (cost <b>%2</b>, explored %3), "
                    "Dijkstra found <b>%4 moves</b> (min cost <b>%5</b>, explored %6), "
                    "A* found <b>%7 moves</b> (min cost <b>%8</b>, explored %9). "
                    "<i>Select any row or double-click to preview its route on the maze.</i>")
                .arg(bfsRes.moves).arg(bfsRes.totalCost).arg(bfsRes.exploredCount)
                .arg(dijkstraRes.moves).arg(dijkstraRes.totalCost).arg(dijkstraRes.exploredCount)
                .arg(astarRes.moves).arg(astarRes.totalCost).arg(astarRes.exploredCount));
    }
    else
    {
        summaryLabel->setText("<b>Destination Unreachable:</b> No path exists between Source and Destination on the current maze.");
    }
}

void ComparisonPanel::onShowSelectedClicked()
{
    int row = table->currentRow();
    if (row >= 0 && row < static_cast<int>(results.size()))
    {
        const AlgorithmResult &res = results[row];
        if (res.found && !res.path.empty())
            emit showRouteRequested(res);
    }
}

void ComparisonPanel::onLearnSelectedClicked()
{
    int row = table->currentRow();
    if (row >= 0 && row < static_cast<int>(results.size()))
    {
        emit learnAlgorithmRequested(results[row].algorithm);
    }
}

void ComparisonPanel::onRowClicked(int row, int /*column*/)
{
    if (row >= 0 && row < static_cast<int>(results.size()))
    {
        const AlgorithmResult &res = results[row];
        if (res.found && !res.path.empty())
            emit previewRouteRequested(res);
    }
}

void ComparisonPanel::onRowDoubleClicked(int row, int /*column*/)
{
    if (row >= 0 && row < static_cast<int>(results.size()))
    {
        const AlgorithmResult &res = results[row];
        if (res.found && !res.path.empty())
            emit showRouteRequested(res);
    }
}

void ComparisonPanel::onSelectionChanged()
{
    int row = table->currentRow();
    bool hasValidRow = (row >= 0 && row < static_cast<int>(results.size()));
    bool canShow = (hasValidRow && results[row].found && !results[row].path.empty());
    btnLearnSelected->setEnabled(hasValidRow);
    btnShowSelected->setEnabled(canShow);
}
