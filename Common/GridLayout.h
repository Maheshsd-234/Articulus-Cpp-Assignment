#ifndef GridLayout_h
#define GridLayout_h

#include "GeometryUtils.h"
#include "GridModel.h"

//! Maps between the two coordinate spaces that the assignment asks us to keep separate:
//!   * canvas space - pixels, origin top-left, Y down (what the mouse and OpenGL deliver);
//!   * grid space   - logical units where grid point (col, row) is at (col, row).
//! The mapping is a uniform scale plus a translation, so circles stay circles and angles are
//! preserved. That lets all geometry (rasterizing, fitting) run purely in grid space, which makes
//! the results independent of the window size.
//! The grid is centered in the window and keeps square cells when the window is resized.
class GridLayout
{
public:
    explicit GridLayout(int dimension = GridConfig::kDimension);

    //! Recompute origin and spacing for the current window size (call before every use after a
    //! resize; it is cheap).
    void update(double canvasWidth, double canvasHeight);

    //! Distance in pixels between two neighboring grid points.
    double spacing() const { return _spacing; }

    Point2D gridToCanvas(const Point2D& gridPos) const;
    Point2D canvasToGrid(const Point2D& canvasPos) const;

    //! Find the grid point a click at canvasPos refers to. Runs in O(1): the nearest candidate
    //! is found by rounding the grid-space position instead of scanning all points.
    //! \return false if the click is farther than kPickToleranceFraction * spacing from every point.
    bool pickGridPoint(const Point2D& canvasPos, GridIndex& picked) const;

private:
    int _dimension;
    double _originX;    // canvas position of grid point (0, 0)
    double _originY;
    double _spacing;
};

#endif // GridLayout_h
