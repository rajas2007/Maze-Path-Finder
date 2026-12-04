#ifndef RESULTS_PANEL_H
#define RESULTS_PANEL_H

#include <QWidget>
#include <QLabel>
#include <QFrame>
#include <vector>
#include "MazeTypes.h"

class ResultsPanel : public QWidget
{
    Q_OBJECT

public:
    explicit ResultsPanel(QWidget *parent = nullptr);

    void setSelectedAlgorithm(AlgorithmType algo);
    void displayResult(const AlgorithmResult &result, int latestRouteId = -1);
    void setRunningStatus(AlgorithmType algo);
    void updateRankings(const std::vector<AlgorithmResult> &allResults);
    void reset();

private:
    struct RankRowWidgets {
        QFrame *rowFrame = nullptr;
        QLabel *rankLabel = nullptr;
        QLabel *nameLabel = nullptr;
        QLabel *metricLabel = nullptr;
    };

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
    std::vector<RankRowWidgets> rankRows;

    QWidget* createLegendWidget();
    QWidget* createRankingWidget();
    void updateStatusAppearance();
};

#endif // RESULTS_PANEL_H
