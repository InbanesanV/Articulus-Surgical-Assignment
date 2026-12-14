| Test ID | Input | Expected | Actual | Status |
| --- | --- | --- | --- | --- |
| G-01 | gridPoint(i) for i = 0..399 | 400 points, 400 unique (col,row) = (i mod 20, i div 20), index == i | 400 unique; 400 cases, 0 failures, max error 0 | PASS |
| G-02 | 10 viewports (400x400, 833x472, 472x833, 1920x1080, 21x21, 100x37, 37x100, 5x5, 2x3, 1x1); 19 intervals per axis | every adjacent spacing = min(w,h)/21 within 1e-9 | 200 cases, 0 failures, max error 1.28e-13 | PASS |
| G-03 | toPixel(0,0) + toPixel(19,19) on 10 viewports | sum = (w-1, h-1): grid centred | 10 cases, 0 failures, max error 0 | PASS |
| G-04 | toPixel(col,row) on 500x400 | x depends on col only, y on row only, both increase | 401 cases, 0 failures, max error 0 | PASS |
| G-05 | 3000 random grid positions (-8..28) and 3000 pixels (outside the window included) on 10 viewports | round-trip error < 1e-9 (relative to window size for pixels) | 6000 cases, 0 failures, max error 7.11e-15 | PASS |
| G-06 | lengthToPixel(L), L in {0,0.5,1,7.25,100}, 10 viewports | L * min(w,h)/21 | 50 cases, 0 failures, max error 0 | PASS |
| G-07 | pitch in {1,3,5,10,15,20,40,100} px | dot = min(10, 0.6p); hit = min(0.4p, dot/2 + 2); hit < p/2 | 16 cases, 0 failures, max error 0 | PASS |
| G-08a | 400 points x 8 directions at 6.99 px from the centre (pitch 20, hit radius 7) | hit returns that point's index | 3200 cases, 0 failures, max error 0 | PASS |
| G-08b | 400 points x 8 directions at 7.01 px | no hit | 3200 cases, 0 failures, max error 0 | PASS |
| G-08c | 400 points at exactly 7.0 px along +x and -y | inclusive boundary: hit returns that index | 400 cases, 0 failures, max error 0 | PASS |
| G-08d | 380 midpoints between horizontal neighbours (10 px away) | no hit | 380 cases, 0 failures, max error 0 | PASS |
| G-09 | 4000 random set/toggle operations, enumeration, reset, full selection | mask equals an independent std::set model; reset empties | 8004 cases, 0 failures, max error 0 | PASS |
| G-10 | indices 400, 401, 1000, SIZE_MAX/2, SIZE_MAX on gridPoint, isSelected, setSelected, toggleSelection | all rejected, mask unchanged | 26 cases, 0 failures, max error 0 | PASS |
| G-11 | viewports 0x0, 0x5, 5x0, -1x-1, -7x20, 20x-7, INT_MIN x 10, 10 x INT_MIN | valid() false; toGrid, hitTest, nearestPoint empty; nothing drawn | 8 cases, 0 failures, max error 0 | PASS |
| G-12 | NaN/inf/1e308 pixels; INT_MAX x INT_MAX viewport | non-finite pixels rejected; huge viewport valid with pitch INT_MAX/21 | 6 cases, 0 failures, max error 0 | PASS |
| G-13 | 56 viewports (w in 21..1920, h in 21..1080), hitTest at each of 400 centres | hitTest(toPixel(point i)) == i for every i | 22400 cases, 0 failures, max error 0 | PASS |
| G-14 | 25 viewports with w,h in {1,2,3,7,20} | all 400 centres finite and inside [-0.5, size-0.5] | 10000 cases, 0 failures, max error 0 | PASS |
| R-01 | centre (10,10) r=1 (on-grid) | 8 cells {189,190,191,209,211,229,230,231,}, bounds [1,1.41421356] (4 edge neighbours near 0.5/far 1.5 and 4 diagonals near 0.707/far 2.12 qualify; the centre cell has far 0.707 < 1) | 8 cells, bounds [1,1.41421356] | PASS |
| R-02 | centre (10,10) r=0 | 1 cells {210,}, bounds [0,0] (only the cell containing the centre) | 1 cells, bounds [0,0] | PASS |
| R-03 | centre (2.5,3.5) r=0 (off-grid corner tie) | 4 cells {62,63,82,83,}, bounds [0.707106781,0.707106781] (point lies on the shared corner of four closed cells) | 4 cells, bounds [0.707106781,0.707106781] | PASS |
| R-04 | centre (10,10) r=0.25 (small) | 1 cells {210,}, bounds [0,0] (neighbours have near 0.5 > 0.25) | 1 cells, bounds [0,0] | PASS |
| R-05 | centre (10.3,10.2) r=0.1 (off-grid, small) | 1 cells {210,}, bounds [0.360555128,0.360555128] (centre inside cell (10,10), neighbours have near >= 0.2) | 1 cells, bounds [0.360555128,0.360555128] | PASS |
| R-06 | centre (9.5,9.5) r=0.5 | 4 cells {189,190,209,210,}, bounds [0.707106781,0.707106781] (four cells meet at the centre; outer ring cells have near 1.0) | 4 cells, bounds [0.707106781,0.707106781] | PASS |
| R-07 | centre (-1.5,10) r=1 (tangent to the footprint edge x=-0.5) | 1 cells {200,}, bounds [1.5,1.5] (near of cell (0,10) is exactly 1 (closed boundary); (0,9) has near 1.118) | 1 cells, bounds [1.5,1.5] | PASS |
| R-08 | centre (-3,10) r=1 (outside the grid) | 0 cells {}, no bounds (nearest cell edge is 2.5 away) | 0 cells, bounds none | PASS |
| R-09 | centre (9.5,9.5) r=50 (circle encloses the whole grid) | 0 cells {}, no bounds (largest far distance is 14.2 < 50) | 0 cells, bounds none | PASS |
| R-10 | centre (1e300,1e300) r=1 | 0 cells {}, no bounds (extreme coordinates are empty, not an error) | 0 cells, bounds none | PASS |
| R-11 | centre (0,0) r=1e300 | 0 cells {}, no bounds (extreme radius is empty, not an error) | 0 cells, bounds none | PASS |
| R-12 | cell (10,10): centre (13.5,14.5) r=5 and r=5-ulp; centre (13.5,12.5) r=5 and r=5+ulp | included at exactly near=5 and far=5, excluded one ulp outside either | near tie ok, far tie ok | PASS |
| R-13 | 600 circles, integer on-grid centres, integer radii 0..25 | mask and bounds equal the exact integer oracle; invariants hold | 600 cases, 0 failures, max error 0 / invariants: 600 cases, 0 failures, max error 0 | PASS |
| R-14 | 600 circles, off-grid centres inside the grid, radii 0..25 (1/64 steps) | mask and bounds equal the exact integer oracle; invariants hold | 600 cases, 0 failures, max error 0 / invariants: 600 cases, 0 failures, max error 0 | PASS |
| R-15 | 600 circles, small radii 0..1, centres in -2..21 | mask and bounds equal the exact integer oracle; invariants hold | 600 cases, 0 failures, max error 0 / invariants: 600 cases, 0 failures, max error 0 | PASS |
| R-16 | 600 circles, large radii 20..60, centres in -40..60 | mask and bounds equal the exact integer oracle; invariants hold | 600 cases, 0 failures, max error 0 / invariants: 600 cases, 0 failures, max error 0 | PASS |
| R-17 | 600 circles, centres outside the grid footprint (clipped or empty), radii 0..50 | mask and bounds equal the exact integer oracle; invariants hold | 600 cases, 0 failures, max error 0 / invariants: 600 cases, 0 failures, max error 0 | PASS |
| R-18 | 600 exact boundary circles: radius equals a cell's near (or far) distance via Pythagorean offsets | mask and bounds equal the exact integer oracle; invariants hold | 600 cases, 0 failures, max error 0 / invariants: 600 cases, 0 failures, max error 0 | PASS |
| R-19 | all 3600 oracle circles above (R-13..R-18) | no mismatch and no invariant violation | 3600 cases, 0 failures, max error 0 / invariants: 3600 cases, 0 failures, max error 0 | PASS |
| R-20 | 1000 random circles, each run 3 times with an unrelated call between | bit-identical mask and bounds each time; selected indices unique | 1000 cases, 0 failures, max error 0 | PASS |
| R-21 | centre (9.5,9.5), r = 0, 0.25, ..., 10 | mask symmetric under both reflections and transposition | 41 cases, 0 failures, max error 0 | PASS |
| R-22 | 300 interior circles (centre 8..11, r<=3.5) shifted by whole-unit offsets within +-5 | identical mask shifted, bounds equal within 1e-9 | 300 cases, 0 failures, max error 0 | PASS |
| R-23 | NaN or infinite centre; NaN, infinite, -1, -1e-300 radius (8 inputs) | all 8 rejected (no result) | 8 of 8 rejected | PASS |
| R-24 | radius -0.0 at (10,10) | treated as zero radius: one cell {210} | 1 cells | PASS |
| F-01 | 300 random circles (centre +-50, R 0.5..100), 3 points with arc gaps >= 40 deg | centre and radius equal the constructing circle within 1e-9*(R+|c|+1), rms ~ 0 | 300 cases, 0 failures, max error 4.62e-14 | PASS |
| F-02a | 150 exact full circles (n 4..60) | recover centre and radius within 1e-9*(R+|c|+1) | 150 cases, 0 failures, max error 1.42e-14 | PASS |
| F-02b | 150 exact partial arcs (100..300 deg, n 8..60) | recover centre and radius within 1e-7*(R+|c|+1) | 150 cases, 0 failures, max error 7.11e-14 | PASS |
| F-03a | 150 noisy circles (+-2% radial uniform noise, n 12..60) | centre within 6 sigma*sqrt(2/n), radius within 6 sigma/sqrt(n) | 150 cases, 0 failures, max error 0.409 | PASS |
| F-03b | same 150 noisy sets | fit rms <= rms of the constructing circle (least squares cannot be worse) | 150 cases, 0 failures, max error 0 | PASS |
| F-03c | same 150 noisy sets | returned radius = mean distance; centre gradient |sum r_i u_i| <= 1e-6 sum|r_i| | 150 cases, 0 failures, max error 3.76e-08 | PASS |
| F-04a | no points | InsufficientDistinctPoints | InsufficientDistinctPoints | PASS |
| F-04b | one point | InsufficientDistinctPoints | InsufficientDistinctPoints | PASS |
| F-04c | two distinct points | InsufficientDistinctPoints | InsufficientDistinctPoints | PASS |
| F-04d | five copies of one point | InsufficientDistinctPoints | InsufficientDistinctPoints | PASS |
| F-04e | two locations, four copies each | InsufficientDistinctPoints | InsufficientDistinctPoints | PASS |
| F-04f | three points, one NaN coordinate | NonFiniteInput | NonFiniteInput | PASS |
| F-05 | 60 exact 5-point circles, each point repeated 1..4 times | same circle as without duplicates | 60 cases, 0 failures, max error 0 | PASS |
| F-06a | 5 points on y=3 | DegenerateGeometry | DegenerateGeometry | PASS |
| F-06b | 5 points on x=7 | DegenerateGeometry | DegenerateGeometry | PASS |
| F-06c | 4 points on y=x | DegenerateGeometry | DegenerateGeometry | PASS |
| F-06d | 4 points on y=x/2+1 (integers) | DegenerateGeometry | DegenerateGeometry | PASS |
| F-07-h0.01 | points (-1,0), (0,0.01), (1,0): exact circle R=50.005 | rejected with an error, or R and centre within 1e-6 relative | fit R=50.005 relative error 1.42e-16 | PASS |
| F-07-h0.0001 | points (-1,0), (0,0.0001), (1,0): exact circle R=5000 | rejected with an error, or R and centre within 1e-6 relative | rejected: DegenerateGeometry | PASS |
| F-07-h1e-06 | points (-1,0), (0,1e-06), (1,0): exact circle R=500000 | rejected with an error, or R and centre within 1e-6 relative | rejected: DegenerateGeometry | PASS |
| F-07-h1e-09 | points (-1,0), (0,1e-09), (1,0): exact circle R=5e+08 | rejected with an error, or R and centre within 1e-6 relative | rejected: DegenerateGeometry | PASS |
| F-07-h1e-12 | points (-1,0), (0,1e-12), (1,0): exact circle R=5e+11 | rejected with an error, or R and centre within 1e-6 relative | rejected: DegenerateGeometry | PASS |
| F-08 | 80 noisy sets translated by up to +-1000 in each axis | centre moves by the shift; radius and rms unchanged (1e-8*(R+1000)) | 80 cases, 0 failures, max error 1.14e-13 | PASS |
| F-09 | 80 noisy sets scaled by 1e-3, 0.37, 8, 1e3 | centre, radius and rms scale by s (relative error <= 1e-9) | 80 cases, 0 failures, max error 2.19e-16 | PASS |
| F-10a | 80 noisy sets rotated by a random angle about the origin | centre rotates; radius and rms unchanged (1e-8*(R+|c|+1)) | 80 cases, 0 failures, max error 1.38e-08 | PASS |
| F-10b | 80 noisy sets with the point order shuffled | same fit regardless of order (1e-8*(R+|c|+1)) | 80 cases, 0 failures, max error 3.05e-09 | PASS |
| F-11a | 600 random grid selections (3..30 points); non-collinear ones | success: finite centre, radius > 0, finite rms >= 0 | 600 cases, 0 failures, max error 0 | PASS |
| F-11b | same selections, successful fits | reported rms equals RMS recomputed from the returned circle (1e-9*(1+R)) | 600 cases, 0 failures, max error 1.58e-16 | PASS |
| F-11c | random selections that happen to be collinear plus 300 deliberate grid lines (10 slopes, 3+ points) | all rejected as DegenerateGeometry | 300 cases, 0 failures, max error 0 | PASS |
| F-11d | same selections, non-collinear ones | a circle is returned (any 3+ non-collinear points define a circle) | 600 cases, 0 failures, max error 0 | PASS |
| F-11e | same selections, successful fits | fit rms <= independent pattern-search optimum (+1e-6 relative) | 600 cases, 0 failures, max error 0 | PASS |
| F-12a | 13-point fixture from PROBLEM2_TEST_REPORT.md | independent search reaches the documented reference RMS 2.66557740 (1e-6) | search optimum 2.665577402 | PASS |
| F-12b | same 13 points through fitCircle | RMS <= 2.66557740 + 1e-6 | RMS 2.665577402 | PASS |
| F-13a | 17-point fixture from CIRCLE_FITTING_DESIGN.md | independent search finds a circle at or below the documented better RMS 2.67306980 (+1e-6) | search optimum 2.6730698 | PASS |
| F-13b | same 17 points through fitCircle | RMS <= best known 2.67306980 (+1e-6), i.e. no better circle exists that the fit misses | RMS 2.6730698 at centre (8.2647712,7.8297652) R 6.730649; independent search RMS 2.6730698 (-2.91e-12% worse) | PASS |
| F-14 | (17,3) (17,5) (18,15) (18,17): non-collinear, rejected by the existing suite as NoConvergence | fit returns a circle no worse than the independent search, or rejection is justified because the line beats every finite circle | rejected NoConvergence; best circle in search box RMS 0.0830002584, straight-line RMS 0.0819305745 (line is at least as good, so no finite best circle exists) | PASS |
| E-01 | Horizontal ellipse, exact points | Centre, semi-axes and zero rotation recovered | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-02 | Vertical ellipse, exact points | Semi-axes swapped or rotation 90 degrees, centre recovered | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-03 | Rotated ellipse (several angles), exact points | Centre, semi-axes and rotation recovered | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-04 | Translated ellipse | Centre moves by the translation; axes and rotation unchanged | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-05 | Scaled ellipse | Centre and semi-axes scale; rotation unchanged | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-06 | Nearly circular ellipse | Stable recovery without rank loss | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-07 | Highly eccentric ellipse | Stable recovery of a high axis ratio | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-08 | Noisy elliptical data | Parameters within a noise-derived tolerance | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-09 | Partial elliptical arcs | Recovery from an arc, or a documented rejection | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-10 | Fewer than five distinct points | Insufficient-data error | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-11 | Degenerate data (collinear, duplicate-only) | Degenerate-geometry error | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-12 | Data fitting a hyperbola or parabola, singular design matrix | Invalid conic and singular system rejected | No ellipse source, target or API exists in the repository | NOT TESTED |
| E-13 | Recovered axes and rotation convention | Semi-axes positive and ordered, rotation in a stated range | No ellipse source, target or API exists in the repository | NOT TESTED |

SUMMARY pass=77 fail=0 not_tested=13 total=90
