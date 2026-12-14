# Articulus Surgical C++ Assignment — Approved Architecture

**Status.** Final for Phase 3 and approved at design level. The Phase 2 starter build is the verified baseline. The interfaces, file layout, and acceptance tests below were written as planned work; they are now implemented, and [PROJECT_STATE.md](PROJECT_STATE.md) records what was built and verified. [Independent review](ARCHITECTURE_REVIEW.md)

## Requirements and interpretation

- **Problem 1.** One window opens with a gray 20 × 20 grid. Left-down sets an unsnapped center, motion previews the radius, and release replaces the preview with a thick blue user circle, blue representative points, and thin red inner and outer circles where bounds exist. The next valid drag clears the previous result.
- **Problem 2.** A separate executable shows the same grid. Left-down on a point toggles that point once. `G` shows a best-fit circle for the current selection. `C` clears the selection and overlay.
- **Extra credit.** A third executable may reuse the fit interaction for an ellipse once both mandatory targets pass. The company also expects independently authored code, efficient algorithms, and documentation that explains the decisions. [Original brief](_original/Assignment.zip)
- **Design choices.** Red bounds share the user center, selection is restricted to the finite grid footprint, and ties on cell edges are included. The fit target accepts lowercase `g`/`c` as well. A successful toggle invalidates the previous fit. A resize preserves completed shapes and marks and cancels an active drag. Both apps retain the starter's `Esc` exit.

## Module responsibilities and ownership

```mermaid
flowchart TD
    P1["Raster app"] --> Adapter["Canvas GLUT adapter"]
    P2["Circle fit app"] --> Adapter
    P1 --> View["Stateless grid drawing"]
    P2 --> View
    P1 --> Raster["Pure circle rasterization"]
    P2 --> Fit["Pure circle fitting"]
    View --> Grid["Grid layout and indices"]
    Raster --> Grid
    Raster --> Geometry["Geometry values"]
    Fit --> Geometry
    Grid --> Geometry
    Adapter --> GLUT["Bundled GLUT and SDK OpenGL"]
```

Arrows indicate source dependencies. The core uses only the standard library. `Canvas` draws with scalar pixel coordinates and stays independent of grid and geometry headers. The stateless grid drawing function takes a layout, a mask, and a point-drawing callable supplied by the concrete canvas. It derives positions by index and changes no application state. App-specific painting and key handling stay in their respective canvases.

```mermaid
classDiagram
    class Canvas {
        +run(owner, width, height, title)
        +display()
        +onMouseButton(button, state, x, y)
        +onMouseMotion(x, y)
        +onKeyboard(key, x, y)
        #onResize(width, height)
    }
    class MyCanvas
    class RasterCanvas {
        -RasterState state
    }
    class CircleFitCanvas {
        -GridMask selected
        -optional~Circle~ fit
    }
    class GridLayout {
        -double pitchPx
        -Point2D originPx
        +toGrid(pixel)
        +toPixel(grid)
        +hitTest(pixel)
    }
    Canvas <|-- MyCanvas
    Canvas <|-- RasterCanvas
    Canvas <|-- CircleFitCanvas
    RasterCanvas ..> GridLayout : derives from viewport
    CircleFitCanvas ..> GridLayout : derives from viewport
```

| Class or module | Planned interface and responsibility |
| --- | --- |
| `Canvas` | Keep the starter's buffer swap, clear, projection, and legacy demo draw helpers. Expose one consuming `run(std::unique_ptr<Canvas>, width, height, title)`, after `glutInit`. Validate a nonnull owner and reject a second start before changing the active instance. Keep the owning slot and window creation private. New public `onMouseMotion` and protected `onResize` hooks default to no action. Add fractional point and circle drawing for the assignment views. |
| `RasterCanvas` | Own `RasterState = variant<Idle, Draft, CompletedRaster>`. A draft holds the unsnapped center and current radius. A completed record owns the input circle and the full raster result, including its only highlight mask. Idle and draft draw the grid gray. |
| `CircleFitCanvas` | Own one `GridMask selected` and one `optional<Circle> fit`. Build a local sample list from marked indices on `G` and assign the fit after validation. On failure keep the selected points, clear the overlay, and log the reason. `C` clears both fields. |
| `GridLayout` and grid values | `Point2D` has two doubles. `GridMask` is `bitset<400>`. A row-major index maps to `(col, row)` in logical grid units. Each input or display derives a `GridLayout` from the current Canvas dimensions. `toGrid(Point2D px)` returns an optional point so invalid viewports and nonfinite results are rejected. `toPixel(Point2D grid)` returns `Point2D`, `lengthToPixel(double)` returns a pixel length, and `hitTest(Point2D px)` returns an optional grid index. |
| Grid drawing | `drawGrid(layout, mask, drawPoint)` derives each center and calls the view's point-drawing function. It owns no state. |
| Geometry results | `Circle` owns a center and radius in grid units. `rasterizeCircle(Circle)` returns an optional `RasterizationResult` with a mask and optional inner/outer distances. An absent result means invalid input. An empty mask is valid and has no bounds. The implemented `fitCircle(samples)` returns either `FittingResult` with a circle and radial RMS or `FitError` for insufficient locations, nonfinite data, degeneracy, numerical range, or nonconvergence. Functions borrow inputs for the call and return values. |

## Event and rendering contracts

```mermaid
sequenceDiagram
    participant Main
    participant Canvas
    participant GLUT
    participant App
    Main->>GLUT: Initialize GLUT
    Main->>Canvas: Transfer one derived canvas owner
    Canvas->>GLUT: Create context
    Canvas->>Canvas: Bind owner and initialize viewport and projection
    Canvas->>GLUT: Register callbacks and enter loop
    GLUT->>Canvas: Display, reshape, or input callback
    Canvas->>App: Forward event to active view
    App->>Canvas: Request redisplay after mutation
    GLUT->>App: Display via Canvas
    App->>Canvas: Clear, draw grid and overlay, swap
```

- Use the callback calling convention from the bundled header. Check signed reshape dimensions before any unsigned conversion. Update dimensions and the valid projection before notifying the view. On zero dimensions, skip the orthographic setup and suppress assignment drawing and pointer mapping until a valid reshape. Destructors release C++ state and make no GL calls during process teardown.
- **Raster sequence.** Valid left-down replaces any state with a zero-radius draft. Motion updates the draft from the current cursor. Left-up finalizes from the release coordinates even when they differ from the last motion event. Release with no draft has no effect. Invalid release cancels the draft. A viewport size change cancels a draft, and a fresh left-down always recovers from an interrupted gesture. Verify outside-window button-up delivery on the actual DLL.
- **Fit sequence.** A successful left-down hit toggles the bit and clears an old fit. Background clicks and button-up leave state alone. `G` fits the current sample list and refreshes. `C` clears and refreshes. The display callback reads state and never recomputes a fit or raster result.

```mermaid
sequenceDiagram
    participant Input as GLUT via Canvas
    participant Raster as RasterCanvas
    participant Core as Pure rasterizer
    Input->>Raster: Valid left-down starts a zero-radius draft
    Input->>Raster: Drag updates preview and requests redraw
    alt Valid left-up during draft
        Input->>Raster: Release at final cursor position
        Raster->>Core: Evaluate the final logical circle
        Core-->>Raster: Mask and optional radial bounds
        Raster->>Raster: Store the complete result and request redraw
    else Resize or invalid release during draft
        Input->>Raster: Cancel draft and request redraw
    end
```

```mermaid
sequenceDiagram
    participant Input as GLUT via Canvas
    participant Fit as CircleFitCanvas
    participant Core as Pure circle fitter
    Input->>Fit: Left-down on grid point
    Fit->>Fit: Toggle bit, clear stale fit, request redraw
    Input->>Fit: G
    Fit->>Core: Fit current marked grid positions
    Core-->>Fit: Circle or error status
    Fit->>Fit: Update overlay and request redraw
    Input->>Fit: C
    Fit->>Fit: Clear mask and overlay, request redraw
```

Pixel-center coordinates use `[0, width−1] × [0, height−1]` with Y down and one uniform pitch `min(width, height) / 21`. Center the `19 × pitch` span within these bounds. Map the paint and hit-test paths from that same layout. Convert to GL once at the drawing boundary using `(x + 0.5, height − y − 0.5)` and retain doubles through mapping. The legacy demo helpers keep their existing behavior. The hit radius is `min(0.4 × pitch, dotDiameter/2 + 2 px)`, with `dotDiameter = min(10 px, 0.6 × pitch)` before OpenGL's size limits. The hit radius is below half a pitch. Tiny positive viewports can show overlapping dots.

Paint gray and blue dots from the current mask. Draw the user circle as a filled blue ring of specified pixel thickness, using a triangle strip around the same centerline. Draw the thin red bounds afterward so nearby outlines stay visible. At zero radius draw a marker. Restore changed GL state. Adapt sampling to the projected radius and check approximation on large visible arcs. Coincident bounds can overlap. The width policy stays within the supplied OpenGL API. [Windows OpenGL line widths](https://learn.microsoft.com/en-us/windows/win32/opengl/gllinewidth)

## Core algorithms and failure policy

**Rasterization.** Each grid center has a closed unit square. The minimum distance from the circle center is the clamped nearest position, and the maximum comes from the farthest corner. Mark the center when the input radius falls in that distance interval. Use finite, overflow-aware distance calculations and a floating-point boundary tolerance. Scan distances to the marked centers in the same pass to obtain concentric inner and outer radii. Reject a nonfinite center, nonfinite or negative radius, or unrepresentable distance. Zero radius selects the cell or tied cells containing the center. The finite union of squares clips selection beyond the grid. Cost is one pass over 400 points.

**Best-fit circle.** Minimize the sum of squared radial residuals. Center and scale finite samples and require three distinct locations with adequate geometric rank. Use a rank-revealing QR solve for an algebraic seed. For any center, the least-squares radius is the mean sample distance. Eliminate that variable and refine the two center coordinates with bounded, damped Gauss–Newton and a decreasing-objective acceptance rule. Require convergence under scale-relative criteria and check the **undamped** model for numerical rank. Skip a singular trial centered exactly on a sample, or report nonconvergence when no admissible trial can be evaluated.

Near a line, the radial error of circles with centers receding from the data approaches orthogonal line error. The solver checks each candidate against the line limit. Unless the validated primary meets the normalized RMS floor, it compares that candidate with converged fits from the two line-normal starts, the centroid, and eight ring starts (Phase 8C), replacing the incumbent only when a challenger is better by more than the `256ε` noise floor. It returns the lowest admissible rounded-output RMS or a fit error if none passes. The bounded search can still miss a better local minimum. [Implemented fitting design](CIRCLE_FITTING_DESIGN.md)

**Optional ellipse.** Keep ellipse types, result handling, rendering, and the solver in the optional target. Reuse the grid/key interaction at the view boundary. Require at least five distinct points with sufficient conic design rank and recover finite positive semiaxes. A normalized constrained algebraic ellipse fit is a candidate, subject to its own numeric gate. Its objective must be stated in the documentation. [Direct least-squares ellipse paper](https://www.microsoft.com/en-us/research/publication/direct-least-squares-fitting-of-ellipses/)

Phase 7 closed with the optional target deferred. The closeout records the candidate design and missing implementation and verification artifacts. [Ellipse design status](ELLIPSE_FITTING_DESIGN.md)

## Project layout and implementation dependency order

```text
Assignment/
  Assignment.sln
  Assignment/       existing x86 project, becomes CircleRasterization
    Canvas.*         shared starter GLUT adapter
    main.cpp, MyCanvas.*   original demo entry and view; removed in Phase 9 (unused, see baseline commit cc5bdb4)
    RasterMain.cpp, RasterCanvas.*
    glut.h, glut32.lib, glut32.dll
  CircleFit/        BestFitCircle project, entry point and CircleFitCanvas
  Shared/
    Geometry.h, Grid.h, Grid.cpp, GridDrawing.h
    CircleRasterizer.h, CircleRasterizer.cpp
    CircleFit.h, CircleFit.cpp
  Tests/
    GeometryTests.vcxproj, GeometryTests.cpp
  [EllipseFitApp/]  optional separate executable and solver
```

Keep `Debug|Win32` and `Release|Win32` with `v145` and explicit C++17. Retain `GLUT_DISABLE_ATEXIT_HACK` and the x86 import library. Use `NOMINMAX` at the Windows boundary where standard min/max functions are used. Share source by project-relative paths and compile one entry point per executable. Keep build products and GLUT DLL copies in project-local output directories. The SDK OpenGL libraries remain inherited from the verified configuration. [MSVC language modes](https://learn.microsoft.com/en-us/cpp/build/reference/std-specify-language-standard-version)

1. **Core values and grid.** Add logical indices, mask, coordinate layout, and headless checks for centered mapping, hit testing, and resize.
2. **GLUT adapter.** Add explicit startup ownership, reshape/drag forwarding, and fractional drawing. Build and run the original demo against the adapted framework before changing its compile list.
3. **Mandatory app shells.** Set up the two Win32 executable targets and DLL placement. Verify each opens a gray 400-point grid. Establish the shared draw routine and per-app state.
4. **Raster workflow.** Implement and test the pure cell rule, then connect drag, release, reset, and completed rendering.
5. **Circle-fit workflow.** Implement and test the pure solver, then connect selection, `G`, `C`, errors, and fit rendering.
6. **Mandatory verification and documentation.** Run both configurations and both actual UI paths. Document the chosen criteria, limitations, controls, and reproducible build/run steps. Attempt the isolated ellipse only after these gates pass.

## Known risks and assumptions

| Risk or assumption | How it will be checked |
| --- | --- |
| The release illustration governs the completed frame. The finite square-cell rule, concentric extrema, treatment of ties, and geometric fit objective are design decisions where the brief leaves details open. | Compare the completed view with the supplied illustration and document the selected criteria. |
| Outside-window release behavior is pending verification on the supplied GLUT runtime. Tiny viewports can overlap dots, and coincident bounds can overlap each other. | Exercise outside release, recovery on the next press, resize, and the visible distinction between thick and thin strokes. |
| Rank and convergence tolerances for the circle fit remain open. Near-linear samples can give very large radii, and a local solver can miss a better fit. | Use independent numerical fixtures to establish tolerances and test rejection of unstable fits. |
| The Phase 2 builds cover the original starter. Compatibility of the proposed C++17 targets and DLL deployment still needs clean builds and launches. | Check each executable independently in both Win32 configurations. |
| The ellipse is contingent on a stable solver and passing mandatory regressions. | Keep the optional code and target isolated until those conditions are met. |

## Implementation acceptance tests

| Area | Planned evidence |
| --- | --- |
| Build and dependencies | Clean-build both Win32 configurations. Launch both executables independently from their output directories. Verify the bundled DLL loads and the adapted original demo retains its behavior. |
| Grid and resize | Test 400 initial gray points, no out-of-range indices, round-trip mapping at noninteger pitch, square and wide viewports, click alignment, tiny positive and zero dimensions, and retained completed geometry across resize. |
| Raster | Use an independently specified expected mask for a small circle, exact boundary ties, off-grid center, zero radius at `(2.5, 3.5)`, and empty/clipped cases. Verify no rounding of the center, min/max radii, a missed final motion event, release past the window edge, cancel on resize, and second-drag reset. Inspect wide blue vs thin red strokes. |
| Fit | Verify exact three-point and symmetric four-point circles, noisy data against an independent geometric reference and convergence tolerance, translation and scale, duplicates, insufficient and collinear samples, a nearly linear high-radius case, and nonfinite input. Confirm hit, miss, retry, toggle invalidation, and clear in the UI. |
| Optional | If attempted, verify exact rotated, nearly circular, noisy, and degenerate inputs. Re-run the mandatory tests with the optional project excluded. |
