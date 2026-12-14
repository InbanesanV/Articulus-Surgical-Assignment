// Tests for the internals of CircleFit.cpp (linear solver and compensated sum). The source file is included, not linked,
// so the anonymous-namespace helpers are reachable exactly as production compiles them.
#include "../Shared/CircleFit.cpp"

#include <iostream>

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

    constexpr double DefaultRankTolerance = 1.4901161193847656e-8;  // sqrt(epsilon), as fitCircle uses for small inputs

    LinearFit solve(std::vector<LeastSquaresRow> rows)
    {
        return solveLeastSquares(rows, DefaultRankTolerance);
    }

    // Rows (a, b, c) with c = 0.5 a + 0.25 b exactly, so the solution is (0.5, 0.25).
    std::vector<LeastSquaresRow> wellPosedRows(double scale)
    {
        std::vector<LeastSquaresRow> rows;
        for (int i = 0; i < 20; ++i) {
            const double a = (i % 2) ? 1.0 : 0.0, b = (i % 2) ? 0.0 : 1.0;
            rows.push_back({a * scale, b * scale, (0.5 * a + 0.25 * b) * scale});
        }
        return rows;
    }

    void testSolver(Checks& checks)
    {
        const auto good = solve(wellPosedRows(1.0));
        checks.expect(good.solution && std::abs(good.solution->x - 0.5) < 1e-14 && std::abs(good.solution->y - 0.25) < 1e-14, "solve an exact well-posed system");

        const double nan = std::numeric_limits<double>::quiet_NaN(), inf = std::numeric_limits<double>::infinity();
        checks.expect(!solve({{1, 0, 1}, {nan, 1, 2}, {0, 1, 1}}).solution, "reject a NaN entry in the first column");
        checks.expect(!solve({{1, 0, 1}, {0, nan, 2}, {0, 1, 1}}).solution, "reject a NaN entry in the second column");
        checks.expect(!solve({{1, 0, 1}, {0, 1, nan}, {0, 1, 1}}).solution, "reject a NaN right-hand side");
        checks.expect(!solve({{1, 0, 1}, {inf, 1, 2}, {0, 1, 1}}).solution, "reject an infinite entry");
        checks.expect(!solve({{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}).solution, "reject a zero matrix");
        checks.expect(!solve({{1, 1, 2}, {2, 2, 4}, {3, 3, 6}}).solution, "reject identical columns");
        checks.expect(!solve({{1, 0, 1}, {2, 0, 2}, {3, 0, 3}}).solution, "reject a zero column");

        // Singular values of [[3, 0], [0, 4]] are 4 and 3. The 2x2 formulas are exact for this matrix.
        const auto diagonal = solve({{3, 0, 0}, {0, 4, 0}});
        checks.expect(std::abs(diagonal.largest - 4.0) < 1e-15 && std::abs(diagonal.smallest - 3.0) < 1e-15,
                      "singular values of a diagonal matrix");

        // Near-parallel columns c1 and c1 + 2^-k w: solution error stays within 256 cond eps while accepted.
        for (const int k : {8, 16, 20}) {
            std::vector<LeastSquaresRow> rows;
            for (int i = 0; i < 40; ++i) {
                const double c1 = 1.0 + (i * 7) % 64, w = static_cast<double>((i * 5) % 33) - 16.0;
                const double c2 = c1 + std::ldexp(w, -k);
                rows.push_back({c1, c2, 3.0 * c1 - 2.0 * c2});
            }
            const auto fit = solve(rows);
            const double bound = 256.0 * std::ldexp(1.0, k) * Epsilon;
            checks.expect(fit.solution && std::abs(fit.solution->x - 3.0) <= 3.0 * bound &&
                          std::abs(fit.solution->y + 2.0) <= 2.0 * bound, "near-parallel columns solved within the conditioning bound");
        }
        {
            std::vector<LeastSquaresRow> rows;
            for (int i = 0; i < 40; ++i) {
                const double c1 = 1.0 + (i * 7) % 64, w = static_cast<double>((i * 5) % 33) - 16.0;
                rows.push_back({c1, c1 + std::ldexp(w, -30), c1});
            }
            checks.expect(!solve(rows).solution, "columns nearly parallel beyond the rank floor are rejected");
        }

        // The rank floor is absolute below unit scale on purpose (a minimum of curvature information).
        checks.expect(solve(wellPosedRows(std::ldexp(1.0, -20))).solution.has_value(), "small but above the floor is accepted");
        checks.expect(!solve(wellPosedRows(std::ldexp(1.0, -40))).solution, "below the absolute floor is rejected");
    }

    void testCompensatedSum(Checks& checks)
    {
        Sum cancel;
        for (const double term : {1.0, 1e16, 1.0, -1e16}) {
            cancel.add(term);
        }
        checks.expect(cancel.total() == 2.0, "compensated sum survives a term larger than the running total");

        Sum bigFirst;
        for (const double term : {1e100, 1.0, -1e100}) {
            bigFirst.add(term);
        }
        checks.expect(bigFirst.total() == 1.0, "compensated sum keeps a small term between large cancelling ones");

        Sum tenths;
        double naive = 0.0;
        for (int i = 0; i < 1000000; ++i) {
            tenths.add(0.1);
            naive += 0.1;
        }
        const double exact = 100000.0000000000055511;
        checks.expect(std::abs(tenths.total() - exact) <= 1e-10 && std::abs(naive - exact) > 1e-7,
                      "compensated sum of a million tenths is far more accurate than a plain sum");

        Sum empty;
        checks.expect(empty.total() == 0.0, "empty compensated sum is zero");
    }
}

int main()
{
    Checks checks;
    testSolver(checks);
    testCompensatedSum(checks);
    std::cout << checks.total - checks.failed << '/' << checks.total << " solver checks passed\n";
    return checks.failed == 0 ? 0 : 1;
}
