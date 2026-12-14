# Final Test Report

Every result here was produced on the final source tree. Raw logs are in `Documentation/audit-logs/` (`9H/` for the final builds and suites, `9G/` for the per-project builds). Nothing in this report is estimated. Where something was **not** run, it says so.

## 1. Test environment

| Item | Value |
| --- | --- |
| OS | Windows 11 Home (10.0.26300), 64-bit |
| IDE and compiler | Visual Studio Community 2026 `18.13.12503.80`, MSVC `19.52.37032.0`, MSBuild `18.13.1.56102` |
| Settings | Toolset `v145`, `/std:c++17`, `/W4`, `/EHsc`, `/fp:precise`, dynamic C++ runtime |
| SDK | Windows SDK `10.0.26100.0` |
| Platform | Win32 (x86), Debug and Release |
| Source of versions | `BUILD_REPORT.md` (toolchain query) |

## 2. Build results

Clean `Rebuild`, after the last source change.

| Target | Debug | Release |
| --- | --- | --- |
| `CircleRasterization` project alone | 0 warnings, 0 errors | 0 warnings, 0 errors |
| `BestFitCircle` project alone | 0 warnings, 0 errors | 0 warnings, 0 errors |
| Full solution (6 projects: 2 applications, 4 test programs) | 0 warnings, 0 errors | 0 warnings, 0 errors |

## 3. Automated suites

| Suite | What it checks | Debug | Release |
| --- | --- | --- | --- |
| `GeometryTests` | Grid mapping and hit test, rasterization, circle-fit fixtures, error codes | 2,209 / 2,209 | 2,209 / 2,209 |
| `ExpandedTests` | 90 rows. Independent oracles for rasterization (exact integer) and fitting (separate global search), invariance (translation, scale, rotation, order), degenerate inputs | 77 PASS, 0 FAIL, 13 NOT TESTED | identical |
| `CanvasTests` | `RasterCanvas` and `CircleFitCanvas` event handling against a recording stub of `Canvas` | 26 / 26 | 26 / 26 |
| `SolverTests` | The least-squares solver and compensated sum (NaN and infinite rows, rank floor, summation) | 19 / 19 | 19 / 19 |

The 13 NOT TESTED rows are the ellipse rows E-01 to E-13: no ellipse code exists. Run times (Debug / Release): `ExpandedTests` about 76 s / 11 s, the others about 1 s or less.

## 4. Numerical test cases: expected versus actual

Actual values come from calling `rasterizeCircle` and `fitCircle` from the final sources in a Release x86 driver run for this report. Expected values are derived by hand or by an independent computation, as stated. The same cases (and many more, see `Documentation/TEST_RESULTS.md`) run inside `ExpandedTests` and `GeometryTests`.

### 4.1 Rasterization

| Case | Expected (derivation) | Actual |
| --- | --- | --- |
| Center (10,10), r = 1 | 8 points: the 4 edge neighbours (near 0.5, far 1.5) and 4 diagonals (near 0.707, far 2.12). The center cell has far 0.707 < 1. Inner 1, outer √2 = 1.41421356 | 8 points, inner 1.000000000, outer 1.414213562 |
| Center (10,10), r = 0 | 1 point (only the cell containing the center), bounds 0 and 0 | 1 point, 0 and 0 |
| Center (10.3, 10.2), r = 0.1 | 1 point. Distance to (10,10) is √(0.3² + 0.2²) = 0.360555128 | 1 point, 0.360555128 for both |
| Center (9.5, 9.5), r = 0.5 | 4 points (four cells meet at the center), distance √0.5 = 0.707106781 | 4 points, 0.707106781 for both |
| Center (−1.5, 10), r = 1 (tangent to the grid's left cell edge at −0.5) | 1 point, (0,10), distance 1.5 | 1 point, 1.5 for both |
| Center (−3, 10), r = 1 (outside) | 0 points, no bounds | 0 points, no bounds |
| Center (9.5, 9.5), r = 50 (encloses grid) | 0 points, no bounds | 0 points, no bounds |

Larger-scale evidence from earlier phases (probe programs and outputs under `audit-logs/9A-probes`, `9B-probes`): the membership rule matched an independent double-precision oracle on 120,000,000 cell decisions and an exact integer oracle on 56,000,000 decisions with 0 mismatches. 158,546 exact tie cells stayed correct one ulp either side. Mirror and transpose symmetry held on 12,000,000 cell pairs. These probes were not re-run for this report.

### 4.2 Circle fit

| Case | Expected | Actual |
| --- | --- | --- |
| (0,0) (4,0) (0,3) | Circumcircle: center (2, 1.5), R 2.5, RMS 0 | center (2.000000000, 1.500000000), R 2.500000000, RMS 0 |
| Corners (5,5) (14,5) (5,14) (14,14) | Center (9.5, 9.5), R = 9√2 / 2 = 6.363961031, RMS 0 | center (9.5, 9.5), R 6.363961031, RMS 0 |
| 8 points on a ring, center (9.5, 9.5), R 8 | center (9.5, 9.5), R 8, RMS 0 | center (9.5, 9.5), R 8.000000000, RMS 0 |
| All 400 points | Center (9.5, 9.5) by symmetry. R 7.6447784657 and RMS 2.8385493144 from the radial moments (`CIRCLE_FITTING_DESIGN.md`) | R 7.644778466, RMS 2.838549314 |
| 17-point fixture (`PROJECT_STATE.md`, Phase 8C) | RMS not above the independent search optimum 2.6730698 (the earlier three-start fit returned 2.744) | center (8.264771, 7.829765), R 6.730649, RMS 2.673069800 |
| (0,0) (1,1) (2,2) (3,3) (collinear) | `DegenerateGeometry` | `DegenerateGeometry` |
| Two distinct points | `InsufficientDistinctPoints` | `InsufficientDistinctPoints` |
| Zigzag (0,0) (1,1) (2,0) (3,1) (4,0) (5,1) | No finite best circle (circles approach the line RMS 0.476 only as R → ∞). `BestFitIsLine` | `BestFitIsLine` |
| Two full rows, 40 points | Line RMS 0.5 is not beaten. `BestFitIsLine` | `BestFitIsLine` |
| (17,3) (17,5) (18,15) (18,17) | Line RMS 0.0819 beats every finite circle (best 0.0830, `TEST_RESULTS.md` F-14). `BestFitIsLine` | `BestFitIsLine` (this input returned `NoConvergence` before the Phase 9B fix; the test now expects the correct code) |

Larger-scale evidence from earlier phases: exact on 225,362 three-point sets including 90,182 nearly collinear (worst relative error 1.5e-13); 39,009 collinear triples all rejected; no reference search beat the fit on 613 random subsets or on 1,500 random inputs; results invariant under scaling, rotation, reflection, permutation and duplication; radius-1 circles fitted at common offsets from 1 to 1e11 (192 of 192 cases). These probes were not re-run for this report.

### 4.3 Measured run time (one machine, informational)

Release x86, `/O2`, this machine, loop averages in a console driver (not the GUI).

| Operation | Measured |
| --- | --- |
| `rasterizeCircle` (once per mouse release) | about 129 µs per call (2,000 calls) |
| `fitCircle`, 4 points | about 0.01 ms per call (200 calls) |
| `fitCircle`, all 400 points | about 73 ms per call (20 calls) |

These are not guaranteed bounds and were not measured on other hardware.

## 5. GUI verification

| Check | Result |
| --- | --- |
| Each of the four executables (`CircleRasterization` and `BestFitCircle`, Debug and Release) started, was still running after 2 s, and showed the expected window title (`Circle Rasterization`, `Best-Fit Circle`) | **Observed, passed** |
| Event handling (press, drag, release, resize cancel, click toggle, `G`, `C`, `Esc`, ignored buttons) | **Covered by `CanvasTests`** against a stub. The test fails if the resize-cancel line is disabled (25/26), so it is not vacuous |
| Pixels: drawn colors, stroke quality, clipping, window resize in the real window | **Not verified by automation.** `CanvasTests` records the draw calls and colors but does not render |
| Manual checklist (`Documentation/GUI_TEST_CHECKLIST.md`, 13 rows for Problem 1 and 17 for Problem 2) | **Not completed.** No row is ticked on the final build |
| Earlier native observation | In Phase 7D a native Release run of both programs verified drag and release, fitting, deselection and clear, before the later fit, offset and refactoring changes |

## 6. Regression history

| Phase | `GeometryTests` | `ExpandedTests` | `CanvasTests` | `SolverTests` | Change |
| --- | --- | --- | --- | --- | --- |
| 7E | 2,199 | n/a | n/a | n/a | Baseline for the mandatory apps |
| 8B | 2,199 | 76 PASS, 1 FAIL | n/a | n/a | New suite found the 17-point fit 2.65% worse than a better circle |
| 8C | 2,201 | 77 PASS, 0 FAIL | 26 | n/a | Twelve-start fit, new canvas tests |
| 9B | 2,204 | 77 PASS, 0 FAIL | 26 | n/a | `BestFitIsLine` replaces false "did not converge" |
| 9C/9D | 2,209 | 77 PASS, 0 FAIL | 26 | 19 | Large-offset fix, NaN guard, Neumaier sum, named constants, shared colors |
| Final | **2,209** | **77 PASS, 0 FAIL, 13 NOT TESTED** | **26** | **19** | Obsolete starter and container files removed |

No test, tolerance or expected value was removed or loosened to reach these results. The one changed expectation is the (17,3) (17,5) (18,15) (18,17) fixture, which now expects `BestFitIsLine` instead of `NoConvergence`.

## 7. Known limitations

- No ellipse implementation and no ellipse test.
- The interactive GUI checklist is not done on the final build. Pixels and real-window behaviour are unverified.
- `Canvas::drawCirclePx` has no automated test.
- The circle fit is a bounded twelve-start search. It is not proven globally optimal.
- Sanitizers, static analysis and code coverage were not run.
- Built and tested only with Visual Studio 2026 on Windows 11. Not tested on a machine without Visual Studio (runtime redistributable not verified).
- Highlight rule, red-circle meaning and rejected flat selections are described in `README.md` and `ALGORITHM_EXPLANATION.md`.
