# Software Design

## 1. Architecture

```
            +---------------------------+      +---------------------------+
            |  RasterMain.cpp (main)    |      |  CircleFit/main.cpp (main)|
            +-------------+-------------+      +-------------+-------------+
                          | Canvas::run                      | Canvas::run
                          v                                  v
 +----------------------------------+     +----------------------------------+
 | RasterCanvas        (Problem 1)  |     | CircleFitCanvas     (Problem 2)  |
 |  state: monostate|Draft|Completed|     |  state: GridMask, optional Circle|
 +-----------+-----------+----------+     +-----------+-----------+----------+
             | derives   | uses                       | derives   | uses
             v           v                            v           v
 +-----------------+  +------------------------------------------------------+
 | Canvas          |  | Shared/  (no GLUT, no OpenGL)                        |
 | window, GLUT    |  |  Geometry.h   Point2D, Circle                        |
 | callbacks, GL   |  |  Grid.h/.cpp  GridMask, GridLayout (coordinates, hit)|
 | drawing         |  |  GridDrawing.h  drawGrid, colors                     |
 +-----------------+  |  CircleRasterizer.h/.cpp  rasterizeCircle            |
                      |  CircleFit.h/.cpp         fitCircle                  |
                      +------------------------------------------------------+
```

The two programs share `Canvas` and `Shared/` but not each other: `Assignment.vcxproj` compiles `RasterCanvas` and the rasterizer, `CircleFit.vcxproj` compiles `CircleFitCanvas` and the fitter. Neither references the test projects.

## 2. Components

| Component | Responsibility | Depends on |
| --- | --- | --- |
| `Canvas` (supplied skeleton, extended) | Owns the single window. Registers the GLUT callbacks, keeps the window size, sets the projection, provides `refresh`, `clear`, `swapBuffers`, `drawPointPx`, `drawCirclePx`. Virtual hooks: `display`, `onMouseButton`, `onMouseMotion`, `onKeyboard`, `onResize` | GLUT, OpenGL |
| `RasterCanvas` | Problem 1 event handling and drawing. Turns mouse events into a circle in grid units, calls `rasterizeCircle`, draws the result | `Canvas`, `Grid`, `CircleRasterizer`, `GridDrawing` |
| `CircleFitCanvas` | Problem 2 event handling and drawing. Toggles selection, calls `fitCircle` on `G`, prints errors | `Canvas`, `Grid`, `CircleFit`, `GridDrawing` |
| `GridLayout` | The only place that converts between pixels and grid units. Also the dot size and click tolerance | `Geometry` |
| `GridMask` helpers | 400-bit selection set, indexed row-major (`index = row·20 + column`) | `Geometry` |
| `drawGrid`, `Rgb` constants | Draw all 400 points through a callback, and define the three colors used | `Grid` |
| `rasterizeCircle` | Pure function: circle in grid units → highlighted mask and radial bounds | `Grid` |
| `fitCircle` | Pure function: points in any units → circle and RMS, or a `FitError` | `Geometry` |

**Design decisions**

- *Canvas space and grid space stay separate.* The canvases handle pixels, `GridLayout` converts, and the math modules see grid units only. `Canvas` includes no grid or geometry header.
- *Math modules return values and never print or draw.* Failures are `std::optional` or a `FitError`; the canvas chooses the message.
- *A virtual `Canvas` subclass per program,* not one program with a mode switch, because the brief asks for two programs.
- *`std::variant` for the Problem 1 state,* so that "no circle", "being dragged" and "finished" cannot be mixed up.

## 3. Mathematical module independence

`Shared/` includes only the standard library. `CircleRasterizer.cpp` and `CircleFit.cpp` do not include each other, and `CircleFit` does not use the grid at all (it fits any `std::vector<Point2D>`). Because no window is needed, all geometry is tested by ordinary console programs (`GeometryTests`, `ExpandedTests`, `SolverTests`). `CanvasTests` replaces the `Canvas` drawing members with a recording stub, so the event handlers also run without OpenGL.

## 4. Coordinate transformations

`GridLayout(width, height)` for a window of `width × height` pixels:

```
pitch  = min(width, height) / 21                      (20 points = 19 gaps, plus a margin of one gap each side)
origin = ((width  − 1 − 19·pitch) / 2,
          (height − 1 − 19·pitch) / 2)                (pixel position of grid point (0,0))
toPixel(g) = origin + g · pitch                       toGrid(p) = (p − origin) / pitch
```

- Grid and canvas both have **y pointing down**, so the transform has no flip. A non-square window leaves equal margins on the long side, and the grid stays square.
- `toGrid` keeps positions outside the grid (a center may be anywhere in the window).
- Drawing converts once more. `Canvas` sets `gluOrtho2D(0, w, 0, h)` (y up), so `drawPointPx` and `drawCirclePx` place a pixel `(x, y)` at `(x + 0.5, h − y − 0.5)`, the center of that pixel.
- Dot diameter is `min(10, 0.6·pitch)` pixels. A click selects the nearest point if it is within `min(0.4·pitch, diameter/2 + 2)` pixels of it.

## 5. Application state

**Problem 1** (`RasterCanvas::state_`)

| State | Holds | Entered when |
| --- | --- | --- |
| `monostate` | nothing | start; a draft is cancelled; a release fails |
| `Draft` | circle (center, current radius), window size at press | left button down inside the window |
| `Completed` | the circle and its `RasterizationResult` | left button up with a valid result |

Left-down always replaces the state, which is how a new drag resets the grid. A resize that changes the window size while a `Draft` exists cancels it. A `Completed` circle is stored in grid units, so it is simply redrawn after a resize.

**Problem 2** (`CircleFitCanvas`): `selected_` is the 400-bit `GridMask`, `fit_` is an optional circle. A valid click toggles one bit and clears `fit_`. `G` sets or clears `fit_`. `C` resets both.

## 6. Event handling

| GLUT callback | `Canvas` | `RasterCanvas` | `CircleFitCanvas` |
| --- | --- | --- | --- |
| Mouse button | forwards | left down: new `Draft` (center = `toGrid(pixel)`). Left up: finish draft, rasterize | left down: `hitTest`, toggle, clear fit |
| Mouse motion (button held) | forwards | update draft radius = distance from center to pointer, in grid units | not used |
| Keyboard | forwards | `Esc` exits | `Esc` exits, `G`/`g` fit, `C`/`c` clear |
| Reshape | sets viewport and projection, calls `onResize`, refresh | cancel draft if size changed | not used |
| Display | calls `display()` if the window is non-empty | draws | draws |

Only the left button is handled. Right and middle buttons are ignored.

## 7. Rendering lifecycle

1. `main` calls `glutInit`, then `Canvas::run(std::make_unique<…Canvas>(), 400, 400, title)`.
2. `run` stores the canvas as the single instance, creates a double-buffered RGBA window, enables smoothing, registers the callbacks and calls `glutMainLoop`.
3. An event handler changes state and calls `refresh()`, which asks GLUT for a redraw.
4. `display()`: `clear()`, draw (below), `swapBuffers()`.

Draw order: Problem 1 draws the grid points, then the thick blue circle (3 px), then the red inner and outer circles (1 px). Problem 2 draws the red circle (2 px) first and the points on top. Circles are drawn as clipped, tessellated strokes: the arc is cut at the window sides first so a very large radius costs a bounded number of segments.

## 8. Maintenance notes

- Constants have names in one place: layout numbers in `Grid.cpp`, colors in `GridDrawing.h`, tolerances at the top of `CircleFit.cpp`.
- The only global state is the `Canvas::_instance` singleton from the skeleton.
- Not covered by an automated test: `Canvas::drawCirclePx` and the OpenGL calls themselves (pixels are not checked).
