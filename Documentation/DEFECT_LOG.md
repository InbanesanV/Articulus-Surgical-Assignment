# Phase 8C · Defect Log

Inputs: `Documentation/BASELINE_AUDIT.md` (8A) and `Documentation/TEST_RESULTS.md` (8B). Everything below was executed in this phase unless it says otherwise. Raw logs are in `Documentation/audit-logs/8C-*`.

## Summary

| ID | Sev | Defect | Status |
| --- | --- | --- | --- |
| A-04 / F-13b | Medium | Circle fit returns a worse local minimum | **Fixed** |
| A-02 | Medium | No automated coverage of the GLUT-facing canvases | **Fixed** (new `CanvasTests`) |
| A-06 | Medium | No submission-facing README | **Fixed** (`README.md`) |
| A-01 | High | Ellipse extra credit absent | **Closed by decision: submit mandatory-only** |
| A-05 | Medium | Lost left release leaves a raster draft | **Not confirmed. No change** |
| A-03 | Medium | Phase evidence logs are git-ignored | Not changed. Accepted |
| A-07 | Medium | Nothing committed | Not applied. Needs your permission |
| R-01..R-08 | Low | See the last section | Not changed, with reasons |

No Critical defect exists. Priority order was High, then Medium, then Low. A-01 was assessed first and is blocked on a decision, so work moved to the Medium items.

## A-01 · High · Ellipse extra credit absent · CLOSED BY DECISION

- **Reproduce.** The solution has no ellipse project, and the 13 ellipse rows in 8B are NOT TESTED because there is nothing to run. This was re-checked by searching all `.md` files: none of them says the ellipse is implemented. `BUILD_REPORT.md`, `PROJECT_STATE.md` and `ELLIPSE_TEST_REPORT.md` all say it is excluded. The contradictory "Extra Credit implemented" claim lives outside the repository.
- **Root cause.** Phase 7 closed the ellipse as incomplete (no source, target or fixtures).
- **Why not fixed.** The only real fix is a new feature: a third executable, a conic-fit algorithm (for example the direct least-squares ellipse fit), a solver for the center, axes and rotation, rank and degeneracy handling, and about 13 new tests. That is not a "smallest correction" and it adds a new project to the solution. You asked me to report the justification before applying anything that large.
- **Decision.** The project owner chose to submit mandatory-only. No ellipse code is added. The repository already matches this. Any status wording outside the repository that says the extra credit is implemented must be corrected to say it is not attempted. The 13 ellipse rows (E-01 to E-13) stay NOT TESTED by design.

## A-04 / F-13b · Medium · Worse local minimum in the circle fit · FIXED

1. **Reproduced.** Clean Release build, `ExpandedTests.exe`: F-13b returned RMS `2.744017871` against `2.6730698` (2.65% worse), centre `(9.043046, 9.8427489)`, R `6.5044663`.
2. **Root cause.** `fitCircle` ran only the algebraic start and the two line-normal starts. For the 17-point selection all three converge into the same local basin. The better basin around centre `(8.265, 7.830)` is reached from the centroid.
3. **Source.** `Assignment/Shared/CircleFit.cpp`, final loop of `fitCircle`.
4. **Change.**
   - Added a centroid start and an 8-point ring of starts at radius 0.5 (samples are normalized to unit extent), 11 extra starts in all, held in a fixed `std::array`.
   - A challenger now replaces the incumbent only if its normalized RMS is lower by more than `ExactFitRmsFloor` (`256ε`, the module's existing "exact fit" noise floor).
5. **Regression test.** `GeometryTests.cpp` gained the 17-point case, expecting centre `(8.2648, 7.8298)`, R `6.7306`, RMS `2.6730698`. F-13b in `ExpandedTests` is the independent-oracle regression, and it now passes.
6. **Intermediate failure, found and fixed.** My first version added only the centroid start. It broke the existing check "fit an exact arc above the undamped Jacobian rank floor" ((-1,0), (0,2e-4), (1,0)). The centroid candidate won on noise (RMS `9.5e-14` against `1.2e-13`) and returned centre y `-2499.99989752` instead of `-2499.9999`, a 2.5e-6 difference. Both circles are exact at the double-precision floor, so the fix was to the selection rule (the noise margin in item 4) and **no test tolerance was changed**.
7. **Broader evidence.** A replay of 30,000 random grid selections (3 to 30 points, fixed seed) with the production code, compared to the pre-fix code:

   | Measure | Result |
   | --- | --- |
   | Selections that improved | 78 (largest gain 6.4% RMS) |
   | Selections that got worse | **0** |
   | Rejections (error results) | 26 before and 26 after, the same set |
   | Agreement with a scratch search using the same start set and no noise margin | all 30,000 equal within 1e-9 |

   This replay ran as a scratch driver outside the repository, so it is not a maintained test.
8. **Remaining limit.** The search is still bounded and has no global-optimality proof. A start set of this size cannot rule out a missed basin on some other selection. The 600-selection F-11e check and the 30,000 replay found none above.

## A-02 · Medium · No headless canvas tests · FIXED

- **Reproduced.** `GeometryTests.cpp` includes only the `Shared/` headers, so no event-handling code was under test.
- **Change.** New project `Assignment/Tests/CanvasTests.vcxproj` (registered in `Assignment.sln`) and `CanvasTests.cpp`. It compiles the real `RasterCanvas.cpp` and `CircleFitCanvas.cpp` against a recording stub of the `Canvas` drawing members, so no window, OpenGL context or `glut32.dll` is needed.
- **One production touch.** `Canvas.h` gained `friend struct CanvasTestAccess;` so a test can deliver a resize. A first attempt used `#define private public`, which broke linking because MSVC puts access in the mangled name. The friend declaration changes no behavior.
- **Coverage (26 checks).** Initial grid, held-drag preview (thick blue, radius equals the pointer distance in pixels), release (blue points equal `rasterizeCircle`, thin red bounds), second press resets, resize cancels a draft, a completed result survives resize, right button and outside-window press ignored, release without a draft ignored, click select and deselect, off-point click ignored, `G` and `g` fit an exact circle at the right pixel centre and radius, selection change invalidates the fit, resize keeps marks and fit, `C` clears, two-point fit is rejected with a stderr message.
- **Can it fail?** Yes. With the resize cancel in `RasterCanvas::onResize` temporarily disabled, the suite reported `FAIL: raster: resize during a drag cancels the draft` (25/26). The change was reverted.
- **Not covered.** Real OpenGL output. The stub records draw calls, not pixels.

## A-05 · Medium · Lost release leaves a draft · NOT CONFIRMED

- **Reproduction attempt.** Source inspection agrees with the audit: only a new left press or a size change clears a draft. But `glutMotionFunc` only fires while a mouse button is down, and GLUT's Windows port is believed to capture the mouse during a press (from memory of its source, not checked here), which would deliver a release outside the window. A lost release needs capture to be stolen mid-drag (for example by an Alt+Tab or a system dialog). I could not drive that here.
- **Action.** No production change, because the audit itself says to fix this only if a native check confirms it. A regression test pins the safe behavior that exists: a new left press with no prior release starts a fresh zero-radius draft (`raster: a press with no prior release starts a fresh zero-radius draft`).
- **Still open.** Native capture-loss check. If it reproduces, the likely fix is to cancel the draft when a non-left button event arrives.

## A-06 · Medium · No README · FIXED

`README.md` now gives the build command, executable paths, controls, test executables, short algorithm summaries with links, and known limits.

## A-03 · Medium · Evidence is git-ignored · NOT CHANGED

The earlier `Phase*` folders sit under git-ignored `Debug/` and `Release/` and are large (three of them are 15 MB, 15 MB and 23 MB). Un-ignoring them would bloat the repository, so I left `.gitignore` alone. All Phase 8 logs, including this phase's, are in `Documentation/audit-logs/`, which is not ignored. The older report links will still break in a clone.

## A-07 · Medium · Nothing committed · NOT APPLIED

Committing needs your permission. All work, including this phase, is still uncommitted.

## Low items

| ID | Result |
| --- | --- |
| R-01 | Not changed. Stroke collapse at about 1e17 radius is outside the mouse range. |
| R-02 | Not changed. An isolated iteration-budget test needs a purpose-built fixture that I did not find. |
| R-03 | Not changed. `std::exit` on Esc is benign here. |
| R-04 | Not touched. The stale `Assignment/Debug/` starter output is git-ignored and was not made by this work. |
| R-05 | Not touched. The Docker stubs are untracked files you may want to delete. |
| R-06 | Partly improved. `CanvasTests` prints a named failure per check. `GeometryTests` is unchanged. |
| R-07, R-08 | Documented design limit and benign build message. No change. |

## Checks performed

| Area | What was done |
| --- | --- |
| Numerical stability | 30,000-selection replay (above), the full ExpandedTests fit sweeps (F-01 to F-14), and the 2,201 GeometryTests checks including the noise-floor case that my first attempt broke. |
| Memory safety | The only new storage is a fixed 11-element `std::array` indexed by a bounded loop. Sanitizers and static analysis were **not run**. |
| Event handling | 26 headless canvas checks above, one mutation-checked. |
| Coordinate mapping | Preview radius and fit centre and radius are asserted in pixels against `GridLayout`. G-01 to G-14 still pass. |
| Rendering | Draw-call recording only (colors, widths, counts). No pixels were inspected and no screenshot was taken. |
| Build compatibility | Win32 Debug and Release, 0 warnings, 0 errors. x64 is not a supported configuration (32-bit GLUT). |

## Final build and test results

Clean `/t:Rebuild` of `Assignment/Assignment.sln` (5 projects) in each configuration.

| Item | Debug Win32 | Release Win32 |
| --- | --- | --- |
| Rebuild | exit 0, 0 warnings, 0 errors | exit 0, 0 warnings, 0 errors |
| `GeometryTests.exe` | `2201/2201`, exit 0 | `2201/2201`, exit 0 |
| `CanvasTests.exe` | `26/26`, exit 0 | `26/26`, exit 0 |
| `ExpandedTests.exe` | 77 PASS, 0 FAIL, 13 NOT TESTED, exit 0 (about 200 s) | identical, exit 0 (about 29 s) |

Before this phase: GeometryTests 2,199, ExpandedTests 76 PASS and 1 FAIL, no CanvasTests.

## Executables and runtime DLLs

All are x86 (PE machine `0x14C`). Paths are relative to `Assignment/`.

| Executable | Debug | Release |
| --- | --- | --- |
| `CircleRasterization.exe` | `Assignment/Debug/bin/` | `Assignment/Release/bin/` |
| `BestFitCircle.exe` | `CircleFit/Debug/bin/` | `CircleFit/Release/bin/` |
| `GeometryTests.exe`, `ExpandedTests.exe`, `CanvasTests.exe` | `Tests/Debug/bin/` | `Tests/Release/bin/` |

`glut32.dll` sits beside each of the four GUI executables and its SHA-256 `722B8D2C…B468` equals the supplied DLL. The three test executables need no DLL. All four GUI executables started and opened their windows ("Circle Rasterization", "Best-Fit Circle") in a 3-second smoke launch, and I stopped each one afterwards. No mouse or keyboard interaction was driven in the GUI.

## Remaining blockers

1. **A-05.** Native capture-loss check is not done.
2. **A-07.** Commit needs your permission.
3. Not run: sanitizers, static analysis, coverage, IDE F5, screenshots for submission, interactive GUI checks of this phase's fit change (the fit is covered by tests, not by a native run).
