#ifndef ROUTE_BST_H
#define ROUTE_BST_H

#include <string>
#include <vector>

struct BSTNode
{
    int routeId;
    int cost;
    std::string algorithm;

    BSTNode *left;
    BSTNode *right;
};

struct BSTSearchResult
{
    bool found = false;
    int routeId = -1;
    int cost = 0;
    std::string algorithm;
    std::vector<int> searchPath;
};

struct BSTNodeData
{
    int routeId = -1;
    int cost = 0;
    std::string algorithm;
    int depth = 0;
};

struct BSTVisualNode
{
    int routeId = -1;
    int cost = 0;
    std::string algorithm;
    int leftChildId = -1;
    int rightChildId = -1;
    int depth = 0;
};

class RouteBST
{
private:
    BSTNode *root;

    BSTNode* insertNode(BSTNode *node,
                        int routeId,
                        int cost,
                        const std::string &algorithm);

    void inorderHelper(BSTNode *node, std::vector<BSTNodeData> &result, int depth) const;
    void collectVisualNodes(BSTNode *node, std::vector<BSTVisualNode> &nodes, int depth) const;
    void destroyTree(BSTNode *node);
    BSTNode* copyTree(const BSTNode *node);
    int countNodes(BSTNode *node) const;

public:
    RouteBST();
    ~RouteBST();
    RouteBST(const RouteBST &other);
    RouteBST& operator=(const RouteBST &other);

    void insert(int routeId, int cost, const std::string &algorithm);
    BSTSearchResult find(int routeId) const;
    void search(int routeId);
    void display() const;

    std::vector<BSTNodeData> getInOrder() const;
    std::vector<BSTVisualNode> getVisualNodes() const;
    int getCount() const;
    const BSTNode* getRoot() const;
    void clear();
};

#endif // ROUTE_BST_H
