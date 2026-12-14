# Phase 9A · Independent Code Review

Scope: the production sources (`Assignment/Shared/*`, `Assignment/Assignment/{Canvas,RasterCanvas,RasterMain}.*`, `Assignment/CircleFit/*`), the original brief (`_original/Assignment.zip`, `Assignment.docx`), and the claims in the design and status documents. **No production code was modified.** Every statement below was checked against source or against a program I ran. Statements from earlier phases were treated as unverified unless re-run here.

## Verdict

No Critical or High defect was found. The mandatory behaviour is implemented and, where I could test it independently, correct. The confirmed defects are one Medium (misleading failure for a class of valid selections) and four Low (repository hygiene, stale documents, duplication, an untested drawing routine). The largest risk to a hiring review is not correctness but **size and readability**: roughly 800 lines of numerically hardened code for two problems whose brief asks for "clear and easy to understand code".

| ID | Severity | Type | One line |
| --- | --- | --- | --- |
| C-1 | Medium | Confirmed defect | `G` on some valid selections prints "did not converge" and draws nothing; the best fit is a line, not a failure |
| C-2 | Low | Confirmed defect | Template `Dockerfile`/`compose*.yaml` cannot build this project; starter files and legacy draw helpers are dead |
| C-3 | Low | Confirmed defect | Documents contradict the code (three starts vs twelve); all work is uncommitted |
| C-4 | Low | Confirmed defect | Duplicated grid-drawing lambda, unnamed color and tuning constants, duplicated π |
| C-5 | Low | Confirmed gap | `Canvas::drawCirclePx` has no automated test |
| D-1 | Medium (for a hiring review) | Judgment | Exact big-integer rasterizer and a 523-line fitter exceed what the inputs need |
| D-2 | Info | Judgment | Highlight rule uses finite closed unit cells, not unbounded Voronoi regions |
| T-1…T-6 | Low | Theoretical risk | See the last section |

## What was verified independently

| Claim | Method | Result |
| --- | --- | --- |
| Rasterization membership follows `near ≤ r ≤ far` over closed unit cells | New double-precision oracle (MSVC `long double` is 64-bit, the same as `double`; the exact-integer oracle in Phase 9B supersedes it), 300,000 circles (centers in [-3,23]², radii in [0,30], one third snapped to half-integers to force ties), all 400 cells each | **120,000,000 cell decisions, 0 mismatches**, 0 ambiguous cases. Source: `audit-logs/9A-probes/rprobe.cpp` |
| Inner and outer circle are the min and max center-to-point distance over highlighted points | Same oracle | Max deviation from production `7.1e-15`; no case where the bounds were present with an empty mask or absent with a non-empty one |
| Fit is exact on three non-collinear points | `tprobe.cpp`: circumcircle in double precision over 225,362 triples, including 90,182 with `|cross| ≤ 2` (nearly collinear) | **0 failures**, worst relative error `1.5e-13` on center and radius |
| Collinear triples are rejected | Same run | 39,009 collinear triples, **all rejected**, none accepted |
| Fit reaches the global least-squares circle | `fprobe.cpp`: independent reference (141² coarse grid over [-60,80]², best 12 local minima refined by pattern search, double precision). Random subsets, ring subsets, shallow-arc subsets | 613 sets in two seeds (777 and 4242): **0 cases where production was worse than the reference** (tolerance 1e-6 relative). The reference is box-limited and is not a proof of global optimality |
| Windows build and suites | Clean rebuild, both configurations | 0 warnings, 0 errors. `GeometryTests` 2,201/2,201, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED (ellipse). Logs: `audit-logs/8D-*` |

## Requirement compliance

| Brief requirement | Status | Evidence |
| --- | --- | --- |
| P1: 20×20 gray grid, single window | Met | `Grid.cpp:57-66`, `RasterCanvas.cpp:14-20` |
| P1: left-down sets center, drag updates radius | Met | `RasterCanvas.cpp:50-55, 73-80` |
| P1: on release highlight nearest points in blue | Met, with rule D-2 | `RasterCanvas.cpp:56-70`, `CircleRasterizer.cpp:217-243` |
| P1: blue thick original, two red thin circles | Met | `RasterCanvas.cpp:35-39` (3 px blue, 1 px red) |
| P1: no center snapping, canvas and grid spaces separate | Met | `RasterCanvas.cpp:51` stores `toGrid(pixel)` unsnapped; `Canvas` includes no grid header |
| P1: new drag resets grid | Met | `RasterCanvas.cpp:53` replaces the state at button-down |
| P2: click toggles blue and gray; `G`; `C` | Met | `CircleFitCanvas.cpp:46-89` |
| Extra credit: ellipse | **Not attempted** (decision A-01) | No source exists |
| "Develop all original code", no third-party libraries | Met by inspection (GLUT is the supplied skeleton) | No other includes |
| "Minimize global variables, hard-coded constants, code duplication" | Partly met | See C-4. The only global state is the `Canvas::_instance` singleton from the skeleton |
| "Explain your algorithms" | Met, but over-documented | 12 top-level `.md` files plus `Documentation/` |

Brief ambiguity: P1 says to "erase the circle" on release and also to draw the original circle. The implementation erases the preview and draws the final circle. That reconciles both sentences.

---

## Confirmed defects

### C-1 · Medium · A valid selection can end in "did not converge" · FIXED in Phase 9B

> **Fixed.** `FitError::BestFitIsLine` is returned when the update budget, the damping search or a non-positive curvature stalls and no circle beats the line by the existing `beatsLine` margin (`CircleFit.cpp`, `stalled` in `refine`). The canvas prints "The best fit is a straight line, not a finite circle." Instrumenting the failing cases showed the budget-exhausted site (`:390`) fires for them, because the center drifts toward infinity. A genuine budget failure where a circle does beat the line still returns `NoConvergence`. Regression fixtures: zigzag, scattered 4-point set and two full rows in `GeometryTests.cpp`. Verified after rebuild: `GeometryTests` 2,204/2,204, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, in Debug and Release. The text below is the original finding.

- **Where.** `Assignment/Shared/CircleFit.cpp:354, 382, 390, 412` (all `FitError::NoConvergence`), message at `Assignment/CircleFit/CircleFitCanvas.cpp:21-22`, printed at `:78`.
- **Evidence.** `zprobe.cpp` and `qprobe.cpp` call the production `fitCircle`:

  | Selection | Production | Independent reference |
  | --- | --- | --- |
  | Zigzag `(0,0)(1,1)(2,0)(3,1)(4,0)(5,1)` | `NoConvergence` | Line RMS `0.476198436`. Circles approach that value only as `R → ∞` (center `y ≈ 6.7e5` gives `0.476198436`) |
  | Two full rows `(0..19,0)` and `(0..19,1)`, 40 points | `NoConvergence` | Line RMS `0.5`. Same behavior, `R → ∞` |
  | Random 4-point set `(18,10)(16,13)(13,11)(4,15)`, found by the fit probe (1 of 409 random sets) | `NoConvergence` | Line RMS `1.05182668`. Best finite circle has center `y ≈ -1413`, RMS `1.0518072`, an improvement of 1.9e-5 relative |
- **Impact.** The user selects valid, non-collinear points, presses `G`, nothing is drawn, and the console says the fit "did not converge". For the first two cases there is no finite minimizer, so "did not converge" is the wrong diagnosis. The `1e-4` relative margin in `beatsLine` (`CircleFit.cpp:288-289`) is the documented cause of the third case, but the error code differs from the `DegenerateGeometry` code used for exact collinearity. The enum conflates "iteration budget exhausted" and "the data prefer a line". I did not isolate which of the four return sites fires in each case.
- **Recommendation.** Add a distinct `FitError` (for example `BestFitIsLine`) and a message such as "The best fit is a straight line." Decide whether that case should draw a very large circle or nothing, and test both zigzag and two-row fixtures.
- **Why not higher.** Both outcomes are defensible mathematically and the README already states the near-collinear limit. It is a message and classification defect, not a wrong circle.

### C-2 · Low · Template container files and dead starter code

- **Evidence.** `Dockerfile:14` runs `g++ -o myapp main.cpp`. There is no `main.cpp` at the repository root (`ls main.cpp` fails), and the project needs MSVC, Win32 and `glut32.lib`. `compose.yaml` and `compose.debug.yaml` depend on that file. The starter `Assignment/Assignment/main.cpp`, `MyCanvas.cpp` and `MyCanvas.h` are in no project: the project lists `RasterMain.cpp` only (`Assignment.vcxproj:95-99`). `Canvas::drawPoint` and `Canvas::drawCircle` (`Canvas.cpp:32-39, 52-64`) are called only from the orphan `MyCanvas.cpp:19, 21`.
- **Impact.** A reviewer who runs `docker build .` gets an error. Dead code suggests an unfinished cleanup.
- **Recommendation.** Delete the three container files (or replace them with a working note that Linux is unsupported because GLUT is Win32-only). Delete or exclude the orphan starter files and the two legacy draw helpers.

### C-3 · Low · Stale documents; nothing committed

- **Evidence.** `CIRCLE_FITTING_DESIGN.md:1, 5, 171` still say "three-start policy" and "at most three starts". The code runs twelve: the algebraic start, two line normals, the centroid and eight ring starts (`CircleFit.cpp:491, 504-518`). `ARCHITECTURE.md:3` says the document describes "planned work". `BUILD_REPORT.md` quotes 2,199 checks where the suite now has 2,201. `git status` shows one baseline commit (`cc5bdb4`) and every deliverable modified or untracked.
- **Impact.** A reader trusting the design record will misjudge the work cap. Anything not committed is not part of a repository snapshot.
- **Recommendation.** Fix or delete the contradicting lines, and commit once the user approves.

### C-4 · Low · Duplication and unnamed constants

- **Evidence.**
  - The grid-point drawing lambda is duplicated verbatim: `RasterCanvas.cpp:14-20` and `CircleFitCanvas.cpp:34-40`.
  - Color triples `(127,127,127)`, `(0,0,255)`, `(220,0,0)` appear as literals in `RasterCanvas.cpp:16, 18, 35, 37, 39` and `CircleFitCanvas.cpp:34, 38, 40`.
  - `CircleFit.cpp` holds about a dozen unnamed tuning constants: `1e-10` and `1e-8` (`:379-380`), `1e-4` (`:289`), `64.0` (`:208, 439`), `128.0` (`:258`), `256.0` (`:288, 321`), `1e-3` (`:362`), `8` and `2.0` (`:392, 394`), `1.0/1024.0` (`:338`). Only `ExactFitRmsFloor`, `MaxUpdates` and `MaxDampedTrials` are named.
  - π is written out in `CircleFit.cpp:507` and `Canvas.cpp:78`.
- **Impact.** The brief names "hard coded constants" and "code duplication" explicitly.
- **Recommendation.** Move the lambda and the three colors into `GridDrawing.h`. Name each tolerance next to its reason, as `ExactFitRmsFloor` already is.

### C-5 · Low · Drawing routine without a test

- **Evidence.** `CanvasTests.cpp:39-41` replaces the `Canvas` members with a recording stub, so `Canvas.cpp` is never compiled into any test. `drawCirclePx` (`Canvas.cpp:66-158`) clips an arc against an expanded viewport, tessellates it, and builds triangle strips.
- **Impact.** I read the routine and found no defect: cuts at `acos` and `asin` angles lie in [0, 2π], the capacity of 10 cut slots covers the maximum 2 + 8, arc midpoints are tested against the expanded viewport, and the segment count is guarded before the `int` conversion. This is a reading, not a test.
- **Recommendation.** Record vertices through a stub of `glVertex2d` and assert that all emitted points lie on the requested annulus and that a window-sized circle emits a bounded count.

---

## Design judgments

### D-1 · Medium for the hiring audience · Implementation exceeds what the inputs need

- **Rasterizer.** `CircleRasterizer.cpp` is 288 lines. It decodes doubles into dyadics and keeps a 132-limb (4,224-bit) accumulator so that the cell test is exact for any finite double including subnormals and values near `DBL_MAX`. The reachable inputs are a mouse pixel divided by a pitch: centers within a few units of the grid and radii bounded by a window size. My double-precision oracle (above) agreed on 120 million decisions, including tie cases. A ≈30-line clamp-and-compare would give the same answer in the reachable domain. The exactness does give a clean statement of tie behavior, and I found no flaw in the arithmetic (see T-1). The cost is that a reviewer must trust 288 lines of multi-precision code.
- **Fitter.** `CircleFit.cpp` is 523 lines: compensated sums, a Householder QR, Gauss–Newton with Levenberg-style damping, guarded Newton steps, twelve starts, and rounded-output validation. A Kåsa seed plus a few damped Gauss–Newton steps is the textbook solution. The extra machinery bought the measured results above, but at the price of `refine` (87 lines), `evaluate` (65 lines) and `fitCircle` (106 lines).
- **Recommendation.** If readability is the aim, keep the tested implementations but add a short top-of-file map of the algorithm steps and a worked example. Do not rewrite now: the existing tests protect the current behavior.

### D-2 · Info · Which points count as "nearest"

A point is highlighted when the circle crosses or touches its closed unit square (`CircleRasterizer.cpp:217-243`). Tangent contact counts. Squares are finite, so an edge point is not highlighted for an arc that lies entirely outside the grid, although it would be the nearest grid point in the Voronoi sense. This is a documented choice (`ARCHITECTURE.md` "Design choices") and the brief says to "give some thought to what it means" to qualify, so I treat it as acceptable. A reviewer may expect the alternative rule `|distance − r| ≤ 0.5`.

---

## Area-by-area findings

### Correctness
- **Rasterization.** `nearestEdge`/`farthestEdge` (`:162-178`) implement the near and far distance of a cell correctly; `intersectsCell` is the continuity argument for a connected convex cell. Verified numerically (table above).
- **Inner and outer definition.** `CircleRasterizer.cpp:270-285` takes min and max exact distance over highlighted grid points and rounds once with round-to-nearest-even (`roundedDistance`, `:187-215`). Verified numerically.
- **Circle fit.** Radial least squares with mean-distance radius is the standard geometric fit. `Curvature::positive` followed by a Cholesky Newton step is consistent: shifted pivot `xx − floor` implies the unshifted pivots are positive. Verified numerically (above).
- **Ellipse.** Nothing is implemented. I checked the formulas in `ELLIPSE_FITTING_DESIGN.md`: constraint `4ac − b² = 1`, center from `2Qh = −ℓ`, `ρ = hᵀQh − f`, semiaxes `√(ρ/λ)` are all correct. One inconsistency: with that constraint the Fitzgibbon fit cannot return a hyperbola, yet the planned test row E-12 expects hyperbola-shaped data to be "rejected".
- **Matrix solver.** `solveLeastSquares` (`CircleFit.cpp:81-131`): the Householder vector is `x − diag·e₁` with `diag = −sign(x₀)·‖x‖`, so `‖v‖ ≥ ‖x‖ > 0` and the division at `:100` cannot be by zero. The two-by-two singular value formulas at `:119-121` are the exact ones for an upper-triangular matrix. Only one column pivot decision is made, which is sufficient for two columns.
- **Conditioning.** Samples are re-centered and scaled to unit extent (`:441-472`), the rank floor is `max(√ε, 64nε)`, and the shallow-arc form `shiftedDistance` avoids cancellation. The cost is C-1: curvature below about `1e-4` relative is treated as a line.

### C++ engineering
- **Memory safety and bounds.** No raw owning pointers. Grid indices are checked at every entry point (`Grid.cpp:19, 28, 33`). `Magnitude` indexing is guarded only by `assert` (T-1).
- **Undefined behavior.** I found none. Shifts are by amounts below the operand width (`CircleRasterizer.cpp:69-70`, `:209-210` where the exponent difference is at most 1), `memcpy` is used for type punning, and every `static_cast<int>` of a double is range-guarded or bounded by construction.
- **Lifetime and ownership.** `Canvas::run` takes a `unique_ptr`; the singleton is reset on failure. Reference-returning APIs do not exist, so there is nothing to dangle.
- **Const correctness.** Good. `RasterCanvas::drawOverlay` (`RasterCanvas.cpp:32`) does not touch members besides drawing and could be `static`; nit.
- **Uninitialized variables.** None found. Aggregates are value-initialized (`Evaluation(count) : samples(count)`, `limbs_{}`, `std::array<…> distinct{}`).
- **Integer overflow and conversion.** `k * k` is at most `39²`; `coefficient * significand` is below 2⁵⁹; `lowSquared` is below 2⁶⁴; carries are at most 2³³. The minimum exponent passed to `Magnitude::add` is exactly `−2150` (`2·(−1074)`, and the midpoint case `2·(−1075)`), which equals `ProductUnitExponent`, and the largest limb index touched for `DBL_MAX` is 131 of 132. These bounds hold but have no margin.
- **Error handling.** Invalid input returns `std::nullopt` or a `FitError`; the canvases clear the overlay and keep the marks on failure.
- **Floating point.** Dependence on `std::fma` and `std::hypot` is fine on MSVC `/fp:precise`. Results were identical in Debug and Release.

### Architecture
- Layering matches the document: `Canvas` includes no grid or geometry header; `Shared/` has no GLUT include. The geometry core is graphics-independent and tested without a window.
- **Duplicate state.** `RasterCanvas::Draft` stores `width` and `height` beside `Canvas::_width/_height` (`RasterCanvas.h:20-25`). It is used to cancel a draft on resize (`RasterCanvas.cpp:96-103`). Acceptable, but the same effect could clear the draft unconditionally in `onResize`.
- **Unnecessary abstraction.** The templated `drawGrid` with a callback is small and justified once the duplicate lambda moves inside it (C-4). `FitCandidate`/`CandidateOutcome`/`LinearFit`/`Evaluation`/`Curvature` are internal and each has one caller.
- **Dependencies.** Only the standard library and the supplied GLUT.

### OpenGL / GLUT
- **Callbacks.** Registered after the window exists and after `_instance` is set (`Canvas.cpp:186-187, 242-246`), so the static callbacks never see a null instance.
- **Coordinates.** `drawPointPx` and `drawCirclePx` both place geometry at `x + 0.5` and `_height − y − 0.5`, which matches GLUT's integer top-left mouse pixels and `GridLayout`'s pixel-center convention (`Grid.cpp:63-65`). Consistent.
- **State restoration.** `glPushAttrib`/`glPopAttrib` brackets both helpers (`Canvas.cpp:43, 49, 124, 157`). Legacy `drawPoint` does not restore color but is unused.
- **Resize.** `reshape` guards zero size and skips the projection (`Canvas.cpp:165-179`); `displayCallback` skips drawing at zero size. A completed circle re-projects; a draft is cancelled.
- **Rendering.** Thick strokes are triangle strips; `GL_LINE_SMOOTH` does not smooth polygons, so the blue circle's edges are probably aliased. Not observed by me.
- **Not observable by me.** Mouse capture and release outside the window are a GLUT driver matter (see T-3).

### Performance
- `rasterizeCircle`: always 400 cell visits, each with a few 132-limb compares. Measured about **176 µs per call**, once per mouse release.
- `fitCircle`: measured about **1.5 ms** for 5 points, **4.9 ms** average over the random probe sets, and about **84 ms** for all 400 points. These ran while another CPU-heavy probe was active, so they are upper bounds. They happen once per `G`.
- Work is bounded by constants: 12 starts × 64 updates × (1 Newton + 12 damped trials) × O(n). The documented `O(n(1+k))` is accurate with `k` ≤ 12·64·13.
- Avoidable overhead (all minor): `nearestPoint` scans 400 points per click where rounding would give O(1) (`Grid.cpp:118-127`); `glPushAttrib` per point, 400 times per frame (`Canvas.cpp:43`); `GridLayout` rebuilt on every event.

---

## Theoretical risks (not reproduced)

| ID | Risk | Where | Note |
| --- | --- | --- | --- |
| T-1 | Invariants of the multi-precision accumulator are guarded only by `assert`, which is compiled out in Release. A future change to the exponent range could write past `limbs_` | `CircleRasterizer.cpp:65, 97, 104` | Today's bounds hold (see "Integer overflow"). A `static_assert` on the limb capacity and a checked index would remove the risk |
| T-2 | `std::exit` is called from a member function of the object owned by the static `Canvas::_instance`, so the object is destroyed while the function is on the stack | `RasterCanvas.cpp:107-109`, `CircleFitCanvas.cpp:62-63` | Benign: nothing touches the object afterwards |
| T-3 | A lost left-button release leaves a stale preview that persists until the next press | `RasterCanvas.cpp:56-70` | Earlier phases list this as unconfirmed (A-05). Not tested by me. The next press replaces it |
| T-4 | Mid-drag resize cancels the draft and the release is ignored | `RasterCanvas.cpp:96-103` | Intended and documented; a user may find it abrupt |
| T-5 | `Canvas` is a singleton behind a static `unique_ptr`; a second `run` returns failure | `Canvas.cpp:183` | Inherited from the skeleton; fine for one window |
| T-6 | Console subsystem: a failed fit reports only on stderr | `CircleFitCanvas.cpp:78`, `CircleFit.vcxproj:32` | A console window opens, so the message is visible; double-click launch still shows it |

## Reproducing the evidence

The probe sources and the build script are in `Documentation/audit-logs/9A-probes/`. They compile against the production sources by include path and do not alter them. `build.bat` expects the `v145` environment at `D:\VisualStudio2026\Community\VC\Auxiliary\Build\vcvars32.bat` and a `<name>_` object folder beside each probe. `fprobe.cpp` uses seed 777; change `g(777)` to `g(4242)` for the second run. `qprobe.cpp` still contains a leftover `main_old`; its second `main` is the live one.

## Not done

- No sanitizers, static analysis, fuzzing of the GLUT layer, or interactive GUI run. Visual quality (stroke aliasing, color) was not observed.
- The fit reference is box-limited, so "not worse than the reference" over 613 sets is evidence, not proof, of global optimality.
- The code was not compared to external solutions, so no originality finding is made.

---

## Phase 9C · Targeted corrections: change record

Task as requested: correct confirmed defects from this review and `MATHEMATICAL_REVIEW.md`, only where justified by correctness, numerical stability, safety, maintainability, measurable performance or assignment compliance. No multithreading, new data structure or new architecture was added. A parallel session fixed M-1, M-2 and M-3 in the same pass (recorded in `PROJECT_STATE.md`, Phases 9C to 9E); its edits are included in the final verification below.

### Status of every finding

| ID | Status | Note |
| --- | --- | --- |
| C-1 | Fixed (9B) | `FitError::BestFitIsLine` |
| C-2 | **Fixed** (owner approved deletion) | Deleted `Dockerfile`, `compose.yaml`, `compose.debug.yaml`, `.dockerignore`, starter `MyCanvas.cpp/.h`, `main.cpp`, and the unused `Canvas::drawPoint` and `drawCircle`. Rebuilt and re-tested clean (`audit-logs/9H`). Starter files remain in baseline commit `cc5bdb4` |
| C-3 | Fixed | Stale "three-start" and "planned work" text corrected. `BUILD_REPORT.md` keeps its Phase 7 counts on purpose: they are dated evidence for that phase |
| C-4 | Fixed | See changes 1 and 2 below |
| C-5 | **Open** | `Canvas::drawCirclePx` still has no automated test. Reviewing it found no defect; a test needs a GL stub and was judged out of proportion |
| D-1 | Not changed | Judgment. Rewriting protected, tested code was rejected |
| D-2 | Documented | Highlight rule is in `README.md` Known limits |
| M-1 | Fixed (9C session) | `recover` allows for coordinate spacing |
| M-2, M-3 | Fixed (9D, 9E session) | Finite-row guard, Neumaier sum, `SolverTests` |
| M-4, M-5 | Documented | `README.md` Known limits. By definition, not defects |
| M-6 | n/a | Ellipse not implemented |
| T-1 | Fixed (compile time) | See change 3 |
| T-2 to T-6 | Not changed | Benign or intended, listed above |
| Performance | No change | Fit about 84 ms for 400 points once per `G`; rasterization about 176 µs once per release. The O(400) `nearestPoint` scan and per-point `glPushAttrib` are unmeasured and not noticeable. No measured case justified an edit |

### Changes made in this task

All four are behaviour-preserving: same outputs bit for bit, same controls.

| # | Files | Reason | Previous behaviour | Corrected behaviour | Complexity | Regression |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | `Shared/GridDrawing.h`, `Assignment/RasterCanvas.cpp`, `CircleFit/CircleFitCanvas.cpp` | C-4: brief says minimize duplication and hard-coded constants | Color triples `(127,127,127)`, `(0,0,255)`, `(220,0,0)` appeared as literals in eight places, and the selected/unselected branch was written twice | `Rgb`, `GridGray`, `SelectedBlue`, `BoundRed`, `pointColor()` defined once and used by both applications | None (constexpr) | `CanvasTests` 26/26 (records every draw call and its color), `GeometryTests` 2,209/2,209 |
| 2 | `Shared/CircleFit.cpp` | C-4 maintainability: 11 unexplained tuning literals | `1e-10`, `1e-8`, `1e-4`, `64`, `128`, `256`, `1e-3`, `1/1024`, `8`, `2.0` and a hand-written π inline | Named constants, each with a one-line reason: `GradientTolerance`, `StepTolerance`, `LineMarginFraction`, `DistanceFloorFactor`, `CurvatureFloorFactor`, `RoundingFactor`, `InitialDamping`, `ProbeStep`, `NewtonAfterUpdates`, `MaxNewtonStepScale`, `RankCountFactor`, `Pi`. Values unchanged | None | `GeometryTests`, `SolverTests` 19/19, `ExpandedTests` 77 PASS (fit results unchanged, including F-13b and the offset fixtures) |
| 3 | `Shared/CircleRasterizer.cpp` | T-1 safety: limb capacity was guarded only by `assert`, which Release removes | Capacity of the 132-limb accumulator for the largest finite input was an unstated assumption | `static_assert` proves `(2·971 + 64 + 2150)/32 + 2 = 131 < 132`. Build fails if the range or limb count changes | None (compile time) | Clean Debug and Release builds, `ExpandedTests` R-10, R-11 (extreme inputs) PASS |
| 4 | `Shared/CircleFit.cpp` | Consolidation: my M-2 guard duplicated the one the parallel session added | Two identical finite-row loops in `solveLeastSquares` | One loop, with the other session's comment | Removes an O(rows) pass | `SolverTests` 19/19 |
| 5 | `CIRCLE_FITTING_DESIGN.md`, `ARCHITECTURE.md`, `README.md` | C-3, M-4, M-5 | Design record said three starts; architecture said "planned work"; README did not mention the line case or that red circles need not straddle blue | Text matches the code | n/a | n/a |

### Final verification for this task

Clean `Rebuild` of all six projects in Debug and Release Win32, then every suite. Logs: `Documentation/audit-logs/9F/`.

| Item | Debug | Release |
| --- | --- | --- |
| Build | 0 warnings, 0 errors | 0 warnings, 0 errors |
| `SolverTests` | 19/19 | 19/19 |
| `GeometryTests` | 2,209/2,209 | 2,209/2,209 |
| `CanvasTests` | 26/26 | 26/26 |
| `ExpandedTests` | 77 PASS, 0 FAIL, 13 NOT TESTED | identical |

No test, tolerance or expected value was removed or loosened. Not run: sanitizers, static analysis, coverage, interactive GUI checks.
