#pragma once

#include "Geometry.h"

#include <bitset>
#include <cstddef>
#include <optional>
#include <vector>

inline constexpr std::size_t GridRows = 20;
inline constexpr std::size_t GridColumns = 20;
inline constexpr std::size_t GridPointCount = GridRows * GridColumns;

using GridMask = std::bitset<GridPointCount>;

struct GridPoint
{
    std::size_t index;
    Point2D position;
};

std::optional<GridPoint> gridPoint(std::size_t index);
bool isSelected(const GridMask& mask, std::size_t index);
bool setSelected(GridMask& mask, std::size_t index, bool selected);
bool toggleSelection(GridMask& mask, std::size_t index);
std::vector<GridPoint> selectedPoints(const GridMask& mask);

class GridLayout
{
public:
    GridLayout(int width, int height);

    bool valid() const;
    double pitch() const;
    double pointDiameterPx() const;
    double hitRadiusPx() const;

    // The inverse rejects invalid viewports and preserves finite off-grid positions.
    std::optional<Point2D> toGrid(Point2D pixel) const;
    Point2D toPixel(Point2D grid) const;
    double lengthToPixel(double gridLength) const;

    std::optional<std::size_t> nearestPoint(Point2D pixel) const;
    std::optional<std::size_t> hitTest(Point2D pixel) const;

private:
    int width_;
    int height_;
    double pitch_ = 0.0;
    Point2D origin_{};
};
