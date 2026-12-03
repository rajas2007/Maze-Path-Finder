#ifndef MAZE_H
#define MAZE_H

#include <vector>
#include "MazeTypes.h"

struct Point
{
    int row;
    int col;

    bool operator==(const Point &other) const
    {
        return row == other.row && col == other.col;
    }
    bool operator!=(const Point &other) const
    {
        return !(*this == other);
    }
};

class Maze
{
private:
    std::vector<std::vector<int>> grid;
    std::vector<std::vector<bool>> pathOverlay;

    int rows;
    int cols;

    Point source;
    Point destination;

public:
    Maze(int r = 7, int c = 7);

    void createSampleMaze();
    void display();

    Point getSource() const;
    Point getDestination() const;
    void setSource(Point p);
    void setDestination(Point p);

    int getRows() const;
    int getCols() const;

    bool isValid(int row, int col) const;
    bool isWalkable(int row, int col) const;

    int getCell(int row, int col) const;
    void setCell(int row, int col, int value);
    CellType getCellType(int row, int col) const;
    int getCellCost(int row, int col) const;

    void markPath(const std::vector<int> &path);
    void clearOverlay();
    const std::vector<std::vector<bool>>& getPathOverlay() const;

    const std::vector<std::vector<int>>& getGrid() const;
    void setGrid(const std::vector<std::vector<int>>& newGrid, Point src, Point dst);
};

#endif // MAZE_H
