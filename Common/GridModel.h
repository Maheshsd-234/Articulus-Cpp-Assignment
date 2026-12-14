#ifndef GridModel_h
#define GridModel_h

#include <vector>
#include "GridConfig.h"

//! Logical position of a grid point: column (X) and row (Y), both in [0, dimension).
//! In *grid space* the point at (col, row) sits exactly at the coordinates (col, row), so one
//! grid unit equals one grid spacing. Grid space knows nothing about pixels.
struct GridIndex
{
    int col;
    int row;
    GridIndex() : col(0), row(0) {}
    GridIndex(int c, int r) : col(c), row(r) {}
};

//! Stores the selection state of every point of the square grid. The model is pure data: it never
//! draws and never touches pixels, so it is shared unchanged by both programs.
class GridModel
{
public:
    explicit GridModel(int dimension = GridConfig::kDimension);

    int dimension() const { return _dimension; }
    int pointCount() const { return _dimension * _dimension; }

    //! True if (col, row) is a valid grid position.
    bool contains(int col, int row) const;
    bool isSelected(int col, int row) const;
    //! Set the state of one point; positions outside the grid are ignored.
    void setSelected(int col, int row, bool selected);
    //! Flip the state of one point. \return the new state (false for invalid positions).
    bool toggle(int col, int row);
    //! Return every point to the unselected (gray) state.
    void clearSelection();
    int selectedCount() const { return _selectedCount; }
    //! All selected points, in row-major order.
    std::vector<GridIndex> selectedPoints() const;

private:
    int _dimension;
    int _selectedCount;
    std::vector<unsigned char> _selected;   // row-major, 1 = selected
};

#endif // GridModel_h
