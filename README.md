# Circle Rasterization and Best-Fit Circle

Two separate Windows programs for the C++ coding assignment, built on the supplied GLUT skeleton. Each shows a window with a 20 × 20 grid of points.

- **Problem 1, `CircleRasterization`.** Drag a circle with the mouse. On release the grid points that the circle passes nearest are highlighted, and the inner and outer circles of those points are drawn.
- **Problem 2, `BestFitCircle`.** Click grid points to select them, press `G` to draw the circle that best fits the selection, press `C` to reset.

The optional ellipse extra credit is **not implemented**.

## Implemented features

| Program | Behaviour |
| --- | --- |
| Problem 1 | Gray 20 × 20 grid. Left-button press sets an unsnapped center, dragging sets the radius, release shows the final thick blue circle, blue highlighted points, and two thin red circles (inner and outer). A new press resets the grid. |
| Problem 2 | Click toggles a point between gray and blue. `G` draws the least-squares circle through the selected points in red. `C` clears selection and circle. A failed fit prints the reason to the console and keeps the selection. |
| Both | The grid is centered and square at any window size, and everything rescales on resize. The geometry code (`Shared/`) does not use the window system. |

## Prerequisites

- Windows. Developed and tested on Windows 11. 64-bit Windows runs the 32-bit programs.
- Visual Studio 2026 with the **Desktop development with C++** workload (platform toolset `v145`, C++17).
- No other libraries. `glut.h`, `glut32.lib` and `glut32.dll` are the files supplied with the assignment skeleton and are in `Assignment/Assignment/`.

## Build

Open `Assignment/Assignment.sln` and build the **Win32** platform (`Debug` or `Release`). Do not select x64: the supplied `glut32.lib` is 32-bit.

From a Visual Studio Developer PowerShell:

```powershell
msbuild Assignment/Assignment.sln /t:Rebuild /p:Configuration=Release /p:Platform=Win32
```

Each application also builds on its own:

```powershell
msbuild Assignment/Assignment/Assignment.vcxproj /p:Configuration=Release /p:Platform=Win32
msbuild Assignment/CircleFit/CircleFit.vcxproj /p:Configuration=Release /p:Platform=Win32
```

## Target architecture and runtime dependencies

- **Architecture:** x86 (Win32), console subsystem. The console window shows fit errors in Problem 2.
- **GLUT:** `glut32.dll` is copied next to each executable by a post-build step. Copy the whole `bin` folder if you move an executable.
- **System libraries:** `opengl32.dll` and `glu32.dll` (part of Windows).
- **C++ runtime:** both configurations link the runtime dynamically (`/MD`, `/MDd`). A machine without Visual Studio needs the Microsoft Visual C++ Redistributable (x86) for the same toolset. Not verified on a clean machine.

## Executables

| Program | Release | Debug |
| --- | --- | --- |
| Problem 1 | `Assignment/Assignment/Release/bin/CircleRasterization.exe` | `Assignment/Assignment/Debug/bin/CircleRasterization.exe` |
| Problem 2 | `Assignment/CircleFit/Release/bin/BestFitCircle.exe` | `Assignment/CircleFit/Debug/bin/BestFitCircle.exe` |
| Tests | `Assignment/Tests/Release/bin/{GeometryTests,ExpandedTests,CanvasTests,SolverTests}.exe` | `Assignment/Tests/Debug/bin/…` |

The test programs need neither a window nor GLUT.

## Controls

| Program | Input | Action |
| --- | --- | --- |
| Problem 1 | Left button down | Set the circle center (not snapped to a point). A previous result is cleared |
| Problem 1 | Drag with the button held | Radius follows the pointer distance from the center (blue preview) |
| Problem 1 | Left button up | Finish: blue circle, blue points, red inner and outer circles |
| Problem 2 | Left click on a point | Toggle that point gray ↔ blue. Any shown circle is removed |
| Problem 2 | `G` or `g` | Draw the best-fit circle (red) for the selected points |
| Problem 2 | `C` or `c` | Clear all selections and the circle |
| Both | `Esc` | Exit |

## Documentation

| Document | Content |
| --- | --- |
| [Documentation/USER_GUIDE.md](Documentation/USER_GUIDE.md) | How to run and use each program |
| [Documentation/ALGORITHM_EXPLANATION.md](Documentation/ALGORITHM_EXPLANATION.md) | Rasterization, inner/outer circles, circle fit, numerical techniques, complexity |
| [Documentation/SOFTWARE_DESIGN.md](Documentation/SOFTWARE_DESIGN.md) | Components, state, coordinates, event and drawing flow |
| [Documentation/FINAL_TEST_REPORT.md](Documentation/FINAL_TEST_REPORT.md) | Build and test results, GUI verification status |
| [Documentation/ENGINEERING_SIGNOFF.md](Documentation/ENGINEERING_SIGNOFF.md) | Final engineering review and readiness verdict |

Design and review history (`ARCHITECTURE.md`, `RASTERIZATION_DESIGN.md`, `CIRCLE_FITTING_DESIGN.md`, `Documentation/CODE_REVIEW.md`, `Documentation/MATHEMATICAL_REVIEW.md`, and others) is kept as a record of how the work was verified.

## Known limitations

- **No ellipse.** The extra credit was not attempted.
- **Interactive checks.** The mouse and keyboard behaviour is covered by automated tests that call the event handlers directly. The manual GUI checklist (`Documentation/GUI_TEST_CHECKLIST.md`) has not been completed on the final build.
- **Highlight rule.** A point is highlighted when the circle crosses or touches the closed unit square around it. A circle that lies entirely outside the grid, or encloses it, highlights nothing and shows no red circles.
- **Red circles.** They are the smallest and largest distance from the center to the highlighted *points*. They need not enclose the blue circle: they can be up to `√2/2` grid steps from it.
- **Best fit.** A bounded search from twelve start positions. It matched or beat an independent reference on every tested input, but it is not a proof of a global optimum.
- **Flat selections.** Selections that are collinear, or whose best fit is a line (for example two full rows), draw nothing. Arcs flatter than about `1e-4` of the half-chord are rejected even though a huge circle exists. Each case prints a message.
- **Platform.** Win32 x86 only, built and tested with Visual Studio 2026 on Windows 11. Not built with other compilers.

## Attribution

The skeleton (`Canvas`, `glut.h`, `glut32.lib`, `glut32.dll`) was supplied with the assignment. `Canvas` was extended for resize handling, fractional-pixel drawing and mouse motion. All other source is original to this project. The development, review and documentation of this project used an AI coding assistant (Claude Code). The assignment text contains no AI-disclosure policy, so the submitter should confirm that this statement meets the company's requirements.
