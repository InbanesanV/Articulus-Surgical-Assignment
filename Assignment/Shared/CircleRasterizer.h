#pragma once

#include "Grid.h"

struct RadialBounds
{
    double inner;
    double outer;
};

struct RasterizationResult
{
    GridMask highlighted;
    std::optional<RadialBounds> bounds;
};

// Input and output distances are in logical grid units.
// An absent result means invalid input. A valid empty mask has no bounds.
std::optional<RasterizationResult> rasterizeCircle(const Circle& circle);
