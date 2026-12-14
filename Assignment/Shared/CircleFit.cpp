#include "CircleFit.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
#include <utility>

namespace
{
    constexpr double Pi = 3.14159265358979323846;
    constexpr double Epsilon = std::numeric_limits<double>::epsilon();
    // Rounding allowance: how many epsilon of accumulated error the accept/reject tests tolerate.
    constexpr double RoundingFactor = 256.0;
    constexpr double ExactFitRmsFloor = RoundingFactor * Epsilon;
    // A sample closer than this many epsilon (per unit of |center|) to the center has no usable direction.
    constexpr double DistanceFloorFactor = 64.0;
    // Curvature below this many epsilon (relative to the Jacobian scale) is not treated as positive.
    constexpr double CurvatureFloorFactor = 128.0;
    // A circle must beat the straight-line RMS by this fraction to count as a circle.
    constexpr double LineMarginFraction = 1e-4;
    // Convergence: gradient relative to the RMS, and the Gauss-Newton step relative to the center's size.
    constexpr double GradientTolerance = 1e-10;
    constexpr double StepTolerance = 1e-8;
    // Initial Levenberg damping relative to the squared Jacobian scale.
    constexpr double InitialDamping = 1e-3;
    // Offset (normalized units) of the probes used when a start lands exactly on a sample.
    constexpr double ProbeStep = 1.0 / 1024.0;
    // Newton steps are tried only after this many accepted updates, and only if no longer than this many centers.
    constexpr int NewtonAfterUpdates = 8;
    constexpr double MaxNewtonStepScale = 2.0;
    // Rank threshold is max(sqrt(epsilon), RankCountFactor * n * epsilon).
    constexpr double RankCountFactor = 64.0;
    // Rounding the recovered center to world coordinates costs at most about this many epsilon per unit of
    // |coordinate| / scale (a few ulps for the origin shift and the recombination, not just half an ulp).
    constexpr double CoordinateSpacingFactor = 16.0;
    // Largest tolerated spacing of world coordinates, as a fraction of the data extent.
    constexpr double MaxCoordinateSpacing = 1e-3;
    constexpr int MaxUpdates = 64;
    constexpr int MaxDampedTrials = 12;
    using LeastSquaresRow = std::array<double, 3>;

    // Neumaier compensated sum: also exact when a term is larger than the running total.
    struct Sum
    {
        double value = 0.0;
        double correction = 0.0;

        void add(double term)
        {
            const double next = value + term;
            correction += std::abs(value) >= std::abs(term) ? (value - next) + term : (term - next) + value;
            value = next;
        }

        double total() const
        {
            return value + correction;
        }
    };

    double dot(Point2D a, Point2D b)
    {
        return std::fma(a.x, b.x, a.y * b.y);
    }

    double maxAbs(Point2D p)
    {
        return std::max(std::abs(p.x), std::abs(p.y));
    }

    bool finite(Point2D p)
    {
        return std::isfinite(p.x) && std::isfinite(p.y);
    }

    struct Sample
    {
        Point2D position;
        double squaredNorm = 0.0;
    };

    struct FitData
    {
        std::vector<Sample> samples;
        Point2D origin;
        Point2D meanOffset;
        double scale;
        double inverseCount;
        double inverseRootCount;
        double rankTolerance;
        double lineRms = 0.0;
    };

    struct LinearFit
    {
        double largest = 0.0;
        double smallest = 0.0;
        std::optional<Point2D> solution;
    };

    double columnNorm(const std::vector<LeastSquaresRow>& rows, std::size_t column, std::size_t first)
    {
        double norm = 0.0;
        for (std::size_t i = first; i < rows.size(); ++i) {
            norm = std::hypot(norm, rows[i][column]);
        }
        return norm;
    }

    // The rank floor is absolute once the largest singular value is below 1: it asks for a minimum amount of
    // curvature information in the Jacobian, not only a good condition number. Rows are unit-scaled by the caller.
    LinearFit solveLeastSquares(std::vector<LeastSquaresRow>& rows, double rankTolerance)
    {
        // A NaN column norm would skip the elimination below and leave unreduced entries to be solved as if triangular.
        for (const auto& row : rows) {
            if (!std::isfinite(row[0]) || !std::isfinite(row[1]) || !std::isfinite(row[2])) {
                return {};
            }
        }
        // After the initial pivot there is only one unprocessed column.
        const bool exchanged = columnNorm(rows, 1, 0) > columnNorm(rows, 0, 0);
        if (exchanged) {
            for (auto& row : rows) {
                std::swap(row[0], row[1]);
            }
        }

        for (std::size_t col = 0; col < 2; ++col) {
            const double norm = columnNorm(rows, col, col);
            if (!(norm > 0.0)) {
                continue;
            }
            const double diagonal = -std::copysign(norm, rows[col][col]);
            rows[col][col] -= diagonal;
            const double reflectorNorm = columnNorm(rows, col, col);
            for (std::size_t i = col; i < rows.size(); ++i) {
                rows[i][col] /= reflectorNorm;
            }
            // Apply the Householder reflection to the remaining column and RHS.
            for (std::size_t target = col + 1; target < 3; ++target) {
                Sum projection;
                for (std::size_t i = col; i < rows.size(); ++i) {
                    projection.add(rows[i][col] * rows[i][target]);
                }
                for (std::size_t i = col; i < rows.size(); ++i) {
                    rows[i][target] = std::fma(-2.0 * projection.total(), rows[i][col], rows[i][target]);
                }
            }
            rows[col][col] = diagonal;
        }

        const double a = rows[0][0];
        const double b = rows[0][1];
        const double d = rows[1][1];
        LinearFit result;
        result.largest = (std::hypot(a + d, b) + std::hypot(a - d, b)) / 2.0;
        if (result.largest > 0.0) {
            result.smallest = (std::abs(a) / result.largest) * std::abs(d);
        }
        if (result.smallest > rankTolerance * std::max(1.0, result.largest)) {
            const double y = rows[1][2] / d;
            const double x = std::fma(-b, y, rows[0][2]) / a;
            if (finite({x, y})) {
                result.solution = exchanged ? Point2D{y, x} : Point2D{x, y};
            }
        }
        return result;
    }

    double shiftedDistance(const Sample& sample, Point2D center, double centerNorm, double distance)
    {
        // Rationalize distance - centerNorm to retain precision for shallow arcs.
        const double denominator = distance + centerNorm;
        return denominator == 0.0 ? 0.0 :
            (sample.squaredNorm - 2.0 * dot(center, sample.position)) / denominator;
    }

    struct SampleEvaluation
    {
        double distance;
        double residual;
        Point2D direction;
    };

    struct Curvature
    {
        double xx = 0.0;
        double xy = 0.0;
        double yy = 0.0;
        double floor = 0.0;

        bool positive() const
        {
            const double first = xx - floor;
            return first > 0.0 && yy - floor > xy * (xy / first);
        }

        Point2D newtonStep(Point2D gradient) const
        {
            // Cholesky solve for the unshifted, positive definite Hessian.
            const double first = std::sqrt(xx);
            const double lower = xy / first;
            const double second = std::sqrt(std::fma(-lower, lower, yy));
            const double forward = -gradient.x / first;
            const double y = ((-gradient.y - lower * forward) / second) / second;
            return {(forward - lower * y) / first, y};
        }
    };

    struct Evaluation
    {
        explicit Evaluation(std::size_t count) : samples(count) {}

        std::vector<SampleEvaluation> samples;
        Point2D center{};
        Point2D meanDirection{};
        Point2D gradient{};
        double radius = 0.0;
        double rms = 0.0;
        bool differentiable = false;
        LinearFit linear;
        Curvature curvature;
    };

    void fillJacobian(const FitData& data, const Evaluation& eval, std::vector<LeastSquaresRow>& rows)
    {
        rows.clear();
        for (const auto& sample : eval.samples) {
            rows.push_back({(sample.direction.x - eval.meanDirection.x) * data.inverseRootCount,
                            (sample.direction.y - eval.meanDirection.y) * data.inverseRootCount,
                            -sample.residual * data.inverseRootCount});
        }
    }

    bool evaluate(const FitData& data, Point2D center, Evaluation& eval,
                  std::vector<LeastSquaresRow>& rows)
    {
        if (!finite(center)) {
            return false;
        }
        eval.center = center;
        eval.linear = {};
        eval.differentiable = true;
        const double centerNorm = std::hypot(center.x, center.y);
        const double distanceFloor = DistanceFloorFactor * Epsilon * std::max(1.0, centerNorm);
        Sum shift, directionX, directionY;
        for (std::size_t i = 0; i < data.samples.size(); ++i) {
            const auto& sample = data.samples[i];
            const Point2D offset{center.x - sample.position.x, center.y - sample.position.y};
            const double distance = std::hypot(offset.x, offset.y);
            const double t = shiftedDistance(sample, center, centerNorm, distance);
            eval.samples[i] = {distance, t, {}};
            shift.add(t);
            if (distance > distanceFloor) {
                const Point2D direction{offset.x / distance, offset.y / distance};
                eval.samples[i].direction = direction;
                directionX.add(direction.x);
                directionY.add(direction.y);
            } else {
                eval.differentiable = false;
            }
        }
        const double meanShift = shift.total() * data.inverseCount;
        eval.radius = centerNorm + meanShift;
        eval.meanDirection = {directionX.total() * data.inverseCount, directionY.total() * data.inverseCount};

        Sum squaredResidual, gradX, gradY, hxx, hxy, hyy, curvatureScale;
        for (auto& sample : eval.samples) {
            sample.residual -= meanShift;
            const double residual = sample.residual;
            squaredResidual.add(residual * residual);
            if (eval.differentiable) {
                const Point2D u = sample.direction;
                const double jx = u.x - eval.meanDirection.x;
                const double jy = u.y - eval.meanDirection.y;
                const double ratio = residual / sample.distance;
                gradX.add(residual * jx);
                gradY.add(residual * jy);
                hxx.add(std::fma(ratio * u.y, u.y, jx * jx));
                hxy.add(std::fma(-ratio * u.x, u.y, jx * jy));
                hyy.add(std::fma(ratio * u.x, u.x, jy * jy));
                curvatureScale.add(std::abs(ratio));
            }
        }
        eval.rms = std::sqrt(squaredResidual.total() * data.inverseCount);
        if (!std::isfinite(eval.radius) || eval.radius <= 0.0 || !std::isfinite(eval.rms)) {
            return false;
        }
        if (eval.differentiable) {
            fillJacobian(data, eval, rows);
            eval.linear = solveLeastSquares(rows, data.rankTolerance);
            eval.gradient = {gradX.total() * data.inverseCount, gradY.total() * data.inverseCount};
            eval.curvature = {hxx.total() * data.inverseCount, hxy.total() * data.inverseCount,
                              hyy.total() * data.inverseCount,
                              CurvatureFloorFactor * Epsilon * std::max(eval.linear.largest * eval.linear.largest,
                                                         curvatureScale.total() * data.inverseCount)};
        }
        return true;
    }

    double objectiveChange(const FitData& data, const Evaluation& current, const Evaluation& trial,
                           std::vector<double>& changes)
    {
        const Point2D step{trial.center.x - current.center.x, trial.center.y - current.center.y};
        Sum distanceChange;
        for (std::size_t i = 0; i < data.samples.size(); ++i) {
            const Point2D q = data.samples[i].position;
            const Point2D sumOfOffsets{2.0 * (current.center.x - q.x) + step.x,
                                       2.0 * (current.center.y - q.y) + step.y};
            const double denominator = trial.samples[i].distance + current.samples[i].distance;
            changes[i] = denominator == 0.0 ? 0.0 : dot(sumOfOffsets, step) / denominator;
            distanceChange.add(changes[i]);
        }
        const double meanChange = distanceChange.total() * data.inverseCount;
        Sum costChange;
        for (std::size_t i = 0; i < changes.size(); ++i) {
            const double change = changes[i] - meanChange;
            costChange.add(change * (current.samples[i].residual + change / 2.0));
        }
        return costChange.total() * data.inverseCount;
    }

    bool beatsLine(const FitData& data, double rms)
    {
        const double margin = std::max(ExactFitRmsFloor * std::max(1.0, data.lineRms),
                                       LineMarginFraction * data.lineRms);
        return data.lineRms - rms > margin;
    }

    struct FitCandidate
    {
        FittingResult result;
        double normalizedRms;
    };

    using CandidateOutcome = std::variant<FitCandidate, FitError>;

    CandidateOutcome recover(const FitData& data, const Evaluation& eval)
    {
        const Circle circle{{std::fma(data.scale, data.meanOffset.x + eval.center.x, data.origin.x),
                             std::fma(data.scale, data.meanOffset.y + eval.center.y, data.origin.y)},
                            data.scale * eval.radius};
        if (!finite(circle.center) || !std::isfinite(circle.radius) || circle.radius <= 0.0) {
            return FitError::NumericalRange;
        }
        const Point2D center{(circle.center.x - data.origin.x) / data.scale - data.meanOffset.x,
                             (circle.center.y - data.origin.y) / data.scale - data.meanOffset.y};
        const double centerNorm = std::hypot(center.x, center.y);
        const double radius = circle.radius / data.scale;
        Sum squaredResidual;
        for (const auto& sample : data.samples) {
            const double distance = std::hypot(center.x - sample.position.x, center.y - sample.position.y);
            const double residual = shiftedDistance(sample, center, centerNorm, distance) + (centerNorm - radius);
            squaredResidual.add(residual * residual);
        }
        const double roundedRms = std::sqrt(squaredResidual.total() * data.inverseCount);
        const double rms = data.scale * roundedRms;
        // The world-space center is rounded to the spacing of its own coordinates. In normalized units that is about
        // epsilon * |coordinate| / scale, which exceeds epsilon * max(1, R, |c|) when the data sit far from the origin.
        // Allow for that rounding, but refuse a circle whose coordinates cannot resolve the data to MaxCoordinateSpacing.
        const double spacing = CoordinateSpacingFactor * Epsilon * std::max(maxAbs(circle.center), maxAbs(data.origin)) / data.scale;
        if (spacing > MaxCoordinateSpacing) {
            return FitError::NumericalRange;
        }
        const double tolerance = std::max(ExactFitRmsFloor * std::max({1.0, eval.radius,
                                                                      std::hypot(eval.center.x, eval.center.y)}),
                                          spacing);
        if (!std::isfinite(rms) || roundedRms - eval.rms > tolerance || !beatsLine(data, roundedRms)) {
            return FitError::NumericalRange;
        }
        return FitCandidate{{circle, rms}, roundedRms};
    }

    CandidateOutcome refine(const FitData& data, Point2D start, std::vector<LeastSquaresRow>& rows)
    {
        Evaluation current(data.samples.size());
        Evaluation trial(data.samples.size());
        std::vector<double> changes(data.samples.size());
        if (!evaluate(data, start, current, rows)) {
            return FitError::NumericalRange;
        }
        if (!current.differentiable) {
            const double diagonal = ProbeStep / std::sqrt(2.0);
            const std::array<Point2D, 8> offsets{{{ProbeStep, 0}, {0, ProbeStep}, {-ProbeStep, 0}, {0, -ProbeStep},
                {diagonal, diagonal}, {-diagonal, diagonal}, {-diagonal, -diagonal}, {diagonal, -diagonal}}};
            Evaluation best(data.samples.size());
            double bestChange = 0.0;
            for (const auto offset : offsets) {
                if (evaluate(data, {start.x + offset.x, start.y + offset.y}, trial, rows) && trial.linear.solution) {
                    const double change = objectiveChange(data, current, trial, changes);
                    if (std::isfinite(change) && change < bestChange) {
                        bestChange = change;
                        std::swap(best, trial);
                    }
                }
            }
            if (!best.linear.solution) {
                return FitError::NoConvergence;
            }
            std::swap(current, best);
        }
        if (!current.linear.solution) {
            return FitError::DegenerateGeometry;
        }

        double damping = InitialDamping * current.linear.largest * current.linear.largest;
        const auto tryStep = [&](Point2D step) {
            const Point2D candidate{current.center.x + step.x, current.center.y + step.y};
            if (!evaluate(data, candidate, trial, rows) || !trial.linear.solution) {
                return false;
            }
            const double change = objectiveChange(data, current, trial, changes);
            if (!std::isfinite(change) || change >= 0.0) {
                return false;
            }
            std::swap(current, trial);
            damping = std::max(damping / 10.0, Epsilon * current.linear.largest * current.linear.largest);
            return true;
        };

        // Running out of steps with no circle clearly better than the line means the optimum is a line at infinity.
        const auto stalled = [&] {
            return beatsLine(data, current.rms) ? FitError::NoConvergence : FitError::BestFitIsLine;
        };
        for (int update = 0; ; ++update) {
            const double centerScale = 1.0 + maxAbs(current.center);
            if (maxAbs(current.gradient) <= GradientTolerance * std::max(1.0, current.rms) &&
                maxAbs(*current.linear.solution) <= StepTolerance * centerScale) {
                if (!current.curvature.positive()) {
                    return stalled();
                }
                if (!beatsLine(data, current.rms)) {
                    return FitError::DegenerateGeometry;
                }
                return recover(data, current);
            }
            if (update == MaxUpdates) {
                return stalled();
            }
            if (update >= NewtonAfterUpdates && current.curvature.positive()) {
                const Point2D step = current.curvature.newtonStep(current.gradient);
                if (finite(step) && maxAbs(step) <= MaxNewtonStepScale * centerScale && tryStep(step)) {
                    continue;
                }
            }
            bool accepted = false;
            for (int attempt = 0; attempt < MaxDampedTrials; ++attempt) {
                fillJacobian(data, current, rows);
                const double rootDamping = std::sqrt(damping);
                rows.push_back({rootDamping, 0.0, 0.0});
                rows.push_back({0.0, rootDamping, 0.0});
                const auto damped = solveLeastSquares(rows, data.rankTolerance);
                if (damped.solution && tryStep(*damped.solution)) {
                    accepted = true;
                    break;
                }
                damping *= 10.0;
            }
            if (!accepted) {
                return stalled();
            }
        }
    }
}

CircleFitOutcome fitCircle(const std::vector<Point2D>& points)
{
    std::array<Point2D, 3> distinct{};
    std::size_t distinctCount = 0;
    for (const Point2D point : points) {
        if (!finite(point)) {
            return FitError::NonFiniteInput;
        }
        if (distinctCount < distinct.size()) {
            const auto end = distinct.begin() + distinctCount;
            if (std::none_of(distinct.begin(), end, [point](Point2D p) { return p.x == point.x && p.y == point.y; })) {
                distinct[distinctCount++] = point;
            }
        }
    }
    if (distinctCount < distinct.size()) {
        return FitError::InsufficientDistinctPoints;
    }

    const double count = static_cast<double>(points.size());
    FitData data{{}, points.front(), {}, 0.0, 1.0 / count, 1.0 / std::sqrt(count),
                 std::max(std::sqrt(Epsilon), RankCountFactor * count * Epsilon)};
    data.samples.reserve(points.size());
    for (const Point2D p : points) {
        const Point2D offset{p.x - data.origin.x, p.y - data.origin.y};
        if (!finite(offset)) {
            return FitError::NumericalRange;
        }
        data.scale = std::max(data.scale, maxAbs(offset));
        data.samples.push_back({offset});
    }
    if (data.scale == 0.0) {
        return FitError::NumericalRange;
    }

    Sum meanX, meanY;
    for (auto& sample : data.samples) {
        const Point2D offset = sample.position;
        sample.position = {offset.x / data.scale, offset.y / data.scale};
        if ((offset.x != 0.0 && sample.position.x == 0.0) || (offset.y != 0.0 && sample.position.y == 0.0)) {
            return FitError::NumericalRange;
        }
        meanX.add(sample.position.x);
        meanY.add(sample.position.y);
    }
    data.meanOffset = {meanX.total() * data.inverseCount, meanY.total() * data.inverseCount};
    Sum centeredX, centeredY, meanSquare;
    for (auto& sample : data.samples) {
        sample.position.x -= data.meanOffset.x;
        sample.position.y -= data.meanOffset.y;
        sample.squaredNorm = dot(sample.position, sample.position);
        centeredX.add(sample.position.x);
        centeredY.add(sample.position.y);
        meanSquare.add(sample.squaredNorm);
    }

    std::vector<LeastSquaresRow> rows;
    rows.reserve(points.size() + 2);
    Sum scatterXX, scatterXY, scatterYY;
    for (const auto& sample : data.samples) {
        const double x = sample.position.x - centeredX.total() * data.inverseCount;
        const double y = sample.position.y - centeredY.total() * data.inverseCount;
        rows.push_back({2.0 * x * data.inverseRootCount, 2.0 * y * data.inverseRootCount,
                        (sample.squaredNorm - meanSquare.total() * data.inverseCount) * data.inverseRootCount});
        scatterXX.add(x * x);
        scatterXY.add(x * y);
        scatterYY.add(y * y);
    }
    const LinearFit algebraic = solveLeastSquares(rows, data.rankTolerance);
    if (!algebraic.solution) {
        return FitError::DegenerateGeometry;
    }
    data.lineRms = algebraic.smallest / 2.0;
    CandidateOutcome best = refine(data, *algebraic.solution, rows);
    const auto* primary = std::get_if<FitCandidate>(&best);
    // Use the normalized score before scaling can underflow a nonzero RMS.
    if (primary && primary->normalizedRms <= ExactFitRmsFloor) {
        return primary->result;
    }

    const double scatterDifference = scatterXX.total() - scatterYY.total();
    const double angle = scatterDifference == 0.0 && scatterXY.total() == 0.0 ? 0.0 :
        0.5 * std::atan2(2.0 * scatterXY.total(), scatterDifference);
    const Point2D normal{-std::sin(angle), std::cos(angle)};
    // Besides the line normals, start at the centroid and on a half-unit ring around it (samples are normalized
    // to unit extent). The normals alone converged to a worse local minimum on some selections (audit A-04).
    constexpr std::size_t RingStarts = 8;
    std::array<Point2D, 3 + RingStarts> starts{{{-normal.x, -normal.y}, normal, {0.0, 0.0}}};
    for (std::size_t k = 0; k < RingStarts; ++k) {
        const double ringAngle = 2.0 * Pi * static_cast<double>(k) / static_cast<double>(RingStarts);
        starts[3 + k] = {0.5 * std::cos(ringAngle), 0.5 * std::sin(ringAngle)};
    }
    for (const Point2D start : starts) {
        const CandidateOutcome outcome = refine(data, start, rows);
        const auto* candidate = std::get_if<FitCandidate>(&outcome);
        const auto* previous = std::get_if<FitCandidate>(&best);
        // A challenger must beat the incumbent by more than rounding noise, or an exact fit could be displaced.
        if (candidate && (!previous || candidate->normalizedRms + ExactFitRmsFloor < previous->normalizedRms)) {
            best = outcome;
        }
    }
    if (const auto* candidate = std::get_if<FitCandidate>(&best)) {
        return candidate->result;
    }
    return std::get<FitError>(best);
}
