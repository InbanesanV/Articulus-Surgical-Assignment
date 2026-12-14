# Circle rasterization design — verified in Phase 5B

**Status.** The approved closed-cell rule is implemented. This document records the mathematical specification, the implementation details confirmed at finalization, and the original design-level checks. [Production test report](PROBLEM1_TEST_REPORT.md)

## Requirements and interpretation

| Company brief | Design interpretation |
| --- | --- |
| Left-down sets a continuous center, drag updates the radius, and release highlights the points that represent the circumference. | Use the represented logical mouse-down position without snapping. Select points whose closed unit cells intersect the circumference within the finite grid footprint. |
| Erase the circle on release and show the original circle in thick blue with two thin red circles for the selected points. | Remove the preview and render the completed frame. The supplied illustration shows all three outlines together. |
| Draw inner and outer circles for the highlighted set. | The brief gives no radius formula and does not explicitly specify the bounds' center. The illustration shows nested outlines consistent with a common center. Use the user center for both bounds and take the minimum and maximum selected-point distances from it. |

The inner radius is the largest concentric open disk radius with no selected point strictly inside. The outer radius is the smallest concentric closed disk radius containing every selected point. Thus `inner ≤ outer`, while bracketing the input radius depends on where the selected points lie. A singleton has equal bounds. An empty selection has no bounds and still displays the user circle. [Company brief and illustration](_original/Assignment.zip) · [Approved architecture](ARCHITECTURE.md)

## Algorithm comparison

Let `N = 400`, `R` be the radius in grid pitches, and `M` the number of angular samples. Auxiliary space below excludes the output mask. Any method that visits a point more than once can deduplicate with that mask.

| Method | Geometry, coverage, and consistency | Extremes, work, and implementation cost |
| --- | --- | --- |
| Bresenham incremental circle | Integer error updates produce a consistent traced outline on an integer lattice. The common symmetric form needs quantized center and radius. Axis and diagonal emissions can repeat. Its trace can omit cells touched only at edges or corners. | Tiny circles lose subcell detail. Filtering output clips to the finite grid after tracing, so a large mostly off-grid circle still costs `O(R)` steps. `O(1)` workspace. Integer arithmetic avoids roundoff within range and needs overflow checks for large inputs. [Bresenham, 1977](https://public.callutheran.edu/~reinhart/CSC505/Week1/BresenhamCircles.pdf) |
| Midpoint circle | Uses the sign of the implicit circle equation at a candidate midpoint to choose the next lattice step. The classical integer, octant-symmetric form has similar coverage and duplicate cases. A fractional center generally breaks octant symmetry about the lattice. | `O(R)` time and `O(1)` workspace. Rounded input can move the chosen outline for a small drag. A floating, clipped adaptation adds decisions and loses much of the simple integer formulation. [UIC midpoint circle notes](https://www.cs.uic.edu/~jbell/CourseNotes/ComputerGraphics/Circles.html) |
| Radial-distance band | Scan `abs(hypot(p − c) − r) ≤ t`. It supports continuous centers, is deterministic, and visits each point once. A narrow band can miss touched cells. A wide band can mark untouched cells. For `c = (0,0)` and `r = 1.4`, a half-diagonal band marks `(2,0)` even though its cell starts at distance `1.5`. | `O(N)` time and `O(1)` workspace. Finite clipping is simple and work stays bounded for large radii. With small radii, selection depends heavily on the band width. Use an overflow-safe norm and a boundary tolerance. |
| Angular nearest-neighbor | Sample points on the continuous circumference, then map samples to nearest grid centers. The center stays continuous, but the sample count and starting angle can affect selection. Small circles often repeat centers. A finite sample set can miss arbitrarily short cell crossings and tangencies. | `O(M)` with direct lattice lookup or `O(MN)` with the existing scan, plus the mask and `O(1)` workspace when streamed. Large radii need more samples for comparable spacing. Reject samples outside the footprint to avoid projecting distant arcs onto edge points. |
| **Closed-cell intersection** | Scan all cells and mark exactly those touched by the continuous circumference in exact arithmetic. Includes tangencies and preserves off-grid centers. Each index can be set once. The trace can be wider than a single lattice step at corners. | `O(N)` time and `O(1)` workspace. Small circles can select one or several cells according to their position. Large or clipped circles still require only 400 tests. Uses exact distance comparisons for cell boundaries. |
| Grid-line event traversal | Intersect the analytic circle with the finite grid's horizontal and vertical cell edges, sort by angle, and classify the arcs between events. Can produce the same exact coverage when tangencies and simultaneous events are handled. | For `m` grid lines and `e` events, `O(m + e log e)` time and `O(e)` workspace before the mask. Handles clipping before traversal, but root stability, coincident events, a whole circle inside one cell, and angular wrap complicate the code and tests. |

**Recommendation.** Use closed-cell intersection. It gives a geometric meaning to “nearest” for every point of the visible circumference and bounds the work by 400 cell tests regardless of radius. The implementation derives the predicate below from distances to a square.

## Selection rule and proof

In logical grid coordinates, a center `p = (i,j)` owns the closed cell

```text
Qp = [i − 1/2, i + 1/2] × [j − 1/2, j + 1/2],  0 ≤ i,j ≤ 19
```

These cells cover `F = [−1/2,19.5]²`. Squared distance to a lattice point is the sum of the two axis distances squared. Minimizing on each axis independently gives the half-pitch boundaries and makes each square the point's nearest-neighbor region inside `F`. Outer rows and columns retain their half-cell extent. The circumference is clipped by this footprint independently of the window and its grid margins.

For circle center `c = (cx,cy)`, set `a = abs(cx − i)` and `b = abs(cy − j)`.

```text
near = hypot(max(a − 1/2, 0), max(b − 1/2, 0))
far  = hypot(a + 1/2, b + 1/2)
select p if near ≤ r ≤ far
```

The closest location clamps each center coordinate to the corresponding cell interval. The farthest corner maximizes both absolute coordinate differences. The distance to `c` is continuous on the line segment connecting these two locations, which lies in the square. It takes every value from `near` to `far` there. This proves both directions of the predicate, including tangency.

In exact arithmetic, every selected point has a witness on the in-footprint circumference within half a cell diagonal (`√2/2` grid units), and every in-footprint circumference point lies within that distance of a selected point. Shared edges and corners select every touching cell. A circle wholly enclosing the footprint selects nothing when its circumference misses the footprint.

## Independent review findings

No Critical issue was identified. The real-arithmetic interval proof is valid for the approved uniform grid. The earlier floating-point policy failed to preserve that rule.

| Severity | Mathematical evidence and counterexample | Impact | Correction |
| --- | --- | --- | --- |
| **High** | For `c = (10.5 − 2⁻⁴⁹, 10)` and `r = 2⁻⁵²`, the adjacent cell at `(11,10)` begins `2⁻⁴⁹` from `c`. Its gap to the circle is `7 × 2⁻⁵²`, below the old `16 × epsilon` allowance. The exact circle lies inside one cell. | The old policy marks `210,211` instead of `210` and changes the outer bound. Its claimed exact coverage admits an untouched cell. | Use exact signs for the closed-cell predicate on represented logical inputs. A tie requires equality. |
| **Medium** | For `c = (−2⁴⁰,10)` and `r = 2⁴⁰ − 1/2`, the left footprint edge is exactly tangent. Both values are representable, but the old allowance is about `0.00390625`, above its `1/1024` cap. | The old policy rejects the entire circle even though the answer is the singleton `200`. A similar cutoff rejects the valid column-0 mask for `c = (−10¹⁶,10)` and `r = 10¹⁶`. | Remove the magnitude cutoff. Compare exact squared distances without representing their squares as doubles. |
| **Medium** | With `c = (DBL_MAX,DBL_MAX)` and `r = DBL_MAX`, even the closest cell distance exceeds `DBL_MAX`. Distance overflow proves nothing about the validity of the input circle. | The old policy reports failure where the circumference has a valid empty intersection with the grid. | Classify cells using the exact sign tests. Compute display radii only after the mask is nonempty. |
| **Low** | The exact real radius `√(1/2)` at `(10,10)` touches nine cells. The binary64 value `0x1.6a09e667f3bcdp-1` lies above that radius. Its predecessor lies below. | A unit test that expects nine cells from a rounded radical can reject a correct implementation. | Separate the real-number example from the binary64 fixtures. Use dyadic inputs for exact tangencies and test both sides of the irrational boundary. |

The finite footprint is a clipping choice. If edge Voronoi regions extended indefinitely, a circle entirely outside the grid could select a border point. The brief supplies a finite grid and gives no rule for such outward extension. The chosen footprint avoids that behavior. The company also gives no bound formula or bracketing guarantee. The extrema remain concentric about the supplied center, as justified above.

## Final numerical specification

The exact predicate takes the finite binary64 values supplied by the app as dyadic numbers. Continuous mouse coordinates still pass through the double-precision mapper without snapping. Mapping can round a conceptual real tangency onto either side. The core classifies the values it receives consistently. This exact-sign decision supersedes the tolerance in the approved architecture's rasterization paragraph.

For each cell, find the nearest witness `qNear` by clamping each coordinate of `c` to the closed interval. For the farthest witness `qFar`, choose the lower endpoint on an axis when the corresponding center coordinate is at or above the cell center. Choose the upper endpoint otherwise. At equality either endpoint yields the same distance. For each witness `q` compare the sign of

```text
F(q) = (cx − qx)² + (cy − qy)² − r²
```

Include the cell exactly when `F(qNear) ≤ 0` and `F(qFar) ≥ 0`. The predicate has zero classification tolerance. At `r = 0`, use direct comparisons against the exactly representable half-integer cell edges. This includes every closed cell containing the center, with no special rounding at shared edges.

### Bounded exact comparison

Decode each finite binary64 operand into sign, integer significand (`≤ 53` bits), and a power-of-two exponent. The smallest possible exponent is `−1074`. Confirm binary64 and the target layout before using C++17 `memcpy` to inspect the representation. All selection arithmetic after decoding is integer. [MSVC floating-point behavior](https://learn.microsoft.com/en-us/cpp/build/reference/fp-specify-floating-point-behavior)

Expand `F` into at most seven signed dyadic terms. For a cell-edge witness `w = k/2`, an axis contributes `u² − k·u + k²/4` with `abs(k) ≤ 39`. An axis where the clamp returns `u` contributes zero. Subtract `r²` once. Precompute the three input square terms. A significand times a cell-edge coefficient fits in 64 bits. Build each 53-bit significand square from 32-bit parts with portable 64-bit intermediates.

Use `2⁻²¹⁵⁰` as the common unit. Input products require only `2⁻²¹⁴⁸`, and the two additional bits allow squared midpoints for output rounding. Add shifted magnitudes into separate positive and negative accumulators and compare them. Each magnitude is below `2²⁰⁴⁹` before scaling, and the sum of at most seven is below `2²⁰⁵²`. Each accumulator therefore needs at most 4,202 bits. Two fixed arrays of 132 unsigned 32-bit limbs suffice with room for carries. For 400 cells evaluated on release, the specification uses one predicate without a floating filter or a third-party arithmetic dependency.

### Bounds and result contract

For nonempty masks, find the selected centers with the minimum and maximum squared distances to `c`. The implementation evaluates each selected center's squared distance once using the same dyadic sums as the cell predicate. It subtracts the negative magnitude from the positive magnitude and compares the exact unsigned result with the running extrema. This gives the same ordering as the original pairwise distance-difference formula and lets display conversion reuse the retained squared magnitudes. Reject nonfinite input and negative radius. Return a valid empty mask when no cell qualifies, including when every cell lies beyond the largest representable distance.

Round each exact extremum to binary64 only for display. For an exact squared distance `D²` below `DBL_MAX²`, binary-search the ordered nonnegative finite binary64 encodings for adjacent radii `lo` and `hi` satisfying `lo² ≤ D² < hi²`. Compare `D²` with the exact square of their midpoint, using ties to even. An exact match is retained as `lo` and rounds to itself. A midpoint can have a 54-bit significand and exponent `−1075`. If `D² ≥ DBL_MAX²`, return `DBL_MAX`. The cell witness gives `D ≤ r + √2/2 ≤ DBL_MAX + √2/2`, well below the overflow rounding threshold. This conversion is monotone, so rounded radii may coincide but cannot reverse order.

```text
Rasterize(circle)
    if either center coordinate or radius is nonfinite, or radius < 0: return invalid
    start an empty mask and no extrema
    for each row-major point:
        if radius == 0:
            include only when its closed cell contains the center
        else:
            include only when exact F(nearest witness) <= 0
                             and exact F(farthest witness) >= 0
        for each included point:
            set its bit and update the exact min/max squared distances
    if the mask is empty: return mask and absent bounds
    round the two exact extremum distances to binary64 for display
    return mask and bounds
```

**Invariants.** The completed application state retains the supplied center and radius. Each selected index has an intersection witness and is written once. Every circumference point in the footprint has a selected center within `√2/2` grid units. Bounds exist exactly when the mask is nonempty. The geometric extrema are attained by selected centers and stay ordered in the display result.

**Complexity.** Exactly 400 visits on a fully evaluated input. At most two predicate comparisons per cell and two extremum comparisons per selected point. Each of the two display conversions uses a binary search with at most 63 iterations. With fixed binary64 precision this is `O(N)` time, `O(1)` auxiliary space, and `N` bits for the mask. Integer width and visit count are independent of the radius. Rendering tessellation has its own cost.

## Verified cases and implementation tests

Coordinates are `(column,row)` and indices are row-major. Bounds in the table are geometric expectations before display rounding.

| Center and radius | Expected selection and bounds |
| --- | --- |
| `(10,10)`, `r = 1/4` | Center on a grid point, sub-pitch radius, and inside-only selection. Index `210`. Bounds `(0,0)`. |
| `(10.5,10.5)`, `r = 1/4` | Center between four points and outside-only selection. `210,211,230,231`. Both bounds are `√(1/2)`. |
| `(10.25,10.125)`, `r = 1/4` | Arbitrary off-grid center with an exact side tangent. `210,211` with squared bounds `5/64` and `37/64`. |
| `(10.5,10.5)`, `(10,10)`, or `(−0.75,10)`, `r = 0` | Respectively four corner-tied cells, only `210`, or an empty mask. The first two have equal bounds and the empty case has absent bounds. |
| `(10,10)`, `r = 1` or `5/4` | The eight neighbors `189,190,191,209,211,229,230,231`. Bounds `1` and `√2`. With `r = 5/4`, four centers are inside and four outside. |
| `(10,10)`, `r = √(1/2)` in real arithmetic | The eight neighbors plus `210`. At the upper binary64 neighbor, expect only the eight. At the lower binary64 neighbor, expect `190,209,210,211,230`. |
| `(−1,10)`, `r = 1` | Partial clipping. `180,200,220` with bounds `1` and `√2`. |
| `(−2,10)`, `r = 1` | Entire circle lies outside the footprint. Empty mask and absent bounds. |
| `(−1.5,10)`, `r = 1` | Exact footprint tangency selects only `200`. Both bounds are `1.5`. Reducing `r` by `10⁻⁶` produces an empty mask. |
| `(9.5,9.5)`, `r = 50` | The circle encloses the grid and its circumference misses the footprint. Empty mask and absent bounds. |
| `(−10⁶,10)`, `r = 10⁶` | All 20 points of column 0. Bounds `10⁶` and `√(10¹² + 100)`. |
| `(−2⁴⁰,10)`, `r = 2⁴⁰ − 1/2` | One exact tangent at `200`. Both bounds are `2⁴⁰`. |
| `(−10¹⁶,10)`, `r = 10¹⁶` | All 20 points of column 0. The geometric bounds are `10¹⁶` and `√(10³² + 100)`, which round to the same binary64 value. |
| `c = (10.5 − 2⁻⁴⁹,10)`, `r = 2⁻⁵²` | Only `210`. The adjacent cell is disjoint. |
| `(10,10)`, smallest positive binary64 radius | Only `210` with both bounds zero. An underflowed square must not turn this radius into a zero-radius input. |
| `(DBL_MAX,DBL_MAX)`, `r = DBL_MAX` | Valid empty mask. The nearest cell lies beyond `r`. |
| NaN, infinity, or negative radius | Invalid input. Verify rejection in the production tests. |

**Analytical verification.** The distance interval and coverage proof apply to every square cell and all nonnegative real radii. Uniform pitch and unit logical cells follow from the grid mapper. The test cases above expose the effects of clipping, tangencies, and rounding without using input-radius bracketing as a correctness condition.

**Phase 5B software verification.** A scratch JavaScript calculation compared exact binary64 witness signs against an independent circle-edge intersection oracle, including a witness for a circle wholly inside a cell. It agreed on all **34,000 cell classifications** across **21 named finite fixtures and 64 deterministic generated circles**. The old policy was separately reproduced for the false-positive and large-tangent counterexamples. A separate scratch check passed **24 display rounding cases**, including halfway ties, subnormals, and large distances. These calculations used JavaScript BigInt and predated the C++ implementation. [Implemented C++ and Windows verification](PROBLEM1_TEST_REPORT.md)

## Implementation interface and event plan

| Component | Planned contract |
| --- | --- |
| `Geometry.h` | `Circle` with `Point2D center` and `double radius` in logical units. |
| `CircleRasterizer.h/.cpp` | Pure `rasterizeCircle(const Circle&) → std::optional<RasterizationResult>`. The result owns `GridMask highlighted` and optional `RadialBounds{inner, outer}`. Use `gridPoint(index)` for existing lattice positions. |
| `RasterCanvas` | Own one state of `Idle`, `Draft`, or `CompletedRaster`. A draft holds the current circle and starting viewport dimensions. A completed state holds the input circle and its one raster result. |
| `Canvas` | Add a protected fractional `drawCirclePx` taking scalar center, radius, width, and RGB. The current `onMouseButton`, `onMouseMotion`, and `onResize` hooks already forward the required events. Implement overrides in `RasterCanvas`. |
| Projects and tests | Register the rasterizer in the raster and core test projects. Add the deterministic cases to the headless suite. Verify the raster UI with the supplied GLUT DLL. |

1. A valid left-down clears the previous result and starts a radius-zero preview. Construct `GridLayout` from the current viewport and use `toGrid` directly for the center. Problem 2 uses `hitTest` to obtain a grid index for selection.
2. During a draft, map motion through the same layout and update the radius with the Euclidean distance from the saved logical center. Redraw the preview. When GLUT delivers a captured position outside the window, use that position without clamping.
3. On left-up, recompute the radius from the release coordinates and rasterize once. Store the completed result and request redraw. Invalid input cancels the draft. A release without a draft leaves the displayed state alone.
4. An actual viewport size change cancels a draft. A duplicate same-size notification preserves it. A completed result stays in logical units and is reprojected on resize. Verify outside-window release delivery on the bundled runtime and recovery on the next press.
5. Clear, paint through `drawGrid`, draw the overlay for the current state, and swap. The preview uses a gray grid and blue circle. The completed frame paints the mask, then the thick blue user outline, then the thin red bounds when present. Repeated red radii may be drawn once. A zero-radius outline is a marker.

The implementation uses `GridLayout::toPixel` and `lengthToPixel` for overlays and the same pixel-center conversion as `drawPointPx`. It guards nonfinite projected geometry before issuing GL commands. The blue outline uses a screen-space triangle strip with nominal three-pixel width. The red outlines use one-pixel lines. The renderer splits the angular range at the sides of an expanded viewport before tessellation and uses `2R sin²(Δ/4)` to target a sagitta of 0.25 pixels. This is a rendering target independent of cell classification. The renderer restores changed GL attributes. The legacy integer circle helper remains the demo's path. [Renderer precision finding](PROBLEM1_VERIFICATION.md)

**Implementation gates.** Pass the mask and bounds fixtures in Win32 Debug and Release. Verify unsnapped mouse-down, final radius from release, second-drag reset, resize during and after drag, clipping, and visible stroke widths.
