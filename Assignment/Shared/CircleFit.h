#pragma once

#include "Geometry.h"

#include <variant>
#include <vector>

enum class FitError
{
    InsufficientDistinctPoints,
    NonFiniteInput,
    DegenerateGeometry,
    NumericalRange,
    NoConvergence,
    // The data are fit as well by a straight line as by any finite circle (the optimum runs off to infinity).
    BestFitIsLine
};

struct FittingResult
{
    Circle circle;
    double radialRms;
};

using CircleFitOutcome = std::variant<FittingResult, FitError>;

// The circle and its radial RMS use the same units as the samples.
CircleFitOutcome fitCircle(const std::vector<Point2D>& samples);
