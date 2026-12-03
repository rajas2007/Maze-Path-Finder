#include "ResultsPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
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

QFrame* createStatTile(QWidget *parent, const QString &title, const char *accent, QLabel **outValueLabel)
{
    QFrame *tile = new QFrame(parent);
    tile->setProperty("role", "statCard");
    tile->setProperty("accent", accent);
    QVBoxLayout *v = new QVBoxLayout(tile);
    v->setContentsMargins(10, 7, 10, 7);
    v->setSpacing(1);

    QLabel *lbl = new QLabel(title, tile);
    lbl->setProperty("role", "kpiLabel");

    QLabel *val = new QLabel("-", tile);
    val->setProperty("role", "kpiValue");

    v->addWidget(lbl);
    v->addWidget(val);
    *outValueLabel = val;
    return tile;
}
}

ResultsPanel::ResultsPanel(QWidget *parent)
    : QWidget(parent),
      selectedAlgo(AlgorithmType::BFS),
      lastExecutedAlgo(AlgorithmType::BFS),
      hasExecuted(false)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(12);

    // 1. Execution Telemetry Card
    QFrame *resultCard = new QFrame(this);
    resultCard->setProperty("role", "card");
    QVBoxLayout *resultVBox = new QVBoxLayout(resultCard);
    resultVBox->setContentsMargins(14, 12, 14, 12);
    resultVBox->setSpacing(10);

    QLabel *sectionHdr = new QLabel("EXECUTION TELEMETRY", resultCard);
    sectionHdr->setProperty("role", "sectionHeader");
    resultVBox->addWidget(sectionHdr);

    // Status Badge
    statusBadge = new QLabel("Ready to Run", resultCard);
    statusBadge->setObjectName("statusBadge");
    statusBadge->setAlignment(Qt::AlignCenter);
    statusBadge->setProperty("status", "ready");
    repolishWidget(statusBadge);
    resultVBox->addWidget(statusBadge);

    // Selected vs Last Executed Meta Row
    QGridLayout *metaGrid = new QGridLayout();
    metaGrid->setHorizontalSpacing(8);
    metaGrid->setVerticalSpacing(3);

    auto makeCaption = [resultCard](const QString &text) {
        QLabel *lbl = new QLabel(text, resultCard);
        lbl->setProperty("role", "caption");
        return lbl;
    };

    metaGrid->addWidget(makeCaption("Selected:"), 0, 0);
    selectedAlgoLabel = new QLabel("BFS", resultCard);
    selectedAlgoLabel->setProperty("role", "accentValue");
    selectedAlgoLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    metaGrid->addWidget(selectedAlgoLabel, 0, 1);

    metaGrid->addWidget(makeCaption("Executed:"), 1, 0);
    executedAlgoLabel = new QLabel("None (Not Run)", resultCard);
    executedAlgoLabel->setObjectName("executedAlgoLabel");
    executedAlgoLabel->setProperty("state", "idle");
    executedAlgoLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    repolishWidget(executedAlgoLabel);
    metaGrid->addWidget(executedAlgoLabel, 1, 1);

    resultVBox->addLayout(metaGrid);

    // 2x2 KPI Stat Cards
    QGridLayout *kpiGrid = new QGridLayout();
    kpiGrid->setSpacing(7);
    kpiGrid->addWidget(createStatTile(resultCard, "MOVES", "cyan", &movesLabel), 0, 0);
    kpiGrid->addWidget(createStatTile(resultCard, "TOTAL COST", "emerald", &costLabel), 0, 1);
    kpiGrid->addWidget(createStatTile(resultCard, "VISITED", "indigo", &exploredLabel), 1, 0);
    kpiGrid->addWidget(createStatTile(resultCard, "ROUTE ID", "amber", &routeIdLabel), 1, 1);
    resultVBox->addLayout(kpiGrid);

    // Explanation Note
    explanationLabel = new QLabel("Select an algorithm and run or animate to inspect exploration and path metrics.", resultCard);
    explanationLabel->setObjectName("explanationLabel");
    explanationLabel->setWordWrap(true);
    resultVBox->addWidget(explanationLabel);

    mainLayout->addWidget(resultCard);

    // 2. Legend Card
    mainLayout->addWidget(createLegendWidget());
    mainLayout->addStretch();
}

QWidget* ResultsPanel::createLegendWidget()
{
    QFrame *legendCard = new QFrame(this);
    legendCard->setProperty("role", "card");
    QVBoxLayout *legendVBox = new QVBoxLayout(legendCard);
    legendVBox->setContentsMargins(14, 12, 14, 12);
    legendVBox->setSpacing(9);

    QLabel *hdr = new QLabel("MAP LEGEND", legendCard);
    hdr->setProperty("role", "sectionHeader");
    legendVBox->addWidget(hdr);

    QGridLayout *legendGrid = new QGridLayout();
    legendGrid->setHorizontalSpacing(10);
    legendGrid->setVerticalSpacing(5);

    auto addLegendItem = [legendGrid, legendCard](int row, int col, const QString &symbol, const char *cellKind, const QString &text) {
        QHBoxLayout *itemBox = new QHBoxLayout();
        itemBox->setSpacing(7);

        QLabel *symLabel = new QLabel(symbol, legendCard);
        symLabel->setFixedSize(22, 22);
        symLabel->setAlignment(Qt::AlignCenter);
        symLabel->setProperty("role", "legendSymbol");
        symLabel->setProperty("cellKind", cellKind);
        repolishWidget(symLabel);

        QLabel *descLabel = new QLabel(text, legendCard);
        descLabel->setProperty("role", "caption");

        itemBox->addWidget(symLabel);
        itemBox->addWidget(descLabel);
        itemBox->addStretch();

        legendGrid->addLayout(itemBox, row, col);
    };

    // Col 0
    addLegendItem(0, 0, "S", "source", "Source (1)");
    addLegendItem(1, 0, "D", "dest", "Destination");
    addLegendItem(2, 0, "C", "checkpoint", "Checkpoint");
    addLegendItem(3, 0, "#", "wall", "Wall");
    addLegendItem(4, 0, ".", "normal", "Normal (1)");

    // Col 1
    addLegendItem(0, 1, "2", "difficult", "Difficult (2)");
    addLegendItem(1, 1, "5", "hazard", "Hazard (5)");
    addLegendItem(2, 1, "*", "path", "Final Route");
    addLegendItem(3, 1, "~", "visited", "Explored");

    legendVBox->addLayout(legendGrid);
    return legendCard;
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
        explanationLabel->setText(QString("Algorithm changed to %1. Click Run Instant or Animate to execute. Metrics below are from %2.")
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
        else if (result.algorithm == AlgorithmType::AStar)
        {
            explanationLabel->setText("A* minimizes f = g + h using terrain cost g and Manhattan distance h, guaranteeing optimal cost while exploring fewer cells.");
        }
        else if (result.algorithm == AlgorithmType::GreedyBestFirst)
        {
            explanationLabel->setText("Greedy Best-First always expands the cell closest to the goal by Manhattan distance h alone. Fast in open space, but does not guarantee shortest moves or lowest cost.");
        }
        else if (result.algorithm == AlgorithmType::BellmanFord)
        {
            explanationLabel->setText("Bellman-Ford relaxes all directed edges up to V-1 times (stopping early if nothing changes), guaranteeing the minimum weighted cost.");
        }
        else if (result.algorithm == AlgorithmType::IDDFS)
        {
            explanationLabel->setText("Iterative Deepening DFS increases the depth limit each round and only revisits cells at a strictly smaller depth, matching BFS's minimum move count.");
        }
        else if (result.algorithm == AlgorithmType::BidirectionalBFS)
        {
            explanationLabel->setText("Bidirectional BFS expands level by level from both Source and Destination, finishing the current level before picking the best meeting cell with minimum moves.");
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
    explanationLabel->setText("Select an algorithm and run or animate to inspect exploration and path metrics.");
}
