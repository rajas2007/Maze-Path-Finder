#include <iostream>
#include "RouteHistory.h"

using namespace std;

RouteHistory::RouteHistory()
{
    head = nullptr;
}

RouteHistory::~RouteHistory()
{
    clear();
}

void RouteHistory::clear()
{
    RouteNode *curr = head;
    while (curr != nullptr)
    {
        RouteNode *next = curr->next;
        delete curr;
        curr = next;
    }
    head = nullptr;
}

void RouteHistory::copyFrom(const RouteHistory &other)
{
    clear();
    RouteNode *curr = other.head;
    while (curr != nullptr)
    {
        addRoute(curr->routeId, curr->path, curr->moves, curr->totalCost, curr->algorithm);
        curr = curr->next;
    }
}

RouteHistory::RouteHistory(const RouteHistory &other)
{
    head = nullptr;
    copyFrom(other);
}

RouteHistory& RouteHistory::operator=(const RouteHistory &other)
{
    if (this != &other)
    {
        copyFrom(other);
    }
    return *this;
}

void RouteHistory::addRoute(int routeId, vector<int> path, int moves,
                            int totalCost, string algorithm)
{
    RouteNode *newNode = new RouteNode;

    newNode->routeId = routeId;
    newNode->path = path;
    newNode->moves = moves;
    newNode->totalCost = totalCost;
    newNode->algorithm = algorithm;
    newNode->next = nullptr;

    if (head == nullptr)
    {
        head = newNode;
    }
    else
    {
        RouteNode *temp = head;

        while (temp->next != nullptr)
        {
            temp = temp->next;
        }

        temp->next = newNode;
    }
}

void RouteHistory::displayHistory() const
{
    if (head == nullptr)
    {
        cout << endl;
        cout << "No route history available." << endl;
        return;
    }

    RouteNode *temp = head;

    cout << endl;
    cout << "========== ROUTE HISTORY ==========" << endl;

    while (temp != nullptr)
    {
        cout << endl;
        cout << "Route ID: " << temp->routeId << endl;
        cout << "Algorithm: " << temp->algorithm << endl;
        cout << "Moves: " << temp->moves << endl;
        cout << "Total Cost: " << temp->totalCost << endl;

        cout << "Path: ";

        for (size_t i = 0; i < temp->path.size(); i++)
        {
            cout << temp->path[i];

            if (i != temp->path.size() - 1)
                cout << " -> ";
        }

        cout << endl;

        temp = temp->next;
    }
}

int RouteHistory::getCount() const
{
    int count = 0;
    RouteNode *temp = head;

    while (temp != nullptr)
    {
        count++;
        temp = temp->next;
    }

    return count;
}

vector<RouteSnapshot> RouteHistory::getSnapshot() const
{
    vector<RouteSnapshot> snapshot;
    RouteNode *curr = head;
    while (curr != nullptr)
    {
        RouteSnapshot item;
        item.routeId = curr->routeId;
        item.path = curr->path;
        item.moves = curr->moves;
        item.totalCost = curr->totalCost;
        item.algorithm = curr->algorithm;
        snapshot.push_back(item);

        curr = curr->next;
    }
    return snapshot;
}

const RouteNode* RouteHistory::getHead() const
{
    return head;
}
