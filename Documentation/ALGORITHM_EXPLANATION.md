# Algorithm Explanation

All distances are in **grid units** (neighbouring points are 1 apart, points are at integer positions `(column, row)` from `(0,0)` to `(19,19)`). The code is in `Assignment/Shared/`: `CircleRasterizer.cpp` and `CircleFit.cpp`. Numbers quoted as measured come from `FINAL_TEST_REPORT.md`.

## 1. Circle rasterization (Problem 1)

**Input.** A circle with a continuous center `c` (not snapped) and radius `r ≥ 0`. **Output.** A 400-bit mask of highlighted points and, if any point is highlighted, the inner and outer radii.

### 1.1 Point selection criterion

Each grid point `p = (i, j)` owns the closed unit cell `Q = [i−½, i+½] × [j−½, j+½]`. The point is highlighted when the circle **crosses or touches** its cell:

```
near(Q) ≤ r ≤ far(Q)
```

`near` and `far` are the smallest and largest distance from `c` to any point of `Q`.

- Per axis, the nearest coordinate is `c` itself when it lies inside the cell's range, otherwise the closer edge. `near` combines the two axes by Pythagoras. `far` uses the farther edge on each axis.
- **Why this is correct.** `Q` is connected, and distance from `c` is continuous, so the distances to points of `Q` fill the whole interval `[near, far]`. Some point of `Q` lies exactly on the circle if and only if `r` is in that interval.
- **Ties.** The cell is closed, so a circle that is tangent to a cell edge or passes through a cell corner counts. A circle through a corner shared by four cells highlights all four. Radius 0 highlights the cell(s) containing `c`.

### 1.2 Why this rule

The brief asks the candidate to decide what "nearest" means. Alternatives considered (recorded in `RASTERIZATION_DESIGN.md`):

| Option | Problem |
| --- | --- |
| Bresenham or midpoint circle | Needs an integer center and radius, so it cannot honour an unsnapped center |
| Distance band `\|dist − r\| ≤ t` | Needs a tuning value `t`. A narrow band misses touched cells, a wide one marks untouched cells |
| Sample points on the circle, round each to a grid point | Result depends on the sample count and start angle |
| **Closed-cell intersection** (chosen) | No parameters, deterministic, includes every cell the circle touches, uses the continuous center |

**Consequence.** Cells are finite. A circle that lies entirely outside the grid, or encloses all of it, highlights nothing, although some border point would be "closest" in a Voronoi sense. This is a deliberate, documented choice.

### 1.3 Exact evaluation

A double-precision test of `near² ≤ r² ≤ far²` can misjudge exact ties. The program therefore compares exactly:

1. Each double input is decoded into `significand × 2^exponent` (no rounding).
2. Squared distances are sums of such products, accumulated in a fixed 132 × 32-bit unsigned integer (4,224 bits, unit `2⁻²¹⁵⁰`). A `static_assert` shows that this is large enough for the largest finite double.
3. The two sides are compared as integers. There is no tolerance.

Result: for every finite input the mask is the exact answer for the doubles given. The loop visits all 400 cells; there is no early exit.

### 1.4 Inner and outer circles

Let `H` be the highlighted points. Then

```
inner = min over p in H of ‖p − c‖        outer = max over p in H of ‖p − c‖
```

- The distances are computed exactly as integer squares and compared in that form. Only the final minimum and maximum are converted to a double: a binary search over double encodings finds the nearest double to the square root, with ties to even (one rounding per value).
- If `H` is empty there are no bounds and no red circles. If `inner == outer` one red circle is drawn.
- The red circles are defined by the **points**, not by the blue radius. They need not enclose the blue circle: because every highlighted cell touches the circle, each highlighted point is within `√2/2` (the cell half-diagonal) of a point on the circle, so `|dist − r| ≤ √2/2` for every highlighted point and `outer − √2/2 ≤ r ≤ inner + √2/2`. A tiny circle with its center inside one cell gives `inner == outer ≠ r`.

### 1.5 Complexity

| | Cost |
| --- | --- |
| Time | `O(N)` cell tests with `N = 400` (constant), each a bounded number of fixed-width integer additions and compares. About 63 binary-search steps for each of the two final roots |
| Space | `O(1)` working storage (a few 528-byte accumulators) plus the 400-bit mask |

Measured on one machine (Release x86, `/O2`): about 129 µs per call.

## 2. Best-fit circle (Problem 2)

**Input.** `n` selected grid points `pᵢ` (`3 ≤` distinct, `n ≤ 400`). **Output.** Center `c`, radius `R` and the radial RMS, or an error.

### 2.1 Objective

Geometric least squares: minimise the squared difference between each point's distance to the center and the radius,

```
F(c, R) = Σ ( dᵢ − R )²      dᵢ = ‖c − pᵢ‖
```

### 2.2 Eliminating the radius

For a fixed center the best radius follows from `∂F/∂R = 0`:

```
R(c) = mean(dᵢ)        eᵢ = dᵢ − mean(d)        F(c) = Σ eᵢ²
```

So only the two center coordinates remain. With unit vectors `uᵢ = (c − pᵢ)/dᵢ` and `ū = mean(uᵢ)`:

```
∂eᵢ/∂c = uᵢ − ū            ∇F(c) = 2 Σ eᵢ (uᵢ − ū)
```

### 2.3 Seed: algebraic (Kåsa) fit

Shift the points to have zero mean. Then `‖p − c‖² = R²` becomes `‖p‖² − 2 p·c = R² − ‖c‖²`, a constant. Subtracting the mean of `‖p‖²` leaves one linear equation per point:

```
2 pᵢ · c = ‖pᵢ‖² − mean(‖p‖²)
```

This `n × 2` linear least-squares problem is solved by Householder QR. It is exact for three non-collinear points and a good starting point otherwise. Its smallest singular value also gives the RMS of the best **straight line** through the points, used below to decide whether a circle is meaningfully better than a line.

### 2.4 Refinement: damped Gauss–Newton

Starting from the seed, repeat: build the Jacobian rows `uᵢ − ū` and the residuals `eᵢ`; solve the damped least-squares system for a step `δ` (the damping adds `√λ·I` rows, Levenberg style); accept the step only if the objective decreases; shrink `λ` on success and grow it on failure. After 8 accepted updates, a Newton step from the exact Hessian (Cholesky) is tried first when the Hessian is positive definite. At most 64 updates per start and 12 damping attempts per update.

**Convergence** requires a small gradient (relative to the RMS), a small undamped Gauss–Newton step (relative to the center's size), a positive-definite Hessian, and a circle that beats the line (next section).

### 2.5 Lines and degenerate input

| Condition | Result |
| --- | --- |
| Fewer than 3 distinct points | `InsufficientDistinctPoints` |
| NaN or infinite coordinate | `NonFiniteInput` |
| Rank-deficient seed (collinear points) | `DegenerateGeometry` |
| The best finite circle is not better than the line RMS by `1e-4` relative (optimum runs to infinity) | `BestFitIsLine` |
| Iteration budget exhausted while a circle does beat the line | `NoConvergence` |
| Coordinates cannot be represented to the needed accuracy | `NumericalRange` |

### 2.6 Multiple starts

Gauss–Newton finds a local minimum, and the objective can have more than one. The fit therefore runs from twelve starts: the algebraic seed, the two normals of the best line, the centroid, and eight points on a ring of radius 0.5 (normalized units) around the centroid. A challenger replaces the current best only if its RMS is lower by more than `256ε`. If the first fit is already exact to that level the other starts are skipped. This is a bounded search, not a proof of a global optimum.

### 2.7 Algorithm selection

| Method | Reason not used alone |
| --- | --- |
| Circumcircle of three points | Ignores all other points. Sensitive for thin triangles. Kept as a test oracle |
| Kåsa, Taubin, Pratt (algebraic) | Closed form, but they minimise algebraic quantities, not distance. At the same center they give different radii (for distances 4, 4, 5, 5: 4.5 geometric, 4.528 Kåsa-type, 4.581 Pratt-type) and a higher geometric RMS |
| **Geometric least squares, Kåsa seed** (chosen) | Minimises the quantity the assignment's "best fit" most naturally means. The algebraic fit supplies a start inside the right basin |
| Plain Gauss–Newton | Can overshoot. Damping with a decrease test fixes that |

### 2.8 Numerical stability techniques

| Technique | Where | Purpose |
| --- | --- | --- |
| Translate to the first point, scale by the largest extent, subtract the mean | `fitCircle` | Removes dependence on position and unit. Results are identical under scaling by powers of two |
| Neumaier compensated sums | `Sum` | Accurate means and moments even when a term exceeds the running sum |
| Householder QR with a column swap | `solveLeastSquares` | Stable solve. Rejects non-finite rows. Rank test on the singular values |
| `d − ‖c‖` computed as `(‖p‖² − 2c·p)/(d + ‖c‖)` | `shiftedDistance` | Avoids cancellation for shallow arcs and far centers |
| Objective change computed from differences, not by subtracting two sums | `objectiveChange` | The step test stays correct near the minimum |
| Skip singular trial points (center on a sample) | `refine` | Unit vector undefined there. Probes eight nearby offsets |
| Rebuild the circle in the original coordinates and recompute its RMS | `recover` | Rejects a result the output coordinates cannot represent. Allows for rounding of `ε·|coordinate|/scale` |
| Named tolerances next to their reason | top of `CircleFit.cpp` | One place to audit them |

### 2.9 Complexity

With `n ≤ 400` points and at most 12 starts:

| | Cost |
| --- | --- |
| Time | `O(n)` per objective evaluation. Per start at most 8 probes + 64 updates × (1 Newton + 12 damped trials). Total `O(12 · 64 · 13 · n)` worst case, in practice a few dozen evaluations |
| Space | `O(n)` for samples, residuals and Jacobian rows |

Measured on one machine (Release x86, `/O2`): about 73 ms for all 400 points, about 0.01 ms for four points. The fit runs once per `G` press.

## 3. Best-fit ellipse (extra credit): not implemented

There is no ellipse code, executable or test in this project, and the program has no ellipse control. `ELLIPSE_FITTING_DESIGN.md` records a candidate approach (a constrained algebraic conic fit with normalization, then recovery of center, axes and rotation) only as a design note. It was not built, run or verified, so no derivation is claimed here. See `ENGINEERING_SIGNOFF.md`, section 6.
