# User Guide

## Launch

Build the solution first (see `README.md`). Then start either program from File Explorer or a terminal. `glut32.dll` must sit next to the executable (the build puts it there).

```powershell
.\Assignment\Assignment\Release\bin\CircleRasterization.exe   # Problem 1
.\Assignment\CircleFit\Release\bin\BestFitCircle.exe          # Problem 2
```

Each opens a 400 × 400 window with a white background and a 20 × 20 grid of gray points, plus a console window. Start Problem 2 from a terminal if you want to read its messages. The window can be resized: the grid stays centered and square, and everything rescales.

## Problem 1: Circle Rasterization

1. **Press** the left mouse button where you want the circle's center. The center is exactly where you press, it is not moved to a grid point.
2. **Drag** with the button held. A thick blue circle follows the pointer; its radius is the distance from the center to the pointer.
3. **Release.** The preview becomes the final thick blue circle. The grid points that the circle passes through turn blue. Two thin red circles show the smallest and largest distance from the center to those blue points. If the two distances are equal, one red circle is drawn.
4. **Start again** by pressing the button anywhere. The previous circle, blue points and red circles disappear at once.

Notes:

- A circle that misses the whole grid, or encloses it, highlights nothing and shows no red circles.
- Resizing the window during a drag cancels that drag. Resizing after release keeps the result.
- A press outside the 20 × 20 area but inside the window is accepted as a center.

## Problem 2: Best-Fit Circle

1. **Click** a gray point to select it (blue). Click a blue point to deselect it. Clicks that are not close to a point do nothing.
2. Press **`G`** (or `g`) to draw the circle that best fits the selected points, in red. Select at least three points that do not lie on a line.
3. **Change the selection** after fitting: the red circle disappears when you click a point. Press `G` again for the new fit.
4. If no circle can be drawn, the selection stays and the console prints one of:

| Message | Meaning |
| --- | --- |
| Select at least three distinct points. | Fewer than three points |
| The selection does not resolve a circle. | Points on a straight line |
| The best fit is a straight line, not a finite circle. | Points are fit as well by a line (for example two full rows) |
| The circle could not be represented accurately. | Numerical range problem |
| The circle fit did not converge. | The search stopped without a result |

## Optional ellipse operation

Not available. The ellipse extra credit was not implemented, and neither program has an ellipse control.

## Reset and exit

| Program | Reset | Exit |
| --- | --- | --- |
| Problem 1 | Press the left button to begin a new circle | `Esc` |
| Problem 2 | `C` (or `c`) clears all selections and the circle | `Esc` |
