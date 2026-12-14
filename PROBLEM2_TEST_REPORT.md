# Phase 6 · Problem 2 verification and closeout

**Verdict.** The application meets the brief's selection, fitting-control, and reset requirements. The implementation follows the approved bounded local-fit design. Full mandatory acceptance remains open because the returned circle can have materially higher error than another feasible circle on a legal grid selection. The native raster preview check also remains open. The Phase 6E review identified no Critical or High findings.

Phase 6E reviewed the brief and source and independently checked the numerical fixtures using the production fitter, analytical references, and an 85-digit decimal reference. At closeout, both Win32 configurations rebuilt and independently launched Release apps completed their main workflows. [Original brief](_original/Assignment.zip) · [Implemented design](CIRCLE_FITTING_DESIGN.md) · [Build and runtime report](BUILD_REPORT.md)

## Findings

### P2-01 · Medium · A valid primary fit can hide a better circle

- **File and function.** `fitCircle` returns an admissible primary result before trying the two line-normal starts. This matches the approved local-search policy. [CircleFit.cpp](Assignment/Shared/CircleFit.cpp#L480)
- **Reproduce.** Feed the following `(column,row)` locations to `fitCircle` in this row-major order, or select those dots and press `G`.

  ```text
  (19,4) (17,5) (18,5) (18,6) (10,9) (15,9) (0,12)
  (9,14) (6,15) (12,16) (19,16) (0,17) (5,19)
  ```

- **Evidence.** The unmodified fitter returned center `(10.94196434,11.13387708)`, radius `7.82759225`, and RMS `3.04151430` in both builds. Independent decimal refinement found center `(5.81534559,4.05401089)`, radius `12.11706298`, and RMS `2.66557740`. Direct radial-distance recomputation confirmed the lower error.
- **Impact.** The alternate circle has 12.36% lower RMS on the identical selection. Positive curvature and improvement over the line establish an admissible local fit, while the original brief asks for the best fit.
- **Recommended correction.** Compare the two existing line-normal starts for non-exact fits even when the primary succeeds. Return the lowest verified RMS and keep this fixture as a regression. A review-only source copy took this path and reproduced RMS `2.66557740`. The bounded search would still have no global guarantee.

### P2-02 · Low · The maintained tests do not isolate iteration-budget exhaustion

- **File and function.** `testCircleFitting` exercises a stationary saddle and a slow fixture. Neither assertion uniquely tests the `MaxUpdates` exit in `refine`. [GeometryTests.cpp](Assignment/Tests/GeometryTests.cpp#L242) · [CircleFit.cpp](Assignment/Shared/CircleFit.cpp#L372)
- **Reproduce.** Run the asymmetric fixture from the table below with a zero-update budget. The approved design names this controlled test, but the maintained suite always uses the production limit of 64. In a review-only copy with the limit set to zero, the exact triangle still succeeded and the asymmetric fixture returned `NoConvergence`.
- **Impact.** The normal suite can pass if the bounded-exit branch regresses, and the saddle assertion cannot distinguish stationary rejection from exhaustion.
- **Recommended correction.** Add a controlled budget fixture at the private refinement boundary. Keep the public API and production limit intact.

## Expected versus actual

The C++ audit executable called the unmodified fitter in both Win32 configurations. Exact circles were checked by circumcircle geometry or symmetry. For nonlinear fixtures a decimal reference differentiated `mean(d²) − mean(d)²` and solved for stationarity independently of the production QR and damping. It also recomputed RMS directly from distances to the returned circle. Unless noted, results matched in both configurations. [Debug numerical output](Assignment/Tests/Debug/Phase6E/Debug/audit-output.txt) · [Release numerical output](Assignment/Tests/Debug/Phase6E/Release/audit-output.txt)

| ID | Condition and expected result | Actual | Status |
| --- | --- | --- | --- |
| P2-N01 | Exact triangle, unequal-column triangle, full and partial circles recover their analytic circles | Centers and radii matched. Ordinary grid RMS stayed below `9×10⁻¹⁶`. Isolated QR recovered `(1.9999999999996423,−3)` for the expected `(2,−3)`. | Pass |
| P2-N02 | Noisy symmetric, asymmetric, and duplicate-weighted fits minimize radial error at the reference solutions | Radius/RMS pairs were `4.5/0.5`, `3.328701833/0.111356903`, and `4.333333333/0.471404521`. Repeating a sample on an exact circle preserved that circle. | Pass |
| P2-N03 | Shallow arc with `h=0.01` fits. Near-line `h=10⁻¹²` and exact collinear sets reject. | Shallow center `(0,−49.995)`, radius `50.005`. Near-line seed singular value `4.71×10⁻¹³` versus threshold `1.49×10⁻⁸`. Both collinear variants returned `DegenerateGeometry`. | Pass |
| P2-N04 | Translation, reordering, and scaling preserve the circle for representable data | Unit, `16×`, `10⁻¹⁵⁰×`, `10¹⁵⁰×`, and translated cases matched the analytic circles. Translated and scaled radius was `40`. | Pass |
| P2-N05 | Reject zero, one, or two distinct samples, nonfinite input, and unrepresentable output | All mapped to the prescribed error. The `2⁵³` translation was rejected. Rounding its ideal center would give RMS about `0.8378265451`. The subnormal and offset-overflow fixtures also rejected. | Pass |
| P2-N06 | Cross, late-roundoff, and slow-iteration fixtures converge at their reference fits | RMS values were `0.343185448`, `2.167195316`, and `2.919518159`. | Pass |
| P2-N07 | Reject a line-dominated fit or stationary saddle. Accept an alternate circle that beats the line margin. | Line-basin retry RMS `2.484017725`. Isolated line guard rejected `0.0099998` and accepted `0.0099900` for line RMS `0.01`. The saddle's negative Hessian direction was confirmed and it returned `NoConvergence`. | Pass |
| P2-N08 | All 400 grid points yield center `(9.5,9.5)`, radius `7.6447784657`, RMS `2.8385493144` | Production and the independently summed radial moments matched. | Pass |
| P2-N09 | A valid fit should have the lowest radial RMS found for the 13-point selection | Production RMS `3.04151430` versus the independently verified `2.66557740`. | Fail · P2-01 |
| P2-N10 | A forced zero-update budget preserves exact seed success but rejects a fit requiring refinement | Both outcomes observed in the controlled copy, separate from the normal production suite. | Pass · controlled check |
| P2-N11 | The Phase 6B sweep should return finite positive circles or explicit errors, with correct RMS for each circle | Both builds returned 998 fits, one `NoConvergence`, and one `DegenerateGeometry`. Maximum absolute RMS discrepancy divided by sample span was `4.76×10⁻¹⁶`. This sweep checked residuals and error handling. | Pass |

## GUI, build, and safety checks

| Check | Expected | Actual |
| --- | --- | --- |
| Native Windows Debug | Gray grid, blue selection, `G` renders a valid circle, invalid `g` preserves points without an overlay | Observed. Clicks between dots preserved the fit. |
| Native Debug state and resizing | Resize keeps the overlay aligned. Deselecting clears the stale circle. `C` clears the selection. | Observed after maximize, restore, deselection, and clear. |
| Build and Problem 1 regressions | All three targets compile and link. The full test suite passes. | Debug and Release Win32 each rebuilt with zero warnings and errors. Both passed **2,194/2,194**, including all **2,149** existing grid and raster checks. |
| Code inspection | Validated indices and numerical inputs, scoped ownership, restored draw state, and shared coordinate mapping | `GridLayout` handles threshold hits and reprojection. A single mask and optional circle own the view state. The fitter checks sample count, rank before back-substitution, and finite positive output. `Canvas` balances its drawing attribute saves and restores. The fitter uses bounded iterations and `O(n)` scratch space. |

Native Release GUI and the Problem 1 GUI were not rerun in Phase 6E. Both were exercised in Phase 6D. IDE F5, x64, and sanitizers were not run. [Earlier Windows observations](BUILD_REPORT.md)

## Closeout against the original brief

| Mandatory item | Evidence at closeout | Status |
| --- | --- | --- |
| Separate programs with a gray 20 × 20 grid | Both Release executables opened separately. The geometry suite checked each of the 400 positions. | Pass |
| Problem 1 unsnapped left-down center and radius updates while dragging | Fractional center and radius updates passed the callback harness. Native drag and release produced the expected completed circle. Continuous held-button preview remains untested in the native GUI. | Callback pass · native preview not tested |
| Problem 1 highlights representative points and draws the original circle and two bounds | Exact-mask and bound fixtures passed. Release showed blue marks, a thick blue circle, and two thin red bounds. The design documents the closed-cell and concentric-extrema interpretations. | Pass |
| Problem 1 resets for another draw | The second Release drag replaced the prior marks and circles. | Pass |
| Problem 2 toggles points between gray and blue | Selection passed in Release at closeout. Native Debug also verified deselection and clearing the stale result. | Pass |
| Problem 2 `G` fits the selection | Release fit the exact three-point case. The numerical suite and independent reference checks passed. The 13-point fixture still shows a better circle than the one production returns. | Control pass · fit quality open |
| Problem 2 `C` restores the original grid | Release cleared a visible fit and all marks. | Pass |

The final Win32 rebuilds had zero warnings and errors, and both geometry runs passed **2,194/2,194**. P2-01 and P2-02 remain open. The controlled budget check does not replace a maintained regression. IDE F5, sanitizers, and the native raster drag gaps were not rerun at closeout. [Final logs and executable links](BUILD_REPORT.md#phase-6-closeout-rerun) · [Problem 1 test evidence](PROBLEM1_TEST_REPORT.md)
