#include "GridModel.h"
#include <cstddef>

GridModel::GridModel(int dimension)
: _dimension(dimension > 0 ? dimension : 1)
, _selectedCount(0)
, _selected(static_cast<size_t>(_dimension) * _dimension, 0)
{
}

bool GridModel::contains(int col, int row) const
{
    return col >= 0 && col < _dimension && row >= 0 && row < _dimension;
}

bool GridModel::isSelected(int col, int row) const
{
    return contains(col, row) && _selected[row * _dimension + col] != 0;
}

void GridModel::setSelected(int col, int row, bool selected)
{
    if (!contains(col, row)) {
        return;
    }
    unsigned char& cell = _selected[row * _dimension + col];
    if ((cell != 0) != selected) {
        cell = selected ? 1 : 0;
        _selectedCount += selected ? 1 : -1;
    }
}

bool GridModel::toggle(int col, int row)
{
    if (!contains(col, row)) {
        return false;
    }
    setSelected(col, row, !isSelected(col, row));
    return isSelected(col, row);
}

void GridModel::clearSelection()
{
    _selected.assign(_selected.size(), 0);
    _selectedCount = 0;
}

std::vector<GridIndex> GridModel::selectedPoints() const
{
    std::vector<GridIndex> result;
    result.reserve(_selectedCount);
    for (int row = 0; row < _dimension; ++row) {
        for (int col = 0; col < _dimension; ++col) {
            if (_selected[row * _dimension + col] != 0) {
                result.push_back(GridIndex(col, row));
            }
        }
    }
    return result;
}
