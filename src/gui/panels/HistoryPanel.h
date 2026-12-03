#ifndef HISTORY_PANEL_H
#define HISTORY_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include "RouteHistory.h"
#include "RouteSorter.h"

class HistoryPanel : public QWidget
{
    Q_OBJECT

public:
    explicit HistoryPanel(QWidget *parent = nullptr);

    void updateHistory(const RouteHistory &history);

signals:
    void replayRouteRequested(const RouteSnapshot &snapshot);

private slots:
    void onRowSelected(int row);
    void onRowDoubleClicked(int row, int column);
    void onReplayClicked();
    void onSortByCostClicked();
    void onSortByMovesClicked();
    void onResetOrderClicked();

private:
    QLabel *countLabel;
    QTextEdit *chainVisualizer;
    QTableWidget *routesTable;
    QPushButton *btnReplay;
    QPushButton *btnSortCost;
    QPushButton *btnSortMoves;
    QPushButton *btnResetOrder;

    RouteSorter sorter;
    std::vector<RouteSnapshot> originalRoutes;
    std::vector<RouteSnapshot> displayedRoutes;

    void populateTable();
    void applySortedRecords(const std::vector<RouteRecord> &sortedRecords);
};

#endif // HISTORY_PANEL_H
