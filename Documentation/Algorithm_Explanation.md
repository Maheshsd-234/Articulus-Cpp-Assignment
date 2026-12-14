# Algorithm Explanation

## 0. Shared foundation

**Grid.** 20 x 20 = 400 points, equal spacing, centered with an 8% margin, kept square when the window
is resized (`GridLayout::update`). Constants live in `GridConfig.h`.

**Two coordinate spaces (kept separate on purpose).**
*Canvas space* = pixels, origin top-left, Y down. *Grid space* = logical units where grid point
`(col,row)` sits at `(col,row)`. The mapping `canvas = origin + grid * spacing` is a uniform scale plus a
translation, so circles stay circles and angles are preserved. Everything mathematical (rasterizing,
fitting) works in grid space; only `GridLayout` converts. Consequences: the circle center is stored as a
real number in grid space (never snapped); a window resize cannot change a result; the fitters never see pixels.

**Picking a point (O(1)).** Instead of scanning 400 points, round the grid-space click position to the
nearest integer pair and accept it only if it is within 0.4 spacing of that point (so clicks between points
select nothing).

## 1. Problem 1 - circle rasterization

### Input handling
Press -> reset the grid, store the exact click as center (grid space), enter *Dragging*.
Motion (`glutMotionFunc`, newly forwarded by `Canvas`) -> radius = Euclidean distance from center to mouse,
kept as `double`. Release -> radius final, rasterize, highlight, draw three circles. A press/release with
(almost) no movement is a click and draws nothing.

### What does "nearest points" mean?
Selecting "all points with `| d - r | < tolerance`" with one global tolerance is fragile: too small leaves
gaps, too large gives a thick, ragged band whose width depends on the circle's orientation. Instead the
points are chosen like a *digital circle*:

For a circle with center `(cx,cy)` and radius `r` (grid units):

* **Steep parts (|y - cy| <= r/sqrt2).** For every grid row `j`, the circle crosses the line `y=j` at
  `x = cx +- sqrt(r^2 - (j-cy)^2)`. For each crossing pick the nearest grid column `round(x)`.
* **Flat parts (|x - cx| <= r/sqrt2).** Symmetric: for every grid column `i` pick the nearest row.

Along the dominant axis the circle moves at most one unit per step, so each step yields exactly one point
per side: no gaps and no redundant clusters. The two scans overlap by one grid line around the 45-degree
handover; without it a grid line can fall into a "dead zone" and leave a one-point gap (this was found by
the randomized connectivity test and fixed). Scan lines that do not actually cross the circle are skipped.

**Accuracy bound.** A chosen point is within 0.5 grid spacing of a true crossing along an axis, so its
radial error `|d - r|` is at most half a spacing. The test suite checks this on 20,000 random circles
(worst observed: exactly 0.500).

**Complexity.** O(N) for an N x N grid (2N scan lines), instead of O(N^2) for testing every point.

**Fallback.** A tiny circle lying between four points has no crossing on any grid line; then the point(s)
with minimal radial error are used if within 1/sqrt2 spacing (the largest possible distance from any
location to its nearest grid point). Otherwise (circle completely off the grid) nothing is highlighted - the
code never crashes on an empty selection.

### Inner and outer circles
The assignment does not give a formula; the interpretation used is
`r_inner = min d_i`, `r_outer = max d_i`, where `d_i` is the distance of chosen point `i` from the *original*
center. Both circles share the original center; they bracket the highlighted points like a tolerance band.

### Drawing
Original circle: thick blue (3.5 px). Inner/outer: thin red (1 px). The skeleton's `drawCircle` has no line
width and integer arguments, so `drawCircleEx` was added (width + sub-pixel center/radius, segment count
growing with radius so big circles stay round). Line width is restored after each call.

## 2. Problem 2 - best-fit circle

### Selection
Left-button press toggles the point under the cursor (gray <-> blue). `G` collects selected points as
`(col,row)`, calls `CircleFitter::Fit`, stores the result; `C` clears the selection and the fitted shapes.

### Stage 1 - algebraic least squares (closed form)
A circle `(x-a)^2 + (y-b)^2 = r^2` is `x^2 + y^2 + A x + B y + C = 0` with `a=-A/2`, `b=-B/2`,
`r^2 = (A^2+B^2)/4 - C`. For each point the residual `z_i + A x_i + B y_i + C` (with `z = x^2+y^2`) is
linear in `(A,B,C)`. Minimizing the sum of squares gives the 3x3 normal equations

```
| sum x^2  sum xy  sum x |   | A |       | sum x z |
| sum xy  sum y^2  sum y | * | B | = -   | sum y z |
| sum x    sum y     n   |   | C |       | sum z   |
```

solved by **Gaussian elimination with partial pivoting** (`GeometryUtils::SolveLinearSystem`): at each column the
row with the largest entry becomes the pivot, which keeps elimination stable; a pivot below
`1e-12 x` (largest entry) means "singular" and is reported instead of dividing by ~0.
Points are first **centered on their centroid and scaled to unit RMS radius** so the matrix entries are O(1) no
matter where the points are.

### Stage 2 - geometric refinement
The algebraic error is not the distance to the circle and is biased towards smaller circles when the points
cover only an arc. So the algebraic result seeds a **Levenberg-Marquardt** minimization of the true objective
`sum (|p_i - c| - r)^2` over `(a,b,r)`. Jacobian row: `[-(x-a)/d, -(y-b)/d, -1]`. Each iteration solves
`(J^T J + lambda diag(J^T J)) delta = -J^T res` with the same 3x3 solver; steps that do not lower the cost are
rejected (lambda x10), accepted steps lower lambda. It stops on a tiny step or no improvement (usually 3-10
iterations). The RMS orthogonal error is reported.

### Invalid / degenerate input (all reported through `FitStatus`, never a crash)
| Situation | Detection | Message |
|---|---|---|
| 0, 1, 2 points; or < 3 *distinct* points (repeats) | count of distinct points | need at least 3 points |
| collinear (exact or 1e-10 relative) | eigenvalues of the 2x2 covariance: `lambda_min <= 1e-10 lambda_max` | points are collinear |
| near-collinear, huge radius | `r^2 <= 0`, non-finite, or radius > 1e6 (normalized) | numerically unstable fit |
| NaN/Inf input | `isfinite` check | numerically unstable fit |
| singular normal equations | pivot test in the solver | numerically unstable fit |

Valid but nearly collinear sets (e.g. `(0,0),(10,1),(19,0)`) legitimately give a large circle and are accepted.

## 3. Extra credit - best-fit ellipse

Conic `A x^2 + B xy + C y^2 + D x + E y + F = 0`. Plain least squares can return a hyperbola or parabola.
The **direct least-squares** method of Fitzgibbon, Pilu and Fisher fixes the scale with the constraint
`4AC - B^2 = 1`, so any solution is an ellipse. In the numerically stable partitioned form of Halir and Flusser:

1. Normalize points (centroid, unit RMS).
2. With `D1 = [x^2, xy, y^2]`, `D2 = [x, y, 1]`: `S1 = D1^T D1`, `S2 = D1^T D2`, `S3 = D2^T D2`.
3. `T = -S3^-1 S2^T` (three 3x3 solves via the same Gaussian-elimination routine; singular `S3` <=> collinear points).
4. `M = C1^-1 (S1 + S2 T)` with `C1^-1 = [[0,0,1/2],[0,-1,0],[1/2,0,0]]`.
5. Eigenvectors of the 3x3 matrix `M`: eigenvalues are roots of the characteristic cubic, solved in closed
   form (trigonometric form for three real roots, Cardano otherwise) and polished with Newton steps; each
   eigenvector is the cross product of the two most independent rows of `M - lambda I`. Exactly one
   eigenvector satisfies `4 a c - b^2 > 0`; it is the ellipse's `(A,B,C)`, and `(D,E,F) = T (A,B,C)`.
6. Conic -> geometry: center from the gradient condition, `f0 =` conic value at center, axes
   `sqrt(-f0 / lambda_i)` from the eigenvalues of `[[A, B/2],[B/2, C]]`, rotation `0.5 atan2(B, A-C)`
   (adjusted so the *major* axis defines the angle). Undo the normalization.
7. Validation: >= 5 distinct points, finite positive axes, no absurd size.

Drawing: `drawEllipseEx` generates a rotated line loop. Because the grid->canvas map is a uniform scale +
translation, the ellipse's angle is unchanged and only its axes are scaled.
Complexity: O(n) to accumulate the scatter matrices, then constant work.
