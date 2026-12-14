#include "../Shared/GridDrawing.h"
#include "../Shared/CircleFit.h"
#include "../Shared/CircleRasterizer.h"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iostream>
#include <limits>
#include <set>
#include <tuple>
#include <utility>

namespace
{
    struct Checks
    {
        int total = 0;
        int failed = 0;

        void expect(bool passed, const char* description)
        {
            ++total;
            if (!passed) {
                ++failed;
                std::cerr << "FAIL: " << description << '\n';
            }
        }
    };

    bool near(double first, double second)
    {
        return std::abs(first - second) < 1e-10;
    }

    void testIndicesAndSelection(Checks& checks)
    {
        checks.expect(GridRows == 20 && GridColumns == 20 && GridPointCount == 400, "20 x 20 grid");
        std::set<std::pair<double, double>> coordinates;
        for (std::size_t index = 0; index < GridPointCount; ++index) {
            const auto point = gridPoint(index);
            checks.expect(point && point->index == index &&
                          point->position.x == static_cast<double>(index % 20) &&
                          point->position.y == static_cast<double>(index / 20), "row-major point");
            if (point) {
                coordinates.emplace(point->position.x, point->position.y);
            }
        }
        checks.expect(coordinates.size() == 400, "400 unique positions");

        GridMask mask;
        checks.expect(mask.none() && selectedPoints(mask).empty(), "initial selection is empty");
        checks.expect(setSelected(mask, 399, true) && isSelected(mask, 399), "select last point");
        checks.expect(toggleSelection(mask, 0) && isSelected(mask, 0), "toggle on");
        const auto selected = selectedPoints(mask);
        checks.expect(selected.size() == 2 && selected.front().index == 0 &&
                      selected.back().index == 399, "selected points in row-major order");
        checks.expect(toggleSelection(mask, 0) && !isSelected(mask, 0), "toggle off");
        checks.expect(setSelected(mask, 399, false) && mask.none(), "deselect last point");
        setSelected(mask, 42, true);
        const auto invalid = std::numeric_limits<std::size_t>::max();
        checks.expect(!gridPoint(400) && !gridPoint(invalid) && !isSelected(mask, invalid) &&
                      !setSelected(mask, 400, true) && !toggleSelection(mask, invalid) &&
                      mask.count() == 1, "reject invalid indices without changing selection");
        mask.reset();
        checks.expect(mask.none() && selectedPoints(mask).empty(), "reset clears marks");
    }

    void testLayout(Checks& checks, int width, int height)
    {
        const GridLayout layout(width, height);
        checks.expect(layout.valid(), "positive viewport is valid");
        const auto first = layout.toPixel({0, 0});
        const auto last = layout.toPixel({19, 19});
        checks.expect(near(first.x + last.x, width - 1.0) &&
                      near(first.y + last.y, height - 1.0), "grid is centered");
        const double expectedPitch = (width < height ? width : height) / 21.0;
        checks.expect(near(layout.pitch(), expectedPitch) &&
                      near(last.x - first.x, 19.0 * expectedPitch) &&
                      near(last.y - first.y, 19.0 * expectedPitch), "20 points span 19 intervals on both axes");
        for (int index = 1; index < 20; ++index) {
            const double previous = index - 1.0;
            const double current = index;
            checks.expect(near(layout.toPixel({current, 0}).x - layout.toPixel({previous, 0}).x, expectedPitch) &&
                          near(layout.toPixel({0, current}).y - layout.toPixel({0, previous}).y, expectedPitch),
                          "adjacent intervals are uniform with downward Y");
        }
        checks.expect(first.x >= -0.5 && first.y >= -0.5 &&
                      last.x <= width - 0.5 && last.y <= height - 0.5,
                      "grid centers stay inside the viewport's pixel area");
        for (std::size_t index = 0; index < GridPointCount; ++index) {
            const auto grid = gridPoint(index)->position;
            const auto fromPixel = layout.toGrid(layout.toPixel(grid));
            checks.expect(fromPixel && near(fromPixel->x, grid.x) && near(fromPixel->y, grid.y),
                          "grid center round trip");
        }
        const Point2D offGrid{3.25, -0.5};
        const auto roundTrip = layout.toGrid(layout.toPixel(offGrid));
        checks.expect(roundTrip && near(roundTrip->x, offGrid.x) && near(roundTrip->y, offGrid.y),
                      "unsnapped round trip");
    }

    void testHitsAndDrawing(Checks& checks)
    {
        const GridLayout layout(421, 420); // 20px pitch, 7px hit radius.
        const auto point = layout.toPixel({6, 8});
        constexpr std::size_t expectedIndex = 166;
        checks.expect(layout.hitTest(point) == expectedIndex, "hit exact center");
        checks.expect(layout.hitTest({point.x + 7.0, point.y}) == expectedIndex, "include exact hit radius");
        checks.expect(layout.hitTest({point.x + 6.999, point.y}) == expectedIndex, "accept just inside");
        checks.expect(!layout.hitTest({point.x + 7.001, point.y}), "reject just outside");
        checks.expect(!layout.hitTest({point.x + 5.0, point.y + 5.0}), "use Euclidean distance");
        checks.expect(layout.nearestPoint({point.x + 10.0, point.y + 10.0}) == expectedIndex &&
                      !layout.hitTest({point.x + 10.0, point.y + 10.0}), "four-way tie uses first index and misses hit target");
        checks.expect(!layout.nearestPoint({-1, 0}) && !layout.hitTest({421, 0}) &&
                      !layout.hitTest({std::numeric_limits<double>::quiet_NaN(), 0}), "reject invalid clicks");
        checks.expect(!layout.hitTest({0, 0}) && !layout.hitTest({420, 419}), "ignore viewport corners outside the grid");
        checks.expect(!layout.toGrid({0, std::numeric_limits<double>::infinity()}), "reject nonfinite inverse coordinates");
        checks.expect(GridLayout(40, 40).hitRadiusPx() < GridLayout(40, 40).pitch() / 2.0,
                      "small viewport hit targets do not overlap");

        const GridLayout fractional(43, 62);
        const Point2D center = fractional.toPixel({3, 8});
        const double boundary = center.x + fractional.hitRadiusPx();
        checks.expect(fractional.hitTest({boundary, center.y}) == std::size_t{163},
                      "include a fractional hit boundary after pixel-coordinate rounding");
        checks.expect(!fractional.hitTest({boundary + 1e-6, center.y}),
                      "reject a fractional hit beyond the rounding tolerance");

        GridMask mask;
        setSelected(mask, 166, true);
        int drawn = 0;
        int blue = 0;
        drawGrid(layout, mask, [&](Point2D pixel, bool selected, double diameter) {
            ++drawn;
            if (selected) {
                ++blue;
                checks.expect(near(pixel.x, point.x) && near(pixel.y, point.y) &&
                              near(diameter, 10.0), "selected drawing position and diameter");
            }
        });
        checks.expect(drawn == 400 && blue == 1, "draw 400 points using selection colors");
        drawGrid(GridLayout(0, 10), mask, [&](Point2D, bool, double) { ++drawn; });
        checks.expect(drawn == 400, "skip invalid viewport");
    }

    void expectRaster(Checks& checks, Circle circle, std::initializer_list<std::size_t> indices,
                      std::optional<RadialBounds> bounds, const char* description)
    {
        GridMask expected;
        for (const auto index : indices) {
            expected.set(index);
        }
        const auto actual = rasterizeCircle(circle);
        const bool boundsMatch = actual && (bounds
            ? actual->bounds && actual->bounds->inner == bounds->inner &&
                                actual->bounds->outer == bounds->outer
            : !actual->bounds);
        checks.expect(actual && actual->highlighted == expected && boundsMatch, description);
    }

    void testCircleRasterization(Checks& checks)
    {
        const double halfDiagonal = 0x1.6a09e667f3bcdp-1;
        const double diagonal = 0x1.6a09e667f3bcdp+0;
        const std::initializer_list<std::size_t> eight = {189, 190, 191, 209, 211, 229, 230, 231};
        expectRaster(checks, {{10, 10}, 0.25}, {210}, RadialBounds{0, 0}, "inside-only circle");
        expectRaster(checks, {{10.5, 10.5}, 0.25}, {210, 211, 230, 231},
                     RadialBounds{halfDiagonal, halfDiagonal}, "outside-only circle at shared corner");
        expectRaster(checks, {{10.25, 10.125}, 0.25}, {210, 211},
                     RadialBounds{std::sqrt(5.0 / 64), std::sqrt(37.0 / 64)}, "fractional side tangency");
        expectRaster(checks, {{10.5, 10.5}, 0}, {210, 211, 230, 231},
                     RadialBounds{halfDiagonal, halfDiagonal}, "zero-radius tie");
        expectRaster(checks, {{10, 10}, 0}, {210}, RadialBounds{0, 0}, "zero radius at grid point");
        expectRaster(checks, {{-0.75, 10}, 0}, {}, std::nullopt, "zero radius outside grid");
        expectRaster(checks, {{10, 10}, 1}, eight, RadialBounds{1, diagonal}, "unit circle");
        expectRaster(checks, {{10, 10}, 1.25}, eight, RadialBounds{1, diagonal}, "mixed sides");
        expectRaster(checks, {{10, 10}, halfDiagonal}, eight, RadialBounds{1, diagonal},
                     "binary64 radius just above the corner distance");
        expectRaster(checks, {{10, 10}, std::nextafter(halfDiagonal, 0.0)}, {190, 209, 210, 211, 230},
                     RadialBounds{0, 1}, "binary64 radius just below the corner distance");
        expectRaster(checks, {{-1, 10}, 1}, {180, 200, 220}, RadialBounds{1, diagonal}, "clipped arc");
        expectRaster(checks, {{-2, 10}, 1}, {}, std::nullopt, "circle entirely outside the grid");
        expectRaster(checks, {{-1.5, 10}, 1}, {200}, RadialBounds{1.5, 1.5}, "tangent to footprint");
        expectRaster(checks, {{-1.5, 10}, std::nextafter(1.0, 0.0)}, {}, std::nullopt, "tangent near miss");
        expectRaster(checks, {{9.5, 9.5}, 50}, {}, std::nullopt, "circumference encloses the footprint");

        const std::initializer_list<std::size_t> columnZero =
            {0, 20, 40, 60, 80, 100, 120, 140, 160, 180, 200, 220, 240, 260, 280, 300, 320, 340, 360, 380};
        expectRaster(checks, {{-1e6, 10}, 1e6}, columnZero,
                     RadialBounds{1e6, std::sqrt(1e12 + 100.0)}, "large clipped circle");
        expectRaster(checks, {{-0x1p40, 10}, 0x1p40 - 0.5}, {200},
                     RadialBounds{0x1p40, 0x1p40}, "large exact tangent");
        expectRaster(checks, {{-1e16, 10}, 1e16}, columnZero, RadialBounds{1e16, 1e16},
                     "very large circle and coincident rounded bounds");
        expectRaster(checks, {{10.5 - 0x1p-49, 10}, 0x1p-52}, {210},
                     RadialBounds{0.5 - 0x1p-49, 0.5 - 0x1p-49}, "tiny circle beside but not touching an edge");
        expectRaster(checks, {{10, 10}, std::numeric_limits<double>::denorm_min()}, {210},
                     RadialBounds{0, 0}, "smallest positive radius");
        expectRaster(checks, {{-0x1p-53, 0}, 0.625}, {0, 1, 20}, RadialBounds{0x1p-53, 1},
                     "round an exact halfway outer radius down to even");
        expectRaster(checks, {{-3 * 0x1p-53, 0}, 0.625}, {0, 1, 20},
                     RadialBounds{3 * 0x1p-53, 1 + 0x1p-51}, "round an exact halfway outer radius up to even");

        const double max = std::numeric_limits<double>::max();
        expectRaster(checks, {{max, max}, max}, {}, std::nullopt, "finite empty circle with overflowing norms");
        expectRaster(checks, {{-max, 10}, max}, columnZero, RadialBounds{max, max},
                     "rounded finite radius at the upper binary64 limit");
        checks.expect(!rasterizeCircle({{0, 0}, -1}), "reject a negative radius");
        checks.expect(!rasterizeCircle({{0, 0}, std::numeric_limits<double>::infinity()}), "reject infinite radius");
        checks.expect(!rasterizeCircle({{std::numeric_limits<double>::quiet_NaN(), 0}, 1}), "reject NaN center");
    }

    void expectFit(Checks& checks, const std::vector<Point2D>& samples, Circle expected, double rms,
                   const char* description, double tolerance = 1e-9)
    {
        const auto outcome = fitCircle(samples);
        const auto* result = std::get_if<FittingResult>(&outcome);
        checks.expect(result && std::abs(result->circle.center.x - expected.center.x) <= tolerance &&
                      std::abs(result->circle.center.y - expected.center.y) <= tolerance &&
                      std::abs(result->circle.radius - expected.radius) <= tolerance &&
                      std::abs(result->radialRms - rms) <= std::min(tolerance, 1e-8), description);
        if (result) {
            double sum = 0.0;
            for (const auto point : samples) {
                const double distance = std::hypot(point.x - result->circle.center.x, point.y - result->circle.center.y);
                const double residual = distance - result->circle.radius;
                sum += residual * residual;
            }
            const double directRms = std::sqrt(sum / static_cast<double>(samples.size()));
            checks.expect(result->circle.radius > 0.0 && std::abs(result->radialRms - directRms) <= 1e-9,
                          "fit RMS agrees with the returned circle and every sample");
        }
    }

    void expectFitError(Checks& checks, const std::vector<Point2D>& samples, FitError expected, const char* description)
    {
        const auto outcome = fitCircle(samples);
        const auto* error = std::get_if<FitError>(&outcome);
        checks.expect(error && *error == expected, description);
    }

    void testCircleFitting(Checks& checks)
    {
        const std::vector<Point2D> triangle{{0, 0}, {4, 0}, {0, 3}};
        const Circle circumcircle{{2, 1.5}, 2.5};
        expectFit(checks, triangle, circumcircle, 0, "three noncollinear points determine their circumcircle");
        expectFit(checks, {{0, 0}, {0, 8}, {2, 0}}, {{1, 4}, std::sqrt(17.0)}, 0,
                  "pivot the larger second column and restore the original coordinate order");
        expectFit(checks, {{7, 10}, {10, 13}, {13, 10}, {10, 7}}, {{10, 10}, 3}, 0, "exact full circle");
        expectFit(checks, {{15, 10}, {14, 13}, {13, 14}, {10, 15}}, {{10, 10}, 5}, 0, "exact partial circle");
        expectFit(checks, {{6, 10}, {14, 10}, {10, 5}, {10, 15}}, {{10, 10}, 4.5}, 0.5,
                  "noisy symmetric data use the geometric radius and residual");
        expectFit(checks, {{-3, 0}, {3, 0}, {-2, 4}, {2, 4}, {0, 5}}, {{0, 1.4807787294}, 3.3287018330},
                  0.1113569025, "asymmetric radii refine away from the algebraic seed", 1e-7);
        expectFit(checks, {{-1, 0}, {0, 0.01}, {1, 0}}, {{0, -49.995}, 50.005}, 0,
                  "shallow arc with identifiable curvature", 1e-7);
        expectFit(checks, {{0, 0}, {4, 0}, {0, 3}, {0, 0}}, circumcircle, 0, "duplicate on an exact circle");
        expectFit(checks, {{6, 10}, {14, 10}, {10, 5}, {10, 15}, {6, 10}, {14, 10}},
                  {{10, 10}, 13.0 / 3.0}, std::sqrt(2.0) / 3.0, "duplicates contribute their sample weights");

        expectFit(checks, {{1e9, -1e9}, {1e9 + 4, -1e9}, {1e9, -1e9 + 3}}, {{1e9 + 2, -1e9 + 1.5}, 2.5},
                  0, "large translation preserves a representable circle", 1e-6);
        expectFit(checks, {{0, 48}, {64, 0}, {0, 0}}, {{32, 24}, 40}, 0,
                  "scaling and reordering preserve the fit");
        const auto small = fitCircle({{0, 0}, {4e-150, 0}, {0, 3e-150}});
        const auto* smallResult = std::get_if<FittingResult>(&small);
        checks.expect(smallResult && near(smallResult->circle.radius / 1e-150, 2.5) &&
                      near(smallResult->radialRms / 1e-150, 0), "normalization avoids underflow on small circles");
        const auto large = fitCircle({{0, 0}, {4e150, 0}, {0, 3e150}});
        const auto* largeResult = std::get_if<FittingResult>(&large);
        checks.expect(largeResult && near(largeResult->circle.radius / 1e150, 2.5) &&
                      near(largeResult->radialRms / 1e150, 0), "normalization avoids overflow on large circles");

        expectFitError(checks, {}, FitError::InsufficientDistinctPoints, "reject an empty selection");
        expectFitError(checks, {{0, 0}}, FitError::InsufficientDistinctPoints, "reject a singleton");
        expectFitError(checks, {{0, 0}, {1, 1}}, FitError::InsufficientDistinctPoints, "reject two distinct points");
        expectFitError(checks, {{0, 0}, {1, 1}, {0, 0}}, FitError::InsufficientDistinctPoints,
                       "duplicate rows cannot supply a third location");
        expectFitError(checks, {{0, 0}, {1, 1}, {2, 2}}, FitError::DegenerateGeometry, "reject collinear points");
        expectFitError(checks, {{-1, 0}, {0, 1e-12}, {1, 0}}, FitError::DegenerateGeometry,
                       "reject an unresolved near-collinear circle");
        expectFitError(checks, {{-1, 0}, {0, 1e-4}, {1, 0}}, FitError::DegenerateGeometry,
                       "reject an exact arc below the undamped Jacobian rank floor");
        expectFit(checks, {{-1, 0}, {0, 2e-4}, {1, 0}}, {{0, -2499.9999}, 2500.0001}, 0,
                  "fit an exact arc above the undamped Jacobian rank floor", 1e-7);
        const double translation = 0x1p53;
        expectFitError(checks, {{translation, translation}, {translation + 4, translation}, {translation, translation + 6}},
                       FitError::NumericalRange, "reject a rounded output whose RMS degrades");
        const double tiniest = std::numeric_limits<double>::denorm_min();
        expectFitError(checks, {{0, 0}, {tiniest, 0}, {0, tiniest}}, FitError::NumericalRange,
                       "reject unreliable recovery at the subnormal radius limit");
        const double limit = std::numeric_limits<double>::max();
        expectFitError(checks, {{-limit, 0}, {limit, 0}, {0, 1}}, FitError::NumericalRange,
                       "reject unrepresentable normalized offsets");
        expectFitError(checks, {{0, 0}, {1, 1}, {std::numeric_limits<double>::infinity(), 0}},
                       FitError::NonFiniteInput, "reject infinite sample coordinates");
        expectFitError(checks, {{0, std::numeric_limits<double>::quiet_NaN()}}, FitError::NonFiniteInput,
                       "validate coordinates before counting locations");

        const auto cross = fitCircle({{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {0, 0}});
        const auto* crossFit = std::get_if<FittingResult>(&cross);
        checks.expect(crossFit && std::abs(std::abs(crossFit->circle.center.x) - 0.19463588) < 1e-7 &&
                      std::abs(std::abs(crossFit->circle.center.y) - 0.19463588) < 1e-7 &&
                      std::abs(crossFit->circle.radius - 0.87062621) < 1e-7 &&
                      std::abs(crossFit->radialRms - 0.3431854484) < 1e-8, "escape a seed coincident with a sample");
        expectFit(checks, {{11, 4}, {19, 4}, {3, 5}, {0, 6}, {7, 6}, {8, 6}, {7, 9}, {18, 13},
                           {4, 14}, {11, 18}, {19, 18}, {18, 19}},
                  {{11.897787704, 11.302555511}, 8.475602549}, 2.167195316,
                  "resolve decreases near a minimum despite rounded objective ties", 1e-7);
        expectFit(checks, {{5, 0}, {10, 0}, {18, 0}, {0, 1}, {15, 1}, {4, 2}, {10, 2}, {14, 2}, {17, 2},
                           {6, 4}, {9, 4}, {11, 4}, {13, 5}, {3, 8}, {9, 8}, {13, 8}, {17, 8}, {6, 10},
                           {4, 12}, {1, 14}, {7, 14}, {10, 14}, {10, 15}, {2, 17}, {1, 18}, {9, 19}},
                  {{9.008651718, 9.055627405}, 7.604358525}, 2.918410750,
                  "compare converged candidates on the slow-iteration fixture", 1e-7);
        expectFit(checks, {{19, 4}, {17, 5}, {18, 5}, {18, 6}, {10, 9}, {15, 9}, {0, 12}, {9, 14},
                           {6, 15}, {12, 16}, {19, 16}, {0, 17}, {5, 19}},
                  {{5.815345586, 4.054010895}, 12.117062978}, 2.665577402,
                  "a valid algebraic-start fit cannot hide a better line-normal fit", 1e-7);
        // Defect A-04 regression: the line-normal starts alone converged to RMS 2.744017871 here.
        expectFit(checks, {{10, 1}, {4, 3}, {9, 4}, {16, 5}, {12, 7}, {19, 7}, {14, 8}, {16, 8}, {9, 9},
                           {3, 10}, {19, 10}, {6, 11}, {12, 11}, {1, 13}, {11, 13}, {1, 16}, {9, 16}},
                  {{8.2648, 7.8298}, 6.7306}, 2.6730698,
                  "a centroid start finds the better circle the line-normal starts miss", 1e-4);
        expectFit(checks, {{16, 0}, {7, 5}, {7, 9}, {12, 11}, {2, 15}},
                  {{-99.024747, -91.273578}, 146.712675}, 2.484017725,
                  "reject a line-dominated basin and retry from the line normal", 1e-5);
        expectFitError(checks, {{17, 3}, {17, 5}, {18, 15}, {18, 17}}, FitError::BestFitIsLine,
                       "report a line when the stationary saddle is the only candidate");
        // C-1: no finite circle beats the line, so the optimum is at infinity. Not a convergence failure.
        expectFitError(checks, {{0, 0}, {1, 1}, {2, 0}, {3, 1}, {4, 0}, {5, 1}}, FitError::BestFitIsLine,
                       "zigzag: best fit is a line");
        expectFitError(checks, {{18, 10}, {16, 13}, {13, 11}, {4, 15}}, FitError::BestFitIsLine,
                       "scattered four points: circle beats the line by under the 1e-4 margin");
        {
            std::vector<Point2D> twoRows;
            for (int column = 0; column < 20; ++column) {
                twoRows.push_back({static_cast<double>(column), 0.0});
                twoRows.push_back({static_cast<double>(column), 1.0});
            }
            expectFitError(checks, twoRows, FitError::BestFitIsLine, "two full rows: best fit is a line");
        }

        // M-1: a unit circle far from the origin. The rounded world-space center must not fail the output check.
        for (const auto& [count, offset, noise] : {std::tuple<int, double, double>{4, 1e4, 0.0}, {3, 1e7, 0.0},
                                                    {24, 1e6, 0.0}, {8, 1e8, 0.0}, {24, 1e9, 1e-3}}) {
            const double cx = offset + 1.0 / 3.0, cy = offset + 1.0 / 7.0;
            std::vector<Point2D> arc;
            for (int i = 0; i < count; ++i) {
                const double angle = 0.4 + 5.5 * i / count, wobble = noise * std::sin(7.0 * i + 1.0);
                arc.push_back({cx + std::cos(angle) + wobble, cy + std::sin(angle) - wobble});
            }
            const auto outcome = fitCircle(arc);
            const auto* result = std::get_if<FittingResult>(&outcome);
            const double slack = 16.0 * offset * std::numeric_limits<double>::epsilon() + 8.0 * noise + 1e-9;
            checks.expect(result && std::abs(result->circle.center.x - cx) <= slack &&
                          std::abs(result->circle.center.y - cy) <= slack && std::abs(result->circle.radius - 1.0) <= slack,
                          "unit circle with a large common offset is fitted to the spacing of its coordinates");
        }

        std::vector<Point2D> fullGrid;
        for (std::size_t i = 0; i < GridPointCount; ++i) {
            fullGrid.push_back(gridPoint(i)->position);
        }
        expectFit(checks, fullGrid, {{9.5, 9.5}, 7.64477846570276}, 2.83854931440822,
                  "use all 400 grid samples");
    }
}

int main()
{
    Checks checks;
    testIndicesAndSelection(checks);
    testLayout(checks, 400, 400);
    testLayout(checks, 833, 472);
    testLayout(checks, 42, 60);
    testLayout(checks, 1, 1);
    checks.expect(!GridLayout(0, 400).valid() && !GridLayout(400, 0).valid() &&
                  !GridLayout(-1, 400).hitTest({0, 0}) &&
                  !GridLayout(0, 400).toGrid({0, 0}), "reject zero and negative viewports");
    testHitsAndDrawing(checks);
    testCircleRasterization(checks);
    testCircleFitting(checks);
    std::cout << checks.total - checks.failed << '/' << checks.total << " checks passed\n";
    return checks.failed == 0 ? 0 : 1;
}
