#include <iostream>
#include "RouteBST.h"

using namespace std;

RouteBST::RouteBST()
{
    root = nullptr;
}

RouteBST::~RouteBST()
{
    destroyTree(root);
    root = nullptr;
}

void RouteBST::destroyTree(BSTNode *node)
{
    if (node != nullptr)
    {
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }
}

BSTNode* RouteBST::copyTree(const BSTNode *node)
{
    if (node == nullptr)
        return nullptr;

    BSTNode *newNode = new BSTNode;
    newNode->routeId = node->routeId;
    newNode->cost = node->cost;
    newNode->algorithm = node->algorithm;
    newNode->left = copyTree(node->left);
    newNode->right = copyTree(node->right);
    return newNode;
}

RouteBST::RouteBST(const RouteBST &other)
{
    root = copyTree(other.root);
}

RouteBST& RouteBST::operator=(const RouteBST &other)
{
    if (this != &other)
    {
        destroyTree(root);
        root = copyTree(other.root);
    }
    return *this;
}

void RouteBST::clear()
{
    destroyTree(root);
    root = nullptr;
}

BSTNode* RouteBST::insertNode(BSTNode *node,
                              int routeId,
                              int cost,
                              const string &algorithm)
{
    if (node == nullptr)
    {
        BSTNode *newNode = new BSTNode;
        newNode->routeId = routeId;
        newNode->cost = cost;
        newNode->algorithm = algorithm;
        newNode->left = nullptr;
        newNode->right = nullptr;
        return newNode;
    }

    if (routeId < node->routeId)
    {
        node->left = insertNode(node->left, routeId, cost, algorithm);
    }
    else if (routeId > node->routeId)
    {
        node->right = insertNode(node->right, routeId, cost, algorithm);
    }
    else
    {
        // Update existing node with same routeId
        node->cost = cost;
        node->algorithm = algorithm;
    }

    return node;
}

void RouteBST::insert(int routeId, int cost, const string &algorithm)
{
    root = insertNode(root, routeId, cost, algorithm);
}

void RouteBST::inorderHelper(BSTNode *node, vector<BSTNodeData> &result, int depth) const
{
    if (node == nullptr)
        return;

    inorderHelper(node->left, result, depth + 1);

    BSTNodeData item;
    item.routeId = node->routeId;
    item.cost = node->cost;
    item.algorithm = node->algorithm;
    item.depth = depth;
    result.push_back(item);

    inorderHelper(node->right, result, depth + 1);
}

void RouteBST::display() const
{
    cout << endl;
    cout << "========== BST ROUTES ==========" << endl;

    vector<BSTNodeData> nodes = getInOrder();
    for (const auto &node : nodes)
    {
        cout << "Route ID: " << node.routeId
             << " | Algorithm: " << node.algorithm
             << " | Cost: " << node.cost
             << endl;
    }
}

BSTSearchResult RouteBST::find(int routeId) const
{
    BSTSearchResult res;
    BSTNode *curr = root;

    while (curr != nullptr)
    {
        res.searchPath.push_back(curr->routeId);

        if (curr->routeId == routeId)
        {
            res.found = true;
            res.routeId = curr->routeId;
            res.cost = curr->cost;
            res.algorithm = curr->algorithm;
            return res;
        }

        if (routeId < curr->routeId)
        {
            curr = curr->left;
        }
        else
        {
            curr = curr->right;
        }
    }

    res.found = false;
    return res;
}

void RouteBST::search(int routeId)
{
    BSTSearchResult res = find(routeId);

    if (res.found)
    {
        cout << endl;
        cout << "Route found in BST!" << endl;
        cout << "Route ID: " << res.routeId << endl;
        cout << "Algorithm: " << res.algorithm << endl;
        cout << "Cost: " << res.cost << endl;
        cout << "Search Path: ";
        for (size_t i = 0; i < res.searchPath.size(); i++)
        {
            cout << res.searchPath[i];
            if (i + 1 < res.searchPath.size())
                cout << " -> ";
        }
        cout << endl;
    }
    else
    {
        cout << endl;
        cout << "Route not found in BST." << endl;
    }
}

vector<BSTNodeData> RouteBST::getInOrder() const
{
    vector<BSTNodeData> result;
    inorderHelper(root, result, 0);
    return result;
}

void RouteBST::collectVisualNodes(BSTNode *node, vector<BSTVisualNode> &nodes, int depth) const
{
    if (node == nullptr)
        return;

    BSTVisualNode vNode;
    vNode.routeId = node->routeId;
    vNode.cost = node->cost;
    vNode.algorithm = node->algorithm;
    vNode.depth = depth;
    vNode.leftChildId = (node->left != nullptr) ? node->left->routeId : -1;
    vNode.rightChildId = (node->right != nullptr) ? node->right->routeId : -1;
    nodes.push_back(vNode);

    collectVisualNodes(node->left, nodes, depth + 1);
    collectVisualNodes(node->right, nodes, depth + 1);
}

vector<BSTVisualNode> RouteBST::getVisualNodes() const
{
    vector<BSTVisualNode> nodes;
    collectVisualNodes(root, nodes, 0);
    return nodes;
}

int RouteBST::countNodes(BSTNode *node) const
{
    if (node == nullptr)
        return 0;
    return 1 + countNodes(node->left) + countNodes(node->right);
}

int RouteBST::getCount() const
{
    return countNodes(root);
}

const BSTNode* RouteBST::getRoot() const
{
    return root;
}
