#ifndef SORTING_PANEL_H
#define SORTING_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLabel>
#include <vector>
#include "RouteSorter.h"

class SortingPanel : public QWidget
{
    Q_OBJECT

public:
    explicit SortingPanel(QWidget *parent = nullptr);

    void setRoutes(const std::vector<RouteRecord> &routes);

private slots:
    void onSortByCostClicked();
    void onSortByMovesClicked();
    void onResetOrderClicked();

private:
    RouteSorter sorter;
    std::vector<RouteRecord> originalRoutes;
    std::vector<RouteRecord> currentRoutes;

    QTableWidget *table;
    QLabel *statusLabel;
    QPushButton *btnSortCost;
    QPushButton *btnSortMoves;
    QPushButton *btnReset;

    void updateTable();
};

#endif // SORTING_PANEL_H
