#ifndef BST_PANEL_H
#define BST_PANEL_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QPointF>
#include <map>
#include "RouteBST.h"

class BSTCanvas : public QWidget
{
    Q_OBJECT
public:
    explicit BSTCanvas(QWidget *parent = nullptr);
    void setTree(const RouteBST &bst, const std::vector<int> &highlightedPath = {});

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize sizeHint() const override;

private:
    RouteBST currentBST;
    std::vector<int> searchPath;

    struct TreeLayout {
        std::map<const BSTNode *, QPointF> positions;
        QRectF bounds;
    };

    TreeLayout computeLayout(const BSTNode *root) const;
    void assignInOrderPositions(const BSTNode *node, int depth, int &nextRank,
                                TreeLayout &layout) const;
    void drawEdges(QPainter &p, const BSTNode *node, const TreeLayout &layout) const;
    void drawNodes(QPainter &p, const BSTNode *node, const TreeLayout &layout) const;
};

class BSTPanel : public QWidget
{
    Q_OBJECT

public:
    explicit BSTPanel(QWidget *parent = nullptr);

    void updateBST(const RouteBST &bst);

private slots:
    void onSearchClicked();

private:
    RouteBST currentBST;

    QLabel *countLabel;
    BSTCanvas *treeCanvas;
    QTableWidget *inOrderTable;
    QLineEdit *searchLineEdit;
    QPushButton *btnSearch;
    QLabel *searchResultLabel;

    void populateInOrderTable();
};

#endif // BST_PANEL_H
