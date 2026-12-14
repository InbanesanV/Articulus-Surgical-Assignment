# Phase 9B · Mathematical Red-Team Review

Goal: find counterexamples that invalidate the implemented geometric algorithms. Everything here was run against the actual sources in `Assignment/Shared/` (state after the C-1 fix: `GeometryTests` 2,204/2,204, `CanvasTests` 26/26, `ExpandedTests` 77 PASS in Debug and Release). **No production code was changed in this phase.** The probes are in `Documentation/audit-logs/9B-probes/`, with their outputs (`*.out`). They are seeded and deterministic. Build with `build.bat <name>` (or `build_solver.bat`) from that folder; they need the `v145` environment.

One correction to Phase 9A: MSVC's `long double` is 64 bits, the same as `double`. The 9A oracles were therefore double precision, not extended. The 9B rasterization oracle below is exact integer arithmetic and supersedes them. The 9A conclusions did not change.

## Result in one table

| ID | Severity | Area | Counterexample in one line | Reachable from the GUI? |
| --- | --- | --- | --- | --- |
| M-1 | Medium (library) / Low (app) | Fit, normalization, tolerances | Exact or near-exact circles of radius 1 are rejected with `NumericalRange` once a common offset reaches 1e4 to 1e9 | No (grid coordinates are 0 to 19) |
| M-2 | Low | Linear solver | `solveLeastSquares` accepts a matrix containing NaN and rejects a perfectly conditioned small-scale one | No (rows are finite and unit-scaled) |
| M-3 | Low | Compensated sum | `Sum` is Kahan, not Neumaier: `{1, 1e16, 1, -1e16}` gives 0, not 2 | No (terms are bounded by about 1) |
| M-4 | Info | Inner/outer circles | The red circles need not bracket the blue radius: up to √2/2 apart, and a tiny circle can have both red circles outside it | Yes |
| M-5 | Info | Selection criterion | A circle enclosing or lying outside the grid highlights nothing and draws no red circles | Yes |
| M-6 | Info | Ellipse | Not implemented. The documented conversion formulas are correct but lose accuracy without normalization, and the constraint cannot produce a hyperbola | n/a |

No counterexample was found to the rasterization membership rule, to the radial least-squares objective, to the stationarity of returned circles, or to invariance under scaling, rotation, reflection, permutation and duplication.

## What was executed

| Probe | Challenge items | Inputs | Result |
| --- | --- | --- | --- |
| `raster_adv.cpp` | 1, 2, 3, 12, 13 | 56,000,000 cell decisions on the dyadic lattice (centers and radii multiples of 2⁻ᴷ for K = 0..6, 140,000 circles), exact `int64` oracle. 158,546 exact tie cells re-checked at one ulp above and below. 12,000,000 mirror and transpose comparisons. 12 extreme and 6 invalid inputs | **0 failures** |
| `fit_adv.cpp` | 4, 6, 11, 12, 13 | Translation, power-of-two scaling, 90° rotation, reflection, 200 permutations, duplication, 15 exact lattice circles, sagitta sweep under six transforms, collinear and one-ulp-off-collinear, 13 non-finite, overflow and denormal cases, 1,500 random sets with output-consistency, stationarity and 10-start local-search checks | **1 reported failure, which is a wrong expectation in the probe** (denormal triangle is rejected, see below). Real findings: M-1 |
| `offset_adv.cpp` | 11, 12 | Radius-1 circles, n = 3, 4, 8, 24, noise 0 to 1e-3, offsets 1 to 1e11 | M-1 |
| `solver_adv.cpp` | 5, 6, 8, 12, 13 | Includes `CircleFit.cpp` so the anonymous-namespace solver runs as compiled. Near-parallel columns 2⁴..2⁴⁴, uniform scaling 2⁰..2⁻⁶⁰, zero, NaN and inf rows, 20,000 integer 2×2 matrices with exact singular values, 200,000 scatter matrices for the principal axis | M-2, M-3. Singular values and principal axis: **0 failures** |
| `bracket_adv.cpp` | 3 | 1,000,000 random circles, centers in [-2, 22]² | M-4 |
| `ellipse_formula.cpp` | 7 to 11 | The conic-to-ellipse formulas from `ELLIPSE_FITTING_DESIGN.md`, implemented only in the probe | M-6 |

## Findings

### M-1 · Medium for a library, Low for this app · Well-posed circles rejected under a large common offset · FIXED in Phase 9C

> **Fixed.** `recover` now allows for the rounding of world coordinates: a tolerance term `16·ε·max(|center|, |origin|)/scale` (named `CoordinateSpacingFactor`), and it returns `NumericalRange` when that spacing exceeds `1e-3` of the data extent (`MaxCoordinateSpacing`). The cap matters: a first version without it accepted a center that was off by 1 on a radius of 3.6 at an offset of 2⁵³, and the existing test "reject a rounded output whose RMS degrades" caught it. With the fix, all 192 cells of the `offset_adv` table (n = 3, 4, 8, 24; σ = 0 to 1e-3; T = 1 to 1e11) return a circle, with error bounded by about one `ulp(T)` (`audit-logs/9B-probes/offset_adv_after_fix.out`). Five regression fixtures were added to `GeometryTests.cpp`. **Correction to the mechanism below:** the cause was the tolerance ignoring the spacing of world coordinates, not squared versus linear RMS. Comparing squares would not have helped, because `(rms + tol)² = rms² + 2·rms·tol + tol²`. The `δ²/(2·RMS)` remark still explains why σ = 1e-3 failed at T = 1e9. The text below is the original finding.

- **Where.** `Assignment/Shared/CircleFit.cpp:321-324` (`recover`). All other `NumericalRange` returns are input-range checks that do not depend on the offset (`:307`, `:444`, `:450`, `:458`), so by elimination this is the site that fires. I did not instrument it.
- **Reproduce.** `offset_adv.cpp`. Points `(T + 1/3 + cos aᵢ + σ·gᵢ, T + 1/7 + sin aᵢ + σ·hᵢ)` with `aᵢ = 0.4 + 5.5·i/n`, `g` and `h` standard normal, seeded `n·100 + log10 T`. Expected property: a circle with center error and radius error of the order of `ulp(T)`.

  | σ | n = 3 | n = 4 | n = 8 | n = 24 |
  | --- | --- | --- | --- | --- |
  | 0 | fails at T = 1e7 | fails at **1e4** | fails at 1e8 | fails at 1e6 |
  | 1e-9 | 1e7 | 1e7 | 1e6 | 1e6 |
  | 1e-6 | 1e6 | 1e8 | 1e8 | 1e7 |
  | 1e-3 | 1e7 | 1e9 | 1e9 | 1e9 |

  Failures return `NumericalRange`. Passing cells have error from `2e-16` to `1e-9`, as expected. The threshold is not monotone in `n`: four points fail 1,000 to 10,000 times earlier than three or eight.
- **Related.** `base5` = `(16,0)(7,5)(7,9)(12,11)(2,15)` shifted by T = 1e12 returns `DegenerateGeometry`, although the points are nowhere near collinear (`F1`). The 17- and 13-point sets at T = 1e12 return `NumericalRange`. The same data without the shift is fitted.
- **Likely mechanism (derived, not instrumented).** `recover` rebuilds the circle in world coordinates, which rounds the center to `ulp(T)`. It then compares the **RMS** of the rounded circle with the optimizer's RMS and requires the increase to be at most `256ε·max(1, R, |c|)` (`:321-323`). At a stationary point the RMS changes at second order in the center error `δ`: `ΔRMS ≈ δ²/(2·RMS)`. For small RMS this exceeds the absolute tolerance even when `δ` is tiny. Example: σ = 1e-3, T = 1e9, `δ ≈ 6e-8` gives `ΔRMS ≈ 2e-12`, over the tolerance `6e-14`. The rule is not scale-consistent: it should compare squared RMS or scale the tolerance by `δ²/RMS`.
- **Impact.** The app's inputs are 0 to 19, so users never see it. A caller with coordinates in micrometers or in a far-from-origin frame would get no circle from data that is fine.
- **Recommendation.** Compare `RMS²` differences, or bound the allowed increase by the first-order cost of the representable center error. Add a regression at T = 1e6 with σ = 1e-3.

### M-2 · Low · `solveLeastSquares` is not scale-invariant and does not validate finiteness · FIXED in Phase 9D (finiteness); scale rule kept on purpose

> **Fixed.** `solveLeastSquares` now returns no solution if any row entry is non-finite (`Rows{{1,0,1},{NaN,1,2},{0,1,1}}` was solved before; it is rejected now, `solver_adv_after_fix.out`). The absolute rank floor is **not** changed: it is a deliberate minimum of curvature information, and relative scaling would move the near-collinear limit that `beatsLine` and the tests rely on. A comment now says so. The `64·n·ε` term is left in place; it matters only for `n` above about 1e6. The text below is the original finding.

- **Where.** `CircleFit.cpp:84-93` and `:123`.
- **Evidence.** `solver_adv.cpp`.
  - Rank test `smallest > rankTolerance · max(1, largest)` mixes absolute and relative. A system with condition number 1 is accepted down to scale 2⁻²⁷ and rejected from 2⁻²⁸ (largest = smallest = `1.18e-8`), through 2⁻⁶⁰. A similar matrix with entries of 1e-300 is rejected and one with entries of 1e300 is accepted.
  - `Rows{{1,0,1},{NaN,1,2},{0,1,1}}` **returns a solution.** `columnNorm` is NaN, `!(norm > 0)` is true, the column is skipped, and the unreduced entries are used as if they were triangular. An `inf` entry correctly yields no solution.
  - The `64·n·ε` term in `rankTolerance` (`:439`) never wins for `n < 1.0e6` (`64·400·ε = 5.7e-12` against `√ε = 1.5e-8`), so it is dead code for any grid input.
- **Impact.** The fitter feeds the solver finite, roughly unit-scaled rows, so none of this fires today. In practice the absolute floor acts as a curvature-information threshold, and `beatsLine` sets the visible limit (see below). It is a hazard if the solver is reused.
- **Recommendation.** Reject non-finite rows at the top of `solveLeastSquares`. Document that the floor is deliberately absolute, or make it relative.

### M-3 · Low · Compensated sum is Kahan, not Neumaier · FIXED in Phase 9D

> **Fixed.** `Sum` is now Neumaier (`CircleFit.cpp`, accessor `total()`). `{1, 1e16, 1, -1e16}` gives exactly 2 and `1e6 × 0.1` still gives 100000 (`solver_adv_after_fix.out`). The text below is the original finding.

- **Where.** `CircleFit.cpp:18-30`.
- **Evidence.** `Sum{1, 1e16, 1, -1e16}` returns `0`; the exact value is `2`. `1e6 × 0.1` returns `100000` exactly (the naive loop gives `100000.00000133`).
- **Impact.** Kahan fails only when a term is larger than the running sum. The fitter's terms are bounded by about 1, so I could not construct a reachable failure. Documentation that calls the sums "compensated" is accurate, but not "robust to cancellation".
- **Recommendation.** Use Neumaier's variant (a branch on `abs(term) > abs(value)`) if the module is reused for wider-range data.

### M-4 · Info · The red circles need not bracket the blue radius

- **Evidence.** `bracket_adv.cpp`, 200,000 random circles per row, centers in [-2, 22]², radius uniform up to the listed limit:

  | Radius limit | Circles outside `[inner, outer]` | Largest gap |
  | --- | --- | --- |
  | 0.5 | 82.4% | 0.7043 |
  | 1 | 47.5% | 0.7061 |
  | 2 | 26.4% | 0.7035 |
  | 5 | 10.4% | 0.6987 |
  | 15 | 3.3% | 0.6977 |

  The gap never exceeds `√2/2 = 0.7071`, which is the cell half-diagonal, so the bound `inner − √2/2 ≤ r ≤ outer + √2/2` held in every sample. A concrete case: center `(10.3, 10.2)`, `r = 0.1` highlights one point; `inner = outer = 0.360555128`, so the single red circle lies entirely outside the blue one.
- **Assessment.** This follows from the definition (the bounds are the min and max distance of the highlighted *points*, which `raster_adv` confirms exactly), and the brief does not require bracketing. A viewer may expect the red circles to straddle the blue one. A caption or README sentence would pre-empt the question.

### M-5 · Info · No highlight for circles that enclose or miss the grid

- **Evidence.** `raster_adv.cpp` section D: center `(9.5, 9.5)`, `r = 20` highlights 0 points; center `(50, 50)`, `r = 3` highlights 0 points; both return no bounds, so only the blue circle is drawn.
- **Assessment.** Consistent with the finite closed-cell rule (D-2 in the 9A review). Under a "nearest grid point to each point on the circle" reading, the border points would be highlighted for arcs outside the grid. The rule is documented, but it is the most likely point of disagreement with a reviewer's expectation.

### M-6 · Info · Ellipse items 7 to 11

There is no ellipse code. I implemented only the documented conversion in `ellipse_formula.cpp` and checked it against exact ellipses.

| Test | Result |
| --- | --- |
| Formulas themselves (`2Qh = −ℓ`, `ρ = hᵀQh − f`, semi-axes `√(ρ/λ)`, major axis from the eigenvector of `λmin`) | Correct. Round trip is exact to `1e-16` for axis ratio 0.5 and angle errors are `4e-16` |
| Determinant-based solve at axis ratio `b/a` | `1e-2`: relative error 1e-9. `1e-4`: **13.5%**. `1e-6`: **998 of 2,000 rejected** |
| Common offset T with no normalization, `a = 1, b = 0.5` | T = 1e4: axes off by `4.5e-8`. T = 1e6: **`4.9e-4`**. T = 1e7: **1.6%**. T = 1e8: rejected (`ρ ≤ 0`) |
| Near-circular (`b = 1 − 1e-15`, exact circle) | Axes finite and ordered `a ≥ b`; the angle is arbitrary (`1.5708` for the exact circle), as expected |
| Fitzgibbon constraint `4ac − b² = 1` | `x² − y² = 1` has `4ac − b² = −4`, so it cannot satisfy the constraint. A hyperbola is not rejected, it is replaced by the best ellipse. The test row E-12 ("data fitting a hyperbola … invalid") describes behavior this constraint cannot produce |

This supports the design's insistence on translating and scaling first, and warns that a determinant solve for `h` loses roughly `ε·(a/b)²`. A future implementation should use the eigendecomposition of `Q` to solve `Qh = −ℓ/2`. The sample solves above are evidence about the formulas, not about any implementation, and none of items 7 and 10 (constraint enforcement, rotation association) can be tested further without code.

---

## What held up

### 1. Rasterization selection criterion, 2. continuous centers, 3. inner and outer invariants

- **Membership.** `near ≤ r ≤ far` over closed unit cells matches the exact integer oracle on all 56,000,000 decisions, including 37,493 exact ties from the random sweep.
- **Ties.** For 158,546 exact tie cells (centers and radii on the half-integer lattice), the cell is included at `r`, excluded one ulp below for a near-tie, and excluded one ulp above for a far-tie. A double-precision implementation would not pass this.
- **Symmetry.** Mirroring the circle about the grid center, and transposing it, mirrors and transposes the mask exactly on 12,000,000 cell pairs. The bounds are bit-identical.
- **Bounds.** Equal to the min and max point distance (exactly for the lattice cases, 1e-15 relative otherwise). `inner ≤ outer` always. A non-empty mask always has bounds; an empty one never does.
- **Extremes.** Radius 0 at a cell corner highlights 4 points; at `-0.0`, 1; at the denormal `4.9e-324`, 1; `r = DBL_MAX`, 0; centers at `1e15`, `-1e300`, `DBL_MAX`, all return finite, ordered bounds. NaN, inf and negative radius are rejected; `-0.0` radius is accepted. A circle one ulp below tangency at `r = 0.5 − ulp` highlights exactly 1 point.

### 4. Fit objective and accuracy, 6. nearly singular configurations

- **Objective.** On 1,500 random inputs (grid subsets, arbitrary doubles in [-100, 100], noisy arcs) every returned circle had finite output, radius equal to the mean distance, and a reported RMS equal to a two-pass recomputation to `1e-9`. A pattern search started at the returned center found **0** improvements. A further 300 inputs were attacked by 10 random-start local searches each: **0** beat the fit.
- **Exact data.** 15 lattice circles (`x²+y²=N` for N = 25 to 14,365, up to 48 points, offsets 0, 1e3, 1e6) are recovered with center error `≤ 3e-15`, radius error `≤ 2e-15`.
- **Sagitta sweep.** For `(-1,0),(0,h),(1,0)` the smallest accepted `h` is `3.16e-4` (first rejection at `h = 1e-4`) under axis-aligned, scaled by 1e-6, scaled by 1e6, rotated 37°, and translated-plus-scaled-plus-rotated transforms: **identical boundary**. Accepted radii match `(1+h²)/(2h)` to `5e-16` (aligned), `3e-13` (rotated). The one exception is translation by 1e6 (M-1): `h = 0.1` is rejected and smaller `h` accepted again three times.
- **Collinear.** Exact lines at T = 0, 1e6, 1e9 are rejected. One-ulp-bumped lines are also rejected as `DegenerateGeometry`.
- **Triples.** (9A) 225,362 triples including 90,182 nearly collinear: worst relative error `1.5e-13`.

### 5. Linear solver stability, 8. eigen and singular values

- Accepted near-parallel systems have solution error of about `1` to `2·cond·ε` (tested bound `256·cond·ε`) up to condition number about 1e6, and systems with condition number from 1.7e7 are rejected (the `√ε` floor, 6.7e7).
- 20,000 integer 2×2 matrices: `σmax` relative error `7.6e-16`; `σmin` `1.1e-13` at condition number 1.65e3, within `eps·cond`.
- The principal-axis angle `½·atan2(2sxy, sxx − syy)` produces a normal on the minor axis for all 200,000 scatter matrices, including isotropic (`sxx = syy`), `sxy = 0` with either sign and `sxy` within `1e-12` of the PSD limit.

### 11. Normalization and denormalization (apart from M-1)

- Scaling by `2^k`, `k = ±40, ±300, ±1000`, returns the scaled circle with **zero** error for both test sets (bit-exact).
- Integer translation by T up to 1e9 returns the circle with center error `≤ 4.3e-8` (`ulp(1e9) = 1.2e-7`) and radius error 0.
- Permutation (200 shuffles) deviates by `1.6e-12`; duplicating every point leaves the circle unchanged; 90° rotation and reflection are invariant to `1e-9`.

### 13. NaN and infinity

- Fitter: NaN, `+inf` and `-inf` coordinates return `NonFiniteInput`; `±1e308` spans and `±DBL_MAX` corners return `NumericalRange`; `(0,0),(1e308,0),(0,1e308)` returns center `(5e307, 5e307)`, `R = 7.07107e307`; `(0,0),(1e-300,0),(0,1e-300)` returns `R = 7.07107e-301`; identical, empty and two-point inputs return `InsufficientDistinctPoints`; `-0.0` coordinates are fine. All successful outputs were finite.
- The denormal triangle `(0,0),(1e-320,0),(0,1e-320)` is rejected (`NumericalRange`). The one failure `fit_adv` printed is its expectation that it would be fitted; rejecting subnormal-scale data is a defensible choice. It is inconsistent with `1e-300`, which is accepted.
- Rasterizer: NaN and inf centers and radii and negative radii return no result.
- Solver: see M-2.

### 12. Tolerance consistency (summary)

Tolerances in `CircleFit.cpp` are about a dozen unnamed constants (9A finding C-4). Consistent under scaling, rotation and permutation. Inconsistent under translation (M-1), and the solver's rank floor is absolute (M-2). The `64·n·ε` term of the rank tolerance never applies for `n < 1e6`.

## Not done

- No ellipse implementation exists, so constraint enforcement, eigen solver, rotation association and ellipse normalization are untested beyond the formula probe.
- The fit comparison uses a bounded local-search reference, so it supports but does not prove global optimality. Roughly 2,000 inputs in all.
- The `recover` mechanism in M-1 is derived from the code and consistent with the data; it was not instrumented.
- No interval or multiprecision verification of the fitter, and no sanitizer run.
