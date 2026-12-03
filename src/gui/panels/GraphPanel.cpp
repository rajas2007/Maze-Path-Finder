#include "GraphPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QGroupBox>

GraphPanel::GraphPanel(QWidget *parent)
    : QWidget(parent),
      currentMaze(7, 7),
      currentGraph(49)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    // Header
    QLabel *titleLabel = new QLabel("Graph & Adjacency List", this);
    titleLabel->setProperty("role", "panelTitle");
    mainLayout->addWidget(titleLabel);

    // 2-Column Layout: Left: Interactive Vertex Inspector, Right: Full Adjacency Table
    QHBoxLayout *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(14);

    QGroupBox *inspectorGroup = new QGroupBox("Vertex Inspector", this);
    QVBoxLayout *inspLayout = new QVBoxLayout(inspectorGroup);
    inspLayout->setContentsMargins(12, 16, 12, 12);
    inspLayout->setSpacing(8);

    QHBoxLayout *selectRow = new QHBoxLayout();
    QLabel *selectLbl = new QLabel("Vertex ID:", this);
    selectLbl->setProperty("role", "caption");
    vertexSpinBox = new QSpinBox(this);
    vertexSpinBox->setRange(0, 48);
    vertexSpinBox->setValue(0);
    vertexSpinBox->setFixedWidth(74);

    selectRow->addWidget(selectLbl);
    selectRow->addWidget(vertexSpinBox);
    selectRow->addStretch();
    inspLayout->addLayout(selectRow);

    vertexDetailsLabel = new QLabel(this);
    vertexDetailsLabel->setProperty("role", "caption");
    vertexDetailsLabel->setWordWrap(true);
    inspLayout->addWidget(vertexDetailsLabel);

    neighborsTable = new QTableWidget(this);
    neighborsTable->setColumnCount(5);
    neighborsTable->setHorizontalHeaderLabels({"Neighbor", "Row", "Col", "Terrain", "Cost"});
    neighborsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    neighborsTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    neighborsTable->setColumnWidth(3, 155);
    neighborsTable->verticalHeader()->setVisible(false);
    neighborsTable->verticalHeader()->setDefaultSectionSize(40);
    neighborsTable->setShowGrid(true);
    neighborsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    neighborsTable->setAlternatingRowColors(true);
    inspLayout->addWidget(neighborsTable);

    inspectorGroup->setFixedWidth(445);
    contentLayout->addWidget(inspectorGroup);

    // Full Adjacency List Group
    QGroupBox *fullTableGroup = new QGroupBox("Adjacency List", this);
    QVBoxLayout *fullLayout = new QVBoxLayout(fullTableGroup);
    fullLayout->setContentsMargins(12, 16, 12, 12);

    fullAdjTable = new QTableWidget(this);
    fullAdjTable->setColumnCount(5);
    fullAdjTable->setHorizontalHeaderLabels({"Vertex ID", "Coord (R, C)", "Terrain", "Degree", "Adjacent Vertices"});
    fullAdjTable->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Interactive);
    fullAdjTable->horizontalHeader()->setSectionResizeMode(1, QHeaderView::Interactive);
    fullAdjTable->horizontalHeader()->setSectionResizeMode(2, QHeaderView::Interactive);
    fullAdjTable->horizontalHeader()->setSectionResizeMode(3, QHeaderView::Interactive);
    fullAdjTable->horizontalHeader()->setSectionResizeMode(4, QHeaderView::Stretch);
    fullAdjTable->setColumnWidth(0, 105);
    fullAdjTable->setColumnWidth(1, 115);
    fullAdjTable->setColumnWidth(2, 170);
    fullAdjTable->setColumnWidth(3, 90);
    fullAdjTable->verticalHeader()->setVisible(false);
    fullAdjTable->verticalHeader()->setDefaultSectionSize(40);
    fullAdjTable->setShowGrid(true);
    fullAdjTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    fullAdjTable->setAlternatingRowColors(true);
    fullAdjTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    fullLayout->addWidget(fullAdjTable);

    contentLayout->addWidget(fullTableGroup);
    mainLayout->addLayout(contentLayout);

    connect(vertexSpinBox, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &GraphPanel::onVertexSpinBoxChanged);
}

void GraphPanel::setGraphData(const Maze &maze, const Graph &graph)
{
    currentMaze = maze;
    currentGraph = graph;

    int totalV = currentGraph.getVertices();
    vertexSpinBox->setMaximum(std::max(0, totalV - 1));

    updateInspector(vertexSpinBox->value());
    populateAdjacencyTable();
}

void GraphPanel::selectVertex(int vertex)
{
    if (vertex >= 0 && vertex < currentGraph.getVertices())
    {
        vertexSpinBox->setValue(vertex);
    }
}

void GraphPanel::onVertexSpinBoxChanged(int vertex)
{
    updateInspector(vertex);
}

void GraphPanel::updateInspector(int vertex)
{
    int totalV = currentGraph.getVertices();
    if (vertex < 0 || vertex >= totalV)
    {
        vertexDetailsLabel->setText("Invalid vertex");
        neighborsTable->setRowCount(0);
        return;
    }

    int cols = currentMaze.getCols();
    int r = vertex / cols;
    int c = vertex % cols;

    bool isWall = (currentMaze.getCell(r, c) == 1);
    CellType type = currentMaze.getCellType(r, c);
    int cost = currentMaze.getCellCost(r, c);

    if (isWall)
    {
        vertexDetailsLabel->setText(QString("Vertex %1 is a WALL (Blocked) — not connected in graph.").arg(vertex));
        neighborsTable->setRowCount(0);
        return;
    }

    vertexDetailsLabel->setText(QString("Vertex %1 at (%2, %3) | Type: %4 | Cost: %5")
                               .arg(vertex).arg(r).arg(c).arg(getCellTypeName(type)).arg(cost));

    const auto &neighbors = currentGraph.getNeighbors(vertex);
    neighborsTable->setRowCount(static_cast<int>(neighbors.size()));

    for (size_t i = 0; i < neighbors.size(); ++i)
    {
        int nId = neighbors[i];
        int nr = nId / cols;
        int nc = nId % cols;
        CellType nType = currentMaze.getCellType(nr, nc);
        int nCost = currentMaze.getCellCost(nr, nc);

        neighborsTable->setItem(i, 0, new QTableWidgetItem(QString::number(nId)));
        neighborsTable->setItem(i, 1, new QTableWidgetItem(QString::number(nr)));
        neighborsTable->setItem(i, 2, new QTableWidgetItem(QString::number(nc)));
        neighborsTable->setItem(i, 3, new QTableWidgetItem(getCellTypeName(nType)));
        neighborsTable->setItem(i, 4, new QTableWidgetItem(QString::number(nCost)));
    }
}

void GraphPanel::populateAdjacencyTable()
{
    int totalV = currentGraph.getVertices();
    int cols = currentMaze.getCols();

    fullAdjTable->setRowCount(0);
    fullAdjTable->setRowCount(totalV);

    for (int v = 0; v < totalV; ++v)
    {
        int r = v / cols;
        int c = v % cols;
        bool isWall = (currentMaze.getCell(r, c) == 1);
        CellType type = currentMaze.getCellType(r, c);
        const auto &neighbors = currentGraph.getNeighbors(v);

        fullAdjTable->setItem(v, 0, new QTableWidgetItem(QString::number(v)));
        fullAdjTable->setItem(v, 1, new QTableWidgetItem(QString("(%1, %2)").arg(r).arg(c)));
        fullAdjTable->setItem(v, 2, new QTableWidgetItem(isWall ? "Wall (Impassable)" : getCellTypeName(type)));
        fullAdjTable->setItem(v, 3, new QTableWidgetItem(QString::number(neighbors.size())));

        QString nListStr;
        if (isWall)
        {
            nListStr = "None (Blocked Wall)";
        }
        else if (neighbors.empty())
        {
            nListStr = "Isolated (No Walkable Neighbors)";
        }
        else
        {
            for (size_t i = 0; i < neighbors.size(); ++i)
            {
                nListStr += QString::number(neighbors[i]);
                if (i + 1 < neighbors.size())
                    nListStr += ", ";
            }
        }
        fullAdjTable->setItem(v, 4, new QTableWidgetItem(nListStr));
    }
}
