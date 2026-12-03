#include <iostream>
#include "RouteHash.h"

using namespace std;

RouteHash::RouteHash()
{
    clear();
}

void RouteHash::clear()
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        table[i] = HashEntry();
    }
}

int RouteHash::hashFunction(int key) const
{
    int index = key % TABLE_SIZE;
    if (index < 0)
        index += TABLE_SIZE;
    return index;
}

bool RouteHash::insert(int routeId, const string &algorithm, int cost)
{
    int index = hashFunction(routeId);
    int start = index;

    while (table[index].occupied)
    {
        // If routeId already exists, update or move to next
        if (table[index].routeId == routeId)
        {
            table[index].algorithm = algorithm;
            table[index].cost = cost;
            return true;
        }

        index = (index + 1) % TABLE_SIZE;

        if (index == start)
        {
            cout << "Hash table is full." << endl;
            return false;
        }
    }

    table[index].routeId = routeId;
    table[index].algorithm = algorithm;
    table[index].cost = cost;
    table[index].occupied = true;
    return true;
}

HashLookupResult RouteHash::find(int routeId) const
{
    HashLookupResult res;
    int index = hashFunction(routeId);
    int start = index;
    int probes = 0;

    while (table[index].occupied)
    {
        probes++;
        if (table[index].routeId == routeId)
        {
            res.found = true;
            res.routeId = table[index].routeId;
            res.algorithm = table[index].algorithm;
            res.cost = table[index].cost;
            res.slotIndex = index;
            res.probes = probes;
            return res;
        }

        index = (index + 1) % TABLE_SIZE;
        if (index == start)
            break;
    }

    res.found = false;
    res.slotIndex = -1;
    res.probes = probes;
    return res;
}

void RouteHash::search(int routeId)
{
    HashLookupResult res = find(routeId);

    if (res.found)
    {
        cout << endl;
        cout << "Route found in Hash Table!" << endl;
        cout << "Route ID: " << res.routeId << endl;
        cout << "Algorithm: " << res.algorithm << endl;
        cout << "Cost: " << res.cost << endl;
        cout << "Slot Index: " << res.slotIndex << " (probes: " << res.probes << ")" << endl;
    }
    else
    {
        cout << endl;
        cout << "Route not found." << endl;
    }
}

void RouteHash::display() const
{
    cout << endl;
    cout << "========== HASH TABLE ==========" << endl;

    for (int i = 0; i < TABLE_SIZE; i++)
    {
        cout << "Index " << i << ": ";

        if (table[i].occupied)
        {
            cout << "Route " << table[i].routeId
                 << " | "
                 << table[i].algorithm
                 << " | Cost "
                 << table[i].cost;
        }
        else
        {
            cout << "Empty";
        }

        cout << endl;
    }
}

vector<HashEntry> RouteHash::getSlots() const
{
    vector<HashEntry> slots(TABLE_SIZE);
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        slots[i] = table[i];
    }
    return slots;
}

int RouteHash::getOccupiedCount() const
{
    int count = 0;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        if (table[i].occupied)
            count++;
    }
    return count;
}
