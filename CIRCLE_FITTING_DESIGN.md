# Best-fit circle design · Implemented twelve-start policy

> **Phase 8C revision (defect A-04).** The production solver now runs the algebraic start, the two line-normal starts, the centroid, and eight starts on a ring of radius 0.5 around the centroid (normalized units). A challenger replaces the incumbent only if its normalized RMS is lower by more than `256ε`. The 17-point fixture below now returns RMS `2.67306980`. The text below describes the earlier three-start policy and its limitation as originally reviewed. The search is still bounded and carries no global-optimality guarantee. [Defect log](Documentation/DEFECT_LOG.md)

Phase 6C implemented a three-start candidate policy in standard C++17; Phase 8C extended it to twelve starts (see the revision note above). It selects the lowest-error admissible candidate among these starts, with an early return for a numerically exact primary fit. Global optimality remains open. [Production solver](Assignment/Shared/CircleFit.cpp) · [Current implementation results](PROJECT_STATE.md#phase-6--problem-2)

## Objective and baseline

Problem 2 requires a separate program with a gray `20 × 20` grid, blue/gray point toggles, a best-fit circle on `G`, and a reset on `C`. The brief leaves the error metric and invalid-selection behavior open. The approved architecture chooses geometric least squares and keeps the solver independent of OpenGL. [Original brief](_original/Assignment.zip) · [Approved architecture](ARCHITECTURE.md) · [Phase checkpoint](PROJECT_STATE.md)

`CircleFitCanvas` handles selection, fitting, drawing, and clear. `GridLayout` maps pixel hits and draws from logical coordinates. `selectedPoints` enumerates the unique logical locations in row-major order. The fitter uses `Point2D` and `Circle` from `Geometry.h`, with double coordinates and radius in grid units. [Fit canvas](Assignment/CircleFit/CircleFitCanvas.cpp) · [Grid model and mapper](Assignment/Shared/Grid.h) · [Geometry types](Assignment/Shared/Geometry.h)

## Comparison and choice

Here `n` is the number of samples and `k` is the number of solver steps or trials. All methods can be written in standard C++17. The implementation cost is primarily the required numerical solver and its failure paths.

| Method | Accuracy, noise, and arcs | Work and maintenance |
| --- | --- | --- |
| Three-point circumcircle | Exact for three noncollinear points. Area in the denominator makes a skinny triangle sensitive. Choosing three from a noisy set discards evidence. | `O(1)` for a specified triple. Useful as a test oracle. |
| Kåsa algebraic least squares | Uses all points. Exact on a consistent circle with full rank. Under noise, its unweighted squared implicit residual can favor small circles on short arcs. Centering, scaling, and QR improve the solve's conditioning while leaving the objective unchanged. | `O(n)` with two columns after eliminating the intercept. Simple seed. |
| Pratt | Constrained algebraic fit with `B²+C²−4AD=1` for `A‖q‖²+Bqₓ+Cqᵧ+D=0`. Improves the algebraic treatment of short, noisy arcs. Curvature remains hard to identify near a line. | `O(n)` moment formation plus a small constrained solve and root validation. |
| Taubin | Normalizes by the mean squared implicit gradient at the samples. Often improves on Kåsa for noisy arcs and has lower essential bias than Pratt in the cited small-noise model. Near-collinearity still limits radius reliability. | `O(n)` plus a small constrained solve. More numerical cases than the proposed seed. |
| Geometric least squares | Minimizes squared Euclidean point-to-circumference distances. Aligns with the displayed geometry. Sensitive to outliers and shallow arcs. A line can arise as the infinite-radius limit. | An objective. Iterative cost depends on the optimizer. |
| Gauss–Newton | Fits the geometric objective using a local linear model. Fast near a good seed. Near-collinear data or a poor seed can produce an oversized or rank-deficient step. | `O(kn)` with two columns. Plain steps need a descent safeguard. |
| Levenberg–Marquardt | Adds damping to Gauss–Newton, allowing shorter steps when the local model is unreliable. Damping controls steps while the undamped model measures information in the data. | `O(kn)`, with bounded retries and a few scalar controls. A two-column augmented solve reuses the seed's QR routine. |

Use a normalized Kåsa seed followed by bounded damped Gauss–Newton on the geometric objective. A seed that already meets the acceptance checks uses the geometric mean-distance radius. The implementation compares the algebraic start and both line-normal starts unless the primary meets the numerical RMS floor. Pratt and Taubin use different noise-weighting objectives and add constrained solves. Centering and QR stabilize the Kåsa solve but leave its short-arc bias. [Circle-fit analysis by Al-Sharadqah and Chernov](https://arxiv.org/abs/0907.0421) · [Damped least squares by Madsen, Nielsen, and Tingleff](https://www2.imm.dtu.dk/pubdb/edoc/imm3215.pdf) · [Circle and line limits by Chernov and Lesort](https://arxiv.org/abs/cs/0301001)

At a fixed center the geometric radius is `mean(d)`, Kåsa and Taubin give `sqrt(mean(d²))`, and Pratt gives `mean(d⁴)^(1/4)`. These follow by differentiating the fixed-center objectives, including Pratt's `1/(4ρ²)` normalization. For the symmetric fixture with distances `4,4,5,5`, these radii are `4.5`, `4.527692569`, and `4.581276226`, respectively. This is a comparison of objectives at the same center. A three-point circumcircle can be exact on its chosen triple while ignoring the fourth point. Plain Gauss–Newton is the `λ=0` step and has no damping to reduce a poor trial.

## Verified design revision · Compare the bounded starts

Retain the two-column QR seed, radial objective, and all normalization, convergence, rank, line-limit, and output-recovery checks below. Run the existing line-normal starts unless an admissible primary fit passes the numerical-floor shortcut. Each run uses all samples. For passing candidates, compare normalized RMS evaluated at the recovered output circle. Keep the earlier candidate on an exact tie in the fixed order algebraic, negative line-normal, positive line-normal. Each failed run is excluded, including candidate-specific `NumericalRange` during refinement or output recovery. If no candidate passes, return the primary error. Input validation, normalization, and seed rank failures return their own errors before refinement. The public interface and Canvas integration stay as documented below.

An acceptable primary with recovered normalized RMS at or below `256ε` can return immediately. Evaluate that threshold before multiplying by `s` to avoid an underflowed reported RMS triggering the shortcut. The objective has a zero lower bound. For the application's grid, `s ≤ 19`. The measured RMS left by the shortcut is therefore at most about `1.08×10⁻¹²` grid units, subject to the rounding error of the residual computation. The floor serves candidate selection and is independent of rank and convergence tolerances.

```text
prepare normalized samples, algebraic seed, and line normal
return immediately on an input, normalization, or seed-rank error
primary = run and validate the algebraic start
if primary is admissible with recovered normalized RMS ≤ 256ε
    return primary
best = primary if admissible
for each existing line-normal start in fixed order
    candidate = run and validate that start
    if admissible and better than best by normalized RMS
        best = candidate
return best if present, otherwise return the primary error
```

For candidates on the same sample set, `RMS_world=s·RMS_normalized` and `F=RMS_normalized²/2` preserve the score order in exact arithmetic. Including a valid primary and replacing it only on strict improvement gives a measured result no worse than that primary. Three starts can still miss better minima. The revision keeps `O(n(1+k))` time and `O(n)` reusable workspace. There are at most three initial evaluations, up to eight perturbation probes per start, and up to `64·13` trial evaluations per start, excluding the final recovery passes. The extra runs occur on `G`, with at most 400 samples per pass. This is a work bound, separate from runtime measurements.

| Acceptance case for the revision | Expected behavior | Executed outcome |
| --- | --- | --- |
| Exact right triangle `(0,0),(4,0),(0,3)` | Center `(2,1.5)`, radius `2.5`, and primary RMS below the numerical floor. | The prototype returned the analytic circle after one start. |
| Phase 6E legal 13-point selection | Choose the recovered circle near `(5.81534559,4.05401090)` with radius `12.11706298` and RMS `2.66557740 ± 10⁻⁸`, below the primary's `3.04151430`. | The prototype used three starts and returned RMS `2.66557740199`. The independent decimal reference agreed. |
| Production 26-point slow-iteration fixture, subset 39 of the documented sweep | The primary run retains its original stationary fit. The outer policy selects the better admissible candidate if one exists. | The prototype selected center `(9.008651718,9.055627405)`, radius `7.604358525`, and RMS `2.918410750`, below the primary's `2.919518159`. Use `10⁻⁷` for center and radius and `10⁻⁸` for RMS. |
| Zero, insufficient, and collinear samples | Return the prescribed input or seed-rank error before refinement. | The prototype passed the curated cases. Its start counter was zero for empty and collinear inputs. |
| Candidate recovery cannot represent the exact circle in the `2⁵³` translation case | Exclude each failed candidate. When all fail, retain primary `NumericalRange`. | The prototype completed three starts and returned `NumericalRange`. |
| All 400 grid points | Center `(9.5,9.5)`, radius `7.6447784657`, RMS `2.8385493144`. | Both prototype configurations used three starts and matched the independently summed radial moments. |

The 13-point fixture is recorded in P2-01. The current production regression verifies the better circle. [Original reproduction](PROBLEM2_TEST_REPORT.md) · [Production regression](Assignment/Tests/GeometryTests.cpp)

## Independent audit of the revision

No Critical or High issue was found in the revised selection policy. The following findings distinguish numerical correctness within the search from global fit quality.

| Severity | Evidence and counterexample | Impact | Recommended correction |
| --- | --- | --- | --- |
| Medium | On the 17-point fixture below the three selected starts returned RMS `2.74401787086`. A separate run from normalized center `(−0.5,0)` returned `2.67306979976`. Both centers have positive local curvature under the same objective. | A basin outside the three starts can reduce RMS by about 2.59%. | State the bounded-search guarantee explicitly and keep this fixture as a limitation test. A global guarantee would require a separately justified search. |
| Medium | The 26-point slow-iteration fixture pins the primary fit to center `(8.098406787,8.467627298)` and RMS `2.919518159`. Comparing the starts found RMS `2.918410750` at a different center. | Applying the revised policy with the old outer-result assertion would flag an improvement as a regression. | Keep the original result as an isolated primary-run check. Use the revised center and RMS for the public-result check and assert it is no worse than the primary. |
| Low | `NumericalRange` can arise before any start or during a candidate's recovery. Opposite `DBL_MAX` offsets cause the former. The `2⁵³` translation exercises the latter. | A rule that aborts on either error can skip representable alternatives. Retrying invalid normalization would waste work. | Separate preflight failures from per-candidate failures as specified above. |
| Low | A normalized RMS of `0.25` scaled by the smallest positive binary64 value rounds to physical RMS `0`. A comparator using the public RMS could create a false numerical-floor shortcut or tie. | A non-exact candidate could bypass the alternate search on extreme synthetic scales. | Retain the normalized RMS through selection. Test at, below, and above the floor and test ties on the normalized score. |

The 17-point grid fixture in row-major `(column,row)` order is

```text
(10,1) (4,3) (9,4) (16,5) (12,7) (19,7) (14,8) (16,8) (9,9)
(3,10) (19,10) (6,11) (12,11) (1,13) (11,13) (1,16) (9,16)
```

The three-start winner has center near `(9.043046,9.842749)` and radius `6.504466`. The other verified circle has center near `(8.264771,7.829765)` and radius `6.730649`. The extra start was used only to construct the counterexample.

### Analytical checks

- **Objective and matrix.** Differentiating the algebraic cost in the intercept gives `κ=mean(z)−2 mean(q)·c` and the `2(qᵢ−mean(q))` rows. Eliminating the geometric radius gives the unique mean distance for a fixed center. Positive uniform scaling preserves the objective order and parameter recovery. The centered Jacobian subtracts `mean(u)` because the fitted radius depends on the center. The stable `ΔF` formula follows by expanding the change in squared residual.
- **QR and conditioning.** With column pivoting `AP=QR`, solve `Ry=Qᵀb` on the triangular block and recover `c=Py`. A production QR probe with unequal columns recovered `(1.9999999999996423,−3)` for expected `(2,−3)`. The singular-value check operates on the undamped problem. Damping alone cannot establish geometric rank. Row-pivoted elimination on normal equations would still square the condition number.
- **Thresholds and convergence.** The undamped step and gradient checks prevent a tiny damped step from ending a run by itself. The positive-curvature check rejects saddles. For `(-1,0),(0,h),(1,0)`, the weak singular value of `B` at the exact center is `2√2·h²/[3(1+h²)]` for small positive `h`. At `h=10⁻⁴` it is `9.43×10⁻⁹`, below the binary64 rank floor. At `h=2×10⁻⁴` it is `3.77×10⁻⁸`, above the floor. This intentionally excludes some mathematically valid, ill-conditioned arcs. The line margin similarly defines when a near-line improvement is large enough to accept.
- **Alternatives.** The three-point circumcircle remains a useful exact oracle. On the noisy symmetric fixture, Kåsa and Taubin's fixed-center radius `4.527692569` and Pratt's `4.581276226` both give higher radial RMS than the geometric radius `4.5`. This illustrates the objective choice. Each algebraic method could supply a seed, while the measured improvement on the 13-point case came from comparing locally refined candidates. Damping retains plain Gauss–Newton's local model and shortens steps when that model is unreliable.

### Executed software checks

- A **review-only copy** of the C++ solver used the new outer policy and was compiled in Debug and Release Win32 with zero warnings and errors. An independent 85-digit decimal reference recomputed residuals from the returned circles and checked analytic or stationary solutions. The curated checks covered empty, singleton, two-point, collinear, exact three-point, perfect, noisy, near-line, small arc, asymmetric, duplicate, translated/scaled, and all-400 inputs. The `h=10⁻⁴` boundary case returned `DegenerateGeometry`. The `h=2×10⁻⁴` case fitted center near `(0,−2499.9999)` and radius `2500.0001`.
- On the same **1,000 deterministic subsets** used in the earlier audit, each prototype build returned 998 fits and the same two explicit errors. Compared with the recorded production outputs, ten fits improved by more than `10⁻¹⁰` RMS and none had higher reported RMS. Maximum direct decimal RMS discrepancy divided by sample span was `4.76×10⁻¹⁶`. This checks the sampled outcomes and residuals.
- A separate binary64 policy model passed **8/8** boundary checks for the floor, physical underflow, tie order, and failed candidates. [Review-only reference log](Assignment/Tests/Debug/Phase6BRevisit/reference.log)

## Original Phase 6B design audit findings

No Critical issue was found. The least-squares coefficients, intercept elimination, radius recovery in normalized space, reduced derivatives, and linear space bound are sound. The table records findings against the Phase 6A version and the corrections incorporated below.

| Severity | Mathematical evidence and counterexample | Impact | Correction |
| --- | --- | --- | --- |
| High | Subtracting two rounded objective values can lose a real decrease. On the 12-point roundoff fixture below, the old model stalled at `‖g‖∞≈1.02×10⁻⁹` and an undamped step of `3.35×10⁻⁹` normalized units, despite positive Hessian and `σmin(B)≈0.527`. | A well-conditioned fit returned `NoConvergence`. | Evaluate the objective change directly from the change in each distance, using the actual represented displacement. |
| High | A local minimum can have a strong Jacobian and still be worse than the best line. On the five-point line-limit fixture below, the old candidate had `σmin(B)≈0.5464` and RMS `3.109959`. The line RMS was `2.489936`, and another finite circle achieved `2.484018`. | The old conditional line check accepted a provably inferior circle and a single seed could miss the useful basin. | Check every candidate against the line limit. If the primary fit fails, try centers on both sides of the best line. |
| Medium | Gauss–Newton omits the residual-weighted Hessian term. In the 26-point slow-convergence case from the seeded sweep, the corrected decrease test alone still had `‖g‖∞≈9.59×10⁻⁷` at 64 updates. | Bounded, otherwise admissible fits can exhaust the update budget. | Reuse the exact two-by-two Hessian for one safeguarded Newton trial per update after eight accepted steps. Retain damped QR as the fallback. |
| Medium | Binary64 recovery can change the fitted circle even when every returned scalar is finite. Translate `(0,0),(4,0),(0,6)` by `(2⁵³,2⁵³)`. The center needs a Y offset of `3`, which is unrepresentable there. A model return showed normalized-fit RMS near zero, while the recovered circle's direct RMS was `0.8378265451`. | The reported error can describe a different circle from the one returned. | Evaluate RMS for the rounded output parameters and reject materially degraded recovery. |
| Low | The pivot-permutation check was missing from the fixtures. For rows `(0.0001,1),(0.0002,2),(−0.0005,3)` and `b=A(2,−3)`, the second column pivots first. Returning the triangular solution in pivot order swaps the center components. | The existing symmetric fixtures can miss a permutation regression. | Keep the specified permutation restoration and an explicit unequal-column test. |

## Normalize and solve the algebraic seed

Use every sample with equal weight. Validate finiteness and count distinct locations by exact comparison. Finding the first three distinct locations requires a single scan. The grid supplies each location once. General callers may repeat a location, which gives it that multiplicity in the objective.

Use the first point `p₀` as origin. The application supplies a deterministic row-major order. Define `vᵢ=pᵢ−p₀`, `s=maxᵢ‖vᵢ‖∞`, `m=mean(vᵢ/s)`, and `qᵢ=vᵢ/s−m`. A common positive scale preserves circles and the relative geometric objective. Intermediate offsets are bounded after scaling. Reject nonfinite offsets, zero scale, or any nonzero offset component that becomes zero on division. The assignment's samples lie in `[0,19]²`. The relative origin avoids summing large absolute coordinates. Extreme external samples with an unrepresentable difference are outside the supported numeric range.

For a normalized center `c=(a,b)` and radius `ρ`, expand `‖qᵢ−c‖²=ρ²`. With `zᵢ=‖qᵢ‖²` and `κ=ρ²−‖c‖²`, the algebraic problem is

```text
minimize Σᵢ (2 qᵢ · c + κ − zᵢ)²
κ = mean(z) − 2 mean(q) · c
Xᵢ = qᵢ − mean(q),    Aᵢ = 2 Xᵢ,    bᵢ = zᵢ − mean(z)
solve min ‖A c − b‖₂
ρ_algebraic = sqrt(κ + ‖c‖²) = sqrt(mean(‖qᵢ−c‖²))
```

Eliminating the intercept gives a two-column overdetermined solve. Use Householder QR with column pivoting. This uses column exchanges for rank revelation in place of the row exchanges of Gaussian elimination with partial pivoting. At each of the two stages, compute remaining column tail norms with scaled norm accumulation and move the largest to the pivot slot, retaining the earlier column on a tie. Choose the reflector sign to avoid subtracting nearly equal leading components. Apply each reflector to remaining columns and the right-hand side. Check the singular values of `R` before back-substitution, then undo the column permutation. A zero tail has a zero pivot and triggers the rank test. Work directly on the matrix, since normal equations square its condition number. [Pivoted QR reference](https://netlib.org/lapack/lug/node42.html)

For a triangular `R=[[a,b],[0,d]]`, compute `σmax=(hypot(a+d,b)+hypot(a−d,b))/2` and `σmin=(abs(a)/σmax)*abs(d)`, with both zero when `σmax=0`. These are also the singular values of the original two-column matrix. Check the seed using `σ(A)/√n`. Reuse `σmin(A)/(2√n)` as the orthogonal least-squares line RMS. Recover the algebraic radius from RMS distances if needed for diagnostics. The geometric iteration uses the mean distance instead.

For `(0,0),(4,0),(0,3)`, the scale is `4` and the normalized offset mean is `(1/3,1/4)`. The centered right-hand side `z−mean(z)` is `(-25,23,2)/144`. The two-column solve gives `c=(1/6,1/8)`. All three distances to `c` equal `5/8` in normalized units. Undoing the similarity transform gives center `(2,1.5)`, radius `2.5`, and geometric RMS `0`.

## Refine the geometric fit

For each center, `dᵢ=‖c−qᵢ‖`, `ρ(c)=mean(d)`, and `eᵢ=dᵢ−ρ(c)`. The objective is `F(c)=mean(eᵢ²)/2`. Differentiating the original sum of squared radial errors in `ρ` gives the unique minimizing radius for each center. The two-dimensional objective therefore has the same finite minimizers as the original three-parameter fit.

Use `hypot` for distances. Evaluate `tᵢ=dᵢ−‖c‖` via `(‖qᵢ‖²−2c·qᵢ)/(dᵢ+‖c‖)`, with `tᵢ=0` when both denominator terms are zero. Set `eᵢ=tᵢ−mean(t)` and `ρ=‖c‖+mean(t)`. This preserves small differences when the center is distant. A center coincident with a sample has a finite objective and an undefined distance derivative. Reject such derivative evaluations under the proximity rule below.

Let `uᵢ=(c−qᵢ)/dᵢ`. The centered Jacobian has rows `Jᵢ=uᵢ−mean(u)` because the fitted radius varies with the center. Set `B=J/√n`, `f=e/√n`, and `g=Bᵀf`. Factor `B` without damping for rank and the undamped correction `δ₀`. For a trial step solve

```text
minimize ‖[ B ; sqrt(λ) I₂ ] δ + [ f ; 0 ]‖₂²
```

Use the same pivoted QR on the augmented rows. Start `λ=10⁻³ σmax(B)²`. An admissible trial has finite center, residuals, and positive mean radius, passes the center-proximity and undamped Jacobian rank checks, and has strictly negative computed `ΔF`. Recompute residuals from the new center after accepting it. Do not accumulate cost differences across iterations. Multiply `λ` by 10 on rejected damped trials. Divide it by 10 on acceptance, with a floor of `ε σmax(B_new)²`.

For the actual represented displacement `h=c_trial−c`, use the difference-of-squares identity below. It avoids subtracting objective values that can round to the same number near a solution. It also applies when selecting a perturbation from a singular seed, since the residual and distances exist without a Jacobian. A zero denominator means both distances vanish and the distance change is zero.

```text
Δdᵢ = ((2(c−qᵢ)+h) · h) / (dᵢ(trial)+dᵢ(current))
Δeᵢ = Δdᵢ − mean(Δd)
ΔF = mean(Δeᵢ · (eᵢ + Δeᵢ/2))
```

After eight accepted updates in a run, try one Newton step `Hδ=−g` before the damped trials if the Hessian passes the positive-curvature check. Use its two-by-two Cholesky factorization and skip a nonfinite step or `‖δ‖∞ > 2(1+‖c‖∞)`. Apply the same acceptance tests. A rejected Newton trial leaves `λ` unchanged and proceeds to damped QR.

If a start is too close to a sample, try the four axes and four diagonals in fixed order, each with offset length `1/1024` in normalized units. Among admissible probes with negative `ΔF`, use the one giving the greatest decrease. If none qualifies, abandon the run. An axial perturbation alone can keep a symmetric cross on a saddle's symmetry axis.

The two additional starts are `−w` and `+w` in centered normalized coordinates. Here `w` is the unit normal of the least-squares line. Derive it from the centered scatter using `θ=atan2(2 Sxy,Sxx−Syy)/2` and `w=(−sin θ,cos θ)`. For exactly isotropic scatter use `(0,1)`. Both runs reuse the normalized samples and line RMS. The three-start policy above governs whether these runs are needed and how their results compare with the algebraic start.

## Tolerances and failure policy

These settings were checked against the numerical fixtures and the bounded reference sweep. They apply in normalized coordinates. `ε` is `std::numeric_limits<double>::epsilon()`. For binary64 with `n≤400`, `64nε≤5.69×10⁻¹²` and the rank factor is `√ε≈1.49×10⁻⁸`. The factor is a conservative resolution policy; it is independent of world-unit scale and pixel hit tolerance.

| Check | Rule and reason |
| --- | --- |
| Numerical rank | For `A/√n` and the **undamped** `B`, require `σmin > max(√ε,64nε)·max(1,σmax)`. The `√ε` term retains a margin above roundoff. The `1` floor also rejects distant-center fits whose change in residual is too small in every direction. This is a policy for resolvable curvature and deliberately excludes some very shallow arcs. |
| Center proximity | Skip derivative evaluation when any `dᵢ ≤ 64ε·max(1,‖c‖₂)`. The threshold protects normalization of the direction near a rounded coincidence. |
| Convergence | With rank established, require both `‖g‖∞ ≤ 10⁻¹⁰·max(1,√(2F))` and `‖δ₀‖∞ ≤ 10⁻⁸·(1+‖c‖∞)`. The undamped step prevents strong damping from masquerading as convergence. A small cost change alone is insufficient. |
| Local minimum | The Hessian is `H=BᵀB+mean(eᵢ uᵢ⊥(uᵢ⊥)ᵀ/dᵢ)`, with `uᵢ⊥=(−uᵢy,uᵢx)`. The perpendicular outer product avoids cancellation in `1−uᵢx²` and `1−uᵢy²`. Check positive Cholesky pivots of `H−ηI₂`, where `η=128ε·max(σmax(B)²,mean(abs(eᵢ)/dᵢ))`. A failed final check rejects the stationary point. |
| Line limit | Require `lineRms−circleRms > max(256ε·max(1,lineRms),10⁻⁴·lineRms)` for **every** candidate. Both RMS values are normalized. Along `c=Lw` with unit `w` and `L→∞`, the shifted distances tend to `−w·qᵢ`. The orthogonal line RMS is the best such limit. A circle must beat this baseline. The extra 0.01% margin is a policy for indistinguishable curvature. |
| Rounded recovery | Recompute the normalized RMS for the output center and radius. Reject if it increases by more than `256ε·max(1,‖c‖₂,ρ)` or crosses the line margin. This compares recovery error to spread and radius, independent of absolute translation. |
| Work cap | Use at most twelve starts (three in the Phase 6C design: algebraic and two line normals; Phase 8C added the centroid and eight ring starts). Each allows eight initial perturbation probes, 64 accepted updates, and per update at most one Newton trial plus 12 damped trials. Check convergence after the final accepted update. |

| Input or failure | Result |
| --- | --- |
| 0, 1, or 2 distinct locations | `InsufficientDistinctPoints`. Three exact noncollinear locations are enough. |
| Duplicates | Keep their sample weights. Require three distinct locations and the same rank checks. |
| Three collinear points or any rank-one distribution | `DegenerateGeometry` at the seed rank check. |
| Nearly collinear data | Apply seed and Jacobian rank checks and the line comparison. Return `DegenerateGeometry` if the rejected primary run fails rank or the line test and no retry succeeds. A shallow arc with resolvable curvature may succeed. |
| Nonfinite input | `NonFiniteInput` before statistics or distinct checks. |
| Unrepresentable normalization or output, nonfinite recovered parameters, or nonpositive radius | `NumericalRange`. Invalid trial steps are rejected before changing the current iterate. |
| No admissible decreasing step, budget exhausted, or stationary point fails the curvature check | `NoConvergence`. Avoid replacing a geometric fit with an unchecked approximation. |

## Implemented interface and integration

The stateless `fitCircle` function is the public interface. `Assignment/Shared/CircleFit.h` declares it and its result types. The implementation helpers are private to `CircleFit.cpp`. The solver uses standard C++ types and has no graphics dependency.

```cpp
enum class FitError {
    InsufficientDistinctPoints, NonFiniteInput, DegenerateGeometry,
    NumericalRange, NoConvergence
};
struct FittingResult {
    Circle circle;
    double radialRms;
};
using CircleFitOutcome = std::variant<FittingResult, FitError>;
CircleFitOutcome fitCircle(const std::vector<Point2D>& samples);
```

Inputs are borrowed for the call. The result owns the recovered `Circle` and its radial RMS in grid units. Recover `C=p₀+s(m+c)` using `std::fma` componentwise and `R=sρ`. Check finiteness and positive radius. Map the rounded parameters back to `c_out=(C−p₀)/s−m` and `ρ_out=R/s`. For each sample evaluate the normalized residual as `tᵢ(c_out)+(‖c_out‖−ρ_out)` using the shifted-distance identity. Check the recovery rule and report `s·sqrt(mean(residual²))` after a final finite check. This reports the error of the parameters returned to the canvas. Use compensated sums for means, dot products, and objective accumulation, and reusable two-column workspaces. The solver costs `O(n(1+k))` time and `O(n)` scratch space with `k≤3·(8+64·13)` trial evaluations. The result itself is constant size. Sample collection scans 400 grid indices.

On `G`/`g`, the canvas collects logical positions from `selectedPoints(selected_)`, calls the solver, and stores the validated circle in `std::optional<Circle> fit_`. On error it clears the overlay, retains selection, logs the reason, and requests redraw. A successful point toggle clears the old overlay. A miss leaves it alone. `C`/`c` clears both mask and overlay. `display` maps the stored circle through the current `GridLayout`, draws it in red beneath the points, and swaps. Resizing reprojects the logical result. The fit application and geometry test targets compile the solver by project-relative path. [Fit interface](Assignment/Shared/CircleFit.h) · [Fit project](Assignment/CircleFit/CircleFit.vcxproj) · [Test project](Assignment/Tests/GeometryTests.vcxproj)

## Implemented pseudocode and verification

```text
refine(start)
    evaluate seed, or select a decreasing admissible offset if near a sample
    evaluate residual, mean radius, and undamped Jacobian
    check rank and solve undamped correction
    if stationary with small correction
        require positive curvature and improvement over the line
        recover and validate the returned circle and RMS
    otherwise, guard the update limit
        try the eligible Newton step, then damped QR steps
        accept only an admissible step with negative computed ΔF
        repeat from the accepted center or return failure on exhausted trials
```

Centering with a common scale gives a similarity transform and multiplies squared errors by a constant. An exact circle with three distinct noncollinear samples yields a mathematically full-rank consistent seed and zero geometric residual. Numerical rank can still reject an exceptionally shallow arc. In exact arithmetic, the change identity gives the true objective decrease. The final rank, stationarity, and curvature checks support a resolved local minimum that improves on the line limit. A finite search can miss a better basin, and radial least squares remains sensitive to outliers. Fit quality depends on angular coverage as well as point count.

### Deterministic fixtures

`RMS` below denotes radial root-mean-square error. For ordinary exact grid fixtures, compare center and radius within `10⁻⁹` grid units and require `RMS ≤ 10⁻⁹`. For approximate reference fits compare parameters within `10⁻⁷` and RMS within `10⁻⁸`.

| Condition | Expected result |
| --- | --- |
| `(0,0),(4,0),(0,3)` | Center `(2,1.5)`, radius `2.5`, RMS `0`. The center is the midpoint of the right triangle's hypotenuse. |
| `(15,10),(14,13),(13,14),(10,15)` | Exact partial arc, center `(10,10)`, radius `5`, RMS `0`. |
| `(6,10),(14,10),(10,5),(10,15)` | Algebraic radius `√20.5 ≈ 4.527692569`; geometric center `(10,10)`, radius `4.5`, RMS `0.5`. Distances `4,4,5,5` explain the difference. |
| `(-3,0),(3,0),(-2,4),(2,4),(0,5)` | Center near `(0,1.4807787294)`, radius `3.3287018330`, RMS `0.1113569025`. The seed has `y≈1.4913793103` and geometric RMS `0.1115622934`. Require objective decrease. |
| `(-1,0),(0,h),(1,0)` for `h=0.01` | Center `(0,−49.995)`, radius `50.005`, RMS near zero. Require center/radius error below `10⁻⁷`. At `h=10⁻¹²`, expect `DegenerateGeometry` from the seed rank check. |
| Empty, singleton, two locations, or repeats of only two locations | `InsufficientDistinctPoints`. |
| `(0,0),(1,1),(2,2)` | `DegenerateGeometry`. Repeat with translated coordinates to test normalization. |
| Right-triangle fixture with a repeated `(0,0)` | Same exact circle. Include a noisy duplicated sample case and compare against the identical explicitly weighted objective. |
| Translate and scale the right-triangle fixture by `p′=(10⁹,−10⁹)+16p` | Center `(1000000032,−999999976)`, radius `40`, RMS near zero. Check within `10⁻⁶` grid units. Reorder points and compare within the same tolerance. |
| Translate `(0,0),(4,0),(0,6)` by `(2⁵³,2⁵³)` | `NumericalRange` on rounded recovery. The represented samples themselves are distinct. |
| NaN or infinity in any component. Opposite-signed extreme finite points whose anchored difference overflows. | `NonFiniteInput` for the first two. `NumericalRange` for overflowing offsets. |
| `(-1,0),(1,0),(0,-1),(0,1),(0,0)` | Singular seed at `(0,0)`, RMS `0.4`. Expect a diagonal solution with `abs(cₓ)≈abs(cᵧ)≈0.19463588`, radius `0.87062621`, and RMS `0.34318545`. Verify both curvature directions. |
| All 400 grid points `(x,y)` for `x,y=0…19` | Center `(9.5,9.5)`, radius `7.6447784657`, RMS `2.8385493144`. By symmetry the center is stationary. Summing distances gives the mean radius, and `mean(d²)=66.5` gives the RMS via `sqrt(66.5−ρ²)`. Hessian diagonal `0.34142244`, off-diagonal zero. |
| Roundoff fixture `[(11,4),(19,4),(3,5),(0,6),(7,6),(8,6),(7,9),(18,13),(4,14),(11,18),(19,18),(18,19)]` | Center near `(11.897787704,11.302555511)`, radius `8.475602549`, RMS `2.167195316`. Require convergence across the late-step region where independent costs can tie. |
| Line-limit fixture `[(16,0),(7,5),(7,9),(12,11),(2,15)]` | Reject the primary basin. An alternate center near `(−99.024747,−91.273578)` yields radius `146.712675`, RMS `2.484018`. Compare parameters within `10⁻⁵` and RMS within `10⁻⁸`. |
| Saddle fixture `[(17,3),(17,5),(18,15),(18,17)]` | The primary center near `(17.5,10)` has a negative Hessian direction. Reject it. The bounded model retries exhausted without an admissible circle. |
| Isolated line-limit rule for `lineRms=0.01`, including a candidate with a strong Jacobian | `RMS=0.0099998` fails the line margin. `RMS=0.0099900` clears this check, subject to the other acceptance conditions. |
| Unequal-column QR fixture from the audit | Pivot the larger second column first and recover `(2,−3)` in original variable order within `10⁻¹¹`. |
| Trial budget exhausted before convergence | `NoConvergence` and no overlay. Exercise the termination branch with a controlled work limit in the solver test. |
| BestFitCircle GUI | `G` shows the fit for the blue points. An invalid fit clears the overlay and preserves marks. A toggle invalidates the overlay, `C` resets both, and completed geometry survives resize. |

### Evidence and acceptance

- **Analytical checks.** Expanding the circle equation and differentiating the intercept and radius confirms both eliminations. `A=2X` gives the stated line RMS via the smallest singular value of the centered locations. The change-of-squares identity gives `Δd` and `ΔF`. The three-point fixture has an independently known circumcircle. The full grid's stationary point and cost follow from symmetry and radial moments. The large-translation case demonstrates the distinction between a numerically solved center and a representable returned center.
- **Executed numerical checks.** A binary64 JavaScript model used pivoted Givens QR as an independent linear solver. It exercised no points, one point, two points, collinearity, the exact triangle and perfect circle, noisy points, near collinearity, a small arc, an asymmetric fit, duplicates, translation and scaling, the singular cross, and all 400 grid points. The `h=0.01` arc had `σmin(B)≈9.43×10⁻⁵` and passed. At `h=10⁻¹²`, `σmin(A/√n)≈4.71×10⁻¹³` and the seed was rejected. The pivot test recovered `(1.99999999999965,−3.000000000000001)`. Centered finite differences agreed with the tested gradient and Hessian diagonal to within `5×10⁻¹²` and `5×10⁻⁷`, respectively. Direct arithmetic checked the rounded output RMS in the `2⁵³` case.
- **Executed stress comparison.** The model tested 1,000 deterministic grid subsets of 4–28 distinct points. It used the 32-bit recurrence `state ← (1664525·state+1013904223) mod 2³²`, starting at `542291033`, with `u=state/2³²`, `n=4+floor(25u)`, and row-major indices `floor(400u)` drawn until there were `n` distinct indices. The Phase 6A model returned 446 circles, stalled during trials on 535 subsets, hit the update cap on 18, and rejected one saddle. The revised refinement and line-normal retries returned 998 admissible model circles, rejected one saddle, and rejected one candidate at the line limit. The first 26-point slow-convergence example was subset 39 in this sequence. These are design-model outcomes and no global oracle was applied to the sweep.
- **Production verification.** The Phase 6E audit reran the numerical fixtures against `CircleFit.cpp` in both Win32 configurations. The production solver returned 998 admissible circles and two explicit errors on the same 1,000-subset sweep. The maximum discrepancy from independently recomputed RMS, normalized by sample span, was `4.76×10⁻¹⁶`. The zero-update limit was exercised in a review-only copy. The maintained suite lacks a controlled budget fixture. [Expected and actual results](PROBLEM2_TEST_REPORT.md)
- **Phase 6C revision.** Both clean Win32 builds passed 2,199/2,199. The production audit matched the reviewed model on all 1,000 subsets and returned RMS `2.66557740` on the 13-point fixture, 12.36% below the prior result. The 17-point limitation remains reproducible at RMS `2.74401787`. Native Release verified a non-exact fit, deselection, refit, and reset. [Production audit log](Assignment/Tests/Debug/Phase6CProduction/reference.log) · [Checkpoint](PROJECT_STATE.md)
