#ifndef RESULTS_PANEL_H
#define RESULTS_PANEL_H

#include <QWidget>
#include <QLabel>
#include "MazeTypes.h"

class ResultsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ResultsPanel(QWidget *parent = nullptr);

    void setSelectedAlgorithm(AlgorithmType algo);
    void displayResult(const AlgorithmResult &result, int latestRouteId = -1);
    void setRunningStatus(AlgorithmType algo);
    void reset();

private:
    AlgorithmType selectedAlgo;
    AlgorithmType lastExecutedAlgo;
    bool hasExecuted;

    QLabel *statusBadge;
    QLabel *selectedAlgoLabel;
    QLabel *executedAlgoLabel;
    QLabel *movesLabel;
    QLabel *costLabel;
    QLabel *exploredLabel;
    QLabel *routeIdLabel;
    QLabel *explanationLabel;

    QWidget* createLegendWidget();
    void updateStatusAppearance();
};

#endif // RESULTS_PANEL_H
