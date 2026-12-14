#pragma once

#include "Grid.h"

struct Rgb
{
    unsigned char r, g, b;
};

// The only colors either application draws.
constexpr Rgb GridGray{127, 127, 127};
constexpr Rgb SelectedBlue{0, 0, 255};
constexpr Rgb BoundRed{220, 0, 0};

constexpr Rgb pointColor(bool selected)
{
    return selected ? SelectedBlue : GridGray;
}

template<class DrawPoint>
void drawGrid(const GridLayout& layout, const GridMask& mask, DrawPoint drawPoint)
{
    if (!layout.valid()) {
        return;
    }
    const double diameter = layout.pointDiameterPx();
    for (std::size_t index = 0; index < GridPointCount; ++index) {
        drawPoint(layout.toPixel(gridPoint(index)->position), isSelected(mask, index), diameter);
    }
}
