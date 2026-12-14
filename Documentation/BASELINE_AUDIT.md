# Phase 8A · Baseline Audit

Independent QA audit of the repository at `main` (HEAD `cc5bdb4`, with all later work uncommitted). **No production code, test code or project file was changed.** The only files this audit added are this report and `Documentation/audit-logs/`.

**Legend.** *Executed* means run in this audit and the output is in `Documentation/audit-logs/`. *Carried forward* means taken from an earlier phase report and not re-run here. *Not executed* means no evidence exists.

## 1. Headline findings

| # | Severity | Finding |
| --- | --- | --- |
| A-01 | **High** | The ellipse extra credit is **not implemented**, which contradicts the stated "Phases 1–7 complete, Extra Credit implemented" status. |
| A-02 | Medium | The 2,199-check suite covers only the pure `Shared/` code. No `Canvas`, `RasterCanvas` or `CircleFitCanvas` behavior is under automated test. |
| A-03 | Medium | Every evidence log the reports link to sits under a git-ignored `Debug/` or `Release/` folder, so none of it survives a clone or a submission zip. |
| A-04 | Medium | The circle fit uses a bounded three-start search and can return a circle with higher RMS than another valid one. This is a known limitation, carried forward. |
| A-05 | Medium | A lost left-button release leaves a raster draft active. Source inspection confirms this. A native reproduction was not run. |
| A-06 | Medium | There is no `README`, and no single submission-facing document gives build and run steps and explains the algorithms. |
| A-07 | Medium | None of the work is committed. There is one baseline commit, six modified files and about twenty untracked paths. |
| A-08 | Low | Several smaller items. See section 7. |

No Critical defect was found. The clean builds and the full unit suite pass in both configurations.

## 2. Repository and targets

| Item | Result |
| --- | --- |
| Git | Branch `main`, one commit (`cc5bdb4`, original starter). Modified: `Assignment.sln`, `Assignment.vcxproj`, `.filters`, `Canvas.cpp/.h`, `main.cpp`. Everything else is untracked. |
| Solution | `Assignment/Assignment.sln`. Platforms: `Debug\|Win32` and `Release\|Win32` only. |
| `CircleRasterization` | `Assignment/Assignment/Assignment.vcxproj`. Entry `RasterMain.cpp`, plus `RasterCanvas.cpp`, `Canvas.cpp`, `Shared/Grid.cpp`, `Shared/CircleRasterizer.cpp`. |
| `BestFitCircle` | `Assignment/CircleFit/CircleFit.vcxproj`. Entry `CircleFit/main.cpp`, plus `CircleFitCanvas.cpp`, `Canvas.cpp`, `Shared/Grid.cpp`, `Shared/CircleFit.cpp`. |
| `GeometryTests` | `Assignment/Tests/GeometryTests.vcxproj`. One `main`, a hand-rolled `Checks` counter, no framework. |
| Ellipse target | **None.** |
| Stale files | `Assignment/Debug/Assignment.exe` and `starter-smoke.*.log` are leftovers from the starter (git-ignored). `main.cpp` and `MyCanvas.*` are the preserved demo and are not in the raster compile list. |
| Docker files | `Dockerfile`, `compose.yaml`, `compose.debug.yaml` and `.dockerignore` are untracked, generic `gcc:latest` stubs. They cannot build this Windows/GLUT project. |

## 3. Toolchain, GLUT and architecture

| Check | Result | Status |
| --- | --- | --- |
| MSBuild | `18.13.1.56102` at `D:/VisualStudio2026/Community/MSBuild/Current/Bin/amd64/MSBuild.exe` | Executed |
| Toolset and language | `v145`, `stdcpp17`, warning level 4, from `Assignment.vcxproj`. Matches the earlier report. | Inspected |
| GLUT | `glut32.lib` and `glut32.dll` are bundled in `Assignment/Assignment/`. Each app output folder holds a copy by post-build step. | Inspected |
| DLL integrity | All 4 deployed `glut32.dll` copies have SHA-256 `722B8D2C…B468`, equal to the supplied DLL. | Executed |
| Architecture | PE machine `0x14C` (x86) for all 4 app executables and `glut32.dll`. | Executed |
| x64 | `MSBuild /p:Platform=x64` fails with `MSB4126` (invalid solution configuration). Expected, because the supplied GLUT is 32-bit only. | Executed |

## 4. Requirement traceability

Source: the brief in `_original/Assignment.zip` (`Assignment.docx`).

| Req | Brief requirement | Implementation | Automated evidence | GUI evidence | Status |
| --- | --- | --- | --- | --- | --- |
| G1 | Original code, no third-party libraries | Only the supplied GLUT and SDK OpenGL are used. | n/a | n/a | Met by inspection. Originality is not machine-verifiable. |
| G2 | Explain algorithms, documentation | `RASTERIZATION_DESIGN.md`, `CIRCLE_FITTING_DESIGN.md`, `ARCHITECTURE.md` | n/a | n/a | **Partial** (A-06) |
| G3 | Clear structure, few globals and hard-coded constants | `Shared/` core, `Canvas` adapter, one canvas class per app | n/a | n/a | Met by inspection. No formal review. |
| P1-1 | One window, 20×20 grid | `GridLayout`, `drawGrid` | Grid tests | Carried forward | Met |
| P1-2 | All points start gray | `RasterCanvas::display`, gray `(127,127,127)` | Not testable headless | Carried forward | Met (GUI carried forward) |
| P1-3 | Press sets center, drag sets radius, no snapping | `RasterCanvas::onMouseButton/onMouseMotion`, center kept in `double` grid units | Callback harness, not in the maintained suite | Held-button preview **never verified natively** | Met in source, GUI gap |
| P1-4 | On release, erase circle and highlight nearest points in blue | `rasterizeCircle`, closed-cell rule | 2,149 grid and raster checks | Carried forward | Met |
| P1-5 | Original circle blue and thick, inner and outer red and thin | `drawOverlay` (3 px blue, 1 px red) | none | Carried forward | Met (GUI carried forward) |
| P1-6 | New drag resets the grid | `state_ = Draft` on left-down | none maintained | Carried forward (Release) | Met |
| P2-1 | Separate program, 20×20 gray grid | `BestFitCircle` | Grid tests | Carried forward | Met |
| P2-2 | Click toggles blue and gray | `toggleSelection` | Selection tests | Carried forward | Met |
| P2-3 | `G` shows best-fit circle | `fitCircle` | 50 fit checks | Carried forward | Met, with **A-04** |
| P2-4 | `C` resets | `selected_.reset(); fit_.reset()` | none | Carried forward | Met |
| EC | Extra credit: best-fit ellipse | **No source, target or test** | none | none | **Not met** (A-01) |

## 5. Build and test results (Executed)

Commands, run from the repository root in PowerShell:

```powershell
$msbuild = 'D:/VisualStudio2026/Community/MSBuild/Current/Bin/amd64/MSBuild.exe'
foreach ($cfg in 'Debug','Release') {
  & $msbuild Assignment/Assignment.sln /nologo /nr:false /t:Rebuild "/p:Configuration=$cfg" /p:Platform=Win32 /v:minimal /clp:Summary "/flp:LogFile=Documentation/audit-logs/8A-$cfg-rebuild.log;Verbosity=normal"
  & "./Assignment/Tests/$cfg/bin/GeometryTests.exe" *> "Documentation/audit-logs/8A-$cfg-tests.log"
}
```

| Configuration | Rebuild (3 projects) | Warnings | Errors | `GeometryTests.exe` |
| --- | --- | --- | --- | --- |
| Debug Win32 | exit 0, "Build succeeded" | 0 | 0 | exit 0, `2199/2199 checks passed` |
| Release Win32 | exit 0, "Build succeeded" | 0 | 0 | exit 0, `2199/2199 checks passed` |

Logs: `Documentation/audit-logs/8A-Debug-rebuild.log`, `8A-Release-rebuild.log`, `8A-Debug-tests.log`, `8A-Release-tests.log`.

The suite prints only a total, so the split of 50 fit checks and 2,149 grid and raster checks comes from the earlier reports and was not re-measured. The "clean" builds were `/t:Rebuild`. No separate wipe of `obj` folders was done first.

**Not executed in this audit:** GUI launches of either app, IDE F5, sanitizers (ASan, UBSan), static analysis, code coverage, and the x64 build (invalid by design).

## 6. Confirmed defects and gaps

**A-01 · High · Ellipse extra credit is absent.**
- Evidence: the solution lists three projects and none is an ellipse. `ELLIPSE_FITTING_DESIGN.md` is a 15-line design note, and `PROJECT_STATE.md` Phase 7 says "Exclude from submission". The reported status says it is implemented, and the repository says it is not.
- Impact: the extra credit cannot be claimed or demonstrated. The status claim is wrong either way.
- Needs a decision: either implement it in a later phase, or correct the status and submit mandatory-only.

**A-02 · Medium · No automated coverage of the GLUT-facing classes.**
- Evidence: `GeometryTests.cpp` includes only `GridDrawing.h`, `CircleFit.h` and `CircleRasterizer.h`. The 13-check callback harness mentioned in `PROBLEM1_VERIFICATION.md` is not in the repo's maintained suite.
- Impact: state transitions (drag, release, resize, toggle, `G`, `C`) are covered only by earlier manual checks.

**A-03 · Medium · Evidence is git-ignored.**
- Evidence: `git check-ignore -v Assignment/Tests/Debug/Phase7E/rebuild.log` matches `.gitignore:3 [Dd]ebug/`. Every `Phase*` log folder linked from `BUILD_REPORT.md`, `PROJECT_STATE.md` and the test reports is ignored.
- Impact: these links break in a clone or a zip. Only the new `Documentation/audit-logs/` is tracked-eligible.

**A-04 · Medium · Fit can miss a better circle (carried forward, not re-run).**
- Evidence: `PROJECT_STATE.md` reports a 17-point selection returning RMS `2.74401787` versus `2.67306980` with an extra start. The earlier 13-point case was fixed (`3.0415` to `2.6656`).
- Impact: for some selections, `G` shows a circle that is not the true least-squares best fit, which the brief asks for.

**A-05 · Medium · Lost release leaves a draft active.**
- Evidence: `RasterCanvas::onMouseMotion` (`RasterCanvas.cpp:73`) updates any active draft and never checks that the button is still down. Only a new left-down or a size change clears it. This matches `PROBLEM1_VERIFICATION.md`.
- Not verified: whether GLUT on Windows actually drops the release in practice.

**A-06 · Medium · No submission-facing README.**
- Evidence: no `README*` exists. Build, run and controls are spread across `BUILD_REPORT.md` and the design documents, which are written as phase records.
- Impact: a reviewer cannot get from checkout to running app, or to the algorithm explanations, in one place.

**A-07 · Medium · Nothing is committed.**
- Evidence: `git status` shows 6 modified and about 20 untracked paths against the single starter commit. This is a work-loss and reviewability risk. Your rules forbid committing without permission, so no action was taken.

## 7. Potential risks and Low findings

| ID | Sev | Item |
| --- | --- | --- |
| R-01 | Low | A very large synthetic circle loses stroke width (`radius ± 1.5` collapses at about `1e17`). It is outside the mouse range. Carried forward. |
| R-02 | Low | No isolated test of the circle-fit iteration-budget exit (`MaxUpdates`). Carried forward. |
| R-03 | Low | Esc calls `std::exit` from a callback, so destructors do not run. This is benign for this program. |
| R-04 | Low | Stale starter binaries and logs in `Assignment/Debug/`. |
| R-05 | Low | Docker stubs are generic and unusable for this project. They could confuse a reviewer. |
| R-06 | Low | The test harness has no per-test names and no `ctest` or MSBuild test integration. A failure prints a message but gives no isolation. |
| R-07 | Low | Tiny viewports can show overlapping dots, and coincident red bounds share one stroke. Both are documented design limits. |
| R-08 | Low | Release uses LTCG. A first build reports a missing IPDB and then compiles in full. This is benign. |

## 8. Missing verification

1. Native GUI runs in this audit. None were done, so all GUI status above is carried forward.
2. Raster: held-button preview, resize during a drag, release outside the window, and lost capture.
3. Debug GUI for both apps, and IDE F5 from Visual Studio. An earlier IDE attempt was blocked by a sign-in screen.
4. Required screenshots (initial grid, drawing, completed rasterization, second-circle reset) for the submission.
5. Sanitizer, static-analysis and coverage runs.
6. Independent re-check of the 17-point fit case and a broader random comparison with a global reference.
7. Any ellipse verification (nothing exists).

## 9. Prioritized remediation plan

| Priority | Action | Closes |
| --- | --- | --- |
| 1 | Decide: implement the ellipse in a separate gated phase, or formally drop it and correct the status everywhere. | A-01 |
| 2 | Add a headless callback test project for `RasterCanvas` and `CircleFitCanvas` using a stub `Canvas`, with no GLUT. | A-02, A-05 |
| 3 | Run the pending native GUI matrix (Debug and Release, both apps, section 8 items 2–3) and capture the four screenshots. | Section 8 |
| 4 | Move evidence logs and screenshots to a tracked folder, or fix the report links. | A-03 |
| 5 | Cancel the draft on lost capture or deactivation, with a regression test. Only if the native check confirms it. | A-05 |
| 6 | Try a fourth start, or a global check, for the fit. Add the 17-point and 13-point regressions. | A-04 |
| 7 | Write `README.md` (build, run, controls, algorithm summary, limits). | A-06 |
| 8 | With permission, commit the work. Remove or ignore the Docker stubs and stale starter binaries. | A-07, R-04, R-05 |
| 9 | Low items: R-01, R-02 and the test-harness structure. | Section 7 |

## 10. Audit limits

- Counts and verdicts marked "carried forward" come from earlier phase reports. I did not re-run those checks.
- I read the source of `RasterCanvas.cpp`, `CircleFitCanvas.cpp` and parts of `Canvas.cpp`. I did not line-review `CircleFit.cpp` or `CircleRasterizer.cpp`.
- No GUI was launched in this phase.
