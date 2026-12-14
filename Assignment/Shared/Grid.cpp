#include "Grid.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    double distanceSquared(Point2D first, Point2D second)
    {
        const double dx = first.x - second.x;
        const double dy = first.y - second.y;
        return dx * dx + dy * dy;
    }
}

std::optional<GridPoint> gridPoint(std::size_t index)
{
    if (index >= GridPointCount) {
        return std::nullopt;
    }
    return GridPoint{index, {static_cast<double>(index % GridColumns),
                             static_cast<double>(index / GridColumns)}};
}

bool isSelected(const GridMask& mask, std::size_t index)
{
    return index < GridPointCount && mask[index];
}

bool setSelected(GridMask& mask, std::size_t index, bool selected)
{
    if (index >= GridPointCount) {
        return false;
    }
    mask.set(index, selected);
    return true;
}

bool toggleSelection(GridMask& mask, std::size_t index)
{
    return setSelected(mask, index, !isSelected(mask, index));
}

std::vector<GridPoint> selectedPoints(const GridMask& mask)
{
    std::vector<GridPoint> points;
    points.reserve(mask.count());
    for (std::size_t index = 0; index < GridPointCount; ++index) {
        if (mask[index]) {
            points.push_back(*gridPoint(index));
        }
    }
    return points;
}

GridLayout::GridLayout(int width, int height)
    : width_(width), height_(height)
{
    if (width_ <= 0 || height_ <= 0) {
        return;
    }
    pitch_ = std::min(width_, height_) / (static_cast<double>(GridColumns) + 1.0);
    origin_ = {(width_ - 1.0 - (GridColumns - 1) * pitch_) / 2.0,
               (height_ - 1.0 - (GridRows - 1) * pitch_) / 2.0};
}

bool GridLayout::valid() const
{
    return pitch_ > 0.0;
}

double GridLayout::pitch() const
{
    return pitch_;
}

double GridLayout::pointDiameterPx() const
{
    return std::min(10.0, 0.6 * pitch_);
}

double GridLayout::hitRadiusPx() const
{
    return std::min(0.4 * pitch_, pointDiameterPx() / 2.0 + 2.0);
}

std::optional<Point2D> GridLayout::toGrid(Point2D pixel) const
{
    if (!valid()) {
        return std::nullopt;
    }
    const Point2D grid{(pixel.x - origin_.x) / pitch_, (pixel.y - origin_.y) / pitch_};
    if (!std::isfinite(grid.x) || !std::isfinite(grid.y)) {
        return std::nullopt;
    }
    return grid;
}

Point2D GridLayout::toPixel(Point2D grid) const
{
    return {origin_.x + lengthToPixel(grid.x), origin_.y + lengthToPixel(grid.y)};
}

double GridLayout::lengthToPixel(double gridLength) const
{
    return gridLength * pitch_;
}

std::optional<std::size_t> GridLayout::nearestPoint(Point2D pixel) const
{
    if (!valid() || !std::isfinite(pixel.x) || !std::isfinite(pixel.y) ||
        pixel.x < 0.0 || pixel.x > width_ - 1.0 ||
        pixel.y < 0.0 || pixel.y > height_ - 1.0) {
        return std::nullopt;
    }

    std::size_t nearest = 0;
    double bestDistance = distanceSquared(pixel, toPixel(gridPoint(nearest)->position));
    for (std::size_t index = 1; index < GridPointCount; ++index) {
        const double distance = distanceSquared(pixel, toPixel(gridPoint(index)->position));
        // Keep the earlier row-major index on an exact tie.
        if (distance < bestDistance) {
            nearest = index;
            bestDistance = distance;
        }
    }
    return nearest;
}

std::optional<std::size_t> GridLayout::hitTest(Point2D pixel) const
{
    const auto nearest = nearestPoint(pixel);
    if (!nearest) {
        return std::nullopt;
    }

    const Point2D center = toPixel(gridPoint(*nearest)->position);
    // Forming and subtracting pixel coordinates can round an exact boundary outward.
    const double pixelScale = std::max({1.0, std::abs(center.x), std::abs(center.y),
                                        std::abs(pixel.x), std::abs(pixel.y)});
    const double tolerance = 4.0 * std::numeric_limits<double>::epsilon() * pixelScale;
    const double radius = hitRadiusPx() + tolerance;
    if (distanceSquared(pixel, center) <= radius * radius) {
        return nearest;
    }
    return std::nullopt;
}
