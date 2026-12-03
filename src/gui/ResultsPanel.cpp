#include "ResultsPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QStyle>
#include <QVariant>

namespace {
void repolishWidget(QWidget *w)
{
    if (w && w->style())
    {
        w->style()->unpolish(w);
        w->style()->polish(w);
    }
}
}

ResultsPanel::ResultsPanel(QWidget *parent)
    : QWidget(parent),
      selectedAlgo(AlgorithmType::BFS),
      lastExecutedAlgo(AlgorithmType::BFS),
      hasExecuted(false)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(4, 4, 4, 4);
    mainLayout->setSpacing(10);

    // 1. Execution Metrics Card
    QGroupBox *resultGroup = new QGroupBox("Execution Metrics", this);
    QVBoxLayout *resultVBox = new QVBoxLayout(resultGroup);
    resultVBox->setContentsMargins(12, 16, 12, 12);
    resultVBox->setSpacing(10);

    // Status Badge
    statusBadge = new QLabel("Ready to Run", this);
    statusBadge->setObjectName("statusBadge");
    statusBadge->setAlignment(Qt::AlignCenter);
    statusBadge->setProperty("status", "ready");
    repolishWidget(statusBadge);
    resultVBox->addWidget(statusBadge);

    // Metrics Grid
    QGridLayout *grid = new QGridLayout();
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(6);

    auto makeHeader = [this](const QString &text) {
        QLabel *lbl = new QLabel(text, this);
        lbl->setProperty("role", "caption");
        return lbl;
    };

    grid->addWidget(makeHeader("Selected (Next):"), 0, 0);
    selectedAlgoLabel = new QLabel("BFS", this);
    selectedAlgoLabel->setProperty("role", "accentValue");
    grid->addWidget(selectedAlgoLabel, 0, 1);

    grid->addWidget(makeHeader("Last Executed:"), 1, 0);
    executedAlgoLabel = new QLabel("None (Not Run)", this);
    executedAlgoLabel->setObjectName("executedAlgoLabel");
    executedAlgoLabel->setProperty("state", "idle");
    repolishWidget(executedAlgoLabel);
    grid->addWidget(executedAlgoLabel, 1, 1);

    grid->addWidget(makeHeader("Moves (Steps):"), 2, 0);
    movesLabel = new QLabel("-", this);
    movesLabel->setProperty("role", "value");
    grid->addWidget(movesLabel, 2, 1);

    grid->addWidget(makeHeader("Total Cost:"), 3, 0);
    costLabel = new QLabel("-", this);
    costLabel->setProperty("role", "value");
    grid->addWidget(costLabel, 3, 1);

    grid->addWidget(makeHeader("Cells Visited:"), 4, 0);
    exploredLabel = new QLabel("-", this);
    exploredLabel->setProperty("role", "value");
    grid->addWidget(exploredLabel, 4, 1);

    grid->addWidget(makeHeader("Stored Route ID:"), 5, 0);
    routeIdLabel = new QLabel("-", this);
    routeIdLabel->setProperty("role", "value");
    grid->addWidget(routeIdLabel, 5, 1);

    resultVBox->addLayout(grid);

    // Explanation Note
    explanationLabel = new QLabel("Select an algorithm and run or animate to view execution details.", this);
    explanationLabel->setObjectName("explanationLabel");
    explanationLabel->setWordWrap(true);
    resultVBox->addWidget(explanationLabel);

    mainLayout->addWidget(resultGroup);

    // 2. Legend Group
    mainLayout->addWidget(createLegendWidget());

    mainLayout->addStretch();
}

QWidget* ResultsPanel::createLegendWidget()
{
    QGroupBox *legendGroup = new QGroupBox("Legend", this);
    QVBoxLayout *legendVBox = new QVBoxLayout(legendGroup);
    legendVBox->setContentsMargins(12, 16, 12, 10);
    legendVBox->setSpacing(6);

    QGridLayout *legendGrid = new QGridLayout();
    legendGrid->setHorizontalSpacing(10);
    legendGrid->setVerticalSpacing(6);

    auto addLegendItem = [legendGrid, this](int row, int col, const QString &symbol, const char *cellKind, const QString &text) {
        QHBoxLayout *itemBox = new QHBoxLayout();
        itemBox->setSpacing(6);

        QLabel *symLabel = new QLabel(symbol, this);
        symLabel->setFixedSize(19, 19);
        symLabel->setAlignment(Qt::AlignCenter);
        symLabel->setProperty("role", "legendSymbol");
        symLabel->setProperty("cellKind", cellKind);
        repolishWidget(symLabel);

        QLabel *descLabel = new QLabel(text, this);
        descLabel->setProperty("role", "caption");

        itemBox->addWidget(symLabel);
        itemBox->addWidget(descLabel);
        itemBox->addStretch();

        legendGrid->addLayout(itemBox, row, col);
    };

    // Col 0
    addLegendItem(0, 0, "S", "source", "Source (Cost 1)");
    addLegendItem(1, 0, "D", "dest", "Destination");
    addLegendItem(2, 0, "C", "checkpoint", "Checkpoint");
    addLegendItem(3, 0, "#", "wall", "Wall (Blocked)");
    addLegendItem(4, 0, ".", "normal", "Normal (Cost 1)");

    // Col 1
    addLegendItem(0, 1, "2", "difficult", "Difficult (Cost 2)");
    addLegendItem(1, 1, "5", "hazard", "Hazard (Cost 5)");
    addLegendItem(2, 1, "*", "path", "Final Route");
    addLegendItem(3, 1, "~", "visited", "Visited Cell");

    legendVBox->addLayout(legendGrid);
    return legendGroup;
}

void ResultsPanel::setSelectedAlgorithm(AlgorithmType algo)
{
    selectedAlgo = algo;
    selectedAlgoLabel->setText(getAlgorithmName(algo));

    if (hasExecuted && selectedAlgo != lastExecutedAlgo)
    {
        statusBadge->setText("Ready (Selection Changed)");
        statusBadge->setProperty("status", "changed");
        repolishWidget(statusBadge);
        explanationLabel->setText(QString("Algorithm changed to %1. Click Run or Animate to execute. Displayed metrics belong to previous %2 run.")
                                      .arg(getAlgorithmName(algo)).arg(getAlgorithmName(lastExecutedAlgo)));
    }
}

void ResultsPanel::displayResult(const AlgorithmResult &result, int latestRouteId)
{
    hasExecuted = true;
    lastExecutedAlgo = result.algorithm;
    executedAlgoLabel->setText(getAlgorithmName(result.algorithm));
    executedAlgoLabel->setProperty("state", "done");
    repolishWidget(executedAlgoLabel);

    if (result.found)
    {
        statusBadge->setText("Route Found");
        statusBadge->setProperty("status", "found");
        repolishWidget(statusBadge);

        movesLabel->setText(QString::number(result.moves));
        costLabel->setText(QString::number(result.totalCost));
        exploredLabel->setText(result.exploredCount >= 0 ? QString::number(result.exploredCount) : "-");

        if (latestRouteId > 0)
            routeIdLabel->setText(QString("#%1").arg(latestRouteId));
        else
            routeIdLabel->setText("-");

        if (!result.statusMessage.empty() && result.exploredCount < 0)
        {
            explanationLabel->setText(QString::fromStdString(result.statusMessage));
        }
        else if (result.algorithm == AlgorithmType::BFS)
        {
            explanationLabel->setText("BFS explores layer by layer and guarantees the minimum number of moves in an unweighted graph.");
        }
        else if (result.algorithm == AlgorithmType::Dijkstra)
        {
            explanationLabel->setText("Dijkstra extracts the minimum-cost unvisited vertex via priority queue, guaranteeing the minimum weighted cost.");
        }
        else
        {
            explanationLabel->setText("DFS explores deep along each branch before backtracking. It confirms reachability without guaranteeing a shortest path.");
        }
    }
    else
    {
        statusBadge->setText("No Path Found");
        statusBadge->setProperty("status", "error");
        repolishWidget(statusBadge);

        movesLabel->setText("N/A");
        costLabel->setText("N/A");
        exploredLabel->setText(QString::number(result.exploredCount));
        routeIdLabel->setText("-");
        explanationLabel->setText(QString::fromStdString(result.statusMessage.empty() ? "Destination is unreachable." : result.statusMessage));
    }
}

void ResultsPanel::setRunningStatus(AlgorithmType algo)
{
    lastExecutedAlgo = algo;
    executedAlgoLabel->setText(getAlgorithmName(algo));
    executedAlgoLabel->setProperty("state", "running");
    repolishWidget(executedAlgoLabel);

    statusBadge->setText("Exploring...");
    statusBadge->setProperty("status", "running");
    repolishWidget(statusBadge);

    movesLabel->setText("...");
    costLabel->setText("...");
    exploredLabel->setText("...");
    routeIdLabel->setText("-");
    explanationLabel->setText("Replaying algorithm exploration steps...");
}

void ResultsPanel::reset()
{
    hasExecuted = false;
    statusBadge->setText("Ready to Run");
    statusBadge->setProperty("status", "ready");
    repolishWidget(statusBadge);

    executedAlgoLabel->setText("None (Not Run)");
    executedAlgoLabel->setProperty("state", "idle");
    repolishWidget(executedAlgoLabel);

    movesLabel->setText("-");
    costLabel->setText("-");
    exploredLabel->setText("-");
    routeIdLabel->setText("-");
    explanationLabel->setText("Select an algorithm and run or animate to view execution details.");
}
