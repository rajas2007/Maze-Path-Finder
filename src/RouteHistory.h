#ifndef ROUTE_HISTORY_H
#define ROUTE_HISTORY_H

#include <string>
#include <vector>

struct RouteNode
{
    int routeId;
    std::vector<int> path;
    int moves;
    int totalCost;
    std::string algorithm;
    RouteNode *next;
};

struct RouteSnapshot
{
    int routeId = 0;
    std::vector<int> path;
    int moves = 0;
    int totalCost = 0;
    std::string algorithm;
};

class RouteHistory
{
private:
    RouteNode *head;

    void copyFrom(const RouteHistory &other);

public:
    RouteHistory();
    ~RouteHistory();
    RouteHistory(const RouteHistory &other);
    RouteHistory& operator=(const RouteHistory &other);

    void clear();

    void addRoute(int routeId, std::vector<int> path, int moves,
                  int totalCost, std::string algorithm);

    void displayHistory() const;
    int getCount() const;

    std::vector<RouteSnapshot> getSnapshot() const;
    const RouteNode* getHead() const;
};

#endif // ROUTE_HISTORY_H
