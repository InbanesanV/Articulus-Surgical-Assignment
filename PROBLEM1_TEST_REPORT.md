# Problem 1 test report

The original brief's mandatory behaviors are implemented. The ordinary draw-and-release workflow passed on Windows with the supplied GLUT. The active preview was verified through production callbacks with a stub Canvas. Its continuous redraw while the mouse button is held remains unverified in the native GUI.

The completed frame follows the brief's illustration by replacing the preview with the input circumference and its two concentric bounds. The finite closed-cell selection rule, exact tie inclusion, and minimum/maximum bound definitions are approved design decisions. [Original brief](_original/Assignment.zip) · [Rasterization design](RASTERIZATION_DESIGN.md)

## Build and deterministic geometry

Finalization reran MSBuild `Rebuild` and `GeometryTests.exe` for Debug and Release Win32. Fixture results below come from exact assertions in the suite. The additional oracle and callback harnesses were rerun from the Phase 5D test output. [Unit test source](Assignment/Tests/GeometryTests.cpp) · [Build command and environment](BUILD_REPORT.md)

| Test ID | Test condition | Expected result | Actual result | Status |
| --- | --- | --- | --- | --- |
| P1-B01 | Debug rebuild with the prior test window open | Build completes | Clean reported access denied and link failed with `LNK1104`. Closing the test window released the output. | Fail |
| P1-B02 | Debug rebuild after closing the test window | Exit 0, zero errors | Exit 0, zero warnings and errors | Pass |
| P1-B03 | Release rebuild | Exit 0, zero errors | Exit 0, zero warnings and errors | Pass |
| P1-B04 | Both deployed `glut32.dll` copies | Match supplied DLL | Both SHA-256 hashes matched | Pass |
| P1-G01 | Full headless suite, Debug and Release | Every assertion passes | 2,149/2,149 per configuration | Pass |
| P1-G02 | Grid and coordinate mapping | 400 unique positions, 19 uniform intervals per axis, accurate inverse mapping | Count, intervals, and on-grid and off-grid round trips passed, including small and wide viewports | Pass |
| P1-G03 | Sub-pitch circle at `(10,10)` and at `(10.5,10.5)` | Inside-only mask `{210}` with zero bounds. Outside-only mask `{210,211,230,231}` with equal bounds `√(1/2)` | Both exact masks and rounded bounds matched | Pass |
| P1-G04 | Radius zero on a point, at a shared corner, and outside the footprint | One cell, four cells, and an empty mask, respectively | All three masks and bound results matched | Pass |
| P1-G05 | Unit circle and radius `1.25` at `(10,10)` | Same eight neighbors with bounds `1` and `√2` | Both masks and rounded bounds matched | Pass |
| P1-G06 | Fractional side tangent, footprint tangent and adjacent near miss, radii either side of a corner | Include exact tangencies and distinguish the adjacent represented radii | All expected masks and bound results matched | Pass |
| P1-G07 | Partial clipping, wholly exterior circumference, and circumference enclosing the grid | Clipped mask `{180,200,220}` with bounds `1` and `√2`. Empty mask and absent bounds for exterior and enclosing cases | All three results matched | Pass |
| P1-G08 | Subnormal radii, radii near `DBL_MAX`, and very large tangencies | Match masks and finite bounds without floating-point square overflow or underflow changing classification | Exact masks and rounded bounds matched, including a finite empty case and coincident rounded bounds | Pass |
| P1-G09 | Halfway bound rounding and invalid input | Round ties to even. Reject negative radius, infinite radius, and NaN center | Both tie directions and all rejection cases passed | Pass |
| P1-G10 | Independent exact edge-intersection oracle on 142 circles | All masks and display radii agree | 56,800 cell decisions and 160 display-radius comparisons matched | Pass |

## Callbacks, rendering, and Windows GUI

The callback harness ran the production `RasterCanvas` handlers with drawing and viewport stubs. Native GUI observations are from Phases 5C, 5C.1, and 5D except the Debug exit check repeated at finalization. [Native build and launch](BUILD_REPORT.md) · [Independent review and defect reproductions](PROBLEM1_VERIFICATION.md)

| Test ID | Test condition | Expected result | Actual result | Status |
| --- | --- | --- | --- | --- |
| P1-I01 | Normal callbacks with stub Canvas | Off-grid press retains its coordinates. Motion updates the preview. Release uses its own position. Reset, zero radius, and resize transitions follow the design. | 13/13 checks passed. Preview radius was 50 px and release finalized at 60 px. Resize and reset results matched. | Pass |
| P1-I02 | Simulated missing left-up followed by right-button motion | Interrupted draft stops responding to motion | Preview radius changed from 40 to 60 px. A fresh valid left press recovered. | Fail |
| P1-I03 | Stroke arithmetic for synthetic pixel center `(-1e17,200)`, radius `1e17`, and width `3` | Stroke edges remain separated at a visible arc | Both edge radii rounded to `1e17`, collapsing the strip. Arithmetic reproduction only. | Fail |
| P1-W01 | Native startup and ordinary drag/release in Debug and Release | Single gray grid, then blue highlights and thick blue circle with two thin red bounds | Both builds displayed the grid and completed styled overlays | Pass |
| P1-W02 | Native Debug redraw, reset, and off-client release | New draw replaces earlier highlights. Title-bar release completes the clipped circle. Maximize preserves completed geometry. | All three behaviors observed | Pass |
| P1-W03 | Native Debug empty selection and right-click | Valid empty selection has no red bounds. Right-click preserves the result. | Both behaviors observed in Phase 5C | Pass |
| P1-W04 | Escape in the previous native Debug test instance | Application window closes | Window closed and the Debug rebuild could overwrite the output | Pass |
| P1-W05 | Native preview while holding left drag | Preview follows pointer before release | Continuous preview verified in the callback harness only | Not Tested |
| P1-W06 | Native resize during an active drag | Cancel draft on a dimension change and ignore its late release | Verified in the callback harness only | Not Tested |
| P1-W07 | Native release beyond the top-level window and actual capture loss | Delivered release finalizes the circle. Capture loss cancels an interrupted draw. | Title-bar release was exercised. Beyond-window delivery and actual capture loss remain unverified. | Not Tested |
| P1-W08 | Visual Studio IDE F5 | Problem 1 starts through the debugger | IDE sign-in blocked the attempt. Direct launches succeeded. | Not Tested |

No sanitizer run was performed. The recovered linker failure is separate from the two open defects. The reported Low stroke defect concerns synthetic magnitudes beyond the Windows input exercised here.
