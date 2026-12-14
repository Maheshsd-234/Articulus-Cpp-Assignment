#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>

namespace
{
    const double kInvSqrt2 = 0.70710678118654752440;
    // The row scan and the column scan must OVERLAP by one grid line around the 45-degree
    // handover. Without it a grid line can fall in the "dead zone" between the two scan ranges
    // and leave a one-point gap in the ring. The extra line never hurts accuracy: the chosen
    // point is still the nearest grid point to a true circle crossing, so the radial error stays
    // <= half a grid spacing.
    const double kAxisOverlap = 1.0;

    //! Nearest grid index for a real position; -1 (always invalid) if it is absurdly large/NaN.
    int NearestIndex(double v)
    {
        if (!(std::fabs(v) < 1e6)) {
            return -1;
        }
        return static_cast<int>(std::floor(v + 0.5));
    }

    void Mark(std::vector<unsigned char>& marks, int n, int col, int row)
    {
        if (col >= 0 && col < n && row >= 0 && row < n) {
            marks[row * n + col] = 1;
        }
    }
}

RasterizedCircle CircleRasterizer::Rasterize(const Point2D& center, double radius, int n)
{
    RasterizedCircle result;
    if (n <= 0 || !GeometryUtils::IsFinite(center) || !(radius > 0.0) || !std::isfinite(radius)) {
        return result;
    }

    std::vector<unsigned char> marks(static_cast<size_t>(n) * n, 0);
    // A scan line is used only if it really crosses the circle (|offset| <= radius).
    const double axisLimit = std::min(radius, radius * kInvSqrt2 + kAxisOverlap);

    // Steep parts: one step per grid row.
    for (int row = 0; row < n; ++row) {
        const double dy = row - center.y;
        if (std::fabs(dy) <= axisLimit) {
            const double half = std::sqrt(std::max(0.0, radius * radius - dy * dy));
            Mark(marks, n, NearestIndex(center.x + half), row);
            Mark(marks, n, NearestIndex(center.x - half), row);
        }
    }
    // Flat parts: one step per grid column.
    for (int col = 0; col < n; ++col) {
        const double dx = col - center.x;
        if (std::fabs(dx) <= axisLimit) {
            const double half = std::sqrt(std::max(0.0, radius * radius - dx * dx));
            Mark(marks, n, col, NearestIndex(center.y + half));
            Mark(marks, n, col, NearestIndex(center.y - half));
        }
    }

    // Fallback for circles so small that no row/column crossing lands on the grid.
    bool any = false;
    for (size_t i = 0; i < marks.size() && !any; ++i) {
        any = marks[i] != 0;
    }
    if (!any) {
        double best = 1e300;
        for (int row = 0; row < n; ++row) {
            for (int col = 0; col < n; ++col) {
                const double err = std::fabs(GeometryUtils::Distance(center, Point2D(col, row)) - radius);
                best = std::min(best, err);
            }
        }
        if (best <= kInvSqrt2) {    // farthest any location can be from its nearest grid point
            for (int row = 0; row < n; ++row) {
                for (int col = 0; col < n; ++col) {
                    const double err = std::fabs(GeometryUtils::Distance(center, Point2D(col, row)) - radius);
                    if (err <= best + 1e-9) {
                        Mark(marks, n, col, row);
                    }
                }
            }
        }
    }

    // Collect the chosen points and derive the inner / outer radii from them.
    double inner = 1e300, outer = 0.0, maxErr = 0.0;
    for (int row = 0; row < n; ++row) {
        for (int col = 0; col < n; ++col) {
            if (marks[row * n + col] != 0) {
                result.points.push_back(GridIndex(col, row));
                const double d = GeometryUtils::Distance(center, Point2D(col, row));
                inner = std::min(inner, d);
                outer = std::max(outer, d);
                maxErr = std::max(maxErr, std::fabs(d - radius));
            }
        }
    }
    if (!result.points.empty()) {
        result.innerRadius = inner;
        result.outerRadius = outer;
        result.maxRadialError = maxErr;
    }
    return result;
}
