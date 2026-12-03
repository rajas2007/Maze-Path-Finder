#ifndef ROUTE_HASH_H
#define ROUTE_HASH_H

#include <string>
#include <vector>

struct HashEntry
{
    int routeId;
    std::string algorithm;
    int cost;
    bool occupied;

    HashEntry()
    {
        routeId = -1;
        algorithm = "";
        cost = 0;
        occupied = false;
    }
};

struct HashLookupResult
{
    bool found = false;
    int routeId = -1;
    std::string algorithm;
    int cost = 0;
    int slotIndex = -1;
    int probes = 0;
};

class RouteHash
{
private:
    static const int TABLE_SIZE = 10;
    HashEntry table[TABLE_SIZE];

    int hashFunction(int key) const;

public:
    RouteHash();

    bool insert(int routeId, const std::string &algorithm, int cost);
    HashLookupResult find(int routeId) const;

    void search(int routeId);
    void display() const;

    std::vector<HashEntry> getSlots() const;
    int getCapacity() const { return TABLE_SIZE; }
    int getOccupiedCount() const;
    void clear();
};

#endif // ROUTE_HASH_H
