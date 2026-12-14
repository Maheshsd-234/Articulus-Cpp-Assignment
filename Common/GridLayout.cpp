#include "GridLayout.h"
#include <algorithm>

GridLayout::GridLayout(int dimension)
: _dimension(dimension > 1 ? dimension : 2)
, _originX(0.0)
, _originY(0.0)
, _spacing(1.0)
{
}

void GridLayout::update(double canvasWidth, double canvasHeight)
{
    static const double kMinSpacing = 1e-6;     // avoids division by zero for a minimized window
    const double side = std::min(canvasWidth, canvasHeight);
    const double usable = side * (1.0 - 2.0 * GridConfig::kMarginFraction);
    _spacing = std::max(kMinSpacing, usable / (_dimension - 1));
    const double gridExtent = _spacing * (_dimension - 1);
    _originX = (canvasWidth - gridExtent) * 0.5;
    _originY = (canvasHeight - gridExtent) * 0.5;
}

Point2D GridLayout::gridToCanvas(const Point2D& gridPos) const
{
    return Point2D(_originX + gridPos.x * _spacing, _originY + gridPos.y * _spacing);
}

Point2D GridLayout::canvasToGrid(const Point2D& canvasPos) const
{
    return Point2D((canvasPos.x - _originX) / _spacing, (canvasPos.y - _originY) / _spacing);
}

bool GridLayout::pickGridPoint(const Point2D& canvasPos, GridIndex& picked) const
{
    const Point2D g = canvasToGrid(canvasPos);
    if (!GeometryUtils::IsFinite(g)) {
        return false;
    }
    const double col = std::floor(g.x + 0.5);       // nearest column / row by rounding
    const double row = std::floor(g.y + 0.5);
    if (col < 0.0 || col >= _dimension || row < 0.0 || row >= _dimension) {
        return false;
    }
    if (GeometryUtils::Distance(g, Point2D(col, row)) > GridConfig::kPickToleranceFraction) {
        return false;                               // clicked between points: select nothing
    }
    picked = GridIndex(static_cast<int>(col), static_cast<int>(row));
    return true;
}
