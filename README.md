# Articulus C++ Assignment - Circle Rasterization, Best-Fit Circle, Best-Fit Ellipse

**Candidate:** Mahesh S D
**Language / API:** C++11, OpenGL + GLUT (the supplied skeleton), no third-party libraries.

| Program | Project | What it does |
|---|---|---|
| **Problem 1** | `Problem1_CircleRasterization` | Draw a circle with the mouse; the grid points that best represent it turn blue; original (thick blue) + inner/outer (thin red) circles are shown. |
| **Problem 2** | `Problem2_BestFitCircle` | Click grid points, press **G** for the best-fit circle, **C** to clear. |
| **Extra credit** | same program as Problem 2 | Press **E** for the best-fit (rotated) ellipse. |
| Tests | `Tests` | Console tests of all geometry code (no OpenGL needed). |

## Build and run (Windows, Visual Studio)

1. Open `Articulus_Assignment.sln` (made with VS 2013, works in VS 2015 / 2017 / 2019 / 2022).
   If VS offers to retarget the solution / Windows SDK, accept.
2. Select the **Win32** platform (the supplied `glut32.lib` is 32-bit; do not mix architectures).
3. Build the solution (**Ctrl+Shift+B**). Output goes to `bin\Debug` or `bin\Release`;
   `glut32.dll` is copied next to the executables automatically by a post-build step.
4. Set `Problem1_CircleRasterization` or `Problem2_BestFitCircle` as the startup project and run (**F5**),
   or double-click `bin\Debug\Problem1_CircleRasterization.exe` / `Problem2_BestFitCircle.exe`.

`glut.h`, `glut32.lib` and `glut32.dll` are the files supplied with the skeleton (in `Common\`);
nothing else is downloaded or needed.

**Linux / macOS (optional):** install a GLUT (`sudo apt install freeglut3-dev`) and run `make`; this
produces `./problem1`, `./problem2` and `./tests`. `make check` runs the tests.

**Running the tests on Windows:** set `Tests` as the startup project and run; it prints one
PASS/FAIL line per check and exits with code 0 when everything passes.

## Controls

**Problem 1**
- Left button **press**: sets the circle center (exact click position, *not* snapped to a grid point).
- **Drag**: sets the radius; a thin blue preview circle follows the mouse.
- **Release**: preview is replaced by the result: blue highlighted grid points, thick blue original
  circle, thin red inner and outer circles.
- Pressing again starts a new circle and resets the grid to gray. `ESC` quits.

**Problem 2**
- Left click on a grid point: select (blue) / deselect (gray). Clicks that are not close to a point do nothing.
- `G`: best-fit circle through the selected points. `E`: best-fit ellipse (extra credit). `C`: clear everything. `ESC`: quit.
- Not enough points, collinear points, etc. produce a message at the bottom of the window (and in the console).

## Code structure

```
Common/                       shared by both programs
  Canvas.h/.cpp               supplied framework + motion callback + float/line-width drawing helpers
  GridConfig.h                every constant (grid size, margins, colors, sizes) in one place
  GridModel.h/.cpp            selection state of the 20x20 points (pure data)
  GridLayout.h/.cpp           canvas pixels <-> grid space conversion, O(1) click-to-point picking
  GeometryUtils.h             Point2D, distances, Gaussian elimination with partial pivoting
  CircleRasterizer.h/.cpp     Problem 1 algorithm
  CircleFitter.h/.cpp         Problem 2 algorithm (algebraic LS + geometric refinement)
  EllipseFitter.h/.cpp        extra credit algorithm
Problem1_CircleRasterization/ MyCanvas (input, state, drawing) + main
Problem2_BestFitCircle/       MyCanvas (input, state, drawing) + main
Tests/TestMain.cpp            console test suite
Documentation/                Algorithm_Explanation.md, Testing_Report.md, Screenshots/
```

Responsibilities are strictly separated: **MyCanvas** handles events/state/drawing only; **GridModel**
holds data; **GridLayout** is the only place that knows about pixels; the **rasterizer/fitters** are
pure math with no OpenGL and no pixels, so they are unit-testable.

### Changes to the supplied framework
Only additive: (1) `onMouseMotion` virtual + `glutMotionFunc` forwarding (the skeleton registered no motion
callback, which dragging needs); (2) `drawPointEx / drawCircleEx / drawEllipseEx / drawText` helpers with
sub-pixel positions and line width (the original helpers take integers and cannot draw a thick line);
(3) `#ifdef _WIN32` around the `glut.h` include so the code also builds elsewhere. The original
`drawPoint`/`drawCircle` are unchanged apart from using portable `std::cos` etc.

## Algorithms in brief (details in `Documentation/Algorithm_Explanation.md`)

- **Two coordinate spaces.** The circle is stored in *grid space* (grid point `(col,row)` is at `(col,row)`),
  converted from/to pixels only by `GridLayout`. All geometry therefore is independent of window size.
- **Problem 1 - which points represent the circle?** Dominant-axis scan: where the circle is steeper than
  45 degrees, for each grid *row* take the two crossings and the nearest column; elsewhere do the same
  per *column*. One point per step along the dominant axis => a gap-free, one-point-thick ring within
  half a grid spacing of the ideal circle. O(grid dimension). Inner/outer radii = min/max distance of the
  chosen points from the center.
- **Problem 2 - best-fit circle.** (1) Algebraic least squares: linear 3x3 normal equations solved by
  Gaussian elimination with partial pivoting; (2) Levenberg-Marquardt refinement of the true geometric
  (orthogonal-distance) error. Data are centered/scaled first; < 3 points, repeated and collinear
  points, and non-finite or unstable results are detected and reported.
- **Extra credit - ellipse.** Direct least squares with the ellipse constraint `4AC - B^2 = 1`
  (Fitzgibbon-Pilu-Fisher, Halir-Flusser stable form), eigenproblem of a 3x3 matrix solved via a
  closed-form cubic. Needs >= 5 points. The method is from the published papers; the code is written
  from scratch.

## Known limitations / design decisions

- The assignment does not define "nearest points" or "inner/outer circle" precisely; the interpretation
  used (above) is documented and tested.
- In Problem 2 a fitted shape stays visible until the next `G`/`E`/`C`; changing the selection does not
  silently refit. Press `G` again to refit.
- `E` (ellipse) lives in the Problem 2 program so `G`/`C` behave exactly as specified.
- Win32 (x86) only, because the supplied `glut32.lib` is 32-bit.
- Text uses GLUT's built-in bitmap font; the status line can be clipped in very narrow windows.
