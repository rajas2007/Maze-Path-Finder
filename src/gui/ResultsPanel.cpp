#include "ResultsPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QFrame>
#include <QStyle>
#include <QVariant>
#include <algorithm>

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
    v->setContentsMargins(12, 8, 10, 8);
    v->setSpacing(2);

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
    mainLayout->setSpacing(10);

    // 1. Execution Telemetry Card
    QFrame *resultCard = new QFrame(this);
    resultCard->setProperty("role", "card");
    QVBoxLayout *resultVBox = new QVBoxLayout(resultCard);
    resultVBox->setContentsMargins(12, 10, 12, 10);
    resultVBox->setSpacing(8);

    QHBoxLayout *hdrRow = new QHBoxLayout();
    hdrRow->setContentsMargins(0, 0, 0, 0);
    hdrRow->setSpacing(8);

    QLabel *sectionHdr = new QLabel("EXECUTION TELEMETRY", resultCard);
    sectionHdr->setProperty("role", "sectionHeader");

    // Compact Inline Status Pill
    statusBadge = new QLabel(QString::fromUtf8("\xE2\x97\x8F Ready"), resultCard);
    statusBadge->setObjectName("statusBadge");
    statusBadge->setAlignment(Qt::AlignCenter);
    statusBadge->setProperty("status", "ready");
    repolishWidget(statusBadge);

    hdrRow->addWidget(sectionHdr);
    hdrRow->addStretch();
    hdrRow->addWidget(statusBadge);
    resultVBox->addLayout(hdrRow);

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

    // 3. Algorithm Ranking Card (Best -> Worst on current map)
    mainLayout->addWidget(createRankingWidget());
    mainLayout->addStretch();
}

QWidget* ResultsPanel::createLegendWidget()
{
    QFrame *legendCard = new QFrame(this);
    legendCard->setProperty("role", "card");
    QVBoxLayout *legendVBox = new QVBoxLayout(legendCard);
    legendVBox->setContentsMargins(12, 10, 12, 10);
    legendVBox->setSpacing(7);

    QLabel *hdr = new QLabel("MAP LEGEND", legendCard);
    hdr->setProperty("role", "sectionHeader");
    legendVBox->addWidget(hdr);

    QGridLayout *legendGrid = new QGridLayout();
    legendGrid->setHorizontalSpacing(8);
    legendGrid->setVerticalSpacing(5);

    auto addLegendItem = [legendGrid, legendCard](int row, int col, const QString &symbol, const char *cellKind, const QString &text) {
        QHBoxLayout *itemBox = new QHBoxLayout();
        itemBox->setSpacing(5);

        QLabel *symLabel = new QLabel(symbol, legendCard);
        symLabel->setFixedSize(14, 14);
        symLabel->setAlignment(Qt::AlignCenter);
        symLabel->setProperty("role", "legendSymbol");
        symLabel->setProperty("cellKind", cellKind);
        repolishWidget(symLabel);

        QLabel *descLabel = new QLabel(text, legendCard);
        descLabel->setProperty("role", "legendText");

        itemBox->addWidget(symLabel);
        itemBox->addWidget(descLabel);
        itemBox->addStretch();

        legendGrid->addLayout(itemBox, row, col);
    };

    // Compact 3-column grid
    addLegendItem(0, 0, "S", "source", "Source (1)");
    addLegendItem(0, 1, "D", "dest", "Dest");
    addLegendItem(0, 2, "C", "checkpoint", "Checkpoint");

    addLegendItem(1, 0, "#", "wall", "Wall");
    addLegendItem(1, 1, ".", "normal", "Normal (1)");
    addLegendItem(1, 2, "2", "difficult", "Difficult (2)");

    addLegendItem(2, 0, "5", "hazard", "Hazard (5)");
    addLegendItem(2, 1, "*", "path", "Final Route");
    addLegendItem(2, 2, "~", "visited", "Explored");

    legendVBox->addLayout(legendGrid);
    return legendCard;
}

QWidget* ResultsPanel::createRankingWidget()
{
    QFrame *rankCard = new QFrame(this);
    rankCard->setProperty("role", "card");
    QVBoxLayout *rankVBox = new QVBoxLayout(rankCard);
    rankVBox->setContentsMargins(12, 10, 12, 10);
    rankVBox->setSpacing(5);

    QLabel *hdr = new QLabel("ALGORITHM RANKING (BEST \u2192 WORST)", rankCard);
    hdr->setProperty("role", "sectionHeader");
    rankVBox->addWidget(hdr);

    QLabel *criteria = new QLabel("Sorted by Reachable \u2192 Cost \u2192 Moves \u2192 Explored", rankCard);
    criteria->setProperty("role", "dim");
    rankVBox->addWidget(criteria);

    rankRows.clear();
    for (int i = 0; i < 8; ++i)
    {
        QFrame *row = new QFrame(rankCard);
        row->setProperty("role", "rankRow");
        row->setProperty("rankTier", "normal");

        QHBoxLayout *rowLayout = new QHBoxLayout(row);
        rowLayout->setContentsMargins(8, 5, 8, 5);
        rowLayout->setSpacing(8);

        QLabel *badge = new QLabel(QString("#%1").arg(i + 1), row);
        badge->setProperty("role", "rankBadge");
        badge->setProperty("rankTier", "normal");
        badge->setFixedWidth(28);
        badge->setAlignment(Qt::AlignCenter);

        QLabel *name = new QLabel("-", row);
        name->setProperty("role", "rankAlgo");

        QLabel *metric = new QLabel("-", row);
        metric->setProperty("role", "rankMetric");
        metric->setAlignment(Qt::AlignRight | Qt::AlignVCenter);

        rowLayout->addWidget(badge);
        rowLayout->addWidget(name, 1);
        rowLayout->addWidget(metric);

        rankVBox->addWidget(row);
        rankRows.push_back({row, badge, name, metric});
    }

    return rankCard;
}

void ResultsPanel::updateRankings(const std::vector<AlgorithmResult> &allResults)
{
    if (allResults.empty())
        return;

    std::vector<AlgorithmResult> ranked = allResults;
    std::sort(ranked.begin(), ranked.end(), [](const AlgorithmResult &a, const AlgorithmResult &b) {
        if (a.found != b.found)
            return a.found > b.found;
        if (!a.found)
            return a.exploredCount < b.exploredCount;
        if (a.totalCost != b.totalCost)
            return a.totalCost < b.totalCost;
        if (a.moves != b.moves)
            return a.moves < b.moves;
        if (a.exploredCount != b.exploredCount)
            return a.exploredCount < b.exploredCount;
        return a.events.size() < b.events.size();
    });

    const size_t count = std::min(ranked.size(), rankRows.size());
    for (size_t i = 0; i < rankRows.size(); ++i)
    {
        RankRowWidgets &w = rankRows[i];
        if (i >= count)
        {
            w.rowFrame->setVisible(false);
            continue;
        }
        w.rowFrame->setVisible(true);

        const AlgorithmResult &res = ranked[i];
        const char *tier = "normal";
        if (!res.found)
            tier = "low";
        else if (i == 0)
            tier = "gold";
        else if (i <= 2)
            tier = "silver";
        else if (i == count - 1)
            tier = "low";

        w.rowFrame->setProperty("rankTier", tier);
        w.rankLabel->setProperty("rankTier", tier);
        repolishWidget(w.rowFrame);
        repolishWidget(w.rankLabel);

        w.rankLabel->setText(QString("#%1").arg(i + 1));
        w.nameLabel->setText(getAlgorithmName(res.algorithm));

        if (res.found)
        {
            w.metricLabel->setText(QString("C:%1 \u00B7 %2m \u00B7 %3v")
                                       .arg(res.totalCost)
                                       .arg(res.moves)
                                       .arg(res.exploredCount));
            w.rowFrame->setToolTip(
                QString("#%1 %2\nTotal Cost: %3\nMoves: %4\nExplored Cells: %5\nExecution Events: %6")
                    .arg(i + 1)
                    .arg(getAlgorithmName(res.algorithm))
                    .arg(res.totalCost)
                    .arg(res.moves)
                    .arg(res.exploredCount)
                    .arg(res.events.size()));
        }
        else
        {
            w.metricLabel->setText(QString("No Path (%1v)").arg(res.exploredCount));
            w.rowFrame->setToolTip(
                QString("#%1 %2\nDestination unreachable (%3 explored)")
                    .arg(i + 1)
                    .arg(getAlgorithmName(res.algorithm))
                    .arg(res.exploredCount));
        }
    }
}

void ResultsPanel::setSelectedAlgorithm(AlgorithmType algo)
{
    selectedAlgo = algo;
    selectedAlgoLabel->setText(getAlgorithmName(algo));

    if (hasExecuted && selectedAlgo != lastExecutedAlgo)
    {
        statusBadge->setText(QString::fromUtf8("\xE2\x97\x8F Selection Changed"));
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
        statusBadge->setText(QString::fromUtf8("\xE2\x97\x8F Route Found"));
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
        statusBadge->setText(QString::fromUtf8("\xE2\x97\x8F No Path Found"));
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

    statusBadge->setText(QString::fromUtf8("\xE2\x97\x8F Exploring..."));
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
    statusBadge->setText(QString::fromUtf8("\xE2\x97\x8F Ready"));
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
