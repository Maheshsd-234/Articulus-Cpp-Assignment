#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include <vector>
#include "GeometryUtils.h"
#include "GridModel.h"

//! Result of rasterizing a circle onto the grid. All lengths are in GRID units.
struct RasterizedCircle
{
    std::vector<GridIndex> points;  //!< grid points that best represent the circle
    double innerRadius;             //!< min distance of the chosen points from the circle center
    double outerRadius;             //!< max distance of the chosen points from the circle center
    double maxRadialError;          //!< max |distance - radius| over the chosen points
    RasterizedCircle() : innerRadius(0.0), outerRadius(0.0), maxRadialError(0.0) {}
    bool empty() const { return points.empty(); }
};

//! Chooses the grid points that best represent a circle ("digital circle").
//!
//! Strategy (dominant-axis scan, a generalization of the midpoint circle algorithm to an
//! arbitrary real-valued center and radius):
//!   * Where the circle is steeper than 45 degrees (|dy| <= r/sqrt2 from the center) it crosses
//!     every grid ROW at most twice. For each row, take the two crossing X positions and pick the
//!     nearest grid COLUMN for each.
//!   * Where it is flatter than 45 degrees, do the same per grid COLUMN, picking the nearest row.
//! Each step along the dominant axis yields exactly one point per side, so the result has no
//! gaps, no clusters of redundant points, and every chosen point is within about half a grid
//! spacing of the ideal circle (see maxRadialError). Cost is O(grid dimension), not O(points).
//! If nothing is found (tiny circle between points) the single nearest point by radial error is
//! used, provided it is reasonably close (within the largest possible point-to-grid distance).
class CircleRasterizer
{
public:
    //! \param center        circle center in grid space (NOT snapped to a grid point).
    //! \param radius        circle radius in grid units; must be > 0 and finite.
    //! \param gridDimension number of grid points per axis.
    //! An invalid circle yields an empty result (never an error or crash).
    static RasterizedCircle Rasterize(const Point2D& center, double radius, int gridDimension);
};

#endif // CircleRasterizer_h
