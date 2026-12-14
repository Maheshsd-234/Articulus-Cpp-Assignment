#ifndef MyCanvas_h
#define MyCanvas_h

#include <string>
#include "Canvas.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"
#include "GridLayout.h"
#include "GridModel.h"

//! Problem 2 - best-fit circle (plus the optional best-fit ellipse extra credit).
//!   left click : select / deselect the grid point under the cursor
//!   G          : fit and draw the best-fit circle through the selected points
//!   E          : (extra credit) fit and draw the best-fit ellipse
//!   C          : clear selection and any fitted shape
//!   ESC        : quit
//! A fitted shape stays on screen until the next G/E/C, exactly like a "compute" command; it is
//! not silently recomputed when the selection changes.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    virtual ~MyCanvas();
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;

private:
    void clearAll();
    void fitCircle();
    void fitEllipse();
    //! Selected grid points as geometry-space points (grid units).
    std::vector<Point2D> selectedPoints() const;
    void setMessage(const std::string& text);
    void drawGrid();
    void drawFits();
    void drawStatus();

    GridModel _grid;
    GridLayout _layout;
    bool _hasCircle;
    CircleFitResult _circle;        //!< valid when _hasCircle
    bool _hasEllipse;
    EllipseFitResult _ellipse;      //!< valid when _hasEllipse
    std::string _message;           //!< last result / error shown at the bottom of the window
};

#endif // MyCanvas_h
