#include "HistoryPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QGroupBox>

HistoryPanel::HistoryPanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    // Header
    QHBoxLayout *headerLayout = new QHBoxLayout();
    QLabel *titleLabel = new QLabel("Route History (Linked List)", this);
    titleLabel->setProperty("role", "panelTitle");
    countLabel = new QLabel("Total Routes Stored: 0", this);
    countLabel->setProperty("role", "muted");
    headerLayout->addWidget(titleLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(countLabel);
    mainLayout->addLayout(headerLayout);

    // 1. Linked list node chain diagram
    QGroupBox *chainGroup = new QGroupBox("Node Chain", this);
    QVBoxLayout *chainLayout = new QVBoxLayout(chainGroup);
    chainLayout->setContentsMargins(12, 16, 12, 12);

    chainVisualizer = new QTextEdit(this);
    chainVisualizer->setObjectName("chainVisualizer");
    chainVisualizer->setReadOnly(true);
    chainVisualizer->setMaximumHeight(68);
    chainLayout->addWidget(chainVisualizer);
    mainLayout->addWidget(chainGroup);

    // 2. Table of stored routes
    QGroupBox *tableGroup = new QGroupBox("Stored Routes", this);
    QVBoxLayout *tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(12, 16, 12, 12);
    tableLayout->setSpacing(10);

    routesTable = new QTableWidget(this);
    routesTable->setColumnCount(5);
    routesTable->setHorizontalHeaderLabels({"Route ID", "Algorithm", "Moves", "Total Cost", "Path (Vertex Sequence)"});
    routesTable->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    routesTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    routesTable->verticalHeader()->setVisible(false);
    routesTable->verticalHeader()->setDefaultSectionSize(28);
    routesTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    routesTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    routesTable->setAlternatingRowColors(true);
    tableLayout->addWidget(routesTable);

    btnReplay = new QPushButton("Overlay Route on Maze", this);
    btnReplay->setProperty("variant", "accent");
    btnReplay->setEnabled(false);
    tableLayout->addWidget(btnReplay);

    mainLayout->addWidget(tableGroup);

    connect(routesTable, &QTableWidget::cellClicked, this, &HistoryPanel::onRowSelected);
    connect(btnReplay, &QPushButton::clicked, this, &HistoryPanel::onReplayClicked);
}

void HistoryPanel::updateHistory(const RouteHistory &history)
{
    storedRoutes = history.getSnapshot();
    int count = history.getCount();
    countLabel->setText(QString("Total Routes Stored: %1").arg(count));

    // Build chain visual string
    if (storedRoutes.empty())
    {
        chainVisualizer->setPlainText("HEAD -> NULL (No routes saved yet)");
    }
    else
    {
        QString chain = "HEAD -> ";
        for (size_t i = 0; i < storedRoutes.size(); ++i)
        {
            const auto &r = storedRoutes[i];
            chain += QString("[ Node %1 | %2 | Moves: %3 | Cost: %4 ] ---> ")
                         .arg(r.routeId).arg(QString::fromStdString(r.algorithm)).arg(r.moves).arg(r.totalCost);
        }
        chain += "NULL";
        chainVisualizer->setPlainText(chain);
    }

    // Populate table
    routesTable->setRowCount(static_cast<int>(storedRoutes.size()));
    for (size_t i = 0; i < storedRoutes.size(); ++i)
    {
        const auto &r = storedRoutes[i];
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

void HistoryPanel::onRowSelected(int row)
{
    btnReplay->setEnabled(row >= 0 && row < static_cast<int>(storedRoutes.size()));
}

void HistoryPanel::onReplayClicked()
{
    int row = routesTable->currentRow();
    if (row >= 0 && row < static_cast<int>(storedRoutes.size()))
    {
        emit replayRouteRequested(storedRoutes[row]);
    }
}
