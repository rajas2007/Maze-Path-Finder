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
      hoveredVertex(-1)
{
    maze.createSampleMaze();
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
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

QRect MazeWidget::getCellRect(int row, int col) const
{
    int rows = maze.getRows();
    int cols = maze.getCols();
    if (rows <= 0 || cols <= 0)
        return QRect();

    int margin = 12;
    int availW = width() - 2 * margin;
    int availH = height() - 2 * margin;
    if (availW < 20 || availH < 20)
        return QRect();

    int cellW = availW / cols;
    int cellH = availH / rows;
    int cellSize = std::min(cellW, cellH);
    cellSize = std::max(24, std::min(cellSize, 120));

    int totalW = cellSize * cols;
    int totalH = cellSize * rows;

    int startX = margin + (availW - totalW) / 2;
    int startY = margin + (availH - totalH) / 2;

    return QRect(startX + col * cellSize, startY + row * cellSize, cellSize, cellSize);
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
                tip += QString("<br/>Dijkstra Cost: %1").arg(distanceMap.at(v));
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
    return QSize(520, 520);
}

QSize MazeWidget::minimumSizeHint() const
{
    return QSize(320, 320);
}

void MazeWidget::paintEvent(QPaintEvent * /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    // Canvas background
    painter.fillRect(rect(), QColor(11, 17, 32)); // #0B1120 deep navy canvas
    painter.setPen(QPen(QColor(30, 41, 59), 1));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(rect().adjusted(0, 0, -1, -1), 10, 10);

    int rows = maze.getRows();
    int cols = maze.getCols();
    if (rows <= 0 || cols <= 0)
        return;

    int margin = 14;
    int availW = width() - 2 * margin;
    int availH = height() - 2 * margin;
    if (availW < 20 || availH < 20)
        return;

    int cellW = availW / cols;
    int cellH = availH / rows;
    int cellSize = std::min(cellW, cellH);
    cellSize = std::max(24, std::min(cellSize, 120));

    int totalW = cellSize * cols;
    int totalH = cellSize * rows;
    int startX = margin + (availW - totalW) / 2;
    int startY = margin + (availH - totalH) / 2;

    // Subtle deep board tray behind spaced tiles
    QRectF boardRect(startX - 5.0, startY - 5.0, totalW + 10.0, totalH + 10.0);
    painter.setPen(QPen(QColor(30, 41, 59), 1));
    painter.setBrush(QColor(2, 6, 23)); // #020617
    painter.drawRoundedRect(boardRect, 9.0, 9.0);

    Point src = maze.getSource();
    Point dst = maze.getDestination();

    int cellFontSize = std::max(9, cellSize / 5);
    int subFontSize = std::max(7, cellSize / 8);
    QFont cellFont("Segoe UI", cellFontSize, QFont::Bold);
    QFont subFont("Segoe UI", subFontSize, QFont::Normal);
    QFont badgeFont("Segoe UI", std::max(9, cellSize / 4), QFont::Bold);

    qreal tileInset = (cellSize >= 44) ? 1.5 : 1.0;
    qreal tileRadius = std::clamp(cellSize * 0.12, 4.0, 6.0);
    qreal badgeInset = std::max(5.0, cellSize * 0.16);
    int numOffsetY = std::max(3, cellSize / 9);
    int labelOffsetY = std::max(5, cellSize / 6);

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
                bgColor = QColor(30, 41, 59);     // #1E293B solid slate
                borderColor = QColor(51, 65, 85); // #334155 inner bevel border
            }
            else if (isDifficult)
            {
                bgColor = QColor(55, 36, 16);     // Muted warm amber
                borderColor = QColor(146, 86, 20);
            }
            else if (isHazard)
            {
                bgColor = QColor(58, 20, 28);     // Muted crimson
                borderColor = QColor(153, 35, 45);
            }
            else
            {
                bgColor = QColor(15, 23, 42);     // #0F172A normal tile
                borderColor = QColor(30, 41, 59); // #1E293B
            }

            painter.setPen(QPen(borderColor, 1.0));
            painter.setBrush(bgColor);
            painter.drawRoundedRect(tileRect, tileRadius, tileRadius);

            // Subtle inner bevel for walls
            if (isWall)
            {
                QRectF bevelRect = tileRect.adjusted(2.0, 2.0, -2.0, -2.0);
                painter.setPen(QPen(QColor(15, 23, 42, 160), 1.0));
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(bevelRect, std::max(2.0, tileRadius - 1.5), std::max(2.0, tileRadius - 1.5));
            }
            else
            {
                // Soft translucent overlay tints so terrain & cost remain legible
                if (isVisited)
                {
                    painter.setPen(QPen(QColor(59, 130, 246, 110), 1.0));
                    painter.setBrush(QColor(37, 99, 235, 58));
                    painter.drawRoundedRect(tileRect, tileRadius, tileRadius);
                }
                if (isPath)
                {
                    painter.setPen(QPen(QColor(56, 189, 248, 175), 1.25));
                    painter.setBrush(QColor(14, 165, 233, 52));
                    painter.drawRoundedRect(tileRect, tileRadius, tileRadius);
                }
                if (isActive)
                {
                    painter.setPen(QPen(QColor(56, 189, 248), 2.0));
                    painter.setBrush(QColor(37, 99, 235, 110));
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
                painter.setPen(QColor(71, 85, 105));
                painter.drawText(tileRect, Qt::AlignCenter, "#");
            }
            else
            {
                if (isDifficult)
                {
                    painter.setPen(QColor(253, 230, 138));
                    painter.drawText(tileRect.adjusted(0, -numOffsetY, 0, -numOffsetY), Qt::AlignCenter, "2");
                    if (cellSize >= 46)
                    {
                        painter.setFont(subFont);
                        painter.setPen(QColor(245, 158, 11));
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
                        painter.setPen(QColor(239, 68, 68));
                        painter.drawText(tileRect.adjusted(0, labelOffsetY, 0, labelOffsetY), Qt::AlignCenter, "Cost 5");
                    }
                }
                else if (!isSource && !isDest && !isCheckpoint)
                {
                    // Subtle vertex ID in top-left for normal cells
                    painter.setFont(subFont);
                    painter.setPen(isVisited || isPath ? QColor(148, 163, 184) : QColor(71, 85, 105));
                    painter.drawText(tileRect.adjusted(4, 2, -2, -2), Qt::AlignTop | Qt::AlignLeft, QString::number(v));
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

            // Dijkstra cumulative distance tag in bottom-right
            if (distanceMap.find(v) != distanceMap.end() && !isWall && !isSource && !isDest)
            {
                painter.setFont(subFont);
                painter.setPen(QColor(148, 163, 184));
                painter.drawText(tileRect.adjusted(2, 2, -4, -2), Qt::AlignBottom | Qt::AlignRight,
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
            qreal glowW = std::clamp(cellSize * 0.14, 6.0, 10.0);
            qreal lineW = std::clamp(cellSize * 0.06, 2.5, 4.0);

            QPen glowPen(QColor(56, 189, 248, 70), glowW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(glowPen);
            painter.setBrush(Qt::NoBrush);
            painter.drawPath(routePath);

            QPen corePen(QColor(56, 189, 248), lineW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
            painter.setPen(corePen);
            painter.drawPath(routePath);

            // Subtle waypoint dots on intermediate non-endpoint cells
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(224, 242, 254));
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
        side = std::max(side, 16.0);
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
