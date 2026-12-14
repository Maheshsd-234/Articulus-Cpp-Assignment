#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleRasterizer.h"
#include "GridLayout.h"
#include "GridModel.h"

//! Problem 1 - circle rasterization.
//! Left-button press sets the (exact, un-snapped) circle center, dragging sets the radius, and
//! releasing highlights the grid points that best represent the circle and shows the original
//! circle (thick blue) plus the inner / outer circles through those points (thin red).
//!
//! This class only handles input, state and drawing. The grid lives in GridModel, the pixel<->grid
//! conversion in GridLayout and the geometry in CircleRasterizer.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    enum Phase { Idle, Dragging, Completed };

    //! Return to the initial state: all points gray, no circle.
    void reset();
    //! Radius (grid units) of the circle currently defined by the center and a mouse position.
    double radiusTo(int x, int y) const;
    void drawGrid();
    void drawCircles();
    void drawStatus();

    GridModel _grid;
    GridLayout _layout;
    Phase _phase;
    Point2D _center;            //!< circle center in GRID space, so it survives window resizes
    double _radius;             //!< circle radius in GRID units
    RasterizedCircle _result;   //!< filled in when the mouse button is released
};

#endif // MyCanvas_h
