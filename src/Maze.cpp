#include <iostream>
#include "Maze.h"

using namespace std;

Maze::Maze(int r, int c)
{
    rows = (r > 0) ? r : 7;
    cols = (c > 0) ? c : 7;

    grid.assign(rows, vector<int>(cols, 0));
    pathOverlay.assign(rows, vector<bool>(cols, false));

    source = {0, 0};
    destination = {rows - 1, cols - 1};
}

void Maze::createSampleMaze()
{
    grid = {
        {2, 0, 6, 1, 0, 0, 0},
        {1, 1, 6, 1, 0, 1, 0},
        {0, 0, 0, 0, 6, 1, 0},
        {0, 1, 1, 1, 6, 1, 0},
        {0, 0, 0, 0, 7, 0, 0},
        {0, 1, 1, 1, 1, 1, 0},
        {0, 0, 0, 0, 0, 0, 3}
    };

    rows = 7;
    cols = 7;

    pathOverlay.assign(rows, vector<bool>(cols, false));

    source = {0, 0};
    destination = {6, 6};
}

void Maze::display()
{
    cout << endl;
    cout << "========== MAZE ==========" << endl;

    for (int i = 0; i < rows; i++)
    {
        for (int j = 0; j < cols; j++)
        {
            if (pathOverlay[i][j] &&
                !(i == source.row && j == source.col) &&
                !(i == destination.row && j == destination.col))
            {
                cout << "* ";
            }
            else if (grid[i][j] == 0)
            {
                cout << ". ";
            }
            else if (grid[i][j] == 1)
            {
                cout << "# ";
            }
            else if (grid[i][j] == 2)
            {
                cout << "S ";
            }
            else if (grid[i][j] == 3)
            {
                cout << "D ";
            }
            else if (grid[i][j] == 4)
            {
                cout << "C ";
            }
            else if (grid[i][j] == 6)
            {
                cout << "2 ";
            }
            else if (grid[i][j] == 7)
            {
                cout << "5 ";
            }
        }

        cout << endl;
    }

    cout << endl;
    cout << "S = Source" << endl;
    cout << "D = Destination" << endl;
    cout << "C = Checkpoint" << endl;
    cout << "# = Wall" << endl;
    cout << ". = Normal Path (Cost 1)" << endl;
    cout << "2 = Difficult Path (Cost 2)" << endl;
    cout << "5 = Hazard Path (Cost 5)" << endl;
    cout << "* = Route Path" << endl;
}

void Maze::markPath(const vector<int> &path)
{
    pathOverlay.assign(rows, vector<bool>(cols, false));

    for (int vertex : path)
    {
        if (cols <= 0) continue;
        int row = vertex / cols;
        int col = vertex % cols;

        if (isValid(row, col))
        {
            pathOverlay[row][col] = true;
        }
    }
}

void Maze::clearOverlay()
{
    pathOverlay.assign(rows, vector<bool>(cols, false));
}

const vector<vector<bool>>& Maze::getPathOverlay() const
{
    return pathOverlay;
}

Point Maze::getSource() const
{
    return source;
}

Point Maze::getDestination() const
{
    return destination;
}

void Maze::setSource(Point p)
{
    if (isValid(p.row, p.col))
    {
        source = p;
    }
}

void Maze::setDestination(Point p)
{
    if (isValid(p.row, p.col))
    {
        destination = p;
    }
}

int Maze::getRows() const
{
    return rows;
}

int Maze::getCols() const
{
    return cols;
}

bool Maze::isValid(int row, int col) const
{
    return row >= 0 && row < rows && col >= 0 && col < cols;
}

bool Maze::isWalkable(int row, int col) const
{
    if (!isValid(row, col))
        return false;
    return grid[row][col] != 1; // 1 is wall
}

int Maze::getCell(int row, int col) const
{
    if (!isValid(row, col))
        return 1; // treat out-of-bounds as wall
    return grid[row][col];
}

void Maze::setCell(int row, int col, int value)
{
    if (isValid(row, col))
    {
        grid[row][col] = value;
    }
}

CellType Maze::getCellType(int row, int col) const
{
    return intToCellType(getCell(row, col));
}

int Maze::getCellCost(int row, int col) const
{
    if (!isValid(row, col))
        return 1;

    int cell = grid[row][col];

    if (cell == 0 || cell == 2 || cell == 3 || cell == 4)
        return 1;

    if (cell == 6)
        return 2;

    if (cell == 7)
        return 5;

    return 1;
}

const vector<vector<int>>& Maze::getGrid() const
{
    return grid;
}

void Maze::setGrid(const vector<vector<int>>& newGrid, Point src, Point dst)
{
    grid = newGrid;
    rows = static_cast<int>(grid.size());
    cols = rows > 0 ? static_cast<int>(grid[0].size()) : 0;
    pathOverlay.assign(rows, vector<bool>(cols, false));
    source = src;
    destination = dst;
}
