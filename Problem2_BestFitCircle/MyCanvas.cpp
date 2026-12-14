
#include "MyCanvas.h"
#include <cstdio>
#include "Compat.h"
#include <cstdlib>
#include <iostream>

MyCanvas::MyCanvas()
: _hasCircle(false)
, _hasEllipse(false)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::setMessage(const std::string& text)
{
    _message = text;
    std::cout << text << std::endl;
}

void MyCanvas::clearAll()
{
    _grid.clearSelection();
    _hasCircle = false;
    _hasEllipse = false;
    _message.clear();
}

std::vector<Point2D> MyCanvas::selectedPoints() const
{
    const std::vector<GridIndex> selected = _grid.selectedPoints();
    std::vector<Point2D> points;
    points.reserve(selected.size());
    for (size_t i = 0; i < selected.size(); ++i) {
        // In grid space a point's position is simply (column, row).
        points.push_back(Point2D(selected[i].col, selected[i].row));
    }
    return points;
}

void MyCanvas::fitCircle()
{
    _hasCircle = false;
    const std::vector<Point2D> points = selectedPoints();
    _circle = CircleFitter::Fit(points);
    char text[200];
    if (_circle.ok()) {
        _hasCircle = true;
        std::snprintf(text, sizeof text, "Best-fit circle: center (%.2f, %.2f), radius %.2f, RMS error %.3f (grid units, %u points)",
                      _circle.center.x, _circle.center.y, _circle.radius, _circle.rmsError, static_cast<unsigned>(points.size()));
    } else if (_circle.status == FitTooFewPoints) {
        std::snprintf(text, sizeof text, "Cannot fit a circle: need at least 3 selected points (selected: %u).",
                      static_cast<unsigned>(points.size()));
    } else {
        std::snprintf(text, sizeof text, "Cannot fit a circle: %s.", FitStatusText(_circle.status));
    }
    setMessage(text);
}

void MyCanvas::fitEllipse()
{
    _hasEllipse = false;
    const std::vector<Point2D> points = selectedPoints();
    _ellipse = EllipseFitter::Fit(points);
    char text[200];
    if (_ellipse.ok()) {
        _hasEllipse = true;
        std::snprintf(text, sizeof text, "Best-fit ellipse: center (%.2f, %.2f), semi-axes %.2f x %.2f, rotation %.1f deg (%u points)",
                      _ellipse.center.x, _ellipse.center.y, _ellipse.semiMajor, _ellipse.semiMinor,
                      _ellipse.rotation * 180.0 / GeometryUtils::kPi, static_cast<unsigned>(points.size()));
    } else if (_ellipse.status == FitTooFewPoints) {
        std::snprintf(text, sizeof text, "Cannot fit an ellipse: need at least 5 selected points (selected: %u).",
                      static_cast<unsigned>(points.size()));
    } else {
        std::snprintf(text, sizeof text, "Cannot fit an ellipse: %s.", FitStatusText(_ellipse.status));
    }
    setMessage(text);
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    // Toggle on press only (not on release) so one click flips a point exactly once.
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }
    _layout.update(_width, _height);
    GridIndex picked;
    if (_layout.pickGridPoint(Point2D(x, y), picked)) {
        _grid.toggle(picked.col, picked.row);
        refresh();
    }
}

void MyCanvas::onKeyboard(unsigned char key, int /*x*/, int /*y*/)
{
    switch (key) {
    case 'g': case 'G':
        fitCircle();
        break;
    case 'e': case 'E':
        fitEllipse();
        break;
    case 'c': case 'C':
        clearAll();
        break;
    case 27: // ESC
        exit(0);
        break;
    default:
        return;
    }
    refresh();
}

void MyCanvas::display()
{
    _layout.update(_width, _height);
    clear();
    // Fixed drawing order: grid + selection, then fitted shapes on top, then text.
    drawGrid();
    drawFits();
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

void MyCanvas::drawFits()
{
    const double pixelsPerUnit = _layout.spacing();
    if (_hasCircle) {
        const Point2D c = _layout.gridToCanvas(_circle.center);
        drawCircleEx(c.x, c.y, _circle.radius * pixelsPerUnit,
                     GridConfig::kRed.r, GridConfig::kRed.g, GridConfig::kRed.b, GridConfig::kThickLine * 0.6f);
    }
    if (_hasEllipse) {
        // The grid->canvas mapping is a uniform scale + translation, so the rotation angle is
        // unchanged and the axes just scale.
        const Point2D c = _layout.gridToCanvas(_ellipse.center);
        drawEllipseEx(c.x, c.y, _ellipse.semiMajor * pixelsPerUnit, _ellipse.semiMinor * pixelsPerUnit, _ellipse.rotation,
                      GridConfig::kGreen.r, GridConfig::kGreen.g, GridConfig::kGreen.b, GridConfig::kThickLine * 0.6f);
    }
}

void MyCanvas::drawStatus()
{
    drawText(12, 20, "Click: select/deselect | G: best-fit circle | E: ellipse (extra credit) | C: clear | ESC: quit",
             GridConfig::kText.r, GridConfig::kText.g, GridConfig::kText.b);
    char count[64];
    std::snprintf(count, sizeof count, "Selected: %d", _grid.selectedCount());
    drawText(12, 38, count, GridConfig::kText.r, GridConfig::kText.g, GridConfig::kText.b);
    if (!_message.empty()) {
        drawText(12, static_cast<int>(_height) - 12, _message, GridConfig::kText.r, GridConfig::kText.g, GridConfig::kText.b);
    }
}
