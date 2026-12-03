#include "HistoryPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QGroupBox>
#include <unordered_map>

HistoryPanel::HistoryPanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    // Header
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *titleLabel = new QLabel("Saved Route History", this);
    titleLabel->setProperty("role", "panelTitle");
    countLabel = new QLabel("Total Routes Stored: 0", this);
    countLabel->setProperty("role", "muted");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(countLabel);
    mainLayout->addLayout(headerLayout);

    // 1. Linked list node chain diagram
    QGroupBox *chainGroup = new QGroupBox("Linked List Chain", this);
    QVBoxLayout *chainLayout = new QVBoxLayout(chainGroup);
    chainLayout->setContentsMargins(12, 16, 12, 12);

    chainVisualizer = new QTextEdit(this);
    chainVisualizer->setObjectName("chainVisualizer");
    chainVisualizer->setReadOnly(true);
    chainVisualizer->setMaximumHeight(68);
    chainLayout->addWidget(chainVisualizer);
    mainLayout->addWidget(chainGroup);

    // 2. Table of stored routes + sorting & replay toolbar
    QGroupBox *tableGroup = new QGroupBox("Stored Routes", this);
    QVBoxLayout *tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(12, 16, 12, 12);
    tableLayout->setSpacing(10);

    QHBoxLayout *toolbarLayout = new QHBoxLayout();
    toolbarLayout->setSpacing(8);

    btnSortCost = new QPushButton("Sort by Cost", this);
    btnSortCost->setProperty("variant", "primary");

    btnSortMoves = new QPushButton("Sort by Moves", this);
    btnSortMoves->setProperty("variant", "accent");

    btnResetOrder = new QPushButton("Insertion Order", this);
    btnResetOrder->setProperty("variant", "subtle");

    btnReplay = new QPushButton("Overlay Route on Maze", this);
    btnReplay->setProperty("variant", "emerald");
    btnReplay->setEnabled(false);

    toolbarLayout->addWidget(btnSortCost);
    toolbarLayout->addWidget(btnSortMoves);
    toolbarLayout->addWidget(btnResetOrder);
    toolbarLayout->addStretch();
    toolbarLayout->addWidget(btnReplay);
    tableLayout->addLayout(toolbarLayout);

    routesTable = new QTableWidget(this);
    routesTable->setColumnCount(5);
    routesTable->setHorizontalHeaderLabels({"Route ID", "Algorithm", "Moves", "Total Cost", "Path (Vertex Sequence)"});
    routesTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    routesTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    routesTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    routesTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    routesTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    routesTable->setColumnWidth(0, 105);
    routesTable->setColumnWidth(1, 165);
    routesTable->setColumnWidth(2, 95);
    routesTable->setColumnWidth(3, 115);
    routesTable->verticalHeader()->setVisible(false);
    routesTable->verticalHeader()->setDefaultSectionSize(42);
    routesTable->setShowGrid(true);
    routesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    routesTable->setSelectionMode(QAbstractItemView::SingleSelection);
    routesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    routesTable->setAlternatingRowColors(true);
    tableLayout->addWidget(routesTable);

    mainLayout->addWidget(tableGroup, 1);

    connect(routesTable, &QTableWidget::cellClicked, this, &HistoryPanel::onRowSelected);
    connect(routesTable, &QTableWidget::cellDoubleClicked, this, &HistoryPanel::onRowDoubleClicked);
    connect(btnReplay, &QPushButton::clicked, this, &HistoryPanel::onReplayClicked);
    connect(btnSortCost, &QPushButton::clicked, this, &HistoryPanel::onSortByCostClicked);
    connect(btnSortMoves, &QPushButton::clicked, this, &HistoryPanel::onSortByMovesClicked);
    connect(btnResetOrder, &QPushButton::clicked, this, &HistoryPanel::onResetOrderClicked);
}

void HistoryPanel::updateHistory(const RouteHistory &history)
{
    originalRoutes = history.getSnapshot();
    displayedRoutes = originalRoutes;
    int count = history.getCount();
    countLabel->setText(QString("Total Routes Stored: %1").arg(count));

    // Build chain visual string
    if (originalRoutes.empty())
    {
        chainVisualizer->setPlainText("HEAD -> NULL (No routes saved yet)");
    }
    else
    {
        QString chain = "HEAD -> ";
        for (size_t i = 0; i < originalRoutes.size(); ++i)
        {
            const auto &r = originalRoutes[i];
            chain += QString("[ #%1 | %2 | Moves: %3 | Cost: %4 ] ---> ")
                         .arg(r.routeId).arg(QString::fromStdString(r.algorithm)).arg(r.moves).arg(r.totalCost);
        }
        chain += "NULL";
        chainVisualizer->setPlainText(chain);
    }

    bool hasMultiple = originalRoutes.size() > 1;
    btnSortCost->setEnabled(hasMultiple);
    btnSortMoves->setEnabled(hasMultiple);
    btnResetOrder->setEnabled(!originalRoutes.empty());

    populateTable();
}

void HistoryPanel::populateTable()
{
    routesTable->setRowCount(static_cast<int>(displayedRoutes.size()));
    for (size_t i = 0; i < displayedRoutes.size(); ++i)
    {
        const auto &r = displayedRoutes[i];
        routesTable->setItem(i, 0, new QTableWidgetItem(QString("#%1").arg(r.routeId)));
        routesTable->setItem(i, 1, new QTableWidgetItem(QString::fromStdString(r.algorithm)));
        routesTable->setItem(i, 2, new QTableWidgetItem(QString::number(r.moves)));
        routesTable->setItem(i, 3, new QTableWidgetItem(QString::number(r.totalCost)));

        QString pathStr;
        for (size_t p = 0; p < r.path.size(); ++p)
        {
            pathStr += QString::number(r.path[p]);
            if (p + 1 < r.path.size())
                pathStr += " -> ";
        }
        routesTable->setItem(i, 4, new QTableWidgetItem(pathStr));
    }

    btnReplay->setEnabled(false);
}

void HistoryPanel::applySortedRecords(const std::vector<RouteRecord> &sortedRecords)
{
    std::unordered_map<int, size_t> indexById;
    for (size_t i = 0; i < originalRoutes.size(); ++i)
    {
        indexById[originalRoutes[i].routeId] = i;
    }

    displayedRoutes.clear();
    displayedRoutes.reserve(sortedRecords.size());
    for (const auto &rec : sortedRecords)
    {
        auto it = indexById.find(rec.routeId);
        if (it != indexById.end())
        {
            displayedRoutes.push_back(originalRoutes[it->second]);
        }
    }
    populateTable();
}

void HistoryPanel::onSortByCostClicked()
{
    if (originalRoutes.size() <= 1)
        return;

    std::vector<RouteRecord> records;
    records.reserve(originalRoutes.size());
    for (const auto &r : originalRoutes)
    {
        records.push_back({r.routeId, r.algorithm, r.moves, r.totalCost});
    }
    sorter.sortByCost(records);
    applySortedRecords(records);
}

void HistoryPanel::onSortByMovesClicked()
{
    if (originalRoutes.size() <= 1)
        return;

    std::vector<RouteRecord> records;
    records.reserve(originalRoutes.size());
    for (const auto &r : originalRoutes)
    {
        records.push_back({r.routeId, r.algorithm, r.moves, r.totalCost});
    }
    sorter.sortByMoves(records);
    applySortedRecords(records);
}

void HistoryPanel::onResetOrderClicked()
{
    displayedRoutes = originalRoutes;
    populateTable();
}

void HistoryPanel::onRowSelected(int row)
{
    btnReplay->setEnabled(row >= 0 && row < static_cast<int>(displayedRoutes.size()));
}

void HistoryPanel::onRowDoubleClicked(int row, int /*column*/)
{
    if (row >= 0 && row < static_cast<int>(displayedRoutes.size()))
    {
        emit replayRouteRequested(displayedRoutes[row]);
    }
}

void HistoryPanel::onReplayClicked()
{
    int row = routesTable->currentRow();
    if (row >= 0 && row < static_cast<int>(displayedRoutes.size()))
    {
        emit replayRouteRequested(displayedRoutes[row]);
    }
}
