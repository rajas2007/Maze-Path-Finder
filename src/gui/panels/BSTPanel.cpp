#include "BSTPanel.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QGroupBox>
#include <QPainter>
#include <QScrollArea>
#include <algorithm>
#include <limits>

namespace {
constexpr qreal kNodeRadius = 17.0;
constexpr qreal kXSpacing = 66.0;
constexpr qreal kYSpacing = 56.0;
constexpr qreal kLabelHalfW = 42.0;
constexpr qreal kLabelBottomPad = 20.0;
constexpr qreal kMinAutoFitScale = 0.65;
}

// --- BST Canvas Widget ---
BSTCanvas::BSTCanvas(QWidget *parent)
    : QWidget(parent)
{
    setMinimumHeight(180);
}

void BSTCanvas::setTree(const RouteBST &bst, const std::vector<int> &highlightedPath)
{
    currentBST = bst;
    searchPath = highlightedPath;

    const BSTNode *root = currentBST.getRoot();
    if (!root)
    {
        setMinimumSize(320, 180);
    }
    else
    {
        TreeLayout layout = computeLayout(root);
        // If tree exceeds readable auto-fit threshold, expand canvas for QScrollArea
        int minScrollW = std::max(320, static_cast<int>(layout.bounds.width() * kMinAutoFitScale) + 32);
        int minScrollH = std::max(180, static_cast<int>(layout.bounds.height() * kMinAutoFitScale) + 24);
        setMinimumSize(minScrollW, minScrollH);
    }

    updateGeometry();
    update();
}

QSize BSTCanvas::sizeHint() const
{
    const BSTNode *root = currentBST.getRoot();
    if (!root)
        return QSize(500, 220);

    TreeLayout layout = computeLayout(root);
    return QSize(std::max(500, static_cast<int>(layout.bounds.width()) + 32),
                 std::max(220, static_cast<int>(layout.bounds.height()) + 24));
}

void BSTCanvas::assignInOrderPositions(const BSTNode *node, int depth, int &nextRank,
                                       TreeLayout &layout) const
{
    if (!node)
        return;

    assignInOrderPositions(node->left, depth + 1, nextRank, layout);

    qreal cx = nextRank * kXSpacing;
    qreal cy = depth * kYSpacing;
    layout.positions[node] = QPointF(cx, cy);
    nextRank++;

    assignInOrderPositions(node->right, depth + 1, nextRank, layout);
}

BSTCanvas::TreeLayout BSTCanvas::computeLayout(const BSTNode *root) const
{
    TreeLayout layout;
    if (!root)
        return layout;

    int nextRank = 0;
    assignInOrderPositions(root, 0, nextRank, layout);

    qreal minX = std::numeric_limits<qreal>::max();
    qreal maxX = std::numeric_limits<qreal>::lowest();
    qreal minY = std::numeric_limits<qreal>::max();
    qreal maxY = std::numeric_limits<qreal>::lowest();

    for (const auto &entry : layout.positions)
    {
        const QPointF &pt = entry.second;
        minX = std::min(minX, pt.x() - kLabelHalfW);
        maxX = std::max(maxX, pt.x() + kLabelHalfW);
        minY = std::min(minY, pt.y() - kNodeRadius - 4.0);
        maxY = std::max(maxY, pt.y() + kNodeRadius + kLabelBottomPad);
    }

    layout.bounds = QRectF(QPointF(minX, minY), QPointF(maxX, maxY));
    return layout;
}

void BSTCanvas::drawEdges(QPainter &p, const BSTNode *node, const TreeLayout &layout) const
{
    if (!node)
        return;

    const QPointF parentPos = layout.positions.at(node);
    auto isStepEdge = [&](const BSTNode *child) -> bool {
        if (!child || searchPath.size() < 2)
            return false;
        for (size_t i = 0; i + 1 < searchPath.size(); ++i)
        {
            if (searchPath[i] == node->routeId && searchPath[i + 1] == child->routeId)
                return true;
        }
        return false;
    };

    auto paintChildEdge = [&](const BSTNode *child) {
        if (!child)
            return;
        const QPointF childPos = layout.positions.at(child);
        if (isStepEdge(child))
        {
            p.setPen(QPen(QColor(56, 189, 248, 75), 5.0, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(parentPos, childPos);
            p.setPen(QPen(QColor(56, 189, 248), 2.2, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(parentPos, childPos);
        }
        else
        {
            p.setPen(QPen(QColor(51, 65, 85), 1.5, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(parentPos, childPos);
        }
    };

    paintChildEdge(node->left);
    paintChildEdge(node->right);

    drawEdges(p, node->left, layout);
    drawEdges(p, node->right, layout);
}

void BSTCanvas::drawNodes(QPainter &p, const BSTNode *node, const TreeLayout &layout) const
{
    if (!node)
        return;

    const QPointF pos = layout.positions.at(node);
    auto it = std::find(searchPath.begin(), searchPath.end(), node->routeId);
    bool inSearchPath = (it != searchPath.end());
    bool isTargetNode = (!searchPath.empty() && node->routeId == searchPath.back() &&
                         searchPath.size() > 0 && currentBST.find(searchPath.back()).found);

    if (isTargetNode)
    {
        // Outer electric-blue focus ring for the searched/found node
        p.setPen(QPen(QColor(56, 189, 248, 130), 3.0));
        p.setBrush(Qt::NoBrush);
        p.drawEllipse(pos, kNodeRadius + 4.0, kNodeRadius + 4.0);

        p.setPen(QPen(QColor(125, 211, 252), 2.0));
        p.setBrush(QColor(37, 99, 235));
    }
    else if (inSearchPath)
    {
        p.setPen(QPen(QColor(56, 189, 248), 1.8));
        p.setBrush(QColor(30, 58, 138));
    }
    else
    {
        p.setPen(QPen(QColor(71, 85, 105), 1.3));
        p.setBrush(QColor(30, 41, 59));
    }

    p.drawEllipse(pos, kNodeRadius, kNodeRadius);

    // Centered routeId typography
    p.setPen(QColor(248, 250, 252));
    p.setFont(QFont("Segoe UI", 9, QFont::Bold));
    QRectF circleRect(pos.x() - kNodeRadius, pos.y() - kNodeRadius, kNodeRadius * 2.0, kNodeRadius * 2.0);
    p.drawText(circleRect, Qt::AlignCenter, QString::number(node->routeId));

    // Under-label (algorithm & cost)
    p.setFont(QFont("Segoe UI", 7, QFont::Medium));
    p.setPen(inSearchPath ? QColor(186, 230, 253) : QColor(148, 163, 184));
    QRectF subRect(pos.x() - kLabelHalfW, pos.y() + kNodeRadius + 2.0, kLabelHalfW * 2.0, 14.0);
    p.drawText(subRect, Qt::AlignCenter,
               QString("%1 (C:%2)").arg(QString::fromStdString(node->algorithm)).arg(node->cost));

    drawNodes(p, node->left, layout);
    drawNodes(p, node->right, layout);
}

void BSTCanvas::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    painter.fillRect(rect(), QColor(2, 6, 23));
    painter.setPen(QPen(QColor(30, 41, 59), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 8, 8);

    const BSTNode *root = currentBST.getRoot();
    if (!root)
    {
        painter.setPen(QColor(100, 116, 139));
        painter.setFont(QFont("Segoe UI", 10));
        painter.drawText(rect(), Qt::AlignCenter, "BST is currently empty. Run algorithms and save routes to populate the tree.");
        return;
    }

    TreeLayout layout = computeLayout(root);
    qreal padX = 16.0;
    qreal padY = 12.0;
    qreal availW = std::max(1.0, static_cast<qreal>(width()) - 2.0 * padX);
    qreal availH = std::max(1.0, static_cast<qreal>(height()) - 2.0 * padY);

    qreal fitScale = std::min(availW / layout.bounds.width(), availH / layout.bounds.height());
    qreal scale = std::clamp(fitScale, kMinAutoFitScale, 1.0);

    qreal drawnW = layout.bounds.width() * scale;
    qreal drawnH = layout.bounds.height() * scale;
    qreal offsetX = padX + std::max(0.0, (availW - drawnW) / 2.0) - layout.bounds.left() * scale;
    qreal offsetY = padY + std::max(0.0, (availH - drawnH) / 2.0) - layout.bounds.top() * scale;

    painter.save();
    painter.translate(offsetX, offsetY);
    painter.scale(scale, scale);

    drawEdges(painter, root, layout);
    drawNodes(painter, root, layout);

    painter.restore();
}

// --- BST Main Panel ---
BSTPanel::BSTPanel(QWidget *parent)
    : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(18, 16, 18, 16);
    mainLayout->setSpacing(12);

    // Header
    QHBoxLayout *header = new QHBoxLayout();
    QLabel *titleLabel = new QLabel("Binary Search Tree (Keyed by Route ID)", this);
    titleLabel->setProperty("role", "panelTitle");
    countLabel = new QLabel("Tree Nodes: 0", this);
    countLabel->setProperty("role", "muted");
    header->addWidget(titleLabel);
    header->addStretch();
    header->addWidget(countLabel);
    mainLayout->addLayout(header);

    // 1. Interactive Search Bar
    QHBoxLayout *searchRow = new QHBoxLayout();
    searchRow->setSpacing(10);
    QLabel *prompt = new QLabel("Search Route ID:", this);
    prompt->setProperty("role", "caption");
    searchLineEdit = new QLineEdit(this);
    searchLineEdit->setPlaceholderText("e.g. 1, 2, 5...");
    searchLineEdit->setFixedWidth(120);

    btnSearch = new QPushButton("Search", this);
    btnSearch->setProperty("variant", "primary");

    searchResultLabel = new QLabel("Enter route ID to trace search path through BST nodes.", this);
    searchResultLabel->setProperty("role", "dim");

    searchRow->addWidget(prompt);
    searchRow->addWidget(searchLineEdit);
    searchRow->addWidget(btnSearch);
    searchRow->addSpacing(12);
    searchRow->addWidget(searchResultLabel);
    searchRow->addStretch();
    mainLayout->addLayout(searchRow);

    // 2. 2-Column Layout: Left: Tree Canvas, Right: In-Order Traversal Table
    QHBoxLayout *contentLayout = new QHBoxLayout();
    contentLayout->setSpacing(14);

    QGroupBox *canvasGroup = new QGroupBox("Tree Structure", this);
    QVBoxLayout *canvasLayout = new QVBoxLayout(canvasGroup);
    canvasLayout->setContentsMargins(12, 16, 12, 12);

    QScrollArea *scrollArea = new QScrollArea(canvasGroup);
    scrollArea->setWidgetResizable(true);
    scrollArea->setFrameShape(QFrame::NoFrame);
    scrollArea->viewport()->setAutoFillBackground(false);
    treeCanvas = new BSTCanvas(scrollArea);
    scrollArea->setWidget(treeCanvas);
    canvasLayout->addWidget(scrollArea);
    contentLayout->addWidget(canvasGroup, 1);

    QGroupBox *tableGroup = new QGroupBox("In-Order Traversal", this);
    QVBoxLayout *tableLayout = new QVBoxLayout(tableGroup);
    tableLayout->setContentsMargins(12, 16, 12, 12);

    inOrderTable = new QTableWidget(this);
    inOrderTable->setColumnCount(4);
    inOrderTable->setHorizontalHeaderLabels({"Index", "Route ID", "Algorithm", "Total Cost"});
    inOrderTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    inOrderTable->verticalHeader()->setVisible(false);
    inOrderTable->verticalHeader()->setDefaultSectionSize(28);
    inOrderTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    inOrderTable->setAlternatingRowColors(true);
    tableLayout->addWidget(inOrderTable);

    tableGroup->setFixedWidth(368);
    contentLayout->addWidget(tableGroup);

    mainLayout->addLayout(contentLayout);

    connect(btnSearch, &QPushButton::clicked, this, &BSTPanel::onSearchClicked);
    connect(searchLineEdit, &QLineEdit::returnPressed, this, &BSTPanel::onSearchClicked);
}

void BSTPanel::updateBST(const RouteBST &bst)
{
    currentBST = bst;
    countLabel->setText(QString("Tree Nodes: %1").arg(currentBST.getCount()));
    treeCanvas->setTree(currentBST);
    populateInOrderTable();
}

void BSTPanel::populateInOrderTable()
{
    auto nodes = currentBST.getInOrder();
    inOrderTable->setRowCount(static_cast<int>(nodes.size()));

    for (size_t i = 0; i < nodes.size(); ++i)
    {
        inOrderTable->setItem(i, 0, new QTableWidgetItem(QString("[%1]").arg(i + 1)));
        inOrderTable->setItem(i, 1, new QTableWidgetItem(QString("#%1").arg(nodes[i].routeId)));
        inOrderTable->setItem(i, 2, new QTableWidgetItem(QString::fromStdString(nodes[i].algorithm)));
        inOrderTable->setItem(i, 3, new QTableWidgetItem(QString::number(nodes[i].cost)));
    }
}

void BSTPanel::onSearchClicked()
{
    QString text = searchLineEdit->text().trimmed();
    if (text.isEmpty())
    {
        searchResultLabel->setText("<span style='color: #f87171;'>Please enter a valid numeric Route ID.</span>");
        return;
    }

    bool ok = false;
    int id = text.toInt(&ok);
    if (!ok)
    {
        searchResultLabel->setText("<span style='color: #f87171;'>Invalid input. Route ID must be an integer.</span>");
        return;
    }

    BSTSearchResult res = currentBST.find(id);
    treeCanvas->setTree(currentBST, res.searchPath);

    QString pathStr;
    for (size_t i = 0; i < res.searchPath.size(); ++i)
    {
        pathStr += QString("#%1").arg(res.searchPath[i]);
        if (i + 1 < res.searchPath.size())
            pathStr += " ➔ ";
    }

    if (res.found)
    {
        searchResultLabel->setText(QString(
            "<span style='color: #86efac; font-weight: 600;'>Route Found</span> — "
            "Route ID: <b>#%1</b> | Algorithm: <b>%2</b> | Cost: <b>%3</b><br/>"
            "<span style='color: #a1a1aa;'>Search Path Traversed: %4</span>")
            .arg(res.routeId).arg(QString::fromStdString(res.algorithm)).arg(res.cost).arg(pathStr));
    }
    else
    {
        searchResultLabel->setText(QString(
            "<span style='color: #fca5a5; font-weight: 600;'>Route #%1 Not Found</span><br/>"
            "<span style='color: #a1a1aa;'>Search Path Checked: %2</span>")
            .arg(id).arg(pathStr.isEmpty() ? "None (Empty Tree)" : pathStr));
    }
}
