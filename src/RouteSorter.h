#ifndef ROUTE_SORTER_H
#define ROUTE_SORTER_H

#include <vector>
#include <string>

struct RouteRecord
{
    int routeId = 0;
    std::string algorithm;
    int moves = 0;
    int cost = 0;
};

class RouteSorter
{
private:
    void merge(std::vector<RouteRecord> &routes, int left, int mid, int right);
    void mergeSort(std::vector<RouteRecord> &routes, int left, int right);

    int partition(std::vector<RouteRecord> &routes, int low, int high);
    void quickSort(std::vector<RouteRecord> &routes, int low, int high);

public:
    void sortByCost(std::vector<RouteRecord> &routes);
    void sortByMoves(std::vector<RouteRecord> &routes);

    void display(const std::vector<RouteRecord> &routes) const;
};

#endif // ROUTE_SORTER_H
