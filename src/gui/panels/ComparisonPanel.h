#ifndef COMPARISON_PANEL_H
#define COMPARISON_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <vector>
#include "Maze.h"
#include "Graph.h"

class ComparisonPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ComparisonPanel(QWidget *parent = nullptr);

    void updateComparison(Maze &maze, Graph &graph);
    const std::vector<AlgorithmResult>& getResults() const { return results; }

signals:
    void showRouteRequested(const AlgorithmResult &result);
    void previewRouteRequested(const AlgorithmResult &result);
    void learnAlgorithmRequested(AlgorithmType algo);

private slots:
    void onShowSelectedClicked();
    void onLearnSelectedClicked();
    void onRowClicked(int row, int column);
    void onRowDoubleClicked(int row, int column);
    void onSelectionChanged();

private:
    QTableWidget *table;
    QLabel *summaryLabel;
    QPushButton *btnShowSelected;
    QPushButton *btnLearnSelected;

    std::vector<AlgorithmResult> results;
};

#endif // COMPARISON_PANEL_H
