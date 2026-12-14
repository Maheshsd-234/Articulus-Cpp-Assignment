
#include "MyCanvas.h"
#include <cstdio>
#include "Compat.h"
#include <cstdlib>
#include <iostream>

namespace
{
    // A drag shorter than this many pixels is treated as a plain click (no circle).
    const double kMinRadiusPixels = 1.0;
}

MyCanvas::MyCanvas()
: _phase(Idle)
, _radius(0.0)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::reset()
{
    _grid.clearSelection();
    _result = RasterizedCircle();
    _phase = Idle;
    _radius = 0.0;
}

double MyCanvas::radiusTo(int x, int y) const
{
    const Point2D mouseInGrid = _layout.canvasToGrid(Point2D(x, y));
    return GeometryUtils::Distance(_center, mouseInGrid);
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }
    _layout.update(_width, _height);
    if (state == GLUT_DOWN) {
        // New circle: forget the previous result and remember the EXACT click position as the
        // center (converted to grid space, deliberately not snapped to a grid point).
        reset();
        _center = _layout.canvasToGrid(Point2D(x, y));
        _phase = Dragging;
    } else if (state == GLUT_UP && _phase == Dragging) {
        _radius = radiusTo(x, y);
        if (_radius * _layout.spacing() < kMinRadiusPixels) {
            reset();                                    // click without drag: nothing to draw
        } else {
            _result = CircleRasterizer::Rasterize(_center, _radius, _grid.dimension());
            for (size_t i = 0; i < _result.points.size(); ++i) {
                _grid.setSelected(_result.points[i].col, _result.points[i].row, true);
            }
            _phase = Completed;
            std::cout << "Circle: center (" << _center.x << ", " << _center.y << ") radius " << _radius
                      << " | " << _result.points.size() << " points, inner " << _result.innerRadius
                      << ", outer " << _result.outerRadius << ", max radial error "
                      << _result.maxRadialError << " (grid units)" << std::endl;
        }
    }
    refresh();
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (_phase == Dragging) {
        _layout.update(_width, _height);
        _radius = radiusTo(x, y);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 27: // ESC
        exit(0);
        break;
    default:
        break;
    }
}

void MyCanvas::display()
{
    _layout.update(_width, _height);
    clear();
    // Fixed drawing order: grid points first, then circles on top, then text.
    drawGrid();
    drawCircles();
    drawStatus();
    swapBuffers();
}

void MyCanvas::drawGrid()
{
    for (int row = 0; row < _grid.dimension(); ++row) {
        for (int col = 0; col < _grid.dimension(); ++col) {
            const Point2D p = _layout.gridToCanvas(Point2D(col, row));
            if (_grid.isSelected(col, row)) {
                drawPointEx(p.x, p.y, GridConfig::kBlue.r, GridConfig::kBlue.g, GridConfig::kBlue.b,
                            GridConfig::kSelectedPointSize);
            } else {
                drawPointEx(p.x, p.y, GridConfig::kGray.r, GridConfig::kGray.g, GridConfig::kGray.b,
                            GridConfig::kGridPointSize);
            }
        }
    }
}

void MyCanvas::drawCircles()
{
    if (_phase == Idle) {
        return;
    }
    const Point2D center = _layout.gridToCanvas(_center);
    const double pixelsPerUnit = _layout.spacing();
    if (_phase == Dragging) {
        // Live preview while dragging: the user-specified circle only.
        drawCircleEx(center.x, center.y, _radius * pixelsPerUnit,
                     GridConfig::kBlue.r, GridConfig::kBlue.g, GridConfig::kBlue.b, GridConfig::kThinLine);
        return;
    }
    // Completed: original circle (thick blue) plus inner and outer circles (thin red).
    drawCircleEx(center.x, center.y, _radius * pixelsPerUnit,
                 GridConfig::kBlue.r, GridConfig::kBlue.g, GridConfig::kBlue.b, GridConfig::kThickLine);
    if (!_result.empty()) {
        drawCircleEx(center.x, center.y, _result.innerRadius * pixelsPerUnit,
                     GridConfig::kRed.r, GridConfig::kRed.g, GridConfig::kRed.b, GridConfig::kThinLine);
        drawCircleEx(center.x, center.y, _result.outerRadius * pixelsPerUnit,
                     GridConfig::kRed.r, GridConfig::kRed.g, GridConfig::kRed.b, GridConfig::kThinLine);
    }
}

void MyCanvas::drawStatus()
{
    drawText(12, 20, "Problem 1: press the left mouse button for the center, drag for the radius, release to rasterize.  ESC quits.",
             GridConfig::kText.r, GridConfig::kText.g, GridConfig::kText.b);
    char line[160];
    if (_phase == Completed) {
        if (_result.empty()) {
            std::snprintf(line, sizeof line, "No grid point is close enough to this circle.");
        } else {
            std::snprintf(line, sizeof line, "%u points highlighted | radius %.2f | inner %.2f | outer %.2f (grid units)",
                          static_cast<unsigned>(_result.points.size()), _radius, _result.innerRadius, _result.outerRadius);
        }
        drawText(12, static_cast<int>(_height) - 12, line, GridConfig::kText.r, GridConfig::kText.g, GridConfig::kText.b);
    }
}
