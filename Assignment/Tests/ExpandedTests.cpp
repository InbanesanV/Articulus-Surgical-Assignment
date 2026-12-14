// Phase 8B expanded deterministic tests.
//
// Every expected value is derived independently of the code under test:
//  * Grid: closed-form formulas from ARCHITECTURE.md (pitch = min(w,h)/21, centred grid).
//  * Rasterization: an exact integer oracle. Inputs are multiples of 1/64, so every squared
//    distance is an exact integer and the closed-cell rule near^2 <= r^2 <= far^2 is decided
//    without rounding. Hand-derived cases are listed separately.
//  * Circle fit: circles constructed analytically, invariance properties, first-order
//    optimality conditions, and a pattern-search global-optimum oracle written for this file.
//  * Ellipse: no implementation exists in the repository. Those rows are NOT TESTED.
//
// Output is one Markdown table row per test: ID | Input | Expected | Actual | Status.

#include "../Shared/CircleFit.h"
#include "../Shared/CircleRasterizer.h"
#include "../Shared/Grid.h"
#include "../Shared/GridDrawing.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iostream>
#include <limits>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace
{
    // ---------------------------------------------------------------- infrastructure
    struct Row
    {
        std::string id, input, expected, actual;
        const char* status;
    };
    std::vector<Row> g_rows;

    void add(const std::string& id, const std::string& input, const std::string& expected,
             const std::string& actual, bool pass)
    {
        g_rows.push_back({id, input, expected, actual, pass ? "PASS" : "FAIL"});
    }

    void notTested(const std::string& id, const std::string& input, const std::string& expected)
    {
        g_rows.push_back({id, input, expected,
                          "No ellipse source, target or API exists in the repository", "NOT TESTED"});
    }

    std::string num(double v, int precision = 6)
    {
        char buffer[64];
        std::snprintf(buffer, sizeof buffer, "%.*g", precision, v);
        return buffer;
    }

    struct Rng
    {
        std::uint64_t state;
        explicit Rng(std::uint64_t seed) : state(seed) {}
        std::uint32_t next()
        {
            state = state * 6364136223846793005ULL + 1442695040888963407ULL;
            return static_cast<std::uint32_t>(state >> 33); // 31 random bits
        }
        double uniform() { return next() / 2147483648.0; }                       // [0,1)
        double range(double lo, double hi) { return lo + (hi - lo) * uniform(); }
        long long integer(long long lo, long long hi)                            // inclusive
        {
            return lo + static_cast<long long>(next() % static_cast<std::uint32_t>(hi - lo + 1));
        }
    };

    // Aggregates a sweep: total cases, failures, worst numeric error, first failing example.
    struct Tally
    {
        long total = 0, bad = 0;
        double maxError = 0.0;
        std::string first;
        void check(bool good, const std::string& example)
        {
            ++total;
            if (!good) {
                ++bad;
                if (first.empty()) {
                    first = example;
                }
            }
        }
        void error(double e) { maxError = std::max(maxError, e); }
        bool passed() const { return bad == 0 && total > 0; }
        std::string text() const
        {
            std::string s = std::to_string(total) + " cases, " + std::to_string(bad) + " failures, max error " + num(maxError, 3);
            if (!first.empty()) {
                s += "; first failure: " + first;
            }
            return s;
        }
    };

    constexpr double Pi = 3.14159265358979323846;
    const std::vector<std::pair<int, int>> Views = {
        {400, 400}, {833, 472}, {472, 833}, {1920, 1080}, {21, 21}, {100, 37}, {37, 100}, {5, 5}, {2, 3}, {1, 1}};

    std::string viewText(int w, int h) { return std::to_string(w) + "x" + std::to_string(h); }
    double expectedPitch(int w, int h) { return std::min(w, h) / 21.0; }

    // ---------------------------------------------------------------------- GRID
    void gridTests()
    {
        // G-01 exactly 400 unique points with row-major index and integer coordinates.
        {
            std::set<std::pair<double, double>> unique;
            Tally t;
            for (std::size_t i = 0; i < GridPointCount; ++i) {
                const auto p = gridPoint(i);
                const bool good = p && p->index == i && p->position.x == static_cast<double>(i % 20) &&
                                  p->position.y == static_cast<double>(i / 20);
                t.check(good, "index " + std::to_string(i));
                if (p) {
                    unique.emplace(p->position.x, p->position.y);
                }
            }
            add("G-01", "gridPoint(i) for i = 0..399", "400 points, 400 unique (col,row) = (i mod 20, i div 20), index == i",
                std::to_string(unique.size()) + " unique; " + t.text(), unique.size() == 400 && t.passed() && GridPointCount == 400);
        }
        // G-02 uniform spacing equal to min(w,h)/21 on both axes, every viewport.
        {
            Tally t;
            Rng rng(11);
            for (auto [w, h] : Views) {
                const GridLayout layout(w, h);
                const double pitch = expectedPitch(w, h);
                t.check(layout.valid() && std::abs(layout.pitch() - pitch) < 1e-12, "pitch " + viewText(w, h));
                for (int i = 1; i < 20; ++i) {
                    const int j = static_cast<int>(rng.integer(0, 19));
                    const double dx = layout.toPixel({double(i), double(j)}).x - layout.toPixel({double(i - 1), double(j)}).x;
                    const double dy = layout.toPixel({double(j), double(i)}).y - layout.toPixel({double(j), double(i - 1)}).y;
                    t.error(std::max(std::abs(dx - pitch), std::abs(dy - pitch)));
                    t.check(std::abs(dx - pitch) < 1e-9 && std::abs(dy - pitch) < 1e-9, "spacing " + viewText(w, h));
                }
            }
            add("G-02", "10 viewports (400x400, 833x472, 472x833, 1920x1080, 21x21, 100x37, 37x100, 5x5, 2x3, 1x1); 19 intervals per axis",
                "every adjacent spacing = min(w,h)/21 within 1e-9", t.text(), t.passed());
        }
        // G-03 grid centred in the pixel-centre area [0,w-1] x [0,h-1].
        {
            Tally t;
            for (auto [w, h] : Views) {
                const GridLayout layout(w, h);
                const auto a = layout.toPixel({0, 0});
                const auto b = layout.toPixel({19, 19});
                t.error(std::max(std::abs(a.x + b.x - (w - 1.0)), std::abs(a.y + b.y - (h - 1.0))));
                t.check(std::abs(a.x + b.x - (w - 1.0)) < 1e-9 && std::abs(a.y + b.y - (h - 1.0)) < 1e-9,
                        "centre " + viewText(w, h));
            }
            add("G-03", "toPixel(0,0) + toPixel(19,19) on 10 viewports", "sum = (w-1, h-1): grid centred", t.text(), t.passed());
        }
        // G-04 axis orientation: x grows with column, y grows with row, each independent of the other.
        {
            Tally t;
            const GridLayout layout(500, 400);
            for (int i = 0; i < 20; ++i) {
                for (int j = 0; j < 20; ++j) {
                    const auto p = layout.toPixel({double(i), double(j)});
                    const auto q = layout.toPixel({double(i), 0});
                    const auto r = layout.toPixel({0, double(j)});
                    t.check(p.x == q.x && p.y == r.y, "col " + std::to_string(i) + " row " + std::to_string(j));
                }
            }
            t.check(layout.toPixel({1, 0}).x > layout.toPixel({0, 0}).x && layout.toPixel({0, 1}).y > layout.toPixel({0, 0}).y,
                    "direction");
            add("G-04", "toPixel(col,row) on 500x400", "x depends on col only, y on row only, both increase", t.text(), t.passed());
        }
        // G-05 round trips, including off-grid and out-of-viewport positions.
        {
            Tally t;
            Rng rng(5);
            for (auto [w, h] : Views) {
                const GridLayout layout(w, h);
                for (int n = 0; n < 300; ++n) {
                    const Point2D g{rng.range(-8, 28), rng.range(-8, 28)};
                    const auto back = layout.toGrid(layout.toPixel(g));
                    const double e = back ? std::max(std::abs(back->x - g.x), std::abs(back->y - g.y)) : 1e9;
                    t.error(e);
                    t.check(e < 1e-9, "grid->pixel->grid " + viewText(w, h));
                    const Point2D px{rng.range(-50, w + 50.0), rng.range(-50, h + 50.0)};
                    const auto g2 = layout.toGrid(px);
                    const auto px2 = g2 ? layout.toPixel(*g2) : Point2D{1e9, 1e9};
                    const double e2 = std::max(std::abs(px2.x - px.x), std::abs(px2.y - px.y));
                    t.error(e2 / std::max(1.0, std::max(double(w), double(h))));
                    t.check(e2 < 1e-9 * std::max(1.0, std::max(double(w), double(h))), "pixel->grid->pixel " + viewText(w, h));
                }
            }
            add("G-05", "3000 random grid positions (-8..28) and 3000 pixels (outside the window included) on 10 viewports",
                "round-trip error < 1e-9 (relative to window size for pixels)", t.text(), t.passed());
        }
        // G-06 lengthToPixel is exactly pitch scaling.
        {
            Tally t;
            for (auto [w, h] : Views) {
                const GridLayout layout(w, h);
                for (double len : {0.0, 0.5, 1.0, 7.25, 100.0}) {
                    t.check(std::abs(layout.lengthToPixel(len) - len * expectedPitch(w, h)) < 1e-9, "length " + num(len));
                }
            }
            add("G-06", "lengthToPixel(L), L in {0,0.5,1,7.25,100}, 10 viewports", "L * min(w,h)/21", t.text(), t.passed());
        }
        // G-07 hit radius / dot diameter formula from ARCHITECTURE.md.
        {
            Tally t;
            for (int pitch : {1, 3, 5, 10, 15, 20, 40, 100}) {
                const GridLayout layout(21 * pitch, 21 * pitch);
                const double dot = std::min(10.0, 0.6 * pitch);
                const double hit = std::min(0.4 * pitch, dot / 2.0 + 2.0);
                t.check(std::abs(layout.pointDiameterPx() - dot) < 1e-9 && std::abs(layout.hitRadiusPx() - hit) < 1e-9,
                        "pitch " + std::to_string(pitch) + " got dot " + num(layout.pointDiameterPx()) + " hit " + num(layout.hitRadiusPx()) +
                            " want " + num(dot) + " " + num(hit));
                t.check(layout.hitRadiusPx() < pitch / 2.0, "hit radius below half pitch");
            }
            add("G-07", "pitch in {1,3,5,10,15,20,40,100} px", "dot = min(10, 0.6p); hit = min(0.4p, dot/2 + 2); hit < p/2", t.text(), t.passed());
        }
        // G-08 selection threshold on the 420x420 viewport (pitch 20 px, hit radius 7 px).
        {
            const GridLayout layout(420, 420);
            Tally inside, outside, exact, between;
            for (std::size_t i = 0; i < GridPointCount; ++i) {
                const auto c = layout.toPixel(gridPoint(i)->position);
                for (int k = 0; k < 8; ++k) {
                    const double a = k * Pi / 4.0;
                    const auto at = [&](double d) { return Point2D{c.x + d * std::cos(a), c.y + d * std::sin(a)}; };
                    inside.check(layout.hitTest(at(6.99)) == i, "inside point " + std::to_string(i));
                    outside.check(!layout.hitTest(at(7.01)), "outside point " + std::to_string(i));
                }
                exact.check(layout.hitTest({c.x + 7.0, c.y}) == i && layout.hitTest({c.x, c.y - 7.0}) == i,
                            "exact boundary point " + std::to_string(i));
                if (i % 20 != 19) {
                    between.check(!layout.hitTest({c.x + 10.0, c.y}), "midpoint between neighbours");
                }
            }
            add("G-08a", "400 points x 8 directions at 6.99 px from the centre (pitch 20, hit radius 7)", "hit returns that point's index", inside.text(), inside.passed());
            add("G-08b", "400 points x 8 directions at 7.01 px", "no hit", outside.text(), outside.passed());
            add("G-08c", "400 points at exactly 7.0 px along +x and -y", "inclusive boundary: hit returns that index", exact.text(), exact.passed());
            add("G-08d", "380 midpoints between horizontal neighbours (10 px away)", "no hit", between.text(), between.passed());
        }
        // G-09 selection set / toggle / reset against an independent std::set model.
        {
            Tally t;
            Rng rng(3);
            GridMask mask;
            std::set<std::size_t> model;
            for (int step = 0; step < 4000; ++step) {
                const std::size_t index = static_cast<std::size_t>(rng.integer(0, 399));
                if (step % 3 == 0) {
                    const bool want = rng.integer(0, 1) == 1;
                    t.check(setSelected(mask, index, want), "setSelected returns true");
                    if (want) {
                        model.insert(index);
                    } else {
                        model.erase(index);
                    }
                } else {
                    t.check(toggleSelection(mask, index), "toggleSelection returns true");
                    if (!model.erase(index)) {
                        model.insert(index);
                    }
                }
                t.check(isSelected(mask, index) == (model.count(index) == 1), "isSelected matches model");
            }
            const auto listed = selectedPoints(mask);
            bool ordered = listed.size() == model.size();
            std::size_t k = 0;
            for (auto idx : model) {
                if (k >= listed.size() || listed[k].index != idx || listed[k].position.x != double(idx % 20) ||
                    listed[k].position.y != double(idx / 20)) {
                    ordered = false;
                }
                ++k;
            }
            t.check(ordered && mask.count() == model.size(), "selectedPoints is ascending, unique and equals model");
            mask.reset();
            t.check(mask.none() && selectedPoints(mask).empty(), "reset clears");
            for (std::size_t i = 0; i < GridPointCount; ++i) {
                toggleSelection(mask, i);
            }
            t.check(mask.all() && selectedPoints(mask).size() == 400, "all 400 selectable");
            mask.reset();
            t.check(mask.none(), "reset after full selection");
            add("G-09", "4000 random set/toggle operations, enumeration, reset, full selection", "mask equals an independent std::set model; reset empties", t.text(), t.passed());
        }
        // G-10 invalid indices never alter the mask.
        {
            Tally t;
            GridMask mask;
            mask.set(7);
            mask.set(399);
            const GridMask before = mask;
            const std::size_t bad[] = {400, 401, 1000, std::numeric_limits<std::size_t>::max() / 2, std::numeric_limits<std::size_t>::max()};
            for (auto i : bad) {
                t.check(!gridPoint(i), "gridPoint " + std::to_string(i));
                t.check(!isSelected(mask, i), "isSelected");
                t.check(!setSelected(mask, i, true), "setSelected");
                t.check(!setSelected(mask, i, false), "setSelected false");
                t.check(!toggleSelection(mask, i), "toggle");
            }
            t.check(mask == before, "mask unchanged");
            add("G-10", "indices 400, 401, 1000, SIZE_MAX/2, SIZE_MAX on gridPoint, isSelected, setSelected, toggleSelection",
                "all rejected, mask unchanged", t.text(), t.passed());
        }
        // G-11 invalid viewports reject all mapping and draw nothing.
        {
            Tally t;
            const std::pair<int, int> invalid[] = {{0, 0}, {0, 5}, {5, 0}, {-1, -1}, {-7, 20}, {20, -7},
                                                   {std::numeric_limits<int>::min(), 10}, {10, std::numeric_limits<int>::min()}};
            for (auto [w, h] : invalid) {
                const GridLayout layout(w, h);
                int drawn = 0;
                drawGrid(layout, GridMask{}, [&](Point2D, bool, double) { ++drawn; });
                t.check(!layout.valid() && !layout.toGrid({1, 1}) && !layout.hitTest({1, 1}) && !layout.nearestPoint({1, 1}) && drawn == 0,
                        "viewport " + viewText(w, h));
            }
            add("G-11", "viewports 0x0, 0x5, 5x0, -1x-1, -7x20, 20x-7, INT_MIN x 10, 10 x INT_MIN", "valid() false; toGrid, hitTest, nearestPoint empty; nothing drawn", t.text(), t.passed());
        }
        // G-12 non-finite and extreme pixel input, and the largest viewport.
        {
            Tally t;
            const GridLayout layout(420, 420);
            const double nan = std::numeric_limits<double>::quiet_NaN();
            const double inf = std::numeric_limits<double>::infinity();
            for (Point2D p : {Point2D{nan, 1}, Point2D{1, nan}, Point2D{inf, 1}, Point2D{1, -inf}, Point2D{1e308, 1e308}}) {
                t.check(!layout.hitTest(p), "hitTest rejects non-finite or far pixel");
            }
            const int big = std::numeric_limits<int>::max();
            const GridLayout huge(big, big);
            t.check(huge.valid() && std::isfinite(huge.pitch()) && std::abs(huge.pitch() - big / 21.0) < 1.0, "INT_MAX viewport");
            add("G-12", "NaN/inf/1e308 pixels; INT_MAX x INT_MAX viewport", "non-finite pixels rejected; huge viewport valid with pitch INT_MAX/21", t.text(), t.passed());
        }
        // G-13 resized windows: every grid centre still maps back to its own index.
        {
            Tally t;
            long viewports = 0;
            for (int w : {21, 22, 40, 50, 99, 333, 800, 1920}) {
                for (int h : {21, 22, 40, 50, 99, 333, 1080}) {
                    const GridLayout layout(w, h);
                    ++viewports;
                    for (std::size_t i = 0; i < GridPointCount; ++i) {
                        t.check(layout.hitTest(layout.toPixel(gridPoint(i)->position)) == i,
                                "viewport " + viewText(w, h) + " index " + std::to_string(i));
                    }
                }
            }
            add("G-13", std::to_string(viewports) + " viewports (w in 21..1920, h in 21..1080), hitTest at each of 400 centres",
                "hitTest(toPixel(point i)) == i for every i", t.text(), t.passed());
        }
        // G-14 tiny viewports: layout stays finite and centres stay inside the pixel area.
        {
            Tally t;
            for (int w : {1, 2, 3, 7, 20}) {
                for (int h : {1, 2, 3, 7, 20}) {
                    const GridLayout layout(w, h);
                    for (std::size_t i = 0; i < GridPointCount; ++i) {
                        const auto p = layout.toPixel(gridPoint(i)->position);
                        t.check(std::isfinite(p.x) && std::isfinite(p.y) && p.x >= -0.5 - 1e-9 && p.x <= w - 0.5 + 1e-9 &&
                                    p.y >= -0.5 - 1e-9 && p.y <= h - 0.5 + 1e-9,
                                "viewport " + viewText(w, h));
                    }
                }
            }
            add("G-14", "25 viewports with w,h in {1,2,3,7,20}", "all 400 centres finite and inside [-0.5, size-0.5]", t.text(), t.passed());
        }
    }

    // ------------------------------------------------------------- RASTERIZATION
    // Exact oracle on a 1/64 lattice. Units are 1/64 grid unit, so all squares are exact integers.
    struct Oracle
    {
        GridMask mask;
        double inner = 0.0, outer = 0.0;
    };

    Oracle oracle(long long cx, long long cy, long long radius)
    {
        Oracle o;
        long long minD = std::numeric_limits<long long>::max(), maxD = -1;
        for (long long j = 0; j < 20; ++j) {
            for (long long i = 0; i < 20; ++i) {
                const long long ax = std::llabs(cx - 64 * i), ay = std::llabs(cy - 64 * j);
                const long long nx = std::max(ax - 32, 0LL), ny = std::max(ay - 32, 0LL);
                const long long fx = ax + 32, fy = ay + 32;
                const long long r2 = radius * radius;
                if (nx * nx + ny * ny <= r2 && r2 <= fx * fx + fy * fy) {
                    o.mask.set(static_cast<std::size_t>(j * 20 + i));
                    const long long d2 = ax * ax + ay * ay;
                    minD = std::min(minD, d2);
                    maxD = std::max(maxD, d2);
                }
            }
        }
        if (o.mask.any()) {
            o.inner = std::sqrt(static_cast<double>(minD)) / 64.0;
            o.outer = std::sqrt(static_cast<double>(maxD)) / 64.0;
        }
        return o;
    }

    // Compares production against the oracle and checks result invariants. Returns pass/fail.
    bool compareRaster(Tally& match, Tally& invariants, long long cx, long long cy, long long r, const std::string& label)
    {
        const Circle circle{{cx / 64.0, cy / 64.0}, r / 64.0};
        const auto got = rasterizeCircle(circle);
        const Oracle want = oracle(cx, cy, r);
        const std::string where = label + " c=(" + num(circle.center.x) + "," + num(circle.center.y) + ") r=" + num(circle.radius);
        if (!got) {
            match.check(false, where + " returned no result");
            return false;
        }
        bool good = got->highlighted == want.mask && got->bounds.has_value() == want.mask.any();
        if (good && want.mask.any()) {
            const double ei = std::abs(got->bounds->inner - want.inner), eo = std::abs(got->bounds->outer - want.outer);
            match.error(std::max(ei, eo));
            good = ei <= 1e-12 * (1 + want.inner) && eo <= 1e-12 * (1 + want.outer);
        }
        match.check(good, where + " mask " + std::to_string(got->highlighted.count()) + " vs " + std::to_string(want.mask.count()));

        // Invariants that do not use the oracle.
        bool inv = got->highlighted.count() <= 400;
        if (got->bounds) {
            inv = inv && got->bounds->inner <= got->bounds->outer && got->bounds->inner >= 0.0;
            // A cell centre is within half a cell diagonal (0.70711) of some point at distance r.
            inv = inv && got->bounds->inner >= circle.radius - 0.70711 - 1e-9 && got->bounds->outer <= circle.radius + 0.70711 + 1e-9;
            for (const auto& p : selectedPoints(got->highlighted)) {
                const double d = std::hypot(p.position.x - circle.center.x, p.position.y - circle.center.y);
                inv = inv && d >= got->bounds->inner - 1e-9 && d <= got->bounds->outer + 1e-9;
            }
        } else {
            inv = inv && got->highlighted.none();
        }
        invariants.check(inv, where + " invariant");
        return good && inv;
    }

    void expectCase(const std::string& id, const std::string& input, Circle c, std::set<std::size_t> cells,
                    std::optional<RadialBounds> bounds, const std::string& why)
    {
        const auto got = rasterizeCircle(c);
        std::set<std::size_t> actual;
        std::string bText = "none";
        bool good = got.has_value();
        if (got) {
            for (const auto& p : selectedPoints(got->highlighted)) {
                actual.insert(p.index);
            }
            if (got->bounds) {
                bText = "[" + num(got->bounds->inner, 9) + "," + num(got->bounds->outer, 9) + "]";
            }
            good = actual == cells && got->bounds.has_value() == bounds.has_value();
            if (good && bounds) {
                good = std::abs(got->bounds->inner - bounds->inner) < 1e-12 && std::abs(got->bounds->outer - bounds->outer) < 1e-12;
            }
        }
        std::string expectedText = std::to_string(cells.size()) + " cells";
        std::string actualText = got ? std::to_string(actual.size()) + " cells, bounds " + bText : "no result";
        if (cells.size() <= 8) {
            expectedText += " {";
            for (auto i : cells) expectedText += std::to_string(i) + ",";
            expectedText += "}";
        }
        expectedText += bounds ? ", bounds [" + num(bounds->inner, 9) + "," + num(bounds->outer, 9) + "]" : ", no bounds";
        add(id, input, expectedText + " (" + why + ")", actualText, good);
    }

    void rasterTests()
    {
        const double halfDiagonal = std::sqrt(0.5);
        // Hand-derived cases (closed unit cell around each point; member iff near <= r <= far).
        expectCase("R-01", "centre (10,10) r=1 (on-grid)", {{10, 10}, 1.0}, {189, 190, 191, 209, 211, 229, 230, 231},
                   RadialBounds{1.0, std::sqrt(2.0)},
                   "4 edge neighbours near 0.5/far 1.5 and 4 diagonals near 0.707/far 2.12 qualify; the centre cell has far 0.707 < 1");
        expectCase("R-02", "centre (10,10) r=0", {{10, 10}, 0.0}, {210}, RadialBounds{0, 0}, "only the cell containing the centre");
        expectCase("R-03", "centre (2.5,3.5) r=0 (off-grid corner tie)", {{2.5, 3.5}, 0.0}, {62, 63, 82, 83},
                   RadialBounds{halfDiagonal, halfDiagonal}, "point lies on the shared corner of four closed cells");
        expectCase("R-04", "centre (10,10) r=0.25 (small)", {{10, 10}, 0.25}, {210}, RadialBounds{0, 0}, "neighbours have near 0.5 > 0.25");
        expectCase("R-05", "centre (10.3,10.2) r=0.1 (off-grid, small)", {{10.3, 10.2}, 0.1}, {210},
                   RadialBounds{std::hypot(0.3, 0.2), std::hypot(0.3, 0.2)}, "centre inside cell (10,10), neighbours have near >= 0.2");
        expectCase("R-06", "centre (9.5,9.5) r=0.5", {{9.5, 9.5}, 0.5}, {189, 190, 209, 210},
                   RadialBounds{halfDiagonal, halfDiagonal}, "four cells meet at the centre; outer ring cells have near 1.0");
        expectCase("R-07", "centre (-1.5,10) r=1 (tangent to the footprint edge x=-0.5)", {{-1.5, 10}, 1.0}, {200},
                   RadialBounds{1.5, 1.5}, "near of cell (0,10) is exactly 1 (closed boundary); (0,9) has near 1.118");
        expectCase("R-08", "centre (-3,10) r=1 (outside the grid)", {{-3, 10}, 1.0}, {}, std::nullopt, "nearest cell edge is 2.5 away");
        expectCase("R-09", "centre (9.5,9.5) r=50 (circle encloses the whole grid)", {{9.5, 9.5}, 50.0}, {}, std::nullopt,
                   "largest far distance is 14.2 < 50");
        expectCase("R-10", "centre (1e300,1e300) r=1", {{1e300, 1e300}, 1.0}, {}, std::nullopt, "extreme coordinates are empty, not an error");
        expectCase("R-11", "centre (0,0) r=1e300", {{0, 0}, 1e300}, {}, std::nullopt, "extreme radius is empty, not an error");
        {
            // Exact ties: near = 5 (3-4-5 offset) and far = 5 (4-3 offset) for the cell at (10,10).
            const auto at = [](Circle c) {
                const auto r = rasterizeCircle(c);
                return r && r->highlighted.test(210);
            };
            const bool nearTie = at({{13.5, 14.5}, 5.0}) && !at({{13.5, 14.5}, std::nextafter(5.0, 0.0)});
            const bool farTie = at({{13.5, 12.5}, 5.0}) && !at({{13.5, 12.5}, std::nextafter(5.0, 10.0)});
            add("R-12", "cell (10,10): centre (13.5,14.5) r=5 and r=5-ulp; centre (13.5,12.5) r=5 and r=5+ulp",
                "included at exactly near=5 and far=5, excluded one ulp outside either",
                std::string("near tie ") + (nearTie ? "ok" : "wrong") + ", far tie " + (farTie ? "ok" : "wrong"), nearTie && farTie);
        }

        // Oracle sweeps.
        Tally mAll, iAll;
        Rng rng(2024);
        const auto sweep = [&](const char* id, const char* input, int count, auto makeCase) {
            Tally match, inv;
            for (int n = 0; n < count; ++n) {
                long long cx, cy, r;
                makeCase(cx, cy, r);
                compareRaster(match, inv, cx, cy, r, id);
            }
            mAll.total += match.total; mAll.bad += match.bad; mAll.maxError = std::max(mAll.maxError, match.maxError);
            iAll.total += inv.total; iAll.bad += inv.bad;
            if (mAll.first.empty()) mAll.first = match.first;
            if (iAll.first.empty()) iAll.first = inv.first;
            add(id, input, "mask and bounds equal the exact integer oracle; invariants hold", match.text() + " | invariants: " + inv.text(),
                match.passed() && inv.passed());
        };
        sweep("R-13", "600 circles, integer on-grid centres, integer radii 0..25", 600, [&](long long& cx, long long& cy, long long& r) {
            cx = 64 * rng.integer(0, 19); cy = 64 * rng.integer(0, 19); r = 64 * rng.integer(0, 25); });
        sweep("R-14", "600 circles, off-grid centres inside the grid, radii 0..25 (1/64 steps)", 600, [&](long long& cx, long long& cy, long long& r) {
            cx = rng.integer(0, 19 * 64); cy = rng.integer(0, 19 * 64); r = rng.integer(0, 25 * 64); });
        sweep("R-15", "600 circles, small radii 0..1, centres in -2..21", 600, [&](long long& cx, long long& cy, long long& r) {
            cx = rng.integer(-2 * 64, 21 * 64); cy = rng.integer(-2 * 64, 21 * 64); r = rng.integer(0, 64); });
        sweep("R-16", "600 circles, large radii 20..60, centres in -40..60", 600, [&](long long& cx, long long& cy, long long& r) {
            cx = rng.integer(-40 * 64, 60 * 64); cy = rng.integer(-40 * 64, 60 * 64); r = rng.integer(20 * 64, 60 * 64); });
        sweep("R-17", "600 circles, centres outside the grid footprint (clipped or empty), radii 0..50", 600, [&](long long& cx, long long& cy, long long& r) {
            do { cx = rng.integer(-40 * 64, 60 * 64); cy = rng.integer(-40 * 64, 60 * 64); }
            while (cx > -32 && cx < 19 * 64 + 32 && cy > -32 && cy < 19 * 64 + 32);
            r = rng.integer(0, 50 * 64); });
        sweep("R-18", "600 exact boundary circles: radius equals a cell's near (or far) distance via Pythagorean offsets", 600,
              [&](long long& cx, long long& cy, long long& r) {
                  static const int triples[][3] = {{3, 4, 5}, {5, 12, 13}, {8, 6, 10}, {0, 7, 7}, {7, 0, 7}, {9, 12, 15}, {8, 15, 17}, {20, 21, 29}};
                  const auto& t = triples[rng.integer(0, 7)];
                  const long long ci = rng.integer(0, 19), cj = rng.integer(0, 19);
                  const bool useFar = rng.integer(0, 1) == 1;
                  const long long sx = rng.integer(0, 1) ? 1 : -1, sy = rng.integer(0, 1) ? 1 : -1;
                  // near: |c-i| = a + 0.5 gives near dx = a. far: |c-i| = a - 0.5 gives far dx = a.
                  const long long offX = 64 * t[0] + (useFar ? -32 : 32), offY = 64 * t[1] + (useFar ? -32 : 32);
                  cx = 64 * ci + sx * offX; cy = 64 * cj + sy * offY; r = 64 * t[2]; });
        add("R-19", "all 3600 oracle circles above (R-13..R-18)", "no mismatch and no invariant violation",
            mAll.text() + " | invariants: " + iAll.text(), mAll.passed() && iAll.passed());

        // Duplicate prevention and repeated execution.
        {
            Tally t;
            Rng r2(77);
            for (int n = 0; n < 1000; ++n) {
                const Circle c{{r2.range(-5, 25), r2.range(-5, 25)}, r2.range(0, 30)};
                const auto first = rasterizeCircle(c);
                (void)rasterizeCircle({{r2.range(0, 19), r2.range(0, 19)}, r2.range(0, 10)}); // interleaved unrelated call
                const auto again = rasterizeCircle(c);
                const auto third = rasterizeCircle(c);
                bool same = first.has_value() && again.has_value() && third.has_value();
                if (same) {
                    same = first->highlighted == again->highlighted && again->highlighted == third->highlighted &&
                           first->bounds.has_value() == again->bounds.has_value() && again->bounds.has_value() == third->bounds.has_value();
                    if (same && first->bounds) {
                        same = first->bounds->inner == again->bounds->inner && first->bounds->outer == again->bounds->outer &&
                               again->bounds->inner == third->bounds->inner && again->bounds->outer == third->bounds->outer;
                    }
                    std::set<std::size_t> unique;
                    for (const auto& p : selectedPoints(first->highlighted)) unique.insert(p.index);
                    same = same && unique.size() == first->highlighted.count();
                }
                t.check(same, "circle " + std::to_string(n));
            }
            add("R-20", "1000 random circles, each run 3 times with an unrelated call between", "bit-identical mask and bounds each time; selected indices unique",
                t.text(), t.passed());
        }
        // Symmetry about the grid centre (9.5, 9.5).
        {
            Tally t;
            for (int k = 0; k <= 40; ++k) {
                const double radius = k * 0.25;
                const auto r = rasterizeCircle({{9.5, 9.5}, radius});
                bool sym = r.has_value();
                for (std::size_t j = 0; sym && j < 20; ++j)
                    for (std::size_t i = 0; i < 20; ++i) {
                        const bool v = r->highlighted.test(j * 20 + i);
                        sym = sym && v == r->highlighted.test(j * 20 + (19 - i)) && v == r->highlighted.test((19 - j) * 20 + i) &&
                              v == r->highlighted.test(i * 20 + j);
                    }
                t.check(sym, "radius " + num(radius));
            }
            add("R-21", "centre (9.5,9.5), r = 0, 0.25, ..., 10", "mask symmetric under both reflections and transposition", t.text(), t.passed());
        }
        // Translation by whole grid units moves the mask by the same offset.
        {
            Tally t;
            Rng r3(9);
            for (int n = 0; n < 300; ++n) {
                const Point2D c{r3.range(8, 11), r3.range(8, 11)};
                const double radius = r3.range(0, 3.5);
                const int dx = static_cast<int>(r3.integer(-5, 5)), dy = static_cast<int>(r3.integer(-5, 5));
                const auto a = rasterizeCircle({c, radius});
                const auto b = rasterizeCircle({{c.x + dx, c.y + dy}, radius});
                bool ok = a && b && a->highlighted.count() == b->highlighted.count();
                if (ok) {
                    for (const auto& p : selectedPoints(a->highlighted)) {
                        ok = ok && b->highlighted.test(static_cast<std::size_t>((p.position.y + dy) * 20 + (p.position.x + dx)));
                    }
                    if (a->bounds && b->bounds) {
                        t.error(std::abs(a->bounds->inner - b->bounds->inner));
                        ok = ok && std::abs(a->bounds->inner - b->bounds->inner) < 1e-9 && std::abs(a->bounds->outer - b->bounds->outer) < 1e-9;
                    }
                }
                t.check(ok, "case " + std::to_string(n));
            }
            add("R-22", "300 interior circles (centre 8..11, r<=3.5) shifted by whole-unit offsets within +-5", "identical mask shifted, bounds equal within 1e-9", t.text(), t.passed());
        }
        // Invalid input.
        {
            const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
            const Circle bad[] = {{{nan, 0}, 1}, {{0, nan}, 1}, {{inf, 0}, 1}, {{0, -inf}, 1}, {{0, 0}, nan}, {{0, 0}, inf}, {{0, 0}, -1}, {{0, 0}, -1e-300}};
            int rejected = 0;
            for (const auto& c : bad) {
                if (!rasterizeCircle(c)) ++rejected;
            }
            add("R-23", "NaN or infinite centre; NaN, infinite, -1, -1e-300 radius (8 inputs)", "all 8 rejected (no result)", std::to_string(rejected) + " of 8 rejected", rejected == 8);
            const auto neg0 = rasterizeCircle({{10, 10}, -0.0});
            add("R-24", "radius -0.0 at (10,10)", "treated as zero radius: one cell {210}", neg0 ? std::to_string(neg0->highlighted.count()) + " cells" : "rejected",
                neg0 && neg0->highlighted.count() == 1 && neg0->highlighted.test(210));
        }
    }

    // ------------------------------------------------------------------ CIRCLE FIT
    struct FitOut
    {
        bool ok = false;
        Circle circle{{0, 0}, 0};
        double rms = 0;
        FitError error = FitError::InsufficientDistinctPoints;
    };

    FitOut runFit(const std::vector<Point2D>& points)
    {
        FitOut out;
        const auto outcome = fitCircle(points);
        if (const auto* result = std::get_if<FittingResult>(&outcome)) {
            out.ok = true;
            out.circle = result->circle;
            out.rms = result->radialRms;
        } else {
            out.error = std::get<FitError>(outcome);
        }
        return out;
    }

    const char* errorName(FitError e)
    {
        switch (e) {
        case FitError::InsufficientDistinctPoints: return "InsufficientDistinctPoints";
        case FitError::NonFiniteInput: return "NonFiniteInput";
        case FitError::DegenerateGeometry: return "DegenerateGeometry";
        case FitError::NumericalRange: return "NumericalRange";
        case FitError::NoConvergence: return "NoConvergence";
        case FitError::BestFitIsLine: return "BestFitIsLine";
        }
        return "?";
    }

    double rmsAbout(const std::vector<Point2D>& pts, Circle c)
    {
        double s = 0;
        for (auto p : pts) {
            const double r = std::hypot(p.x - c.center.x, p.y - c.center.y) - c.radius;
            s += r * r;
        }
        return std::sqrt(s / pts.size());
    }

    // RMS of distances about their own mean: the best radius for a fixed centre.
    double rmsFixedCentre(const std::vector<Point2D>& pts, double cx, double cy)
    {
        double sum = 0, sq = 0;
        std::vector<double> d(pts.size());
        for (std::size_t i = 0; i < pts.size(); ++i) {
            const double dx = pts[i].x - cx, dy = pts[i].y - cy;
            d[i] = std::sqrt(dx * dx + dy * dy);
            sum += d[i];
        }
        const double mean = sum / pts.size();
        for (double v : d) sq += (v - mean) * (v - mean);
        return std::sqrt(sq / pts.size());
    }

    // Independent global-optimum oracle: coarse grid scan, then pattern search from the best local minima.
    double searchBestRms(const std::vector<Point2D>& pts)
    {
        constexpr int N = 51;
        constexpr double lo = -60.0, hi = 80.0, step = (hi - lo) / (N - 1);
        std::vector<double> f(N * N);
        for (int j = 0; j < N; ++j)
            for (int i = 0; i < N; ++i) f[j * N + i] = rmsFixedCentre(pts, lo + i * step, lo + j * step);
        std::vector<std::pair<double, std::pair<int, int>>> minima;
        for (int j = 0; j < N; ++j)
            for (int i = 0; i < N; ++i) {
                bool isMin = true;
                for (int dj = -1; dj <= 1 && isMin; ++dj)
                    for (int di = -1; di <= 1; ++di) {
                        const int a = i + di, b = j + dj;
                        if ((di || dj) && a >= 0 && a < N && b >= 0 && b < N && f[b * N + a] < f[j * N + i]) {
                            isMin = false;
                            break;
                        }
                    }
                if (isMin) minima.push_back({f[j * N + i], {i, j}});
            }
        std::sort(minima.begin(), minima.end());
        double best = std::numeric_limits<double>::infinity();
        for (std::size_t m = 0; m < minima.size() && m < 8; ++m) {
            double x = lo + minima[m].second.first * step, y = lo + minima[m].second.second * step;
            double v = minima[m].first, s = step;
            // Bounded budget: flat valleys would otherwise let the search crawl indefinitely.
            for (int evaluations = 0; s > 1e-9 && evaluations < 3000; ++evaluations) {
                bool moved = false;
                for (int k = 0; k < 8; ++k) {
                    const double a = k * Pi / 4.0;
                    const double nx = x + s * std::cos(a), ny = y + s * std::sin(a);
                    const double nv = rmsFixedCentre(pts, nx, ny);
                    if (nv < v * (1.0 - 1e-13)) { v = nv; x = nx; y = ny; moved = true; }
                }
                if (!moved) s *= 0.5;
            }
            best = std::min(best, v);
        }
        return best;
    }

    std::vector<Point2D> circlePoints(Point2D c, double R, double start, double span, int n, bool closed)
    {
        std::vector<Point2D> p;
        for (int k = 0; k < n; ++k) {
            const double a = start + span * k / (closed ? n : n - 1);
            p.push_back({c.x + R * std::cos(a), c.y + R * std::sin(a)});
        }
        return p;
    }

    bool circleMatches(const FitOut& f, Point2D c, double R, double tol)
    {
        return f.ok && std::abs(f.circle.center.x - c.x) <= tol && std::abs(f.circle.center.y - c.y) <= tol && std::abs(f.circle.radius - R) <= tol;
    }

    void fitTests()
    {
        // F-01 exact three-point circles.
        {
            Tally t;
            Rng rng(101);
            int made = 0;
            while (made < 300) {
                const Point2D c{rng.range(-50, 50), rng.range(-50, 50)};
                const double R = rng.range(0.5, 100);
                const double g1 = rng.range(40, 160) * Pi / 180, g2 = rng.range(40, 160) * Pi / 180, g3 = 2 * Pi - g1 - g2;
                if (g3 < 40 * Pi / 180) continue;
                const double a = rng.range(0, 2 * Pi);
                const std::vector<Point2D> p = {{c.x + R * std::cos(a), c.y + R * std::sin(a)},
                                                {c.x + R * std::cos(a + g1), c.y + R * std::sin(a + g1)},
                                                {c.x + R * std::cos(a + g1 + g2), c.y + R * std::sin(a + g1 + g2)}};
                const FitOut f = runFit(p);
                const double tol = 1e-9 * (R + std::abs(c.x) + std::abs(c.y) + 1);
                if (f.ok) t.error(std::max({std::abs(f.circle.center.x - c.x), std::abs(f.circle.center.y - c.y), std::abs(f.circle.radius - R)}));
                t.check(circleMatches(f, c, R, tol) && f.rms <= tol, "c=(" + num(c.x) + "," + num(c.y) + ") R=" + num(R) + (f.ok ? "" : std::string(" error ") + errorName(f.error)));
                ++made;
            }
            add("F-01", "300 random circles (centre +-50, R 0.5..100), 3 points with arc gaps >= 40 deg", "centre and radius equal the constructing circle within 1e-9*(R+|c|+1), rms ~ 0", t.text(), t.passed());
        }
        // F-02 exact circular data: full circles and partial arcs.
        {
            Tally full, partial;
            Rng rng(102);
            for (int n = 0; n < 150; ++n) {
                const Point2D c{rng.range(-40, 40), rng.range(-40, 40)};
                const double R = rng.range(1, 60);
                const int count = static_cast<int>(rng.integer(4, 60));
                const double tol = 1e-9 * (R + std::abs(c.x) + std::abs(c.y) + 1);
                const FitOut a = runFit(circlePoints(c, R, rng.range(0, 6), 2 * Pi, count, true));
                full.check(circleMatches(a, c, R, tol) && a.rms <= tol, "full circle n=" + std::to_string(count));
                if (a.ok) full.error(std::abs(a.circle.radius - R));
                const double span = rng.range(100, 300) * Pi / 180;
                const FitOut b = runFit(circlePoints(c, R, rng.range(0, 6), span, std::max(count, 8), false));
                const double tolP = 1e-7 * (R + std::abs(c.x) + std::abs(c.y) + 1);
                partial.check(circleMatches(b, c, R, tolP) && b.rms <= tolP, "arc span " + num(span * 180 / Pi) + " deg");
                if (b.ok) partial.error(std::abs(b.circle.radius - R));
            }
            add("F-02a", "150 exact full circles (n 4..60)", "recover centre and radius within 1e-9*(R+|c|+1)", full.text(), full.passed());
            add("F-02b", "150 exact partial arcs (100..300 deg, n 8..60)", "recover centre and radius within 1e-7*(R+|c|+1)", partial.text(), partial.passed());
        }
        // F-03 noisy circular data: statistical accuracy and optimality conditions.
        {
            Tally accuracy, better, optimal;
            Rng rng(103);
            for (int n = 0; n < 150; ++n) {
                const Point2D c{rng.range(-30, 30), rng.range(-30, 30)};
                const double R = rng.range(5, 50);
                const int count = static_cast<int>(rng.integer(12, 60));
                const double amp = 0.02 * R, sigma = amp / std::sqrt(3.0);
                std::vector<Point2D> pts;
                for (int k = 0; k < count; ++k) {
                    const double a = 2 * Pi * k / count + rng.range(-0.05, 0.05);
                    const double r = R + amp * (2 * rng.uniform() - 1);
                    pts.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)});
                }
                const FitOut f = runFit(pts);
                if (!f.ok) {
                    accuracy.check(false, std::string("fit failed: ") + errorName(f.error));
                    continue;
                }
                const double centreTol = 6 * sigma * std::sqrt(2.0 / count) + 1e-9, radiusTol = 6 * sigma / std::sqrt(double(count)) + 1e-9;
                accuracy.error(std::max(std::abs(f.circle.center.x - c.x), std::abs(f.circle.center.y - c.y)));
                accuracy.check(std::abs(f.circle.center.x - c.x) <= centreTol && std::abs(f.circle.center.y - c.y) <= centreTol &&
                                   std::abs(f.circle.radius - R) <= radiusTol,
                               "trial " + std::to_string(n));
                const double truth = rmsAbout(pts, {c, R});
                better.check(f.rms <= truth + 1e-12 * R, "fit rms " + num(f.rms) + " > constructing circle rms " + num(truth));
                // Least-squares first-order conditions, computed here from the returned circle.
                double meanD = 0, gx = 0, gy = 0, absResidual = 0;
                for (auto p : pts) meanD += std::hypot(p.x - f.circle.center.x, p.y - f.circle.center.y);
                meanD /= count;
                for (auto p : pts) {
                    const double d = std::hypot(p.x - f.circle.center.x, p.y - f.circle.center.y), r = d - f.circle.radius;
                    gx += r * (f.circle.center.x - p.x) / d;
                    gy += r * (f.circle.center.y - p.y) / d;
                    absResidual += std::abs(r);
                }
                optimal.error(std::hypot(gx, gy) / absResidual);
                optimal.check(std::abs(meanD - f.circle.radius) <= 1e-9 * R && std::hypot(gx, gy) <= 1e-6 * absResidual, "trial " + std::to_string(n) + " gradient " + num(std::hypot(gx, gy)));
            }
            add("F-03a", "150 noisy circles (+-2% radial uniform noise, n 12..60)", "centre within 6 sigma*sqrt(2/n), radius within 6 sigma/sqrt(n)", accuracy.text(), accuracy.passed());
            add("F-03b", "same 150 noisy sets", "fit rms <= rms of the constructing circle (least squares cannot be worse)", better.text(), better.passed());
            add("F-03c", "same 150 noisy sets", "returned radius = mean distance; centre gradient |sum r_i u_i| <= 1e-6 sum|r_i|", optimal.text(), optimal.passed());
        }
        // F-04 insufficient and duplicate-only input.
        {
            const auto expectInsufficient = [](const std::string& id, const std::string& input, const std::vector<Point2D>& p) {
                const FitOut f = runFit(p);
                add(id, input, "InsufficientDistinctPoints", f.ok ? "returned a circle" : errorName(f.error),
                    !f.ok && f.error == FitError::InsufficientDistinctPoints);
            };
            expectInsufficient("F-04a", "no points", {});
            expectInsufficient("F-04b", "one point", {{3, 4}});
            expectInsufficient("F-04c", "two distinct points", {{0, 0}, {5, 5}});
            expectInsufficient("F-04d", "five copies of one point", std::vector<Point2D>(5, {2, 2}));
            expectInsufficient("F-04e", "two locations, four copies each", {{0, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 0}, {1, 1}});
            const FitOut nan = runFit({{0, 0}, {1, 0}, {std::numeric_limits<double>::quiet_NaN(), 1}});
            add("F-04f", "three points, one NaN coordinate", "NonFiniteInput", nan.ok ? "returned a circle" : errorName(nan.error), !nan.ok && nan.error == FitError::NonFiniteInput);
        }
        // F-05 duplicates do not disturb an exact fit.
        {
            Tally t;
            Rng rng(105);
            for (int n = 0; n < 60; ++n) {
                const Point2D c{rng.range(-20, 20), rng.range(-20, 20)};
                const double R = rng.range(1, 30);
                auto base = circlePoints(c, R, rng.range(0, 6), 2 * Pi, 5, true);
                std::vector<Point2D> dup;
                for (auto p : base) for (int k = 0, m = static_cast<int>(rng.integer(1, 4)); k < m; ++k) dup.push_back(p);
                const FitOut f = runFit(dup);
                t.check(circleMatches(f, c, R, 1e-9 * (R + 41)) && f.rms <= 1e-9 * (R + 41), "trial " + std::to_string(n));
            }
            add("F-05", "60 exact 5-point circles, each point repeated 1..4 times", "same circle as without duplicates", t.text(), t.passed());
        }
        // F-06 exact collinear data.
        {
            const auto expectDegenerate = [](const std::string& id, const std::string& input, const std::vector<Point2D>& p) {
                const FitOut f = runFit(p);
                add(id, input, "DegenerateGeometry", f.ok ? "returned circle R=" + num(f.circle.radius) : errorName(f.error),
                    !f.ok && f.error == FitError::DegenerateGeometry);
            };
            expectDegenerate("F-06a", "5 points on y=3", {{0, 3}, {2, 3}, {5, 3}, {9, 3}, {19, 3}});
            expectDegenerate("F-06b", "5 points on x=7", {{7, 0}, {7, 4}, {7, 5}, {7, 11}, {7, 19}});
            expectDegenerate("F-06c", "4 points on y=x", {{0, 0}, {3, 3}, {10, 10}, {19, 19}});
            expectDegenerate("F-06d", "4 points on y=x/2+1 (integers)", {{0, 1}, {2, 2}, {6, 4}, {18, 10}});
        }
        // F-07 nearly collinear: must reject or be accurate (never silently wrong).
        {
            for (double h : {1e-2, 1e-4, 1e-6, 1e-9, 1e-12}) {
                const double R = (1 + h * h) / (2 * h), cy = h - R;
                const FitOut f = runFit({{-1, 0}, {0, h}, {1, 0}});
                bool good;
                std::string actual;
                if (!f.ok) {
                    good = f.error == FitError::DegenerateGeometry || f.error == FitError::NumericalRange || f.error == FitError::NoConvergence || f.error == FitError::BestFitIsLine;
                    actual = std::string("rejected: ") + errorName(f.error);
                } else {
                    const double rel = std::max(std::abs(f.circle.radius - R) / R, std::abs(f.circle.center.y - cy) / R);
                    good = rel <= 1e-6 && std::isfinite(f.circle.radius) && f.circle.radius > 0 && std::abs(f.circle.center.x) <= 1e-6 * R;
                    actual = "fit R=" + num(f.circle.radius, 9) + " relative error " + num(rel, 3);
                }
                add("F-07-h" + num(h, 1), "points (-1,0), (0," + num(h, 3) + "), (1,0): exact circle R=" + num(R, 8),
                    "rejected with an error, or R and centre within 1e-6 relative", actual, good);
            }
        }
        // F-08 translation invariance.
        {
            Tally t;
            Rng rng(108);
            for (int n = 0; n < 80; ++n) {
                const Point2D c{rng.range(-20, 20), rng.range(-20, 20)};
                const double R = rng.range(3, 40);
                std::vector<Point2D> pts;
                const int count = static_cast<int>(rng.integer(8, 40));
                for (int k = 0; k < count; ++k) {
                    const double a = rng.range(0, 2 * Pi), r = R * (1 + 0.03 * (2 * rng.uniform() - 1));
                    pts.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)});
                }
                const FitOut base = runFit(pts);
                const Point2D shift{rng.range(-1000, 1000), rng.range(-1000, 1000)};
                std::vector<Point2D> moved;
                for (auto p : pts) moved.push_back({p.x + shift.x, p.y + shift.y});
                const FitOut m = runFit(moved);
                if (!base.ok || !m.ok) { t.check(false, "fit failed"); continue; }
                const double tol = 1e-8 * (R + 1000);
                const double e = std::max({std::abs(m.circle.center.x - base.circle.center.x - shift.x), std::abs(m.circle.center.y - base.circle.center.y - shift.y),
                                           std::abs(m.circle.radius - base.circle.radius), std::abs(m.rms - base.rms)});
                t.error(e);
                t.check(e <= tol, "trial " + std::to_string(n));
            }
            add("F-08", "80 noisy sets translated by up to +-1000 in each axis", "centre moves by the shift; radius and rms unchanged (1e-8*(R+1000))", t.text(), t.passed());
        }
        // F-09 scale invariance.
        {
            Tally t;
            Rng rng(109);
            for (int n = 0; n < 80; ++n) {
                const Point2D c{rng.range(-20, 20), rng.range(-20, 20)};
                const double R = rng.range(3, 40);
                std::vector<Point2D> pts;
                const int count = static_cast<int>(rng.integer(8, 40));
                for (int k = 0; k < count; ++k) {
                    const double a = rng.range(0, 2 * Pi), r = R * (1 + 0.03 * (2 * rng.uniform() - 1));
                    pts.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)});
                }
                const FitOut base = runFit(pts);
                const double s = std::vector<double>{1e-3, 0.37, 8.0, 1e3}[n % 4];
                std::vector<Point2D> scaled;
                for (auto p : pts) scaled.push_back({p.x * s, p.y * s});
                const FitOut m = runFit(scaled);
                if (!base.ok || !m.ok) { t.check(false, "fit failed at scale " + num(s)); continue; }
                const double scale = s * (R + std::abs(c.x) + std::abs(c.y) + 1);
                const double e = std::max({std::abs(m.circle.center.x - s * base.circle.center.x), std::abs(m.circle.center.y - s * base.circle.center.y),
                                           std::abs(m.circle.radius - s * base.circle.radius), std::abs(m.rms - s * base.rms)}) / scale;
                t.error(e);
                t.check(e <= 1e-9, "scale " + num(s) + " trial " + std::to_string(n));
            }
            add("F-09", "80 noisy sets scaled by 1e-3, 0.37, 8, 1e3", "centre, radius and rms scale by s (relative error <= 1e-9)", t.text(), t.passed());
        }
        // F-10 rotation and permutation invariance.
        {
            Tally rot, perm;
            Rng rng(110);
            for (int n = 0; n < 80; ++n) {
                const Point2D c{rng.range(-20, 20), rng.range(-20, 20)};
                const double R = rng.range(3, 40);
                std::vector<Point2D> pts;
                const int count = static_cast<int>(rng.integer(8, 40));
                for (int k = 0; k < count; ++k) {
                    const double a = rng.range(0, 2 * Pi), r = R * (1 + 0.03 * (2 * rng.uniform() - 1));
                    pts.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a)});
                }
                const FitOut base = runFit(pts);
                const double phi = rng.range(0, 2 * Pi), cs = std::cos(phi), sn = std::sin(phi);
                std::vector<Point2D> rotated;
                for (auto p : pts) rotated.push_back({cs * p.x - sn * p.y, sn * p.x + cs * p.y});
                const FitOut r = runFit(rotated);
                std::vector<Point2D> shuffled = pts;
                for (std::size_t i = shuffled.size(); i > 1; --i) std::swap(shuffled[i - 1], shuffled[static_cast<std::size_t>(rng.integer(0, static_cast<long long>(i) - 1))]);
                const FitOut p2 = runFit(shuffled);
                if (!base.ok || !r.ok || !p2.ok) { rot.check(false, "fit failed"); continue; }
                const double tol = 1e-8 * (R + std::abs(c.x) + std::abs(c.y) + 1);
                const Point2D want{cs * base.circle.center.x - sn * base.circle.center.y, sn * base.circle.center.x + cs * base.circle.center.y};
                const double e = std::max({std::abs(r.circle.center.x - want.x), std::abs(r.circle.center.y - want.y), std::abs(r.circle.radius - base.circle.radius), std::abs(r.rms - base.rms)});
                rot.error(e);
                rot.check(e <= tol, "trial " + std::to_string(n));
                const double e2 = std::max({std::abs(p2.circle.center.x - base.circle.center.x), std::abs(p2.circle.center.y - base.circle.center.y), std::abs(p2.circle.radius - base.circle.radius), std::abs(p2.rms - base.rms)});
                perm.error(e2);
                perm.check(e2 <= tol, "trial " + std::to_string(n));
            }
            add("F-10a", "80 noisy sets rotated by a random angle about the origin", "centre rotates; radius and rms unchanged (1e-8*(R+|c|+1))", rot.text(), rot.passed());
            add("F-10b", "80 noisy sets with the point order shuffled", "same fit regardless of order (1e-8*(R+|c|+1))", perm.text(), perm.passed());
        }
        // F-11 random grid selections: validity, residual accuracy and global optimality.
        {
            Tally finite, residual, collinearRejected, noncollinearFit, optimality;
            std::vector<std::string> failures;
            Rng rng(111);
            for (int n = 0; n < 600; ++n) {
                const int count = static_cast<int>(rng.integer(3, 30));
                std::set<std::size_t> chosen;
                while (static_cast<int>(chosen.size()) < count) chosen.insert(static_cast<std::size_t>(rng.integer(0, 399)));
                std::vector<Point2D> pts;
                std::string list;
                for (auto i : chosen) {
                    pts.push_back({double(i % 20), double(i / 20)});
                    list += "(" + std::to_string(i % 20) + "," + std::to_string(i / 20) + ")";
                }
                bool collinear = true;
                for (std::size_t i = 2; i < pts.size(); ++i) {
                    collinear = collinear && (pts[1].x - pts[0].x) * (pts[i].y - pts[0].y) - (pts[1].y - pts[0].y) * (pts[i].x - pts[0].x) == 0;
                }
                const FitOut f = runFit(pts);
                if (collinear) {
                    collinearRejected.check(!f.ok && f.error == FitError::DegenerateGeometry, "collinear " + list + (f.ok ? " fitted" : std::string(" got ") + errorName(f.error)));
                    continue;
                }
                noncollinearFit.check(f.ok, std::string("selection ") + list + " -> " + errorName(f.error));
                if (!f.ok) continue;
                finite.check(std::isfinite(f.circle.center.x) && std::isfinite(f.circle.center.y) && std::isfinite(f.circle.radius) && f.circle.radius > 0 && std::isfinite(f.rms) && f.rms >= 0,
                             "selection " + list);
                const double direct = rmsAbout(pts, f.circle);
                residual.error(std::abs(direct - f.rms) / (1 + f.circle.radius));
                residual.check(std::abs(direct - f.rms) <= 1e-9 * (1 + f.circle.radius), "selection " + list + " reported " + num(f.rms) + " direct " + num(direct));
                const double best = searchBestRms(pts);
                const double excess = f.rms - best;
                optimality.error(std::max(0.0, excess));
                optimality.check(excess <= 1e-6 * best + 1e-9, "selection " + list + " fit rms " + num(f.rms, 9) + " vs independent search " + num(best, 9));
            }
            {
                static const int dirs[][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}, {2, 1}, {1, 2}, {3, 1}, {2, -3}, {3, 2}, {1, 4}};
                int made = 0;
                while (made < 300) {
                    const auto& d = dirs[rng.integer(0, 9)];
                    const int x0 = static_cast<int>(rng.integer(0, 19)), y0 = static_cast<int>(rng.integer(0, 19));
                    std::vector<Point2D> line;
                    for (int k = -40; k <= 40; ++k) {
                        const int x = x0 + k * d[0], y = y0 + k * d[1];
                        if (x >= 0 && x < 20 && y >= 0 && y < 20) line.push_back({double(x), double(y)});
                    }
                    if (line.size() < 3) continue;
                    for (std::size_t i = line.size(); i > 1; --i) std::swap(line[i - 1], line[static_cast<std::size_t>(rng.integer(0, static_cast<long long>(i) - 1))]);
                    line.resize(static_cast<std::size_t>(rng.integer(3, static_cast<long long>(line.size()))));
                    const FitOut f = runFit(line);
                    collinearRejected.check(!f.ok && f.error == FitError::DegenerateGeometry,
                                            "line direction (" + std::to_string(d[0]) + "," + std::to_string(d[1]) + ") " + std::to_string(line.size()) + " points " + (f.ok ? "fitted" : errorName(f.error)));
                    ++made;
                }
            }
            add("F-11a", "600 random grid selections (3..30 points); non-collinear ones", "success: finite centre, radius > 0, finite rms >= 0", finite.text(), finite.passed());
            add("F-11b", "same selections, successful fits", "reported rms equals RMS recomputed from the returned circle (1e-9*(1+R))", residual.text(), residual.passed());
            add("F-11c", "random selections that happen to be collinear plus 300 deliberate grid lines (10 slopes, 3+ points)", "all rejected as DegenerateGeometry", collinearRejected.text(), collinearRejected.passed());
            add("F-11d", "same selections, non-collinear ones", "a circle is returned (any 3+ non-collinear points define a circle)", noncollinearFit.text(), noncollinearFit.passed());
            add("F-11e", "same selections, successful fits", "fit rms <= independent pattern-search optimum (+1e-6 relative)", optimality.text(), optimality.passed());
        }
    }

    // TLS line-fit RMS (smallest eigenvalue of the covariance matrix): the limit of circle fits as R grows.
    double lineRms(const std::vector<Point2D>& p)
    {
        double mx = 0, my = 0;
        for (auto q : p) { mx += q.x; my += q.y; }
        mx /= p.size(); my /= p.size();
        double a = 0, b = 0, c = 0;
        for (auto q : p) { a += (q.x - mx) * (q.x - mx); b += (q.x - mx) * (q.y - my); c += (q.y - my) * (q.y - my); }
        a /= p.size(); b /= p.size(); c /= p.size();
        return std::sqrt(std::max(0.0, (a + c) / 2 - std::sqrt((a - c) * (a - c) / 4 + b * b)));
    }

    void knownFixtureTests()
    {
        const std::vector<Point2D> thirteen = {{19, 4}, {17, 5}, {18, 5}, {18, 6}, {10, 9}, {15, 9}, {0, 12}, {9, 14}, {6, 15}, {12, 16}, {19, 16}, {0, 17}, {5, 19}};
        const std::vector<Point2D> seventeen = {{10, 1}, {4, 3}, {9, 4}, {16, 5}, {12, 7}, {19, 7}, {14, 8}, {16, 8}, {9, 9},
                                                {3, 10}, {19, 10}, {6, 11}, {12, 11}, {1, 13}, {11, 13}, {1, 16}, {9, 16}};
        // F-12: 13-point regression from PROBLEM2_TEST_REPORT.md (reference RMS 2.66557740 from an 85-digit decimal refinement).
        {
            const FitOut f = runFit(thirteen);
            const double oracleBest = searchBestRms(thirteen);
            add("F-12a", "13-point fixture from PROBLEM2_TEST_REPORT.md", "independent search reaches the documented reference RMS 2.66557740 (1e-6)",
                "search optimum " + num(oracleBest, 10), std::abs(oracleBest - 2.66557740) < 1e-6);
            add("F-12b", "same 13 points through fitCircle", "RMS <= 2.66557740 + 1e-6",
                f.ok ? "RMS " + num(f.rms, 10) : std::string("error ") + errorName(f.error), f.ok && f.rms <= 2.66557740 + 1e-6);
        }
        // F-13: 17-point fixture from CIRCLE_FITTING_DESIGN.md (documented better circle, RMS 2.67306980).
        {
            const FitOut f = runFit(seventeen);
            const double oracleBest = searchBestRms(seventeen);
            add("F-13a", "17-point fixture from CIRCLE_FITTING_DESIGN.md", "independent search finds a circle at or below the documented better RMS 2.67306980 (+1e-6)",
                "search optimum " + num(oracleBest, 10), oracleBest <= 2.67306980 + 1e-6);
            add("F-13b", "same 17 points through fitCircle", "RMS <= best known 2.67306980 (+1e-6), i.e. no better circle exists that the fit misses",
                f.ok ? "RMS " + num(f.rms, 10) + " at centre (" + num(f.circle.center.x, 8) + "," + num(f.circle.center.y, 8) + ") R " + num(f.circle.radius, 8) +
                           "; independent search RMS " + num(oracleBest, 10) + " (" + num((f.rms / oracleBest - 1) * 100, 3) + "% worse)"
                  : std::string("error ") + errorName(f.error),
                f.ok && f.rms <= 2.67306980 + 1e-6);
        }
        // F-14: documented stationary-saddle selection. A rejection is justified only if no finite circle beats the straight line.
        {
            const std::vector<Point2D> saddle = {{17, 3}, {17, 5}, {18, 15}, {18, 17}};
            const FitOut f = runFit(saddle);
            const double best = searchBestRms(saddle), line = lineRms(saddle);
            bool good;
            std::string actual;
            if (f.ok) {
                good = f.rms <= best * (1 + 1e-6) + 1e-9;
                actual = "fit RMS " + num(f.rms, 9) + "; search " + num(best, 9) + "; line " + num(line, 9);
            } else {
                good = line <= best + 1e-9;
                actual = std::string("rejected ") + errorName(f.error) + "; best circle in search box RMS " + num(best, 9) + ", straight-line RMS " + num(line, 9) +
                         (good ? " (line is at least as good, so no finite best circle exists)" : " (a finite circle is better than the line, so a best-fit circle exists)");
            }
            add("F-14", "(17,3) (17,5) (18,15) (18,17): non-collinear, rejected as BestFitIsLine (formerly NoConvergence)",
                "fit returns a circle no worse than the independent search, or rejection is justified because the line beats every finite circle", actual, good);
        }
    }

    void ellipseRows()
    {
        notTested("E-01", "Horizontal ellipse, exact points", "Centre, semi-axes and zero rotation recovered");
        notTested("E-02", "Vertical ellipse, exact points", "Semi-axes swapped or rotation 90 degrees, centre recovered");
        notTested("E-03", "Rotated ellipse (several angles), exact points", "Centre, semi-axes and rotation recovered");
        notTested("E-04", "Translated ellipse", "Centre moves by the translation; axes and rotation unchanged");
        notTested("E-05", "Scaled ellipse", "Centre and semi-axes scale; rotation unchanged");
        notTested("E-06", "Nearly circular ellipse", "Stable recovery without rank loss");
        notTested("E-07", "Highly eccentric ellipse", "Stable recovery of a high axis ratio");
        notTested("E-08", "Noisy elliptical data", "Parameters within a noise-derived tolerance");
        notTested("E-09", "Partial elliptical arcs", "Recovery from an arc, or a documented rejection");
        notTested("E-10", "Fewer than five distinct points", "Insufficient-data error");
        notTested("E-11", "Degenerate data (collinear, duplicate-only)", "Degenerate-geometry error");
        notTested("E-12", "Data fitting a hyperbola or parabola, singular design matrix", "Invalid conic and singular system rejected");
        notTested("E-13", "Recovered axes and rotation convention", "Semi-axes positive and ordered, rotation in a stated range");
    }
}

int main()
{
    gridTests();
    rasterTests();
    fitTests();
    knownFixtureTests();
    ellipseRows();

    int pass = 0, fail = 0, notTested = 0;
    std::cout << "| Test ID | Input | Expected | Actual | Status |\n| --- | --- | --- | --- | --- |\n";
    for (const auto& r : g_rows) {
        const std::string status = r.status;
        status == "PASS" ? ++pass : status == "FAIL" ? ++fail : ++notTested;
        std::string actual = r.actual;
        for (auto& ch : actual) if (ch == '|') ch = '/';
        std::cout << "| " << r.id << " | " << r.input << " | " << r.expected << " | " << actual << " | " << r.status << " |\n";
    }
    std::cout << "\nSUMMARY pass=" << pass << " fail=" << fail << " not_tested=" << notTested << " total=" << g_rows.size() << '\n';
    return fail == 0 ? 0 : 1;
}
