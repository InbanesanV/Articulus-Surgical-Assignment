# Phase 9D · Final Engineering Sign-off

**Verdict: NOT READY.** The two mandatory applications build independently, every automated suite passes, and I found no unresolved Critical or High defect. The verdict is NOT READY for two reasons, listed in section 7: the interactive GUI checklist has never been run on the final build, and nothing is committed. **Update:** the obsolete files named in the first version of this report were deleted at the owner's instruction, and the full suite was re-run clean afterwards (`audit-logs/9H`).

Everything below was run or read in this phase, on the repository state of 2026-12-14. Nothing is committed (`git status` shows the whole deliverable as modified or untracked).

## 1. Requirement compliance

| Brief requirement | Status | Evidence |
| --- | --- | --- |
| P1: 20×20 gray grid, single window, left-down sets center, drag sets radius, release highlights nearest points in blue, thick blue original circle, two thin red circles, no center snapping, new drag resets | Implemented | `CanvasTests` (event handling against a recording stub), `ExpandedTests` R-01 to R-24, `GeometryTests`. Window launch observed |
| P2: click toggles blue and gray, `G` fits and draws, `C` clears | Implemented | `CanvasTests`, `ExpandedTests` F-01 to F-14. Window launch observed |
| Two separate programs | Met | `CircleRasterization.exe`, `BestFitCircle.exe`, separate projects |
| Original code, no third-party libraries | Met | Includes are the standard library plus the supplied GLUT and `GL/gl.h`, `GL/glu.h`. `glut.h`, `glut32.lib`, `glut32.dll` come from the starter |
| Minimize globals, hard-coded constants, duplication | Met after Phase 9 | Shared colors, named tuning constants. Only global state is the skeleton's `Canvas::_instance` |
| Explain algorithms | Met | `README.md` and six design documents |
| Extra credit: ellipse | **Not attempted** (decision A-01) | No source exists |

## 2. Build and test evidence

Logs are in `Documentation/audit-logs/9F/` (full solution) and `9G/` (per project).

| Check | Debug Win32 | Release Win32 |
| --- | --- | --- |
| `CircleRasterization` project alone, `/t:Rebuild` | 0 warnings, 0 errors | 0 warnings, 0 errors |
| `BestFitCircle` project alone, `/t:Rebuild` | 0 warnings, 0 errors | 0 warnings, 0 errors |
| Full solution, six projects, `/t:Rebuild` | 0 warnings, 0 errors | 0 warnings, 0 errors |
| `SolverTests` | 19/19 | 19/19 |
| `GeometryTests` | 2,209/2,209 | 2,209/2,209 |
| `CanvasTests` | 26/26 | 26/26 |
| `ExpandedTests` | 77 PASS, 0 FAIL, 13 NOT TESTED | identical |
| Launch smoke check (each exe started, alive after 2 s, title read, then stopped) | `Circle Rasterization`, `Best-Fit Circle` | same |

- **Independence.** Neither application project references the test projects, and neither compiles the other's feature code (`Assignment.vcxproj` and `CircleFit.vcxproj` list their own files plus `Shared/` and `Canvas`).
- **Not run:** sanitizers, static analysis, coverage, and any interactive GUI interaction. The 13 NOT TESTED rows are the ellipse rows E-01 to E-13.
- **Earlier native evidence.** Phase 7D observed native Release raster drag and release, fit, and clear, but on code that has since changed (fit starts, offset tolerance, colors, constants). Those edits are covered by the suites above, not by an interactive re-run.

## 3. Final mathematical assessment

- **Rasterization.** Membership `near ≤ r ≤ far` over closed unit cells in exact integer arithmetic. Matched independent oracles on 120,000,000 (double) and 56,000,000 (exact integer) cell decisions with 0 mismatches. 158,546 exact ties survive a one-ulp perturbation. Mirror and transpose symmetry hold on 12,000,000 pairs. Reachable inputs are well inside the proven limb capacity (compile-time `static_assert`).
- **Circle fit.** Radial least squares, radius equal to the mean distance, damped Gauss–Newton from twelve starts. Exact on 225,362 three-point sets (worst relative error 1.5e-13). Invariant under scaling, rotation, reflection, permutation and duplication. In about 2,000 random inputs and 613 reference comparisons, no reference search beat it. This is strong evidence, **not a proof of global optimality**.
- **Defects found in Phase 9 and now fixed.** C-1 (best fit is a line was reported as "did not converge"), M-1 (circles rejected under large common offsets), M-2 (NaN row accepted by the solver), M-3 (Kahan instead of Neumaier sum). Each has regression fixtures.
- **Results that could mislead a viewer, all documented in `README.md` Known limits:** the red circles need not straddle the blue one (up to `√2/2` of a step); a circle that encloses or misses the grid highlights nothing; near-collinear selections of arc height about `1e-4` of the half-chord or less are rejected; a straight-line best fit draws nothing and says so. No numerical result is wrong, and every rejection path prints a reason.

## 4. Remaining limitations

1. Fit is not proven globally optimal (bounded twelve-start search).
2. Near-collinear and straight-line selections are rejected by design.
3. Highlight rule uses finite closed unit cells (D-2): arcs entirely outside the grid highlight nothing.
4. `Canvas::drawCirclePx` has no automated test (C-5). It was read, not executed.
5. A lost mouse release leaves a stale preview until the next press (A-05, unconfirmed natively).
6. Win32 x86 only (the supplied `glut32.lib` is 32-bit). Visual Studio 2026, toolset `v145`, is required.
7. Nothing is committed. Evidence logs from earlier phases are git-ignored (A-03).
8. The rasterizer (288 lines) and the fitter (about 540 lines) are larger than the inputs strictly need (D-1). They are tested, and a reviewer may find them hard to read against the brief's "clear and easy to understand".

## 5. Mandatory feature readiness

**Functionally complete and automatically verified; not yet confirmed interactively on the final build.**

- Problem 1 and Problem 2 are implemented, build with 0 warnings, and pass all executable checks.
- `Documentation/GUI_TEST_CHECKLIST.md` (13 rows for Problem 1, 17 for Problem 2) is entirely unticked. No one has driven the final binaries with a mouse and keyboard. Rows 1.12 and 2.16 are the known-risky ones.

## 6. Optional feature readiness

**Not implemented, and not claimed.** There is no ellipse source, target, control or test. The 13 ellipse rows report NOT TESTED. `ELLIPSE_FITTING_DESIGN.md` is a design record only; one planned test row (E-12, "hyperbola rejected") describes behaviour its own constraint cannot produce. The submission is mandatory-only by decision A-01, and any status text that leaves the project must say so.

## 7. Submission readiness: NOT READY

Re-run after the cleanup (Debug and Release): both application projects and the six-project solution build with 0 warnings and 0 errors; `SolverTests` 19/19, `GeometryTests` 2,209/2,209, `CanvasTests` 26/26, `ExpandedTests` 77 PASS, 0 FAIL, 13 NOT TESTED. Logs: `Documentation/audit-logs/9H/`.

Verification list from the request:

| Item | Result |
| --- | --- |
| Both mandatory apps build independently | **Pass** (9G) |
| Optional ellipse feature is reliable | **Not applicable**: not implemented |
| All executable tests pass | **Pass** (4 suites, 2 configurations) |
| No unresolved critical defects | **Pass** (none found at any phase) |
| No additional third-party libraries | **Pass** |
| No machine-specific absolute paths | **Pass for sources and projects.** `README.md` fixed in this phase. Historical evidence documents (`BUILD_REPORT.md`, `Documentation/BASELINE_AUDIT.md`, `TEST_RESULTS.md`, `CODE_REVIEW.md`) and the audit logs still quote `D:\VisualStudio2026\...` as the record of what was run |
| No obsolete or unused production files | **Pass after cleanup.** Deleted: `Assignment/Assignment/MyCanvas.cpp`, `MyCanvas.h`, `main.cpp`, the unused `Canvas::drawPoint` and `Canvas::drawCircle`, `Dockerfile`, `compose.yaml`, `compose.debug.yaml`, `.dockerignore`. Remaining: git-ignored starter build outputs under `Assignment/Debug` and `Assignment/Release` (not source) |
| No misleading numerical results | **Pass**, with the documented limits in section 3 |
| No undocumented major design decisions | **Pass**: A-01 (mandatory only), D-2 (highlight rule), twelve-start fit and the offset tolerance are all recorded |

**Required before READY**

1. **Run the GUI checklist** on Release (Debug if time allows) and tick the rows. A failure in rows 1.1 to 1.10 or 2.1 to 2.15 is a mandatory-feature failure and would stay NOT READY.
2. **Commit** once the GUI checklist is done, so the sign-off refers to a snapshot. The starter files are recoverable from baseline commit `cc5bdb4`; the four container files were untracked and are gone.

**Not required, but recommended:** a test for `drawCirclePx` (C-5), and trimming the twelve top-level `.md` files into `Documentation/` during packaging.
