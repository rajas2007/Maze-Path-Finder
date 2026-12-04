#ifndef MAZE_WIDGET_H
#define MAZE_WIDGET_H

#include <QWidget>
#include <QTimer>
#include <QElapsedTimer>
#include <QHash>
#include <vector>
#include <set>
#include <map>
#include "Maze.h"
#include "MazeTypes.h"

class MazeWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MazeWidget(QWidget *parent = nullptr);

    void setMaze(const Maze &m);
    const Maze& getMaze() const { return maze; }
    void setCompactMode(bool compact);

    void clearAnimationState();
    void setVisitedCells(const std::vector<int> &visitedOrder);
    void addVisitedCell(int vertex);
    void setCurrentCell(int vertex);
    void setFinalPath(const std::vector<int> &path);
    void setCellDistance(int vertex, int dist);

signals:
    void cellClicked(int vertex, int row, int col);
    void cellHovered(int vertex, int row, int col);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

private slots:
    void onAnimationTick();

private:
    Maze maze;
    std::vector<int> visitedSequence;
    std::set<int> visitedSet;
    std::vector<int> finalPath;
    std::set<int> pathSet;
    std::map<int, int> distanceMap;
    int currentActiveVertex;
    int hoveredVertex;
    bool compactMode;

    // 60 FPS visual interpolation state
    QTimer *visualTimer;
    QElapsedTimer visualClock;
    QHash<int, qint64> cellAnimStartMs;
    qreal cellPopDurationMs;
    qreal cellCoolDurationMs;
    bool pathAnimActive;
    qint64 pathAnimStartMs;
    qreal pathAnimDurationMs;
    qreal pathDrawProgress;

    void startVisualLoopIfNeeded();
    QRect getCellRect(int row, int col) const;
    int vertexAtPoint(const QPoint &pt) const;
};

#endif // MAZE_WIDGET_H
