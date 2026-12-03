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

    QLabel *headerLabel = new QLabel("BFS vs Dijkstra Comparison", this);
    headerLabel->setProperty("role", "panelTitle");
    mainLayout->addWidget(headerLabel);

    table = new QTableWidget(this);
    table->setColumnCount(6);
    table->setHorizontalHeaderLabels({"Algorithm", "Route Found", "Moves", "Total Cost", "Explored Cells", "Strategy"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(32);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setAlternatingRowColors(true);
    table->setFixedHeight(102);
    mainLayout->addWidget(table);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);
    btnShowBFS = new QPushButton("View BFS Route", this);
    btnShowBFS->setProperty("variant", "accent");

    btnShowDijkstra = new QPushButton("View Dijkstra Route", this);
    btnShowDijkstra->setProperty("variant", "primary");

    btnLayout->addWidget(btnShowBFS);
    btnLayout->addWidget(btnShowDijkstra);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    summaryLabel = new QLabel(this);
    summaryLabel->setWordWrap(true);
    summaryLabel->setProperty("role", "infoCard");
    mainLayout->addWidget(summaryLabel);
    mainLayout->addStretch();

    connect(btnShowBFS, &QPushButton::clicked, this, &ComparisonPanel::onShowBFSClicked);
    connect(btnShowDijkstra, &QPushButton::clicked, this, &ComparisonPanel::onShowDijkstraClicked);
}

void ComparisonPanel::updateComparison(Maze &maze, Graph &graph)
{
    // Compute fresh real results from the core
    bfsResult = graph.runBFS(maze);
    dijkstraResult = graph.runDijkstra(maze);
    const AlgorithmResult &bfsRes = bfsResult;
    const AlgorithmResult &dijkstraRes = dijkstraResult;

    table->setRowCount(2);

    // Row 0: BFS
    table->setItem(0, 0, new QTableWidgetItem("BFS"));
    table->setItem(0, 1, new QTableWidgetItem(bfsRes.found ? "Yes" : "No"));
    table->setItem(0, 2, new QTableWidgetItem(bfsRes.found ? QString::number(bfsRes.moves) : "N/A"));
    table->setItem(0, 3, new QTableWidgetItem(bfsRes.found ? QString::number(bfsRes.totalCost) : "N/A"));
    table->setItem(0, 4, new QTableWidgetItem(QString::number(bfsRes.exploredCount)));
    table->setItem(0, 5, new QTableWidgetItem("Minimizes move count (unweighted traversal)"));

    // Row 1: Dijkstra
    table->setItem(1, 0, new QTableWidgetItem("Dijkstra"));
    table->setItem(1, 1, new QTableWidgetItem(dijkstraRes.found ? "Yes" : "No"));
    table->setItem(1, 2, new QTableWidgetItem(dijkstraRes.found ? QString::number(dijkstraRes.moves) : "N/A"));
    table->setItem(1, 3, new QTableWidgetItem(dijkstraRes.found ? QString::number(dijkstraRes.totalCost) : "N/A"));
    table->setItem(1, 4, new QTableWidgetItem(QString::number(dijkstraRes.exploredCount)));
    table->setItem(1, 5, new QTableWidgetItem("Minimizes cumulative terrain cost (priority queue)"));

    btnShowBFS->setEnabled(bfsRes.found && !bfsRes.path.empty());
    btnShowDijkstra->setEnabled(dijkstraRes.found && !dijkstraRes.path.empty());

    if (bfsRes.found && dijkstraRes.found)
    {
        QString diffExplanation;
        if (bfsRes.moves <= dijkstraRes.moves && bfsRes.totalCost >= dijkstraRes.totalCost)
        {
            diffExplanation = QString(
                "<b>Key Finding:</b> BFS found a route in <b>%1 moves</b> (total cost <b>%2</b>), while Dijkstra found a route in <b>%3 moves</b> (minimum cost <b>%4</b>).<br/>"
                "<b>Algorithmic Insight:</b> BFS explores level-by-level using a standard FIFO queue and guarantees the minimum move count, but is unaware of terrain costs. "
                "Dijkstra uses a priority queue to detour around high-penalty cells (difficult terrain cost 2, hazard cost 5). "
                "Here, Dijkstra took %5 additional move(s) to achieve a cost savings of %6.")
                .arg(bfsRes.moves)
                .arg(bfsRes.totalCost)
                .arg(dijkstraRes.moves)
                .arg(dijkstraRes.totalCost)
                .arg(dijkstraRes.moves - bfsRes.moves)
                .arg(bfsRes.totalCost - dijkstraRes.totalCost);
        }
        else
        {
            diffExplanation = QString(
                "<b>Key Finding:</b> BFS (%1 moves, cost %2) vs Dijkstra (%3 moves, cost %4).<br/>"
                "Dijkstra guarantees the minimum cumulative weighted cost based on cell traversal weights.")
                .arg(bfsRes.moves).arg(bfsRes.totalCost)
                .arg(dijkstraRes.moves).arg(dijkstraRes.totalCost);
        }
        summaryLabel->setText(diffExplanation);
    }
    else if (!bfsRes.found && !dijkstraRes.found)
    {
        summaryLabel->setText("<b>Destination Unreachable:</b> Neither BFS nor Dijkstra could reach the destination on the current maze configuration. Check walls and boundary barriers.");
    }
    else
    {
        QString winner = bfsRes.found ? "BFS" : "Dijkstra";
        summaryLabel->setText(QString("<b>Divergent Outcome:</b> %1 successfully established a route, while the alternate algorithm did not reach the destination.").arg(winner));
    }
}

void ComparisonPanel::onShowBFSClicked()
{
    if (bfsResult.found && !bfsResult.path.empty())
        emit showRouteRequested(bfsResult);
}

void ComparisonPanel::onShowDijkstraClicked()
{
    if (dijkstraResult.found && !dijkstraResult.path.empty())
        emit showRouteRequested(dijkstraResult);
}
