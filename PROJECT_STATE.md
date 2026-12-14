# Articulus Surgical C++ Assignment

## Phases 1–4 · Requirements, environment, architecture, and grid

- **Complete.** The brief requires two separate 20 × 20 grid applications, original code, and algorithm explanations. Ellipse fitting is extra credit. [Original brief](_original/Assignment.zip)
- Visual Studio Community 2026 build `18.13.12503.80`, MSVC `19.52.37032.0`, `v145`, C++17, MSBuild `18.13.1.56102`, Windows SDK `10.0.26100.0`, and x86 GLUT. The original starter built in Win32 Debug and Release and ran in Debug. Retargeting resolved missing `v120`. Original Git baseline `cc5bdb4`. [Build report](BUILD_REPORT.md)
- One Canvas owns each process. Geometry is graphics-independent. A shared centered mapper uses uniform pitch `min(width,height)/21`, 19 intervals per axis, and Y-down until drawing. One mask tracks row-major selections. Hit testing uses squared distance, index tie-breaking, and a capped threshold. Phase 4 passed 2,122 checks in each configuration. [Architecture](ARCHITECTURE.md)

## Phase 5 · Problem 1

- **Implemented.** Left-down records an unsnapped center, motion updates the draft radius, and release replaces the preview with the original thick blue circle, blue grid marks, and thin red concentric bounds. A new drag replaces the result. Completed geometry reprojects on resize.
- Closed unit cells qualify when `near² ≤ r² ≤ far²`. Bounded dyadic arithmetic classifies represented inputs with zero tolerance. Selected-center distance extrema define the red bounds. Empty masks omit bounds and coincident radii share a stroke. Rasterization is `O(N)` time and `O(1)` workspace plus an `N`-bit mask. [Rasterization design](RASTERIZATION_DESIGN.md)
- The independent oracle matched 56,800 cell decisions and 160 display radii. All 13 normal callback checks passed. Native Debug and Release verified completed overlays. The closeout Release run also verified second-drag reset. Held-drag preview was checked in the callback harness. Native held preview, mid-drag resize, capture loss, and release beyond the top-level window remain unverified. Open review findings concern stale drafts after lost release and stroke collapse at extreme synthetic radii. [Problem 1 tests](PROBLEM1_TEST_REPORT.md) · [Independent review](PROBLEM1_VERIFICATION.md)

## Phase 6 · Problem 2

- **Implemented and reviewed.** `BestFitCircle` opens with gray points. Valid left clicks toggle marks and invalidate the previous fit. `G`/`g` fits every selected point and draws a red circle. `C`/`c` clears the fit and marks. Resize preserves logical geometry. Errors clear the overlay, retain marks, and log a reason.
- Center and scale the samples, then use a Kåsa seed. Expanding the circle equation and eliminating the intercept gives a two-column least-squares system solved by pivoted Householder QR. For a fixed center, the best radius is the mean sample distance. Bounded damped Gauss–Newton with guarded Newton steps minimizes squared radial residuals over the center.
- The Phase 6C revision compares the algebraic start and both line-normal starts by recovered normalized RMS. An admissible primary at or below `256ε` returns immediately. Compensated sums, stable objective differences, undamped rank and line checks, and rounded-output validation protect the solve. Invalid input and unresolved fits return explicit errors. Work is `O(n(1+k))` time and `O(n)` workspace with bounded trial count `k`. [Fitting design](CIRCLE_FITTING_DESIGN.md)
- Added `Shared/CircleFit.h/.cpp` during initial implementation and integrated it in the existing fit and test projects. This revision updated `Shared/CircleFit.cpp`, `Tests/GeometryTests.cpp`, and the design and architecture records.
- Both Win32 rebuilds had zero warnings and errors and passed **2,199/2,199**, including 50 fitting and 2,149 grid and raster checks. Both apps deployed the original GLUT DLL. Production matched the reviewed model on 1,000 subsets. [Debug build](Assignment/Tests/Debug/Phase6CRevisit/rebuild.log) · [Release build](Assignment/Tests/Release/Phase6CRevisit/rebuild.log) · [Production audit](Assignment/Tests/Debug/Phase6CProduction/reference.log)
- Native Release verified a non-exact four-point fit, deselection, a three-point refit, and `C` reset. Earlier runs verified resize and standalone launches of both apps. Current Debug GUI, IDE F5, and sanitizers were not run. [Earlier build and GUI results](BUILD_REPORT.md)
- **Fit quality.** The 13-point regression now returns RMS `2.66557740`, down from `3.04151430`. *(Superseded in Phase 8C: the 17-point example now returns `2.67306980`.)* The earlier three-start search could miss a better circle: the 17-point example returned `2.74401787`. The maintained suite still lacks an isolated iteration-budget test. [Design audit](CIRCLE_FITTING_DESIGN.md)

## Phase 7 · Optional ellipse closed as incomplete

- **Exclude from submission.** Ellipse source, target, executable, and fixtures are missing. No ellipse functionality, controls, build, unit tests, or GUI results were verified. The High review blocker remains open. [Ellipse review](ELLIPSE_TEST_REPORT.md)
- No algorithm or eigensolver was selected. The new design record documents the normalized constrained conic candidate, center and axis recovery, rotation, rank and finite checks, proposed controls, and candidate complexity. There is no implemented complexity to report. [Design record](ELLIPSE_FITTING_DESIGN.md)
- Closeout created the design record and updated the architecture, test report, build report, and checkpoint. Phase 7E rebuilt both Win32 configurations cleanly. Both closeout test reruns passed **2,199/2,199**. Phase 7D native Release verified raster drag/release and circle fitting and clear. [Build and regression evidence](BUILD_REPORT.md)
- **Phase 8 prerequisites.** Carry forward the mandatory-only baseline, document the bounded circle-fit limitation and pending native raster preview check, and await authorization.

## Phase 8C · Defect correction

- **Fixed.** A-04: `fitCircle` now also starts from the centroid and an 8-point ring and keeps a challenger only if it beats the incumbent by more than `256ε`. The 17-point case returns RMS `2.67306980`. A 30,000-selection replay improved 78 selections, worsened none and kept the same 26 rejections. A-02: new headless `CanvasTests` project (26 checks) over `RasterCanvas` and `CircleFitCanvas`, plus one `friend` line in `Canvas.h`. A-06: `README.md`. [Defect log](Documentation/DEFECT_LOG.md)
- **Verified.** Clean Win32 rebuilds of all five projects in Debug and Release: 0 warnings, 0 errors. `GeometryTests` 2,201/2,201, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED, in both configurations. All four GUI executables launched and opened a window, with the original `glut32.dll` beside each. [Test results](Documentation/TEST_RESULTS.md)
- **Decision.** A-01: the project will be submitted **mandatory-only**. The ellipse extra credit is not attempted, and any outside status wording must say so.
- **Open.** A-05: lost-release draft is unconfirmed natively and unchanged. A-07: nothing is committed. A-03: older evidence logs remain git-ignored. Not run: sanitizers, static analysis, coverage, screenshots, interactive GUI checks of the fit change.


## Phase 8D · GUI and regression verification

- **Automated regression, re-run from clean.** Rebuilt all five projects in Debug and Release Win32: 0 warnings, 0 errors. `GeometryTests` 2,201/2,201, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED (ellipse), in both configurations. Logs: `Documentation/audit-logs/8D-*`.
- **Launch smoke check (observed).** `CircleRasterization.exe` and `BestFitCircle.exe` in Debug and Release each started, stayed alive for 2 s and showed the expected window title. This is the only GUI observation in this phase.
- **Not performed.** No mouse or keyboard interaction was driven, so **no GUI behaviour is verified in 8D**. `Documentation/GUI_TEST_CHECKLIST.md` gives executable paths and numbered manual steps. Every row is unticked until the user observes it. Ellipse rows are listed as not implemented (mandatory-only decision A-01).

## Phase 9A · Independent code review

- **Written.** `Documentation/CODE_REVIEW.md`. No production code changed. No Critical or High defect found.
- **Independently verified.** A new double-precision oracle (MSVC `long double` is only 64-bit) matched 120,000,000 rasterization cell decisions with 0 mismatches. The fit was exact on 225,362 triples (worst relative error 1.5e-13) and never worse than a separate reference optimizer on 613 random sets. Probe sources are in `Documentation/audit-logs/9A-probes/`.
- **Confirmed defects.** C-1 (Medium): `G` reports "did not converge" for valid selections whose best fit is a line, for example two full rows, a zigzag, and the 4-point set (18,10) (16,13) (13,11) (4,15). C-2 to C-5 (Low): template Docker files that cannot build the project, orphan starter code, documents saying three starts where the code runs twelve, duplicated draw lambda and unnamed constants, and no test for `drawCirclePx`.
- **Judgment.** The exact big-integer rasterizer and the 523-line fitter exceed what the inputs need, which works against the brief's "clear and easy to understand code".
- **Not done.** Nothing was fixed. No GUI interaction, sanitizers or static analysis. Phase 9B was not started.

## Phase 9B · Mathematical red-team review

- **C-1 fixed first.** New `FitError::BestFitIsLine` is returned when the update budget, damping search or curvature check stalls and no circle beats the line by the existing margin. The canvas message says the best fit is a straight line. Three new regression fixtures. Clean Debug and Release rebuilds: 0 warnings, 0 errors. `GeometryTests` 2,204/2,204, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED. Logs: `Documentation/audit-logs/9B-*`.
- **Review written.** `Documentation/MATHEMATICAL_REVIEW.md`. No further production change. Probes and outputs are in `Documentation/audit-logs/9B-probes/`.
- **Held up.** Rasterization matched an exact integer oracle on 56,000,000 decisions, 158,546 exact ties survived one-ulp perturbation, and mirror and transpose symmetry held on 12,000,000 pairs. The fit was invariant under scaling, rotation, reflection and permutation, and no random input beat it.
- **Counterexamples.** M-1 (Medium for a library, unreachable from the GUI): radius-1 circles are rejected with `NumericalRange` at a common offset of 1e4 to 1e9, because `recover` compares RMS, not squared RMS, against an absolute tolerance. M-2 and M-3 (Low): the solver accepts a NaN row and its rank floor is absolute, and the compensated sum is Kahan. M-4 and M-5 (Info): red circles need not bracket the blue radius, and circles that enclose or miss the grid highlight nothing.
- **Correction.** The 9A "long double" oracles were double precision, because MSVC `long double` is 64-bit. Text fixed.
- **Not done.** Ellipse is still unimplemented, so constraint, eigen and rotation checks are limited to the documented formulas. M-1 was fixed afterwards (Phase 9C below). M-2 to M-5 are not fixed.

## Phase 9C · M-1 fix

- **Fixed.** `recover` in `CircleFit.cpp` now allows for the rounding of world-space coordinates (`16·ε·max(|center|, |origin|)/scale`) and rejects with `NumericalRange` only when that spacing exceeds `1e-3` of the data extent. Radius-1 circles at offsets from 1 to 1e11 are now fitted for n = 3, 4, 8, 24 and noise 0 to 1e-3 (192 of 192 cases, previously many `NumericalRange`). Error stays within about one `ulp` of the offset.
- **Lesson.** The first attempt (no cap) broke the existing test for a 2⁵³ offset by accepting a center that was off by 1 on a radius of 3.6. The cap restores that rejection.
- **Verified.** Clean Debug and Release rebuilds, 0 warnings, 0 errors. `GeometryTests` 2,209/2,209 (five new offset fixtures), `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED. Logs: `Documentation/audit-logs/9C-*`, probe output `9B-probes/offset_adv_after_fix.out`.
- **Not fixed.** M-4 and M-5 (Info) from `Documentation/MATHEMATICAL_REVIEW.md`. Nothing committed. M-2 and M-3 were fixed in Phase 9D below.

## Phase 9D · M-2 and M-3 fixes

- **M-3.** `Sum` in `CircleFit.cpp` is now a Neumaier compensated sum with a `total()` accessor. `{1, 1e16, 1, -1e16}` returns 2 (it returned 0).
- **M-2.** `solveLeastSquares` returns no solution for a non-finite row. A NaN row used to yield a solution. The absolute rank floor is unchanged by decision and now documented in a comment.
- **Verified.** Clean Debug and Release rebuilds, 0 warnings, 0 errors. `GeometryTests` 2,209/2,209, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED. The fit probe on 1,500 random inputs found no inconsistent, non-stationary or beaten fit, and the sagitta boundary is now identical under every transform. Logs: `Documentation/audit-logs/9D-*` and `9B-probes/*_after_fix.out`.
- **Not tested directly.** The NaN guard and the Neumaier sum are exercised only by `solver_adv.cpp` (it includes `CircleFit.cpp`), which is not part of the suites. No unit fixture was added to `GeometryTests`.

## Phase 9E · Fixtures for M-2 and M-3

- **New test project** `Assignment/Tests/SolverTests.vcxproj` (in `Assignment.sln`, own `obj-solver` folder). `SolverTests.cpp` includes `Shared/CircleFit.cpp` so it can reach the anonymous-namespace `solveLeastSquares` and `Sum`. 19 checks: NaN and infinite entries, zero matrix, identical and zero columns, 2×2 singular values, near-parallel columns against `256·cond·ε`, the deliberate absolute rank floor, and Neumaier cases (`{1,1e16,1,-1e16}`, `{1e100,1,-1e100}`, a million tenths).
- **Mutation check.** With the Neumaier line reverted to Kahan and the finite guard disabled, the suite fails 2 of 19 (first-column NaN, large-term sum). Production was restored afterwards.
- **Verified.** Clean Debug and Release rebuilds of all 6 projects, 0 warnings, 0 errors. `SolverTests` 19/19, `GeometryTests` 2,209/2,209, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED, in both configurations. Logs: `Documentation/audit-logs/9E-*`.
- **Gaps.** The mutant did not fail the second-column, right-hand-side or infinity NaN checks, so those pass through other rejection paths as well. The solver tests are not wired to any CI. Nothing committed.

## Phase 9F · Targeted corrections (the "Phase 9C" task)

- **Changed.** Shared color constants (`GridDrawing.h`), named tuning constants in `CircleFit.cpp`, a compile-time limb-capacity `static_assert` in `CircleRasterizer.cpp`, one duplicate NaN guard removed, stale design text and README limits corrected. All behaviour-preserving. Per-change record: `Documentation/CODE_REVIEW.md`, "Phase 9C · Targeted corrections".
- **Verified.** Clean Debug and Release rebuilds of six projects, 0 warnings, 0 errors. `SolverTests` 19/19, `GeometryTests` 2,209/2,209, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED, in both configurations. Logs: `Documentation/audit-logs/9F/`.
- **Open.** C-2: container template files cannot build the project (untracked, not deleted, needs a decision). C-5: `drawCirclePx` untested. No performance change was justified by a measurement. Ellipse not implemented. Nothing committed.
- **Coordination note.** A second session edited the same files in parallel (M-1, M-2, M-3 fixes and `SolverTests`). The two edit sets were reconciled in this phase.

## Phase 9D · Final engineering sign-off

- **Written.** `Documentation/ENGINEERING_SIGNOFF.md`. **Verdict: NOT READY.**
- **Evidence.** Each application project rebuilds alone in Debug and Release with 0 warnings and 0 errors (`audit-logs/9G`). The full solution passes `SolverTests` 19/19, `GeometryTests` 2,209/2,209, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED (`audit-logs/9F`). All four executables launch with the expected window titles. No Critical or High defect is open. No third-party library beyond the supplied GLUT.
- **Why NOT READY.** (1) `Documentation/GUI_TEST_CHECKLIST.md` has never been run on the final build. (2) Nothing is committed. A third reason, obsolete files, was removed after the owner approved deletion (below).
- **Changed in this phase.** `README.md` build command no longer carries a machine-specific MSBuild path, notes that each project builds alone, and lists `SolverTests`. Older evidence documents still quote the original paths on purpose.
- **Ellipse.** Not implemented, mandatory-only (A-01). Not claimed anywhere.
- **Stopped before documentation packaging.**

## Phase 9D follow-up · Obsolete files deleted (C-2)

- **Deleted.** `Dockerfile`, `compose.yaml`, `compose.debug.yaml`, `.dockerignore` (untracked, could not build the project), starter `Assignment/Assignment/MyCanvas.cpp`, `MyCanvas.h`, `main.cpp` (in no project; recoverable from `cc5bdb4`), and `Canvas::drawPoint` and `Canvas::drawCircle` with their declarations (only the starter called them).
- **Verified.** Clean Debug and Release rebuilds of six projects, 0 warnings, 0 errors. `SolverTests` 19/19, `GeometryTests` 2,209/2,209, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED. Logs: `Documentation/audit-logs/9H/`.
- **Still NOT READY.** The GUI checklist is unrun and nothing is committed.

## Phase 10A · Technical documentation

- **Written.** `README.md` (rewritten), `Documentation/ALGORITHM_EXPLANATION.md`, `SOFTWARE_DESIGN.md`, `FINAL_TEST_REPORT.md`, `USER_GUIDE.md`. No production code was changed.
- **Basis.** The original brief (`_original/Assignment.zip`, `Assignment.docx`), the final sources, the design records, the 9G and 9H build and test logs, and `ENGINEERING_SIGNOFF.md`. The numerical cases in the test report were re-run from the final sources in a scratch driver kept outside the repository. The 120-million-decision and 225,362-triple probe results are quoted from Phases 9A and 9B and are labelled as not re-run.
- **Ellipse.** The five requested documents ask for ellipse derivation and operation. Both state that the ellipse is not implemented and give no derivation or operating steps.
- **AI disclosure.** The brief contains no disclosure policy. `README.md` carries a factual attribution note (skeleton supplied, remaining code original to the project, AI coding assistant used) and asks the submitter to confirm it meets company requirements. No candidate details were added.
- **Unchanged status.** Sign-off remains NOT READY: the GUI checklist is unrun on the final build and nothing is committed. The test report says so.
