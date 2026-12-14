# Testing Report

## Environment

| Item | Value |
|---|---|
| Automated + GUI tests run on | Ubuntu, g++ 13, freeglut 3.4 + Mesa software OpenGL, X virtual display (Xvfb), mouse/keyboard driven with `xdotool` |
| Compiler flags | `-std=c++11 -Wall -Wextra -pedantic` - **0 warnings** |
| Windows / Visual Studio build | **TO FILL IN after you build:** VS version = ______, result = Pass / Fail |

The GUI code paths (mouse events, drag callback, drawing) were exercised for real; the screenshots in
`Screenshots/` are from those runs. The same sources are used for the Visual Studio projects.

## A. Automated tests (`Tests/TestMain.cpp`) - 45 checks, 0 failed

Full log: `test_output.txt`. Highlights:

| Test | Expected | Actual | Status |
|---|---|---|---|
| Grid size / initial state | 400 points, all unselected | 400, 0 selected | Pass |
| Toggle select / deselect / out of range / clear | state flips, bad indices ignored | as expected | Pass |
| Canvas <-> grid round trip | identity | error < 1e-12 | Pass |
| Click near a point / between points / outside | picks / nothing / nothing | as expected | Pass |
| Zero-size window | no NaN / crash | finite | Pass |
| Rasterizer: zero, negative, NaN radius/center | empty result, no crash | empty | Pass |
| Rasterizer: circle far off the grid | empty, no crash | empty | Pass |
| Rasterizer: tiny circle between 4 points | the 4 nearest points | 4 | Pass |
| Rasterizer: center (9,9), r=5 | symmetric ring, 28 points | 28 | Pass |
| 20,000 random circles inside the grid | non-empty, inner <= outer, every point within 0.5 spacing | worst radial error 0.500, 4..52 points | Pass |
| Same 20,000 circles | one 8-connected ring, no gaps | 0 disconnected | Pass |
| 20,000 random circles partly/fully off-grid | no out-of-range index | 0 | Pass |
| Circle centered on the grid center | mirror-symmetric result | symmetric | Pass |
| Circle fit: 0 / 1 / 2 points, repeated points | "too few" | as expected | Pass |
| Circle fit: 3, 4, 20 collinear points | "collinear" | as expected | Pass |
| Circle fit: (0,0),(10,1),(19,0) nearly collinear | accepted, large circle | accepted, r > 30 | Pass |
| Circle fit: 2000 exact arcs (0.6..6.28 rad, random size/position) | recovered | 2000/2000, worst relative error 5.7e-14 | Pass |
| Circle fit: noisy partial arcs | geometric refinement improves on algebraic | better in 170/300 trials, never required worse | Pass |
| Circle fit of rasterized-circle points | recovers the original circle | center err < 0.2, radius err < 0.2 | Pass |
| Circle fit: NaN input | rejected safely | rejected | Pass |
| Ellipse fit: 4 points / collinear | too few / collinear | as expected | Pass |
| Ellipse: horizontal, vertical, rotated 30 deg, rotated -60 deg, nearly circular, exactly 5 points | parameters recovered | error < 1e-6 in every case | Pass |
| Ellipse: points on a circle | equal axes | 5.0 / 5.0 | Pass |
| Ellipse: 3000 random partial-arc sets | finite ellipse or clean rejection | 3000/3000 | Pass |

## B. GUI tests (driven with real mouse/keyboard events)

| # | Test | Expected | Actual | Status |
|---|---|---|---|---|
| 1 | Problem 1 startup | 20x20 gray grid, nothing else | `1_Problem1_Initial_Grid.png` | Pass |
| 2 | Circle drag | thin preview circle follows the mouse | `2_Problem1_Dragging_Preview.png` | Pass |
| 3 | Circle rasterization | blue points, thick blue original, thin red inner/outer | `3_Problem1_Circle_Rasterization.png` | Pass |
| 4 | Problem 1 reset | second press-drag clears first result | `4_Problem1_Second_Drag_Resets.png` | Pass |
| 5 | Click without drag / zero radius | no circle, no crash | app stays alive | Pass |
| 6 | Problem 2 startup | all gray | `5_Problem2_Initial_Grid.png` | Pass |
| 7 | Point selection | click -> blue, click again -> gray | `6_Problem2_Selected_Points.png` | Pass |
| 8 | Click between points | nothing selected | no change | Pass |
| 9 | `G` with 0 points | message, no crash | "need at least 3 selected points (selected: 0)" | Pass |
| 10 | `G` with 2 points | message, no crash | "... (selected: 2)" | Pass |
| 11 | `G` with 3 collinear points | rejected | "points are collinear" | Pass |
| 12 | `G` with valid points | circle displayed, points stay visible | `7_Problem2_Best_Fit_Circle.png` | Pass |
| 13 | Repeated `G` | refits current selection | works | Pass |
| 14 | `C` | grid gray, circle gone | `10_Problem2_After_Clear.png` | Pass |
| 15 | `E` (extra credit) | rotated ellipse through points | `8_Extra_Best_Fit_Ellipse.png` | Pass |
| 16 | `G` + `E` together | both shapes shown | `9_Extra_Circle_and_Ellipse_Together.png` | Pass |

## C. Problem 1 checklist from the reference material

| Item | Status |
|---|---|
| Exactly 400 points initially, all gray | Pass |
| Mouse-down establishes the exact (un-snapped) center | Pass |
| Dragging updates the radius | Pass |
| Mouse release stops the preview | Pass |
| Appropriate grid points turn blue | Pass |
| Original circle thick blue; inner/outer thin red | Pass |
| A second drag resets the previous result | Pass |
| Small and large circles | Pass (automated: radius 0.01 .. 40 grid units) |
| Circles near the canvas boundary / partly off-grid | Pass (automated) |
| Zero radius / empty selection | Pass |

## D. To do on your machine (Windows)

Build both projects in Visual Studio, run them, repeat B.1-B.16 quickly, and fill in the Environment table.
