# Windows build and runtime report

## Phase 7 closeout · Mandatory build retained

The optional ellipse is incomplete and excluded from the submission baseline. The solution still has the two mandatory apps and `GeometryTests`. There is no ellipse source, project, executable, or test suite, so ellipse build, numerical, and GUI checks were not executed. [Design status](ELLIPSE_FITTING_DESIGN.md) · [Review](ELLIPSE_TEST_REPORT.md)

Phase 7E rebuilt Debug and Release Win32 with zero warnings or errors. At closeout, running `./Assignment/Tests/Debug/bin/GeometryTests.exe` and `./Assignment/Tests/Release/bin/GeometryTests.exe` again returned exit 0 and **2,199/2,199** checks each. The native Release smoke tests below were observed in Phase 7D. [Debug rebuild](Assignment/Tests/Debug/Phase7E/rebuild.log) · [Release rebuild](Assignment/Tests/Release/Phase7E/rebuild.log) · [Debug closeout](Assignment/Tests/Debug/Phase7Final/geometry-tests.log) · [Release closeout](Assignment/Tests/Release/Phase7Final/geometry-tests.log)

## Phase 7D · Automated build and debugging

**Mandatory targets verified.** Debug and Release Win32 compiled and linked all three projects with zero warnings or errors. Each geometry run passed **2,199/2,199** checks, including 50 fitting and 2,149 grid and raster checks. The two Release apps also ran independently on Windows.

**Optional ellipse blocked.** The current checkout has no ellipse source, project, test fixture, or executable. The solution lists `CircleRasterization`, `BestFitCircle`, and `GeometryTests`. The workspace and available Git worktree contained only design notes for the ellipse. Optional compilation, linking, matrix and eigenvalue checks, singular-input handling, parameter validation, and rendering were therefore untested. There is no optional compiler or linker error to diagnose. The completed ellipse source, target, and tests are needed to resume those checks. [Solution](Assignment/Assignment.sln) · [Design note](ARCHITECTURE.md)

`vswhere` located Visual Studio Community 2026 build `18.13.12503.80`. The rebuild used MSBuild `18.13.1.56102`, MSVC `19.52.37032.0`, toolset `v145`, and C++17. Link tracking confirmed SDK `10.0.26100.0` x86 OpenGL and GLU libraries. All 31 project input entries existed and each target had one entry point. `dumpbin` confirmed x86 for all six rebuilt executables and the supplied GLUT DLL and import library. Both apps import GLUT, OpenGL, and GLU. Each adjacent GLUT DLL matched the supplied DLL by SHA-256. The test executables had no graphics imports.

Run these commands from the repository root. The two configurations were rebuilt independently with the arguments shown.

```powershell
$msbuild = 'D:/VisualStudio2026/Community/MSBuild/Current/Bin/amd64/MSBuild.exe'
foreach ($cfg in @('Debug', 'Release')) {
    $logDir = "Assignment/Tests/$cfg/Phase7D"
    New-Item -Path $logDir -ItemType Directory -Force | Out-Null
    & $msbuild Assignment/Assignment.sln /nologo /nr:false /t:Rebuild "/p:Configuration=$cfg" /p:Platform=Win32 /v:minimal /clp:Summary /fl "/flp:LogFile=$logDir/rebuild.log;Verbosity=normal"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & "./Assignment/Tests/$cfg/bin/GeometryTests.exe" | Tee-Object -FilePath "$logDir/geometry-tests.log"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
```

| Configuration | Compiler and linker | Unit tests |
| --- | --- | --- |
| Debug Win32 | 3 targets built, exit 0, no warnings or errors. [Build log](Assignment/Tests/Debug/Phase7D/rebuild.log) | 2,199/2,199, exit 0. [Test output](Assignment/Tests/Debug/Phase7D/geometry-tests.log) |
| Release Win32 | 3 targets built, exit 0, no warnings or errors. [Build log](Assignment/Tests/Release/Phase7D/rebuild.log) | 2,199/2,199, exit 0. [Test output](Assignment/Tests/Release/Phase7D/geometry-tests.log) |

Release link-time code generation performed a full compilation after finding no previous IPDB. The build succeeded and required no repair. No mandatory compiler, linker, or runtime defect was reproduced.

| Executable | Debug Win32 | Release Win32 | Phase 7D runtime |
| --- | --- | --- | --- |
| CircleRasterization | [EXE](Assignment/Assignment/Debug/bin/CircleRasterization.exe) | [EXE](Assignment/Assignment/Release/bin/CircleRasterization.exe) | Release displayed the gray grid, then blue marks and a blue circle with two thin red bounds after a drag. |
| BestFitCircle | [EXE](Assignment/CircleFit/Debug/bin/BestFitCircle.exe) | [EXE](Assignment/CircleFit/Release/bin/BestFitCircle.exe) | Release displayed the gray grid, fitted three selected points on `G`, and restored the gray grid on `C`. |
| GeometryTests | [EXE](Assignment/Tests/Debug/bin/GeometryTests.exe) | [EXE](Assignment/Tests/Release/bin/GeometryTests.exe) | Both ran to completion from the terminal. |

Repeat the Release checks using the [manual steps](#manual-gui-verification) below with each app's adjacent DLL. Debug GUI, IDE F5, and sanitizers were not run in Phase 7D. The only repository deliverables changed in this phase were this report and the project checkpoint.

## Prior Phase 6 evidence

Phase 6D verified both applications in Debug and Release Win32. Phase 6 closeout repeated both clean builds and the geometry suite, then launched each rebuilt Release app independently. Both attempts emitted zero warnings or errors and passed **2,194/2,194** checks per configuration. [Requirement traceability and open findings](PROBLEM2_TEST_REPORT.md)

## Toolchain and project checks

- `vswhere` found Visual Studio Community 2026 build `18.13.12503.80` at `D:\VisualStudio2026\Community`. MSBuild reported `18.13.1.56102`. The projects evaluated to toolset `v145`, VC tools directory `14.52.37025`, and `/std:c++17`. The `cl.exe` file version was `19.52.37032.0`.
- The project SDK selector is `10.0`. The compiler and linker tracking logs resolved Windows SDK `10.0.26100.0` for all three targets, including the x86 OpenGL and GLU libraries for both applications. Both solution configurations are Win32.
- All 31 listed project source and header entries exist. Each target compiles its own entry point and pulls in shared sources by relative path. No project references are required. The preserved demo `Assignment/Assignment/main.cpp` is outside the raster target's compile list.

| Target | Entry point | Other translation units |
| --- | --- | --- |
| [CircleRasterization](Assignment/Assignment/Assignment.vcxproj) | `RasterMain.cpp` | `RasterCanvas.cpp`, `Canvas.cpp`, `Grid.cpp`, `CircleRasterizer.cpp` |
| [BestFitCircle](Assignment/CircleFit/CircleFit.vcxproj) | `main.cpp` in `CircleFit/` | `CircleFitCanvas.cpp`, `Canvas.cpp`, `Grid.cpp`, `CircleFit.cpp` |
| [GeometryTests](Assignment/Tests/GeometryTests.vcxproj) | `GeometryTests.cpp` | `Grid.cpp`, `CircleRasterizer.cpp`, `CircleFit.cpp` |

`dumpbin /headers` confirmed machine `14C` (x86) for the six executables and the bundled `glut32.lib` and `glut32.dll`. Both bundled files match the original starter archive by SHA-256. `dumpbin /dependents` showed GLUT, OpenGL, and GLU for all four application executables and no graphics imports for either test executable. The post-build steps placed an identical DLL next to each app. Its SHA-256 is `722B8D2C4912AB640FC766424FE1BFFD45A0E735293AC2D763EB4031684BB468`.

## Build commands and results

Run from the repository root. The two configurations were rebuilt independently with these arguments.

```powershell
$msbuild = 'D:/VisualStudio2026/Community/MSBuild/Current/Bin/amd64/MSBuild.exe'
foreach ($cfg in @('Debug', 'Release')) {
    $logDir = "Assignment/Tests/$cfg/Phase6D"
    New-Item -Path $logDir -ItemType Directory -Force | Out-Null
    & $msbuild Assignment/Assignment.sln /nologo /nr:false /t:Rebuild "/p:Configuration=$cfg" /p:Platform=Win32 /v:minimal /clp:Summary /fl "/flp:LogFile=$logDir/rebuild.log;Verbosity=normal"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    & "./Assignment/Tests/$cfg/bin/GeometryTests.exe" | Tee-Object -FilePath "$logDir/geometry-tests.log"
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}
```

| Configuration | Compiler | Linker | GeometryTests |
| --- | --- | --- | --- |
| Debug Win32 | All 3 targets compiled | All 3 executables linked. MSBuild exit 0, 0 warnings, 0 errors. [Log](Assignment/Tests/Debug/Phase6D/rebuild.log) | 2,194/2,194, exit 0. [Output](Assignment/Tests/Debug/Phase6D/geometry-tests.log) |
| Release Win32 | All 3 targets compiled | All 3 executables linked. MSBuild exit 0, 0 warnings, 0 errors. [Log](Assignment/Tests/Release/Phase6D/rebuild.log) | 2,194/2,194, exit 0. [Output](Assignment/Tests/Release/Phase6D/geometry-tests.log) |

The totals include 45 fitting checks and 2,149 grid and raster checks. The rebuilds produced no missing files, unresolved symbols, or duplicate entry points. The Release message about a missing previous IPDB was followed by successful full compilation. No repair was needed. In earlier phases, unsupported `Debug|x64` produced `MSB4126`, and a running Debug instance held its executable open and caused `LNK1104`. Win32 and exiting the running instance resolved those respective cases. Use the current output names below because the stale `Assignment.exe` is the starter demo.

## Native runtime checks and executable paths

| Target | Debug Win32 | Release Win32 | Observed in Phase 6D |
| --- | --- | --- | --- |
| CircleRasterization | [EXE](Assignment/Assignment/Debug/bin/CircleRasterization.exe) | [EXE](Assignment/Assignment/Release/bin/CircleRasterization.exe) | Both opened a gray grid. Drag and release showed blue marks, a thick blue circle, and two thin red bounds. |
| BestFitCircle | [EXE](Assignment/CircleFit/Debug/bin/BestFitCircle.exe) | [EXE](Assignment/CircleFit/Release/bin/BestFitCircle.exe) | Both opened a gray grid, toggled points to blue, fitted a three-point circle, and cleared the fit and marks while the circle was visible. Debug also retained the selected point and drew no circle when fitting a one-point selection. |
| GeometryTests | [EXE](Assignment/Tests/Debug/bin/GeometryTests.exe) | [EXE](Assignment/Tests/Release/bin/GeometryTests.exe) | Both ran to completion from the terminal. |

No blocker remains for the verified Win32 terminal build and direct launch. IDE F5, x64 builds, sanitizers, and exhaustive GUI testing were **not executed in Phase 6D**. A sign-in screen blocked the earlier IDE attempt. Native held-button preview, resizing during a raster drag, capture loss, and release outside the top-level window remain unverified. Prior Phase 6C covered fit repeat, click misses, deselection, and resize. The Phase 5 review records the open raster edge cases. [Problem 1 verification](PROBLEM1_VERIFICATION.md)

## Phase 6 closeout rerun

The rebuild used the commands above with `$logDir = "Assignment/Tests/$cfg/Phase6Final"`. All four adjacent `glut32.dll` files again matched the original supplied DLL.

| Configuration | Clean rebuild | Geometry suite |
| --- | --- | --- |
| Debug Win32 | Exit 0, 0 warnings, 0 errors. [Build log](Assignment/Tests/Debug/Phase6Final/rebuild.log) | 2,194/2,194, exit 0. [Test output](Assignment/Tests/Debug/Phase6Final/geometry-tests.log) |
| Release Win32 | Exit 0, 0 warnings, 0 errors. [Build log](Assignment/Tests/Release/Phase6Final/rebuild.log) | 2,194/2,194, exit 0. [Test output](Assignment/Tests/Release/Phase6Final/geometry-tests.log) |

The Release raster app opened by itself. Two consecutive drags confirmed the thick blue circle, blue marks, two thin red bounds, and replacement of the first result. After it exited, the Release fit app opened by itself. Three selected dots produced a red circle on `G`, and `C` restored the gray grid. Both apps exited. A live Debug repeat, IDE F5, sanitizers, and the outstanding native raster drag cases were not run at closeout.

## Manual GUI verification

1. Launch an app executable above from its output folder with the adjacent `glut32.dll`. To check the IDE path, open [Assignment.sln](Assignment/Assignment.sln), choose **Debug | Win32**, set the corresponding app as the startup project, and press **F5**.
2. For **CircleRasterization**, start between grid points, drag, and release. Check for a blue user circle, blue highlighted points, and thin red bounds. Draw again and confirm the previous result clears.
3. For **BestFitCircle**, click three noncollinear dots and press `G`. Check that the red circle passes through the three blue dots. Resize and check that the fit stays aligned. Deselect a point and press `G` with two left to verify the fit is absent and blue marks remain. Press `C` to return to the gray grid.
