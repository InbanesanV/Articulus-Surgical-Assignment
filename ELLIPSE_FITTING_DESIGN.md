# Optional best-fit ellipse · Phase 7 closeout

**Status.** Incomplete and excluded from this submission. The checkout contains no ellipse implementation, build target, or executable. This document records the architectural candidate and the requirements for a future review. No ellipse algorithm or numerical implementation was selected or validated in this phase. [Original brief](_original/Assignment.zip) · [Architecture](ARCHITECTURE.md#L141) · [Verification report](ELLIPSE_TEST_REPORT.md)

## Candidate mathematical design

The architecture identifies normalized constrained algebraic least squares as a candidate. Translate by a finite origin `m` and scale uniformly by a finite `s>0` using `q=(p−m)/s`. In normalized coordinates, form the conic `a x²+b xy+c y²+d x+e y+f=0`. Each sample supplies the design row `[x², xy, y², x, y, 1]`. Minimize the sum of squared algebraic residuals under `4ac−b²=1`. The constraint fixes coefficient scale and gives a generalized eigenvalue problem. Solver selection, rank thresholds, and eigenpair acceptance remain open. Centering and scaling reduce coefficient scale disparities. A rank check and a linear solve should precede any recovery that assumes a nonsingular matrix. [Fitzgibbon, Pilu, and Fisher](https://www.microsoft.com/en-us/research/publication/direct-least-squares-fitting-of-ellipses/)

For geometric recovery, write the conic as `qᵀQq+ℓᵀq+f=0`, with `Q=[[a,b/2],[b/2,c]]` and `ℓ=(d,e)`. Choose the overall sign so that `Q` is positive definite. Solve `2Qh=−ℓ` for the center and set `ρ=hᵀQh−f`. Completing the square gives `(q−h)ᵀQ(q−h)=ρ`. A real nondegenerate ellipse requires positive eigenvalues and `ρ>0`. If `λmin≤λmax` are the eigenvalues of `Q`, the logical center is `m+s h` and the major and minor semiaxes are `s√(ρ/λmin)` and `s√(ρ/λmax)`. The major-axis eigenvector gives the rotation modulo π in logical grid coordinates. For equal semiaxes the orientation is indeterminate.

The candidate would reject insufficient distinct points, deficient rank, nonfinite coefficients or recovery, and nonpositive semiaxes. The algebraic objective and the center and axes checks require independent fixtures for exact rotated ellipses, nearly circular, noisy, and degenerate data. Forming a dense six-column design takes `O(n)` time and space for `n` samples. Actual fitting complexity depends on the chosen numerical solver and has not been measured.

## Proposed controls and isolation

An optional executable could reuse the logical grid and use left click to toggle samples, `G` to fit, and `C` to clear. A failed fit would clear the optional overlay and retain the selection. These are proposed controls. There is no ellipse GUI to exercise. The architecture places ellipse types, solver, and rendering in their own optional target.
