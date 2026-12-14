# GUI Test Checklist (Phase 8D)

**Status of every row below: NOT YET OBSERVED.** No interactive GUI test has been performed in this phase. The only direct observation in Phase 8D is that each executable starts and opens a window (see "Launch smoke check" in `PROJECT_STATE.md`). Tick a row only after you have seen it yourself, and write the date and configuration next to it.

## Executables (Win32, x86 GLUT)

| App | Debug | Release | Window title | Initial size |
| --- | --- | --- | --- | --- |
| Problem 1, circle rasterization | `Assignment\Assignment\Debug\bin\CircleRasterization.exe` | `Assignment\Assignment\Release\bin\CircleRasterization.exe` | Circle Rasterization | 400 x 400 |
| Problem 2, best-fit circle | `Assignment\CircleFit\Debug\bin\BestFitCircle.exe` | `Assignment\CircleFit\Release\bin\BestFitCircle.exe` | Best-Fit Circle | 400 x 400 |
| Original starter (not part of the submission) | `Assignment\Debug\Assignment.exe` | `Assignment\Release\Assignment.exe` | n/a | n/a |

Each folder holds `glut32.dll` next to its executable. Paths are relative to the repository root. Launch from PowerShell:

```powershell
Start-Process .\Assignment\Assignment\Release\bin\CircleRasterization.exe
Start-Process .\Assignment\CircleFit\Release\bin\BestFitCircle.exe
```

Run every section once in Release and once in Debug. **Esc** closes either window. Error text from Problem 2 goes to the console's stderr, so for those rows start it from a terminal (`.\Assignment\CircleFit\Release\bin\BestFitCircle.exe`) and watch the terminal.

Colors: grid points gray `(127,127,127)`, selected points and the original circle blue `(0,0,255)`, fit and bound circles red `(220,0,0)`.

## Problem 1: Circle Rasterization

| # | Steps | Expected | Result |
| --- | --- | --- | --- |
| 1.1 | Launch. | 20 x 20 grid of gray dots, centered, equal spacing both ways, no circle. | [ ] |
| 1.2 | Press the left button at a spot **between** dots and hold. | Nothing snaps to a dot. The center is exactly where you pressed. | [ ] |
| 1.3 | Keep holding and move the mouse in a slow circle around the press point. | A thick (about 3 px) blue circle centered on the press point follows the pointer. Its radius equals the pointer's distance from the center. No dots change color yet. | [ ] |
| 1.4 | Release on a spot not on a dot. | Preview is replaced by the final thick blue circle through the release point. Dots whose cell the circle crosses turn blue. Two thin red circles appear, concentric with it: one inside, one outside. | [ ] |
| 1.5 | Judge the red circles. | The inner one touches the nearest-center end of the blue dots and the outer one the farthest. Every blue dot lies between them. If both radii coincide, only one red circle shows. | [ ] |
| 1.6 | Press and release in the same spot (radius 0). | Either one blue dot (the cell containing the press point) with no visible circle, or no change. Record which. It must not crash. | [ ] |
| 1.7 | Start a new drag after a completed circle. | The old circle, blue dots and red circles vanish as soon as the new drag starts. | [ ] |
| 1.8 | Drag a very large circle that leaves the window, release inside. | Circle is clipped by the window edge. Dots still highlight correctly. No crash or hang. | [ ] |
| 1.9 | Press near the window edge, outside the grid but inside the window. | A center is accepted at that unsnapped position. Record the behaviour. | [ ] |
| 1.10 | Complete a circle, then resize the window wider, taller, and very small. | The grid stays centered and square. The circle, highlighted dots and red circles rescale together with it. | [ ] |
| 1.11 | Resize while holding the button mid-drag. | The draft is discarded when the size changes. Record what you see on release. | [ ] |
| 1.12 | Hold, move the pointer **outside** the window, release there. | Known unverified case (defect A-05). Record whether the draft finishes, vanishes or stays stuck. A stuck preview that follows the next mouse movement is the known problem. | [ ] |
| 1.13 | Esc. | Window closes. | [ ] |

## Problem 2: Best-Fit Circle

| # | Steps | Expected | Result |
| --- | --- | --- | --- |
| 2.1 | Launch from a terminal. | 20 x 20 gray grid, nothing selected, no circle. | [ ] |
| 2.2 | Left-click one dot. | It turns blue. | [ ] |
| 2.3 | Click the same dot again. | It returns to gray (deselect). | [ ] |
| 2.4 | Click in empty space between dots, in the margin, and just outside the dot's edge. | Nothing changes. Clicks further than the dot's hit radius are rejected. Right and middle clicks do nothing. | [ ] |
| 2.5 | Select 1 dot and press **G**. | No circle. Terminal prints a "Circle fit unavailable" message about too few points. Dots stay selected. | [ ] |
| 2.6 | Select 2 dots, press **G**. | Same: no circle, message, dots stay. | [ ] |
| 2.7 | Select 3 or more dots in a straight line (row, column or diagonal), press **G**. | No circle, a collinear-input message, dots stay. | [ ] |
| 2.8 | Select 4 dots at the corners of a square (for example columns 5 and 14, rows 5 and 14), press **G**. | A thin red circle passing through all four dots. | [ ] |
| 2.9 | Select 8 or more dots roughly on a ring with some irregular ones, press **G**. | A red circle that follows the ring closely. Not required to touch every dot. | [ ] |
| 2.10 | With a circle shown, click one more dot. | The red circle disappears at once (fit invalidated). The new dot is blue. | [ ] |
| 2.11 | Press **G** again, deselect a dot, press **G** again, repeat 3 times. | Each **G** draws a circle for the current selection. Same selection gives the same circle. | [ ] |
| 2.12 | Press **g** (lowercase). | Same as **G**. | [ ] |
| 2.13 | With a circle and selections, press **C**. | Circle and all blue dots clear. Grid back to all gray. **c** does the same. | [ ] |
| 2.14 | Press **C**, then **G** with nothing selected. | No circle, "too few points" message, no crash. | [ ] |
| 2.15 | Fit a circle, resize wide, tall, very small. | Dots, selections and red circle rescale together, grid stays centered. Circle still passes through the same dots. | [ ] |
| 2.16 | Select all 400 dots (click each) and press **G**. | A circle appears or a clear error is printed. No crash or freeze. Optional, slow to do by hand. | [ ] |
| 2.17 | Esc. | Window closes. | [ ] |

## Extra Credit: Ellipse

The project is submitted **mandatory-only** (decision A-01, Phase 8C). No ellipse source, controls, executable or tests exist, so ellipse rows cannot be run. They are listed so the gap is explicit, not hidden.

| # | Item | Status |
| --- | --- | --- |
| E.1 | Ellipse generation controls | Not implemented. Nothing to test. |
| E.2 | Horizontal, vertical and rotated ellipse fitting | Not implemented. |
| E.3 | Degenerate ellipse input handling | Not implemented. |

What can be checked: pressing any key other than G, C or Esc in `BestFitCircle.exe` does nothing.

| # | Steps | Expected | Result |
| --- | --- | --- | --- |
| E.4 | Press **E**, **e**, **R**, letters and digits in `BestFitCircle.exe` and `CircleRasterization.exe`. | No effect on either app. No ellipse appears. | [ ] |

## Circle-fitting regression protection (GUI side)

These confirm the Phase 8C fit change did not alter visible behaviour. The 17-point case is checked numerically by `ExpandedTests` (F-13b, RMS 2.67306980). GUI checks only compare shapes.

| # | Steps | Expected | Result |
| --- | --- | --- | --- |
| R.1 | Re-run 2.8 and 2.9 in Release and Debug. | Same circle in both configurations. | [ ] |
| R.2 | Select 12 or more dots forming an arc (about a quarter of a ring), press **G**. | A circle through the arc without a wildly large radius. | [ ] |
| R.3 | Select the same dots twice with an **G**, **C**, reselect cycle. | Identical circle each time. | [ ] |

## Automated counterpart

The callback logic behind most rows (mouse down, move, up, resize, key, selection toggling) is exercised headlessly by `CanvasTests` (26 checks). It does not render, so it cannot confirm colors, line thickness, clipping or window behaviour. Those need the manual rows above.
