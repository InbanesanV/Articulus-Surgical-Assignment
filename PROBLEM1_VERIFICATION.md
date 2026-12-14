# Phase 5D · Problem 1 verification

**Verdict** — The rasterizer and ordinary Windows drawing workflow passed the checks below. The review found one Medium input-state defect and one Low rendering defect. No Critical or High defects were identified. Production source was left unchanged.

The review compared the original brief with the approved architecture, rasterization design, and current source. Visual Studio Community 2026 rebuilt the solution with MSVC 19.52, C++17, toolset `v145`, Windows SDK `10.0.26100.0`, and the bundled Win32 GLUT dependency. [Original archive](_original/Assignment.zip) · [Architecture](ARCHITECTURE.md) · [Rasterization design](RASTERIZATION_DESIGN.md) · [Build environment and earlier GUI checks](BUILD_REPORT.md)

## Findings

### Medium · A missing left-button release leaves the draft active

- **Evidence.** `onMouseButton` ignores other buttons. `onMouseMotion` updates any active draft, and neither callback detects cancellation when a left-button release is lost. [RasterCanvas::onMouseButton and onMouseMotion](Assignment/Assignment/RasterCanvas.cpp#L44)
- **Reproduce.** In the callback harness, send left-down at `(220, 200)` and motion to `(260, 200)`. Omit left-up to simulate lost capture. Send right-down and motion at `(280, 200)`. The preview radius grows from 40 to 60 pixels. Native capture loss was untested.
- **Impact.** The unfinished preview can persist or respond to a later drag. A new valid left press or a size change replaces or cancels the draft.
- **Correction.** Handle capture loss or deactivation at the Windows/GLUT input boundary and cancel the draft. Preserve normal captured release outside the client area and add a regression test.

### Low · A very large synthetic circle can lose its stroke width

- **Evidence.** `drawCirclePx` computes the stroke edges as two floating-point radii before forming vertices. [Canvas::drawCirclePx](Assignment/Assignment/Canvas.cpp#L66)
- **Reproduce.** With a 400 × 400 viewport, evaluate the stroke math for center `(-1e17, 200)`, radius `1e17`, and width `3`. The centerline intersects the viewport. Both `radius ± 1.5` evaluate to `1e17` in binary64, so each triangle-strip vertex pair coincides. This was reproduced arithmetically.
- **Impact.** The thick blue stroke can disappear for synthetic coordinates at this scale. This was outside the tested Windows mouse range.
- **Correction.** If the renderer needs to support these magnitudes, compute visible centerline vertices in viewport-local coordinates and apply stroke-width offsets there. Add a regression for a visible near-tangent arc.

## Verification

| Check | Expected | Actual |
| --- | --- | --- |
| MSBuild `Rebuild`, Debug and Release Win32 | Both exit successfully | Both exited 0 with zero warnings and errors |
| `GeometryTests.exe`, each configuration | Full suite passes | 2,149/2,149 per configuration, including zero radius, off-grid centers, exact tangencies, empty and clipped results, extreme radii, and nonfinite input |
| Independent exact edge-intersection oracle | Production masks and rounded radial bounds match | 56,800 cell memberships across 142 circles and 160 display-radius comparisons matched |
| Headless `RasterCanvas` callback harness | Normal draw, reset, and resize transitions match the design | 13/13 checks passed. Simulated missing release reproduced the Medium finding separately. |
| Native Windows Debug GUI | A new drag clears old highlights, completes at the title bar, and preserves the result when maximized | Observed clipped blue circle, blue marks, two thin red bounds, and the same completed result after maximize |

Source inspection confirmed a `20 × 20` grid with 19 intervals per axis, deterministic closed-cell intersection without duplicate indices, and concentric bounds from the nearest and farthest highlighted points. Empty masks omit red bounds. Binary64 coordinates stay in logical grid units through resize. At fixed binary64 precision, the rasterizer visits 400 cells in `O(N)` time with `O(1)` working space plus an `N`-bit mask. The rendering path balances OpenGL attribute saves and restores and swaps once per frame. [Rasterizer](Assignment/Shared/CircleRasterizer.cpp#L246) · [Display and input](Assignment/Assignment/RasterCanvas.cpp)

**Untested in the native GUI this phase** — Held-button preview, resize during drag, actual capture loss, release beyond the top-level window, and Release configuration. Headless callback tests used a stub Canvas. No sanitizer run was performed.
