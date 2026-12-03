#include "SortingPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>

SortingPanel::SortingPanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    QLabel *header = new QLabel("Route Sorter (Merge Sort & Quick Sort)", this);
    header->setProperty("role", "panelTitle");
    mainLayout->addWidget(header);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->setSpacing(10);
    btnSortCost = new QPushButton("Sort by Cost (Merge Sort)", this);
    btnSortCost->setProperty("variant", "primary");

    btnSortMoves = new QPushButton("Sort by Moves (Quick Sort)", this);
    btnSortMoves->setProperty("variant", "accent");

    btnReset = new QPushButton("Reset Order", this);
    btnReset->setProperty("variant", "rose");

    btnLayout->addWidget(btnSortCost);
    btnLayout->addWidget(btnSortMoves);
    btnLayout->addWidget(btnReset);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    statusLabel = new QLabel("Displaying routes in insertion order.", this);
    statusLabel->setProperty("role", "caption");
    mainLayout->addWidget(statusLabel);

    table = new QTableWidget(this);
    table->setColumnCount(5);
    table->setHorizontalHeaderLabels({"Rank", "Route ID", "Algorithm", "Moves", "Total Cost"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(28);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    mainLayout->addWidget(table);

    connect(btnSortCost, &QPushButton::clicked, this, &SortingPanel::onSortByCostClicked);
    connect(btnSortMoves, &QPushButton::clicked, this, &SortingPanel::onSortByMovesClicked);
    connect(btnReset, &QPushButton::clicked, this, &SortingPanel::onResetOrderClicked);
}

void SortingPanel::setRoutes(const std::vector<RouteRecord> &routes)
{
    originalRoutes = routes;
    currentRoutes = routes;
    statusLabel->setText(QString("Displaying %1 route(s) in original order.").arg(routes.size()));
    updateTable();
}

void SortingPanel::onSortByCostClicked()
{
    if (currentRoutes.size() <= 1)
        return;

    // Use coursework Merge Sort implementation directly
    sorter.sortByCost(currentRoutes);
    statusLabel->setText(QString("Sorted %1 route(s) by <b>Total Weighted Cost</b> (Ascending) using <b>Merge Sort</b> [Divide & Conquer, O(n log n)].")
                             .arg(currentRoutes.size()));
    updateTable();
}

void SortingPanel::onSortByMovesClicked()
{
    if (currentRoutes.size() <= 1)
        return;

    // Use coursework Quick Sort implementation directly
    sorter.sortByMoves(currentRoutes);
    statusLabel->setText(QString("Sorted %1 route(s) by <b>Move Count</b> (Ascending) using <b>Quick Sort</b> [Partitioning, Avg O(n log n)].")
                             .arg(currentRoutes.size()));
    updateTable();
}

void SortingPanel::onResetOrderClicked()
{
    currentRoutes = originalRoutes;
    statusLabel->setText(QString("Restored original insertion order (%1 route(s)).").arg(currentRoutes.size()));
    updateTable();
}

void SortingPanel::updateTable()
{
    table->setRowCount(static_cast<int>(currentRoutes.size()));

    for (size_t i = 0; i < currentRoutes.size(); ++i)
    {
        const auto &r = currentRoutes[i];
        table->setItem(i, 0, new QTableWidgetItem(QString("#%1").arg(i + 1)));
        table->setItem(i, 1, new QTableWidgetItem(QString("Route #%1").arg(r.routeId)));
        table->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(r.algorithm)));
        table->setItem(i, 3, new QTableWidgetItem(QString::number(r.moves)));
        table->setItem(i, 4, new QTableWidgetItem(QString::number(r.cost)));
    }
}
