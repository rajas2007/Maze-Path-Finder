#ifndef COMPARISON_PANEL_H
#define COMPARISON_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include "Maze.h"
#include "Graph.h"

class ComparisonPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ComparisonPanel(QWidget *parent = nullptr);

    void updateComparison(Maze &maze, Graph &graph);

signals:
    void showRouteRequested(const AlgorithmResult &result);

private slots:
    void onShowBFSClicked();
    void onShowDijkstraClicked();

private:
    QTableWidget *table;
    QLabel *summaryLabel;
    QPushButton *btnShowBFS;
    QPushButton *btnShowDijkstra;

    AlgorithmResult bfsResult;
    AlgorithmResult dijkstraResult;
};

#endif // COMPARISON_PANEL_H
