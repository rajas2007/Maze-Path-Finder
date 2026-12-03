#include "MazeWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QToolTip>
#include <QtGlobal>
#include <algorithm>

MazeWidget::MazeWidget(QWidget *parent)
    : QWidget(parent),
      maze(7, 7),
      currentActiveVertex(-1),
      hoveredVertex(-1),
      compactMode(false)
{
    maze.createSampleMaze();
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void MazeWidget::setCompactMode(bool compact)
{
    compactMode = compact;
    updateGeometry();
    update();
}

void MazeWidget::setMaze(const Maze &m)
{
    maze = m;
    clearAnimationState();
    update();
}

void MazeWidget::clearAnimationState()
{
    visitedSequence.clear();
    visitedSet.clear();
    finalPath.clear();
    pathSet.clear();
    distanceMap.clear();
    currentActiveVertex = -1;
    update();
}

void MazeWidget::setVisitedCells(const std::vector<int> &visitedOrder)
{
    visitedSequence = visitedOrder;
    visitedSet.clear();
    for (int v : visitedOrder)
        visitedSet.insert(v);
    update();
}

void MazeWidget::addVisitedCell(int vertex)
{
    if (visitedSet.find(vertex) == visitedSet.end())
    {
        visitedSequence.push_back(vertex);
        visitedSet.insert(vertex);
    }
    currentActiveVertex = vertex;
    update();
}

void MazeWidget::setCurrentCell(int vertex)
{
    currentActiveVertex = vertex;
    update();
}

void MazeWidget::setFinalPath(const std::vector<int> &path)
{
    finalPath = path;
    pathSet.clear();
    for (int v : path)
        pathSet.insert(v);
    update();
}

void MazeWidget::setCellDistance(int vertex, int dist)
{
    distanceMap[vertex] = dist;
    update();
}

namespace {
struct BoardLayout {
    int startX = 0;
    int startY = 0;
    int cellSize = 0;
    bool valid = false;
};

BoardLayout computeBoardLayout(int widgetW, int widgetH, int rows, int cols, bool compact)
{
    BoardLayout layout;
    if (rows <= 0 || cols <= 0)
        return layout;

    const int margin = compact ? 6 : 16;
    const int rulerPad = compact ? 0 : 18;
    int availW = widgetW - 2 * margin - rulerPad;
    int availH = widgetH - 2 * margin - rulerPad;
    if (availW < 20 || availH < 20)
        return layout;

    int minCell = compact ? 14 : 24;
    int maxCell = compact ? 42 : 112;
    int cellSize = std::min(availW / cols, availH / rows);
    cellSize = std::max(minCell, std::min(cellSize, maxCell));

    int totalW = cellSize * cols;
    int totalH = cellSize * rows;

    layout.startX = margin + rulerPad + (availW - totalW) / 2;
    layout.startY = margin + rulerPad + (availH - totalH) / 2;
    layout.cellSize = cellSize;
    layout.valid = true;
    return layout;
}
}

QRect MazeWidget::getCellRect(int row, int col) const
{
    BoardLayout layout = computeBoardLayout(width(), height(), maze.getRows(), maze.getCols(), compactMode);
    if (!layout.valid)
        return QRect();

    return QRect(layout.startX + col * layout.cellSize,
                 layout.startY + row * layout.cellSize,
                 layout.cellSize, layout.cellSize);
}

int MazeWidget::vertexAtPoint(const QPoint &pt) const
{
    int rows = maze.getRows();
    int cols = maze.getCols();
    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            if (getCellRect(r, c).contains(pt))
                return r * cols + c;
        }
    }
    return -1;
}

void MazeWidget::mousePressEvent(QMouseEvent *event)
{
    int v = vertexAtPoint(event->pos());
    if (v != -1)
    {
        int r = v / maze.getCols();
        int c = v % maze.getCols();
        emit cellClicked(v, r, c);
    }
    QWidget::mousePressEvent(event);
}

void MazeWidget::mouseMoveEvent(QMouseEvent *event)
{
    int v = vertexAtPoint(event->pos());
    if (v != hoveredVertex)
    {
        hoveredVertex = v;
        if (v != -1)
        {
            int r = v / maze.getCols();
            int c = v % maze.getCols();
            int cost = maze.getCellCost(r, c);
            CellType type = maze.getCellType(r, c);
            const char* typeName = getCellTypeName(type);

            QString tip = QString("<b>Vertex %1</b> (Row %2, Col %3)<br/>Terrain: %4<br/>Entry Cost: %5")
                              .arg(v).arg(r).arg(c).arg(typeName).arg(cost);

            if (distanceMap.find(v) != distanceMap.end())
            {
                tip += QString("<br/>Path Cost (g): %1").arg(distanceMap.at(v));
            }

#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
            QToolTip::showText(event->globalPosition().toPoint(), tip, this);
#else
            QToolTip::showText(event->globalPos(), tip, this);
#endif
            emit cellHovered(v, r, c);
        }
        else
        {
            QToolTip::hideText();
        }
        update();
    }
    QWidget::mouseMoveEvent(event);
}

void MazeWidget::leaveEvent(QEvent *event)
{
    if (hoveredVertex != -1)
    {
        hoveredVertex = -1;
        QToolTip::hideText();
        update();
    }
    QWidget::leaveEvent(event);
}

QSize MazeWidget::sizeHint() const
{
    return compactMode ? QSize(240, 220) : QSize(560, 560);
}

QSize MazeWidget::minimumSizeHint() const
{
    return compactMode ? QSize(180, 180) : QSize(320, 320);
}

void MazeWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    if (!compactMode)
    {
        painter.fillRect(rect(), QColor(32, 40, 56)); // #202838 elevated slate card
        painter.setPen(QPen(QColor(54, 68, 92), 1.2)); // #36445C
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 11, 11);
    }

    int rows = maze.getRows();
    int cols = maze.getCols();
    BoardLayout layout = computeBoardLayout(width(), height(), rows, cols, compactMode);
    if (!layout.valid)
        return;

    int cellSize = layout.cellSize;
    int startX = layout.startX;
    int startY = layout.startY;
    int totalW = cellSize * cols;
    int totalH = cellSize * rows;

    // Distinct recessed board tray behind spaced tiles
    QRectF boardRect(startX - 5.0, startY - 5.0, totalW + 10.0, totalH + 10.0);
    painter.setPen(QPen(QColor(47, 60, 84), 1.0));
    painter.setBrush(QColor(22, 27, 38)); // #161B26
    painter.drawRoundedRect(boardRect, compactMode ? 7.0 : 10.0, compactMode ? 7.0 : 10.0);

    // Coordinate ruler only in full canvas mode
    if (!compactMode)
    {
        QFont rulerFont("Segoe UI", 9, QFont::DemiBold);
        painter.setFont(rulerFont);
        painter.setPen(QColor(159, 176, 199));
        for (int c = 0; c < cols; ++c)
        {
            QRect colRect(startX + c * cellSize, startY - 24, cellSize, 16);
            painter.drawText(colRect, Qt::AlignCenter, QString("C%1").arg(c));
        }
        for (int r = 0; r < rows; ++r)
        {
            QRect rowRect(startX - 32, startY + r * cellSize, 24, cellSize);
            painter.drawText(rowRect, Qt::AlignRight | Qt::AlignVCenter, QString("R%1").arg(r));
        }
    }

    Point src = maze.getSource();
    Point dst = maze.getDestination();

    int cellFontSize = compactMode ? std::clamp(cellSize / 3, 7, 10) : std::clamp(cellSize / 6, 10, 15);
    int subFontSize = std::clamp(cellSize / 10, 8, 10);
    QFont cellFont("Segoe UI", cellFontSize, QFont::Bold);
    QFont subFont("Segoe UI", subFontSize, QFont::DemiBold);
    QFont badgeFont("Segoe UI", compactMode ? std::clamp(cellSize / 3, 7, 10) : std::clamp(cellSize / 5, 10, 15), QFont::Bold);

    qreal tileInset = (cellSize >= 44) ? 1.5 : 0.8;
    qreal tileRadius = std::clamp(cellSize * 0.12, 3.0, 6.0);
    qreal badgeInset = compactMode ? std::max(2.0, cellSize * 0.12) : std::clamp(cellSize * 0.18, 6.0, 16.0);
    int numOffsetY = (compactMode || cellSize < 46) ? 0 : std::clamp(cellSize / 9, 4, 10);
    int labelOffsetY = std::clamp(cellSize / 6, 6, 14);

    // 1. Draw Cells (underlying terrain first, then translucent overlays)
    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < cols; ++c)
        {
            QRect cellRect = getCellRect(r, c);
            QRectF tileRect = QRectF(cellRect).adjusted(tileInset, tileInset, -tileInset, -tileInset);
            int v = r * cols + c;
            int cellVal = maze.getCell(r, c);
            bool isWall = (cellVal == 1);
            bool isSource = (r == src.row && c == src.col);
            bool isDest = (r == dst.row && c == dst.col);
            bool isCheckpoint = (cellVal == 4);
            bool isDifficult = (cellVal == 6);
            bool isHazard = (cellVal == 7);
            bool isVisited = (visitedSet.find(v) != visitedSet.end());
            bool isPath = (pathSet.find(v) != pathSet.end());
            bool isActive = (v == currentActiveVertex);
            bool isHovered = (v == hoveredVertex);

            // Base terrain fill & border
            QColor bgColor;
            QColor borderColor(30, 41, 59);

            if (isWall)
            {
                bgColor = QColor(53, 66, 89);     // #354259 crisp slate wall
                borderColor = QColor(75, 91, 120); // #4B5B78
            }
            else if (isDifficult)
            {
                bgColor = QColor(92, 50, 14);     // Rich amber tile
                borderColor = QColor(217, 119, 6);
            }
            else if (isHazard)
            {
                bgColor = QColor(105, 24, 29);    // Rich crimson tile
                borderColor = QColor(220, 38, 38);
            }
            else
            {
                bgColor = QColor(34, 43, 61);     // #222B3D lighter slate walkable tile
                borderColor = QColor(54, 68, 92); // #36445C
            }

            painter.setPen(QPen(borderColor, 1.1));
            painter.setBrush(bgColor);
            painter.drawRoundedRect(tileRect, tileRadius, tileRadius);

            // Architectural hatched bevel for walls
            if (isWall)
            {
                QRectF bevelRect = tileRect.adjusted(2.5, 2.5, -2.5, -2.5);
                painter.setPen(QPen(QColor(30, 41, 59, 190), 1.0));
                painter.setBrush(QBrush(QColor(22, 27, 38, 120), Qt::BDiagPattern));
                painter.drawRoundedRect(bevelRect, std::max(2.0, tileRadius - 1.5), std::max(2.0, tileRadius - 1.5));
            }
            else
            {
                // Cool cobalt for explored wave vs high-contrast amber/gold for final route
                if (isVisited)
                {
                    painter.setPen(QPen(QColor(96, 165, 250, 155), 1.2));
                    painter.setBrush(QColor(59, 130, 246, 84));
                    painter.drawRoundedRect(tileRect, tileRadius, tileRadius);
                }
                if (isPath)
                {
                    painter.setPen(QPen(QColor(251, 191, 36, 225), 1.6));
                    painter.setBrush(QColor(245, 158, 11, 74));
                    painter.drawRoundedRect(tileRect, tileRadius, tileRadius);
                }
                if (isActive)
                {
                    painter.setPen(QPen(QColor(34, 211, 238), 2.4));
                    painter.setBrush(QColor(6, 182, 212, 125));
                    painter.drawRoundedRect(tileRect, tileRadius, tileRadius);
                }
            }

            // Hover focus ring (electric blue accent)
            if (isHovered)
            {
                painter.setPen(QPen(QColor(56, 189, 248), 1.75));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(tileRect.adjusted(-0.5, -0.5, 0.5, 0.5), tileRadius + 0.5, tileRadius + 0.5);
            }

            // Draw Symbols, Terrain Badges & Labels
            painter.setFont(cellFont);

            if (isWall)
            {
                painter.setPen(QColor(148, 163, 184));
                painter.drawText(tileRect, Qt::AlignCenter, "#");
            }
            else
            {
                if (isDifficult)
                {
                    painter.setPen(QColor(254, 240, 138));
                    painter.drawText(tileRect.adjusted(0, -numOffsetY, 0, -numOffsetY), Qt::AlignCenter, "2");
                    if (cellSize >= 46)
                    {
                        painter.setFont(subFont);
                        painter.setPen(QColor(251, 191, 36));
                        painter.drawText(tileRect.adjusted(0, labelOffsetY, 0, labelOffsetY), Qt::AlignCenter, "Cost 2");
                    }
                }
                else if (isHazard)
                {
                    painter.setPen(QColor(254, 202, 202));
                    painter.drawText(tileRect.adjusted(0, -numOffsetY, 0, -numOffsetY), Qt::AlignCenter, "5");
                    if (cellSize >= 46)
                    {
                        painter.setFont(subFont);
                        painter.setPen(QColor(252, 165, 165));
                        painter.drawText(tileRect.adjusted(0, labelOffsetY, 0, labelOffsetY), Qt::AlignCenter, "Cost 5");
                    }
                }
                else if (!isSource && !isDest && !isCheckpoint && !compactMode)
                {
                    // Legible vertex ID in top-left for normal cells
                    painter.setFont(subFont);
                    painter.setPen(isVisited || isPath ? QColor(203, 213, 225) : QColor(148, 163, 184));
                    painter.drawText(tileRect.adjusted(5, 3, -2, -2), Qt::AlignTop | Qt::AlignLeft, QString::number(v));
                }

                if (isCheckpoint)
                {
                    QRectF badgeRect = tileRect.adjusted(badgeInset, badgeInset, -badgeInset, -badgeInset);
                    painter.setPen(QPen(QColor(56, 189, 248), 1.2));
                    painter.setBrush(QColor(14, 116, 144));
                    painter.drawRoundedRect(badgeRect, badgeRect.height() / 2.0, badgeRect.height() / 2.0);
                    painter.setFont(badgeFont);
                    painter.setPen(QColor(248, 250, 252));
                    painter.drawText(badgeRect, Qt::AlignCenter, "C");
                }
            }

            // Cumulative distance tag in bottom-right (full canvas only)
            if (!compactMode && distanceMap.find(v) != distanceMap.end() && !isWall && !isSource && !isDest)
            {
                painter.setFont(subFont);
                painter.setPen(QColor(203, 213, 225));
                painter.drawText(tileRect.adjusted(2, 2, -5, -3), Qt::AlignBottom | Qt::AlignRight,
                                 QString::number(distanceMap.at(v)));
            }
        }
    }

    // 2. Draw smooth connected Final Path polyline with electric-blue glow
    if (finalPath.size() > 1)
    {
        int totalCells = rows * cols;
        QPainterPath routePath;
        bool started = false;
        for (size_t i = 0; i < finalPath.size(); ++i)
        {
            int u = finalPath[i];
            if (u < 0 || u >= totalCells)
                continue;
            int r1 = u / cols, c1 = u % cols;
            QPointF center = QRectF(getCellRect(r1, c1)).center();
            if (!started)
            {
                routePath.moveTo(center);
                started = true;
            }
            else
            {
                routePath.lineTo(center);
            }
        }

        if (started)
        {
            qreal glowW = std::clamp(cellSize * 0.16, 6.0, 11.0);
            qreal lineW = std::clamp(cellSize * 0.065, 2.5, 4.2);

            QPen glowPen(QColor(245, 158, 11, 82), glowW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(glowPen);
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(routePath);

            QPen corePen(QColor(251, 191, 36), lineW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(corePen);
            painter.drawPath(routePath);

            // Crisp waypoint dots on intermediate non-endpoint cells
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(254, 243, 199));
            qreal dotR = std::clamp(cellSize * 0.055, 2.5, 4.0);
            for (size_t i = 1; i + 1 < finalPath.size(); ++i)
            {
                int u = finalPath[i];
                if (u < 0 || u >= totalCells)
                    continue;
                int r1 = u / cols, c1 = u % cols;
                int val = maze.getCell(r1, c1);
                if (val == 6 || val == 7 || val == 4)
                    continue; // Keep terrain/checkpoint badges crisp
                painter.drawEllipse(QRectF(getCellRect(r1, c1)).center(), dotR, dotR);
            }
        }
    }

    // 3. Draw high-contrast circular Start (S) & Destination (D) badges on top
    auto drawEndpointBadge = [&](const Point &pt, const QColor &fill, const QColor &ring, const QString &label) {
        if (!maze.isValid(pt.row, pt.col))
            return;
        QRectF cellF = QRectF(getCellRect(pt.row, pt.col)).adjusted(tileInset, tileInset, -tileInset, -tileInset);
        qreal side = std::min(cellF.width(), cellF.height()) - badgeInset * 1.4;
        side = compactMode ? std::max(side, 12.0) : std::clamp(side, 18.0, 44.0);
        QRectF pill(cellF.center().x() - side / 2.0, cellF.center().y() - side / 2.0, side, side);

        painter.setPen(QPen(QColor(ring.red(), ring.green(), ring.blue(), 80), 4.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(pill);

        painter.setPen(QPen(ring, 1.75));
        painter.setBrush(fill);
        painter.drawEllipse(pill);

        painter.setFont(badgeFont);
        painter.setPen(QColor(255, 255, 255));
        painter.drawText(pill, Qt::AlignCenter, label);
    };

    drawEndpointBadge(src, QColor(16, 185, 129), QColor(110, 231, 183), "S"); // Emerald Start
    drawEndpointBadge(dst, QColor(239, 68, 68), QColor(252, 165, 165), "D");  // Rose Destination
}
