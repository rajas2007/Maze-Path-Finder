#ifndef STATISTICS_PANEL_H
#define STATISTICS_PANEL_H

#include <QWidget>
#include <QLabel>
#include <QTableWidget>
#include "Maze.h"
#include "Graph.h"

class StatisticsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit StatisticsPanel(QWidget *parent = nullptr);

    void updateStatistics(const Maze &maze, const Graph &graph, int storedRoutesCount);

private:
    QLabel *dimensionsLabel;
    QLabel *totalCellsLabel;
    QLabel *openCellsLabel;
    QLabel *wallCellsLabel;
    QLabel *normalCellsLabel;
    QLabel *difficultCellsLabel;
    QLabel *hazardCellsLabel;
    QLabel *endpointsLabel;

    QLabel *graphVerticesLabel;
    QLabel *graphEdgesLabel;
    QLabel *storedRoutesLabel;

    QTableWidget *complexityTable;

    void populateComplexityTable();
};

#endif // STATISTICS_PANEL_H
