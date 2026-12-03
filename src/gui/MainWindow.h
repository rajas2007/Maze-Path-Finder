#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QTabWidget>
#include <vector>

#include "Maze.h"
#include "Graph.h"
#include "RouteHistory.h"
#include "RouteHash.h"
#include "RouteBST.h"
#include "RouteSorter.h"

#include "MazeWidget.h"
#include "ControlPanel.h"
#include "ResultsPanel.h"

#include "panels/ComparisonPanel.h"
#include "panels/GraphPanel.h"
#include "panels/HistoryPanel.h"
#include "panels/HashTablePanel.h"
#include "panels/BSTPanel.h"
#include "panels/SortingPanel.h"
#include "panels/StatisticsPanel.h"

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onRunRequested();
    void onAnimateRequested();
    void onStepRequested();
    void onPauseRequested();
    void onStopRequested();
    void onResetRequested();
    void onSpeedChanged(int intervalMs);
    void onAlgorithmChanged(AlgorithmType algo);
    void onMazePresetChanged(int presetIndex);
    void onSaveRouteRequested();

    void onAnimationTimerTick();
    void onCellClicked(int vertex, int row, int col);
    void onShowRouteFromComparison(const AlgorithmResult &result);
    void onReplayRouteFromHistory(const RouteSnapshot &snapshot);
    void onHelpClicked();

private:
    // Core DSA Models
    Maze maze;
    Graph graph;
    RouteHistory routeHistory;
    RouteHash routeHash;
    RouteBST routeBST;
    std::vector<RouteRecord> routeRecords;
    int nextRouteId;

    // Animation playback & save state
    QTimer *animTimer;
    AlgorithmResult activeResult;
    size_t currentEventIndex;
    bool isAnimating;
    bool isPaused;
    bool currentResultSaved;
    int lastSavedRouteId;

    // GUI Components
    MazeWidget *mazeWidget;
    ControlPanel *controlPanel;
    ResultsPanel *resultsPanel;

    QTabWidget *tabWidget;
    ComparisonPanel *comparisonPanel;
    GraphPanel *graphPanel;
    HistoryPanel *historyPanel;
    HashTablePanel *hashTablePanel;
    BSTPanel *bstPanel;
    SortingPanel *sortingPanel;
    StatisticsPanel *statisticsPanel;

    void setupUi();
    void loadPreset(int presetIndex);
    void syncAllPanels();
    void processAlgorithmEvent(const AlgorithmEvent &ev);
    void finalizeCompletedRun();
    bool saveCurrentRoute(bool *hashInsertedOut = nullptr);
};

#endif // MAIN_WINDOW_H
