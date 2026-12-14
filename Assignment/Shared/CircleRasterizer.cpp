#include "CircleRasterizer.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace
{
    using Word = std::uint32_t;
    using Wide = std::uint64_t;
    static_assert(sizeof(double) == sizeof(Wide) &&
                  std::numeric_limits<double>::is_iec559 &&
                  std::numeric_limits<double>::digits == 53 &&
                  std::numeric_limits<double>::max_exponent == 1024,
                  "Circle rasterization requires binary64.");

    constexpr Wide SignificandBit = Wide{1} << 52;
    constexpr Wide MaxFiniteEncoding = 0x7fefffffffffffffULL;
    constexpr int ProductUnitExponent = -2150;
    constexpr std::size_t LimbCount = 132;
    // Largest exponent passed to Magnitude::add: a squared DBL_MAX significand (exponent 2*971) plus the
    // 64-bit offset of SquaredDyadic::highSquared. add() writes three limbs from the one its shift selects.
    constexpr int MaxProductExponent = 2 * 971 + 64;
    static_assert((MaxProductExponent - ProductUnitExponent) / 32 + 2 < static_cast<int>(LimbCount),
                  "Magnitude is too small for the largest finite input.");

    struct Dyadic
    {
        Wide significand;
        int exponent;
        bool negative;
    };

    Dyadic decode(Wide encoding)
    {
        const int exponentField = static_cast<int>((encoding >> 52) & 0x7ff);
        const Wide fraction = encoding & (SignificandBit - 1);
        return {exponentField == 0 ? fraction : fraction | SignificandBit,
                exponentField == 0 ? -1074 : exponentField - 1075,
                (encoding >> 63) != 0};
    }

    Dyadic decodeDouble(double value)
    {
        Wide encoding;
        std::memcpy(&encoding, &value, sizeof(encoding));
        return decode(encoding);
    }

    double fromEncoding(Wide encoding)
    {
        double value;
        std::memcpy(&value, &encoding, sizeof(value));
        return value;
    }

    // Unsigned magnitudes in units of 2^-2150. Signed sums keep two of these.
    class Magnitude
    {
    public:
        void add(Wide significand, int exponent)
        {
            if (significand == 0) {
                return;
            }
            assert(exponent >= ProductUnitExponent);
            const auto shift = static_cast<unsigned>(exponent - ProductUnitExponent);
            const std::size_t index = shift / 32;
            const unsigned offset = shift % 32;
            const Wide low = static_cast<Wide>(static_cast<Word>(significand)) << offset;
            const Wide high = (significand >> 32) << offset;
            addWord(index, static_cast<Word>(low));
            addWord(index + 1, (low >> 32) + static_cast<Word>(high));
            addWord(index + 2, high >> 32);
        }

        int compare(const Magnitude& other) const
        {
            for (std::size_t index = limbs_.size(); index > 0; --index) {
                const Word left = limbs_[index - 1];
                const Word right = other.limbs_[index - 1];
                if (left != right) {
                    return left < right ? -1 : 1;
                }
            }
            return 0;
        }

        void subtract(const Magnitude& other)
        {
            Wide borrow = 0;
            for (std::size_t index = 0; index < limbs_.size(); ++index) {
                const Wide current = limbs_[index];
                const Wide subtrahend = static_cast<Wide>(other.limbs_[index]) + borrow;
                limbs_[index] = static_cast<Word>(current - subtrahend);
                borrow = current < subtrahend ? 1 : 0;
            }
            assert(borrow == 0);
        }

    private:
        void addWord(std::size_t index, Wide carry)
        {
            while (carry != 0) {
                assert(index < limbs_.size());
                carry += limbs_[index];
                limbs_[index] = static_cast<Word>(carry);
                carry >>= 32;
                ++index;
            }
        }

        std::array<Word, LimbCount> limbs_{};
    };

    struct SquaredDyadic
    {
        Wide lowSquared;
        Wide cross;
        Wide highSquared;
        int exponent;

        explicit SquaredDyadic(Dyadic value)
        {
            const Wide low = static_cast<Word>(value.significand);
            const Wide high = value.significand >> 32;
            lowSquared = low * low;
            cross = low * high;
            highSquared = high * high;
            exponent = 2 * value.exponent;
        }

        void addTo(Magnitude& target) const
        {
            target.add(lowSquared, exponent);
            target.add(cross, exponent + 33);
            target.add(highSquared, exponent + 64);
        }
    };

    struct Coordinate
    {
        Dyadic value;
        SquaredDyadic square;
    };

    struct DistanceSum
    {
        Magnitude positive;
        Magnitude negative;

        // A witness on this axis is k/2. Expand (u - k/2)^2 before rounding.
        void addAxis(const Coordinate& u, int k)
        {
            u.square.addTo(positive);
            positive.add(static_cast<Wide>(k * k), -2);
            const Wide coefficient = static_cast<Wide>(std::abs(k));
            Magnitude& term = (k < 0) == u.value.negative ? negative : positive;
            term.add(coefficient * u.value.significand, u.value.exponent);
        }
    };

    std::optional<int> nearestEdge(double coordinate, int gridCoordinate)
    {
        const int low = 2 * gridCoordinate - 1;
        const int high = 2 * gridCoordinate + 1;
        if (coordinate < low / 2.0) {
            return low;
        }
        if (coordinate > high / 2.0) {
            return high;
        }
        return std::nullopt;
    }

    int farthestEdge(double coordinate, int gridCoordinate)
    {
        return 2 * gridCoordinate + (coordinate >= gridCoordinate ? -1 : 1);
    }

    Magnitude squareOfEncoding(Wide bits)
    {
        Magnitude result;
        SquaredDyadic(decode(bits)).addTo(result);
        return result;
    }

    double roundedDistance(const Magnitude& squaredDistance)
    {
        Wide high = MaxFiniteEncoding;
        Wide low = 0;

        // The cell witness bounds each extremum by r + sqrt(2)/2, so an
        // extremum at or just above DBL_MAX still rounds to DBL_MAX.
        if (squaredDistance.compare(squareOfEncoding(high)) >= 0) {
            return fromEncoding(high);
        }
        while (high - low > 1) {
            const Wide middle = low + (high - low) / 2;
            if (squareOfEncoding(middle).compare(squaredDistance) <= 0) {
                low = middle;
            } else {
                high = middle;
            }
        }

        const Dyadic lower = decode(low);
        const Dyadic upper = decode(high);
        const int exponent = std::min(lower.exponent, upper.exponent);
        const Wide sum = (lower.significand << (lower.exponent - exponent)) +
                         (upper.significand << (upper.exponent - exponent));
        Magnitude midpointSquared;
        SquaredDyadic(Dyadic{sum, exponent - 1, false}).addTo(midpointSquared);
        const int side = squaredDistance.compare(midpointSquared);
        return fromEncoding(side < 0 || (side == 0 && (low & 1) == 0) ? low : high);
    }

    bool intersectsCell(const Circle& circle, int column, int row,
                        const Coordinate& x, const Coordinate& y, const SquaredDyadic& radius)
    {
        const auto nearX = nearestEdge(circle.center.x, column);
        const auto nearY = nearestEdge(circle.center.y, row);
        if (circle.radius == 0.0) {
            return !nearX && !nearY;
        }

        DistanceSum nearest;
        if (nearX) {
            nearest.addAxis(x, *nearX);
        }
        if (nearY) {
            nearest.addAxis(y, *nearY);
        }
        radius.addTo(nearest.negative);
        if (nearest.positive.compare(nearest.negative) > 0) {
            return false;
        }

        DistanceSum farthest;
        farthest.addAxis(x, farthestEdge(circle.center.x, column));
        farthest.addAxis(y, farthestEdge(circle.center.y, row));
        radius.addTo(farthest.negative);
        return farthest.positive.compare(farthest.negative) >= 0;
    }
}

std::optional<RasterizationResult> rasterizeCircle(const Circle& circle)
{
    if (!std::isfinite(circle.center.x) || !std::isfinite(circle.center.y) ||
        !std::isfinite(circle.radius) || circle.radius < 0.0) {
        return std::nullopt;
    }

    const Dyadic centerX = decodeDouble(circle.center.x);
    const Dyadic centerY = decodeDouble(circle.center.y);
    const Coordinate x{centerX, SquaredDyadic(centerX)};
    const Coordinate y{centerY, SquaredDyadic(centerY)};
    const SquaredDyadic radius(decodeDouble(circle.radius));
    RasterizationResult result;
    Magnitude minimum;
    Magnitude maximum;

    for (std::size_t index = 0; index < GridPointCount; ++index) {
        const Point2D point = gridPoint(index)->position;
        const int column = static_cast<int>(point.x);
        const int row = static_cast<int>(point.y);
        if (!intersectsCell(circle, column, row, x, y, radius)) {
            continue;
        }

        DistanceSum distance;
        distance.addAxis(x, 2 * column);
        distance.addAxis(y, 2 * row);
        distance.positive.subtract(distance.negative);
        const bool first = result.highlighted.none();
        if (first || distance.positive.compare(minimum) < 0) {
            minimum = distance.positive;
        }
        if (first || distance.positive.compare(maximum) > 0) {
            maximum = distance.positive;
        }
        result.highlighted.set(index);
    }

    if (result.highlighted.any()) {
        result.bounds = RadialBounds{roundedDistance(minimum), roundedDistance(maximum)};
    }
    return result;
}
