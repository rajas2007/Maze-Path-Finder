#ifndef GRAPH_PANEL_H
#define GRAPH_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QSpinBox>
#include <QLabel>
#include "Maze.h"
#include "Graph.h"

class GraphPanel : public QWidget
{
    Q_OBJECT

public:
    explicit GraphPanel(QWidget *parent = nullptr);

    void setGraphData(const Maze &maze, const Graph &graph);
    void selectVertex(int vertex);

private slots:
    void onVertexSpinBoxChanged(int vertex);

private:
    Maze currentMaze;
    Graph currentGraph;

    QSpinBox *vertexSpinBox;
    QLabel *vertexDetailsLabel;
    QTableWidget *neighborsTable;
    QTableWidget *fullAdjTable;

    void updateInspector(int vertex);
    void populateAdjacencyTable();
};

#endif // GRAPH_PANEL_H
