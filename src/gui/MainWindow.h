#ifndef MAIN_WINDOW_H
#define MAIN_WINDOW_H

#include <QMainWindow>
#include <QTimer>
#include <QTabWidget>
#include <vector>

#include "Maze.h"
#include "Graph.h"
#include "RouteHistory.h"

#include "MazeWidget.h"
#include "ControlPanel.h"
#include "ResultsPanel.h"
#include "AlgorithmGuidePanel.h"

#include "panels/ComparisonPanel.h"
#include "panels/GraphPanel.h"
#include "panels/HistoryPanel.h"
#include "panels/StatisticsPanel.h"

class QLabel;
class QResizeEvent;
class QScrollArea;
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
    void onPreviewRouteFromComparison(const AlgorithmResult &result);
    void onReplayRouteFromHistory(const RouteSnapshot &snapshot);
    void onWorkspaceTabChanged(int index);
    void onHelpClicked();

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    // Core DSA Models
    Maze maze;
    Graph graph;
    RouteHistory routeHistory;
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
    MazeWidget *miniMazeWidget;
    QFrame *miniMazeCard;
    ControlPanel *controlPanel;
    ResultsPanel *resultsPanel;
    QLabel *gridInfoPill;
    QScrollArea *leftRailScroll;
    QScrollArea *resultsScroll;

    QTabWidget *tabWidget;
    ComparisonPanel *comparisonPanel;
    GraphPanel *graphPanel;
    HistoryPanel *historyPanel;
    StatisticsPanel *statisticsPanel;
    AlgorithmGuidePanel *algorithmGuidePanel;

    void setupUi();
    void updateSidebarWidths();
    void loadPreset(int presetIndex);
    void syncAllPanels();
    void syncMazeWidgetsMaze(const Maze &m);
    void clearMazeWidgetsAnimation();
    void setMazeWidgetsVisited(const std::vector<int> &visitedOrder);
    void addMazeWidgetsVisited(int vertex);
    void setMazeWidgetsCurrent(int vertex);
    void setMazeWidgetsFinalPath(const std::vector<int> &path);
    void setMazeWidgetsDistance(int vertex, int dist);
    AlgorithmResult executeAlgorithm(AlgorithmType algo);
    AlgorithmType algorithmFromName(const std::string &name) const;
    void processAlgorithmEvent(const AlgorithmEvent &ev);
    void finalizeCompletedRun();
    bool saveCurrentRoute();
};

#endif // MAIN_WINDOW_H
