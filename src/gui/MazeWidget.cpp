#include "MazeWidget.h"
#include <QPainter>
#include <QPainterPath>
#include <QPaintEvent>
#include <QMouseEvent>
#include <QToolTip>
#include <QtGlobal>
#include <algorithm>
#include <cmath>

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

QColor lerpColor(const QColor &a, const QColor &b, qreal t)
{
    qreal u = std::clamp(t, 0.0, 1.0);
    return QColor(
        qRound(a.red() + (b.red() - a.red()) * u),
        qRound(a.green() + (b.green() - a.green()) * u),
        qRound(a.blue() + (b.blue() - a.blue()) * u),
        qRound(a.alpha() + (b.alpha() - a.alpha()) * u)
    );
}

qreal easeOutCubic(qreal t)
{
    qreal u = std::clamp(t, 0.0, 1.0);
    qreal inv = 1.0 - u;
    return 1.0 - inv * inv * inv;
}
} // namespace

MazeWidget::MazeWidget(QWidget *parent)
    : QWidget(parent),
      maze(7, 7),
      currentActiveVertex(-1),
      hoveredVertex(-1),
      compactMode(false),
      visualTimer(new QTimer(this)),
      cellPopDurationMs(180.0),
      cellCoolDurationMs(350.0),
      pathAnimActive(false),
      pathAnimStartMs(0),
      pathAnimDurationMs(360.0),
      pathDrawProgress(0.0)
{
    maze.createSampleMaze();
    setMouseTracking(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    visualClock.start();
    visualTimer->setInterval(16); // ~60 FPS interpolation loop
    connect(visualTimer, &QTimer::timeout, this, &MazeWidget::onAnimationTick);
}

void MazeWidget::setCompactMode(bool compact)
{
    compactMode = compact;
    if (compactMode)
    {
        if (visualTimer->isActive())
            visualTimer->stop();
        pathAnimActive = false;
        pathDrawProgress = finalPath.empty() ? 0.0 : 1.0;
    }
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
    if (visualTimer->isActive())
        visualTimer->stop();

    visitedSequence.clear();
    visitedSet.clear();
    finalPath.clear();
    pathSet.clear();
    distanceMap.clear();
    cellAnimStartMs.clear();
    currentActiveVertex = -1;
    pathAnimActive = false;
    pathAnimStartMs = 0;
    pathDrawProgress = 0.0;
    update();
}

void MazeWidget::setVisitedCells(const std::vector<int> &visitedOrder)
{
    visitedSequence = visitedOrder;
    visitedSet.clear();
    cellAnimStartMs.clear();

    const qint64 nowMs = visualClock.elapsed();
    const size_t n = visitedOrder.size();
    cellPopDurationMs = 120.0;
    cellCoolDurationMs = 150.0;

    for (size_t i = 0; i < n; ++i)
    {
        int v = visitedOrder[i];
        visitedSet.insert(v);
        if (!compactMode && n > 0)
        {
            qint64 stagger = static_cast<qint64>((i * 45) / n);
            cellAnimStartMs.insert(v, nowMs + stagger);
        }
    }

    if (!compactMode && !visitedOrder.empty())
        startVisualLoopIfNeeded();

    update();
}

void MazeWidget::addVisitedCell(int vertex)
{
    if (visitedSet.find(vertex) == visitedSet.end())
    {
        visitedSequence.push_back(vertex);
        visitedSet.insert(vertex);
        if (!compactMode)
        {
            cellPopDurationMs = 180.0;
            cellCoolDurationMs = 350.0;
            cellAnimStartMs.insert(vertex, visualClock.elapsed());
            startVisualLoopIfNeeded();
        }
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

    if (path.size() > 1 && !compactMode)
    {
        pathAnimActive = true;
        pathAnimStartMs = visualClock.elapsed();
        pathAnimDurationMs = 360.0;
        pathDrawProgress = 0.0;
        startVisualLoopIfNeeded();
    }
    else
    {
        pathAnimActive = false;
        pathDrawProgress = path.empty() ? 0.0 : 1.0;
    }
    update();
}

void MazeWidget::setCellDistance(int vertex, int dist)
{
    distanceMap[vertex] = dist;
    update();
}

void MazeWidget::startVisualLoopIfNeeded()
{
    if (!compactMode && !visualTimer->isActive())
        visualTimer->start();
}

void MazeWidget::onAnimationTick()
{
    const qint64 nowMs = visualClock.elapsed();
    bool anyActive = false;

    for (auto it = cellAnimStartMs.constBegin(); it != cellAnimStartMs.constEnd(); ++it)
    {
        if (nowMs - it.value() < static_cast<qint64>(cellCoolDurationMs))
        {
            anyActive = true;
            break;
        }
    }

    if (pathAnimActive)
    {
        qreal rawT = static_cast<qreal>(nowMs - pathAnimStartMs) / pathAnimDurationMs;
        if (rawT >= 1.0)
        {
            pathDrawProgress = 1.0;
            pathAnimActive = false;
        }
        else
        {
            pathDrawProgress = easeOutCubic(std::max<qreal>(0.0, rawT));
            anyActive = true;
        }
    }

    if (!anyActive && visualTimer->isActive())
        visualTimer->stop();

    update();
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
        painter.fillRect(rect(), QColor(30, 30, 46));   // #1E1E2E Catppuccin Mocha Base card
        painter.setPen(QPen(QColor(49, 50, 68), 1.2));  // #313244 Surface0 border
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

    // Distinct recessed Mocha Crust tray behind spaced tiles
    QRectF boardRect(startX - 5.0, startY - 5.0, totalW + 10.0, totalH + 10.0);
    painter.setPen(QPen(QColor(49, 50, 68), 1.0)); // #313244 Surface0
    painter.setBrush(QColor(17, 17, 27));          // #11111B Crust
    painter.drawRoundedRect(boardRect, compactMode ? 7.0 : 10.0, compactMode ? 7.0 : 10.0);

    // Coordinate ruler only in full canvas mode
    if (!compactMode)
    {
        QFont rulerFont;
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
        rulerFont.setFamilies({QStringLiteral("Chakra Petch"), QStringLiteral("JetBrains Mono"), QStringLiteral("Consolas")});
#else
        rulerFont.setFamily(QStringLiteral("Chakra Petch"));
#endif
        rulerFont.setPointSize(9);
        rulerFont.setWeight(QFont::Bold);
        painter.setFont(rulerFont);
        painter.setPen(QColor(186, 194, 222)); // #BAC2DE Subtext1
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
    QFont cellFont;
    QFont subFont;
    QFont badgeFont;
#if QT_VERSION >= QT_VERSION_CHECK(5, 13, 0)
    cellFont.setFamilies({QStringLiteral("Chakra Petch"), QStringLiteral("Segoe UI")});
    subFont.setFamilies({QStringLiteral("Chakra Petch"), QStringLiteral("JetBrains Mono"), QStringLiteral("Consolas")});
    badgeFont.setFamilies({QStringLiteral("Chakra Petch"), QStringLiteral("Segoe UI")});
#else
    cellFont.setFamily(QStringLiteral("Chakra Petch"));
    subFont.setFamily(QStringLiteral("Chakra Petch"));
    badgeFont.setFamily(QStringLiteral("Chakra Petch"));
#endif
    cellFont.setPointSize(cellFontSize);
    cellFont.setWeight(QFont::Bold);
    subFont.setPointSize(subFontSize);
    subFont.setWeight(QFont::DemiBold);
    badgeFont.setPointSize(compactMode ? std::clamp(cellSize / 3, 7, 10) : std::clamp(cellSize / 5, 10, 15));
    badgeFont.setWeight(QFont::Bold);

    qreal tileInset = (cellSize >= 44) ? 1.5 : 0.8;
    qreal tileRadius = std::clamp(cellSize * 0.12, 3.0, 6.0);
    qreal badgeInset = compactMode ? std::max(2.0, cellSize * 0.12) : std::clamp(cellSize * 0.18, 6.0, 16.0);
    int numOffsetY = (compactMode || cellSize < 46) ? 0 : std::clamp(cellSize / 9, 4, 10);
    int labelOffsetY = std::clamp(cellSize / 6, 6, 14);

    const qint64 nowMs = visualClock.elapsed();
    const bool isVisualAnimating = !compactMode && visualTimer->isActive();

    // Precompute progressive route trace geometry so path tiles and route line advance together
    const int totalCells = rows * cols;
    std::vector<int> pathVertices;
    std::vector<QPointF> pathCenters;
    std::vector<qreal> pathCumLens;
    std::set<int> tracedPathSet;
    QPainterPath tracedRoutePath;
    qreal tracedTargetLen = 0.0;

    if (finalPath.size() > 1)
    {
        pathVertices.reserve(finalPath.size());
        pathCenters.reserve(finalPath.size());
        for (int u : finalPath)
        {
            if (u < 0 || u >= totalCells)
                continue;
            int pr = u / cols;
            int pc = u % cols;
            pathVertices.push_back(u);
            pathCenters.push_back(QRectF(getCellRect(pr, pc)).center());
        }

        if (pathCenters.size() > 1)
        {
            pathCumLens.resize(pathCenters.size(), 0.0);
            for (size_t i = 1; i < pathCenters.size(); ++i)
            {
                QPointF d = pathCenters[i] - pathCenters[i - 1];
                pathCumLens[i] = pathCumLens[i - 1] + std::hypot(d.x(), d.y());
            }

            qreal totalLen = pathCumLens.back();
            qreal progress = compactMode ? 1.0 : (pathAnimActive ? pathDrawProgress : (finalPath.empty() ? 0.0 : 1.0));
            tracedTargetLen = totalLen * std::clamp(progress, 0.0, 1.0);

            tracedRoutePath.moveTo(pathCenters[0]);
            tracedPathSet.insert(pathVertices[0]);
            for (size_t i = 1; i < pathCenters.size(); ++i)
            {
                if (pathCumLens[i] <= tracedTargetLen)
                {
                    tracedRoutePath.lineTo(pathCenters[i]);
                    tracedPathSet.insert(pathVertices[i]);
                }
                else
                {
                    qreal segLen = pathCumLens[i] - pathCumLens[i - 1];
                    qreal segT = (segLen > 1e-6) ? (tracedTargetLen - pathCumLens[i - 1]) / segLen : 0.0;
                    if (segT > 0.0)
                    {
                        QPointF partialEnd = pathCenters[i - 1] + (pathCenters[i] - pathCenters[i - 1]) * segT;
                        tracedRoutePath.lineTo(partialEnd);
                    }
                    break;
                }
            }
        }
    }

    // Catppuccin Mocha palette for Frontier Flash -> Explored Cooldown Wave
    const QColor frontierFill(203, 166, 247, 195);   // Lavender #CBA6F7 (Open Set)
    const QColor frontierBorder(203, 166, 247, 245); // Lavender #CBA6F7 crisp edge
    const QColor exploredFill(137, 180, 250, 88);    // Sky Blue #89B4FA (Closed Set)
    const QColor exploredBorder(137, 180, 250, 160); // Sky Blue #89B4FA soft border

    // 1. Draw Cells (base terrain first, then animated wave & path overlays)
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
            bool isPath = (tracedPathSet.find(v) != tracedPathSet.end());
            bool isActive = (v == currentActiveVertex);
            bool isHovered = (v == hoveredVertex);

            // Base terrain fill & border
            QColor bgColor;
            QColor borderColor(49, 50, 68);

            if (isWall)
            {
                bgColor = QColor(69, 71, 90);      // #45475A Walls
                borderColor = QColor(88, 91, 112); // #585B70 Surface2
            }
            else if (isDifficult)
            {
                bgColor = QColor(64, 45, 36);      // Warm Mocha Peach tint
                borderColor = QColor(250, 179, 135); // #FAB387 Peach
            }
            else if (isHazard)
            {
                bgColor = QColor(66, 33, 46);      // Deep Mocha Coral tint
                borderColor = QColor(243, 139, 168); // #F38BA8 Red
            }
            else
            {
                bgColor = QColor(30, 30, 46);      // #1E1E2E Unvisited Background
                borderColor = QColor(49, 50, 68);  // #313244 Surface0
            }

            painter.setPen(QPen(borderColor, 1.1));
            painter.setBrush(bgColor);
            painter.drawRoundedRect(tileRect, tileRadius, tileRadius);

            // Clean wall bevel & subtle diagonal hatching (no # glyph clutter)
            if (isWall)
            {
                QRectF bevelRect = tileRect.adjusted(1.5, 1.5, -1.5, -1.5);
                painter.setPen(QPen(QColor(17, 17, 27, 150), 1.0));
                painter.setBrush(QBrush(QColor(205, 214, 244, 14), Qt::BDiagPattern));
                painter.drawRoundedRect(bevelRect, std::max(2.0, tileRadius - 1.5), std::max(2.0, tileRadius - 1.5));
            }
            else
            {
                // Animated Frontier Flash -> Explored Cooldown Wave
                if (isVisited)
                {
                    qreal innerPad = compactMode ? 1.0 : std::clamp(cellSize * 0.055, 2.0, 3.0);
                    QRectF maxWaveRect = tileRect.adjusted(innerPad, innerPad, -innerPad, -innerPad);
                    qreal waveRadius = std::max(2.0, tileRadius - 1.0);

                    if (!compactMode && cellAnimStartMs.contains(v))
                    {
                        qint64 elapsed = nowMs - cellAnimStartMs.value(v);
                        if (elapsed > 0)
                        {
                            qreal popT = static_cast<qreal>(elapsed) / cellPopDurationMs;
                            qreal coolT = static_cast<qreal>(elapsed) / cellCoolDurationMs;
                            qreal popEase = easeOutCubic(popT);
                            qreal coolEase = 1.0 - std::pow(1.0 - std::clamp(coolT, 0.0, 1.0), 2.0);

                            qreal scale = 0.35 + 0.65 * popEase;
                            QPointF center = maxWaveRect.center();
                            qreal w = maxWaveRect.width() * scale;
                            qreal h = maxWaveRect.height() * scale;
                            QRectF animRect(center.x() - w * 0.5, center.y() - h * 0.5, w, h);

                            QColor fill = lerpColor(frontierFill, exploredFill, coolEase);
                            QColor edge = lerpColor(frontierBorder, exploredBorder, coolEase);

                            // Subtle translucent lavender frontier glow while cooling down
                            if (coolT < 1.0)
                            {
                                int glowAlpha = qRound((1.0 - coolEase) * 85.0);
                                painter.setPen(QPen(QColor(203, 166, 247, glowAlpha), 3.0));
                                painter.setBrush(Qt::NoBrush);
                                painter.drawRoundedRect(animRect, waveRadius, waveRadius);
                            }

                            painter.setPen(QPen(edge, 1.1));
                            painter.setBrush(fill);
                            painter.drawRoundedRect(animRect, waveRadius, waveRadius);
                        }
                    }
                    else
                    {
                        painter.setPen(QPen(exploredBorder, 1.0));
                        painter.setBrush(exploredFill);
                        painter.drawRoundedRect(maxWaveRect, waveRadius, waveRadius);
                    }
                }

                // Progressive Final Path cell warm yellow highlight (#F9E2AF)
                if (isPath)
                {
                    qreal pathPad = compactMode ? 0.8 : 1.5;
                    QRectF pathRect = tileRect.adjusted(pathPad, pathPad, -pathPad, -pathPad);
                    painter.setPen(QPen(QColor(249, 226, 175, 210), 1.35));
                    painter.setBrush(QColor(249, 226, 175, 58));
                    painter.drawRoundedRect(pathRect, std::max(2.0, tileRadius - 0.5), std::max(2.0, tileRadius - 0.5));
                }

                // Active Frontier head highlight (#CBA6F7 Lavender)
                if (isActive && !isSource && !isDest)
                {
                    qreal activePad = compactMode ? 1.0 : 2.0;
                    QRectF activeRect = tileRect.adjusted(activePad, activePad, -activePad, -activePad);
                    painter.setPen(QPen(QColor(203, 166, 247), 2.0)); // #CBA6F7 Lavender
                    painter.setBrush(QColor(203, 166, 247, 115));
                    painter.drawRoundedRect(activeRect, std::max(2.0, tileRadius - 0.5), std::max(2.0, tileRadius - 0.5));
                }
            }

            // Hover focus ring (Lavender #CBA6F7)
            if (isHovered)
            {
                painter.setPen(QPen(QColor(203, 166, 247), 1.75)); // #CBA6F7
                painter.setBrush(Qt::NoBrush);
                painter.drawRoundedRect(tileRect.adjusted(-0.5, -0.5, 0.5, 0.5), tileRadius + 0.5, tileRadius + 0.5);
            }

            // Draw Terrain Badges & Labels
            painter.setFont(cellFont);
            if (!isWall)
            {
                if (isDifficult)
                {
                    painter.setPen(QColor(250, 179, 135)); // #FAB387 Peach
                    painter.drawText(tileRect.adjusted(0, -numOffsetY, 0, -numOffsetY), Qt::AlignCenter, "2");
                    if (cellSize >= 46)
                    {
                        painter.setFont(subFont);
                        painter.setPen(QColor(249, 226, 175));
                        painter.drawText(tileRect.adjusted(0, labelOffsetY, 0, labelOffsetY), Qt::AlignCenter, "Cost 2");
                    }
                }
                else if (isHazard)
                {
                    painter.setPen(QColor(243, 139, 168)); // #F38BA8 Coral Red
                    painter.drawText(tileRect.adjusted(0, -numOffsetY, 0, -numOffsetY), Qt::AlignCenter, "5");
                    if (cellSize >= 46)
                    {
                        painter.setFont(subFont);
                        painter.setPen(QColor(243, 139, 168));
                        painter.drawText(tileRect.adjusted(0, labelOffsetY, 0, labelOffsetY), Qt::AlignCenter, "Cost 5");
                    }
                }
                else if (!isSource && !isDest && !isCheckpoint && !compactMode)
                {
                    // Legible Chakra Petch vertex ID in top-left
                    painter.setFont(subFont);
                    painter.setPen(isVisited || isPath ? QColor(205, 214, 244) : QColor(166, 173, 200));
                    painter.drawText(tileRect.adjusted(5, 3, -2, -2), Qt::AlignTop | Qt::AlignLeft, QString::number(v));
                }

                if (isCheckpoint)
                {
                    QRectF badgeRect = tileRect.adjusted(badgeInset, badgeInset, -badgeInset, -badgeInset);
                    painter.setPen(QPen(QColor(116, 199, 236), 1.2)); // #74C7EC Sapphire
                    painter.setBrush(QColor(30, 60, 82));
                    painter.drawRoundedRect(badgeRect, badgeRect.height() / 2.0, badgeRect.height() / 2.0);
                    painter.setFont(badgeFont);
                    painter.setPen(QColor(137, 220, 235)); // #89DCEB Sky
                    painter.drawText(badgeRect, Qt::AlignCenter, "C");
                }
            }

            // Cumulative distance tag in bottom-right (full canvas only)
            if (!compactMode && distanceMap.find(v) != distanceMap.end() && !isWall && !isSource && !isDest)
            {
                painter.setFont(subFont);
                painter.setPen(QColor(186, 194, 222)); // #BAC2DE Subtext1
                painter.drawText(tileRect.adjusted(2, 2, -5, -3), Qt::AlignBottom | Qt::AlignRight,
                                 QString::number(distanceMap.at(v)));
            }
        }
    }

    // 2. Progressive Two-Pass Glowing Final Path Trace (#F9E2AF) + Turn-Only Waypoint Dots
    if (pathCenters.size() > 1 && tracedTargetLen > 0.0)
    {
        qreal glowW = std::clamp(cellSize * 0.18, 8.0, 10.0);
        qreal lineW = std::clamp(cellSize * 0.068, 3.0, 3.5);

        // Pass 1: Soft outer warm-yellow glow stroke
        QPen glowPen(QColor(249, 226, 175, 82), glowW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(glowPen);
        painter.setBrush(Qt::NoBrush);
        painter.drawPath(tracedRoutePath);

        // Pass 2: Crisp Warm Yellow core stroke (#F9E2AF)
        QPen corePen(QColor(249, 226, 175), lineW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(corePen);
        painter.drawPath(tracedRoutePath);

        // Glowing corner/waypoint dots ONLY at direction-change vertices (turns)
        qreal dotR = std::clamp(cellSize * 0.06, 2.8, 4.2);
        for (size_t i = 1; i + 1 < pathVertices.size(); ++i)
        {
            if (pathCumLens[i] > tracedTargetLen)
                break;

            int uPrev = pathVertices[i - 1];
            int uCurr = pathVertices[i];
            int uNext = pathVertices[i + 1];

            int dRow1 = (uCurr / cols) - (uPrev / cols);
            int dCol1 = (uCurr % cols) - (uPrev % cols);
            int dRow2 = (uNext / cols) - (uCurr / cols);
            int dCol2 = (uNext % cols) - (uCurr % cols);

            if (dRow1 == dRow2 && dCol1 == dCol2)
                continue; // Skip straight segments to keep corridors uncluttered

            int cr = uCurr / cols;
            int cc = uCurr % cols;
            int val = maze.getCell(cr, cc);
            if (val == 6 || val == 7 || val == 4)
                continue;

            QPointF pt = pathCenters[i];
            painter.setPen(Qt::NoPen);
            painter.setBrush(QColor(249, 226, 175, 95));
            painter.drawEllipse(pt, dotR + 2.2, dotR + 2.2);

            painter.setPen(QPen(QColor(250, 179, 135), 1.3)); // #FAB387 Peach
            painter.setBrush(QColor(249, 226, 175));          // #F9E2AF Warm Yellow
            painter.drawEllipse(pt, dotR, dotR);
        }
    }

    // 3. Clean Circular Start (S) & Destination (D) Badges with Subtle Pulse Ring
    auto drawEndpointBadge = [&](const Point &pt, const QColor &fill, const QColor &ring, const QString &label, bool pulse) {
        if (!maze.isValid(pt.row, pt.col))
            return;
        QRectF cellF = QRectF(getCellRect(pt.row, pt.col)).adjusted(tileInset, tileInset, -tileInset, -tileInset);
        qreal side = std::min(cellF.width(), cellF.height()) - badgeInset * 1.4;
        side = compactMode ? std::max(side, 12.0) : std::clamp(side, 18.0, 44.0);
        QRectF pill(cellF.center().x() - side / 2.0, cellF.center().y() - side / 2.0, side, side);

        if (pulse)
        {
            qreal phase = static_cast<qreal>(nowMs % 1100) / 1100.0;
            qreal expand = 1.0 + 5.5 * easeOutCubic(phase);
            int alpha = qRound((1.0 - phase) * 120.0);
            painter.setPen(QPen(QColor(ring.red(), ring.green(), ring.blue(), alpha), 1.6));
            painter.setBrush(Qt::NoBrush);
            painter.drawEllipse(pill.adjusted(-expand, -expand, expand, expand));
        }

        painter.setPen(QPen(QColor(ring.red(), ring.green(), ring.blue(), 80), 4.0));
        painter.setBrush(Qt::NoBrush);
        painter.drawEllipse(pill);

        painter.setPen(QPen(ring, 1.75));
        painter.setBrush(fill);
        painter.drawEllipse(pill);

        painter.setFont(badgeFont);
        painter.setPen(QColor(17, 17, 27)); // #11111B Crust high-contrast text on pastel badges
        painter.drawText(pill, Qt::AlignCenter, label);
    };

    drawEndpointBadge(src, QColor(166, 227, 161), QColor(205, 240, 202), "S", isVisualAnimating); // #A6E3A1 Soft Green Start
    drawEndpointBadge(dst, QColor(243, 139, 168), QColor(248, 186, 204), "D", isVisualAnimating); // #F38BA8 Coral Red End
}
