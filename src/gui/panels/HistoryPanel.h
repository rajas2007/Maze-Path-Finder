#ifndef HISTORY_PANEL_H
#define HISTORY_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QLabel>
#include <QPushButton>
#include <QTextEdit>
#include "RouteHistory.h"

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
    void onReplayClicked();

private:
    QLabel *countLabel;
    QTextEdit *chainVisualizer;
    QTableWidget *routesTable;
    QPushButton *btnReplay;

    std::vector<RouteSnapshot> storedRoutes;
};

#endif // HISTORY_PANEL_H
