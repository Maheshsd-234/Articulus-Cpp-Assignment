// Console tests for the pure-logic modules (no OpenGL needed). Prints a PASS/FAIL line per check
// and returns a non-zero exit code if anything fails. Build: see README ("Running the tests").
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <vector>
#include <algorithm>
#include "../Common/CircleRasterizer.h"
#include "../Common/CircleFitter.h"
#include "../Common/EllipseFitter.h"
#include "../Common/GridLayout.h"
#include "../Common/GridModel.h"
#include "../Common/Compat.h"

static int g_failures = 0;
static int g_checks = 0;

static void Check(bool ok, const char* name, const char* detail = "")
{
    ++g_checks;
    if (!ok) { ++g_failures; }
    std::printf("[%s] %s %s\n", ok ? "PASS" : "FAIL", name, detail);
}

static double Rand01() { return std::rand() / (RAND_MAX + 1.0); }
static double RandRange(double lo, double hi) { return lo + (hi - lo) * Rand01(); }

static bool Near(double a, double b, double tol) { return std::fabs(a - b) <= tol; }

// ---------------------------------------------------------------- grid model / layout
static void TestGrid()
{
    GridModel g;
    Check(g.pointCount() == 400, "grid has 400 points");
    Check(g.selectedCount() == 0, "all points start unselected");
    Check(g.toggle(3, 4) && g.isSelected(3, 4) && g.selectedCount() == 1, "toggle selects");
    Check(!g.toggle(3, 4) && !g.isSelected(3, 4) && g.selectedCount() == 0, "toggle again deselects");
    g.setSelected(-1, 5, true); g.setSelected(20, 0, true);
    Check(g.selectedCount() == 0, "out-of-range selections ignored");
    g.setSelected(0, 0, true); g.setSelected(19, 19, true); g.clearSelection();
    Check(g.selectedCount() == 0 && g.selectedPoints().empty(), "clearSelection resets");

    GridLayout layout;
    layout.update(640, 640);
    const Point2D c = layout.gridToCanvas(Point2D(7.25, 3.5));
    const Point2D back = layout.canvasToGrid(c);
    Check(Near(back.x, 7.25, 1e-12) && Near(back.y, 3.5, 1e-12), "canvas<->grid round trip");
    GridIndex idx;
    const Point2D p = layout.gridToCanvas(Point2D(5, 9));
    Check(layout.pickGridPoint(Point2D(p.x + 2, p.y - 2), idx) && idx.col == 5 && idx.row == 9, "pick near a point");
    Check(!layout.pickGridPoint(Point2D(p.x + layout.spacing() * 0.5, p.y), idx), "click between points selects nothing");
    Check(!layout.pickGridPoint(Point2D(-50, -50), idx), "click outside grid selects nothing");
    layout.update(0, 0);   // minimized window must not blow up
    Check(std::isfinite(layout.canvasToGrid(Point2D(1, 1)).x), "zero-size window is safe");
}

// ---------------------------------------------------------------- rasterizer
static bool Connected8(const std::vector<GridIndex>& pts)
{
    if (pts.empty()) return true;
    std::vector<int> label(pts.size(), 0);
    std::vector<size_t> stack(1, 0);
    label[0] = 1;
    size_t seen = 1;
    while (!stack.empty()) {
        const size_t cur = stack.back(); stack.pop_back();
        for (size_t j = 0; j < pts.size(); ++j) {
            if (!label[j] && std::abs(pts[j].col - pts[cur].col) <= 1 && std::abs(pts[j].row - pts[cur].row) <= 1) {
                label[j] = 1; ++seen; stack.push_back(j);
            }
        }
    }
    return seen == pts.size();
}

static void TestRasterizer()
{
    RasterizedCircle r = CircleRasterizer::Rasterize(Point2D(9.5, 9.5), 0.0, 20);
    Check(r.empty(), "zero radius -> empty, no crash");
    r = CircleRasterizer::Rasterize(Point2D(9.5, 9.5), -3.0, 20);
    Check(r.empty(), "negative radius -> empty");
    r = CircleRasterizer::Rasterize(Point2D(std::nan(""), 1.0), 3.0, 20);
    Check(r.empty(), "NaN center -> empty");
    r = CircleRasterizer::Rasterize(Point2D(500, 500), 3.0, 20);
    Check(r.empty(), "circle far outside the grid -> empty");
    r = CircleRasterizer::Rasterize(Point2D(9.5, 9.5), 0.6, 20);
    Check(!r.empty() && r.points.size() == 4, "tiny circle between 4 points -> 4 nearest points");
    r = CircleRasterizer::Rasterize(Point2D(9.0, 9.0), 5.0, 20);
    {
        char b[64];
        std::snprintf(b, sizeof b, "(got %u)", (unsigned)r.points.size());
        Check(r.points.size() == 28, "integer-centered r=5 circle has 28 points", b);
    }
    Check(Near(r.innerRadius, 5.0 - 0.0, 1.0) && r.outerRadius >= r.innerRadius, "inner <= outer");

    // Randomized invariants over many circles that lie inside the grid.
    std::srand(12345);
    int bad = 0, disconnected = 0, trials = 0;
    double worstError = 0.0;
    size_t minPts = 1000000, maxPts = 0;
    for (int t = 0; t < 20000; ++t) {
        const double rad = RandRange(1.0, 9.0);
        const Point2D c(RandRange(rad, 19 - rad), RandRange(rad, 19 - rad));
        const RasterizedCircle rc = CircleRasterizer::Rasterize(c, rad, 20);
        ++trials;
        if (rc.empty()) { ++bad; continue; }
        worstError = std::max(worstError, rc.maxRadialError);
        minPts = std::min(minPts, rc.points.size()); maxPts = std::max(maxPts, rc.points.size());
        if (rc.innerRadius > rc.outerRadius + 1e-12) ++bad;
        if (!Connected8(rc.points)) ++disconnected;
        // every chosen point must be within the radial tolerance
        for (size_t i = 0; i < rc.points.size(); ++i) {
            const double e = std::fabs(GeometryUtils::Distance(c, Point2D(rc.points[i].col, rc.points[i].row)) - rad);
            if (e > 0.5 + 1e-9) ++bad;
        }
        // no *unchosen* point may be closer to the circle than the worst chosen... (looser: gap check)
    }
    char buf[128];
    std::snprintf(buf, sizeof buf, "(%d circles, worst radial error %.3f grid units, %u..%u points)", trials, worstError, (unsigned)minPts, (unsigned)maxPts);
    Check(bad == 0, "20000 random circles: non-empty, inner<=outer, every point within 0.5 spacing", buf);
    Check(disconnected == 0, "20000 random circles: result is one 8-connected ring (no gaps)");

    // Circles that extend beyond the grid / near the borders must not crash and stay in range.
    int oob = 0;
    for (int t = 0; t < 20000; ++t) {
        const Point2D c(RandRange(-10, 30), RandRange(-10, 30));
        const RasterizedCircle rc = CircleRasterizer::Rasterize(c, RandRange(0.01, 40.0), 20);
        for (size_t i = 0; i < rc.points.size(); ++i)
            if (rc.points[i].col < 0 || rc.points[i].col > 19 || rc.points[i].row < 0 || rc.points[i].row > 19) ++oob;
    }
    Check(oob == 0, "20000 random circles partly/fully off-grid: all indices stay in range");

    // Symmetry: a circle centered on the grid center selects a symmetric set.
    r = CircleRasterizer::Rasterize(Point2D(9.5, 9.5), 6.3, 20);
    bool sym = true;
    for (size_t i = 0; i < r.points.size(); ++i) {
        const GridIndex m(19 - r.points[i].col, r.points[i].row);
        bool f = false;
        for (size_t j = 0; j < r.points.size(); ++j) f = f || (r.points[j].col == m.col && r.points[j].row == m.row);
        sym = sym && f;
    }
    Check(sym, "grid-centered circle gives a mirror-symmetric result");
}

// ---------------------------------------------------------------- circle fitter
static std::vector<Point2D> ArcPoints(double cx, double cy, double r, double a0, double a1, int n)
{
    std::vector<Point2D> v;
    for (int i = 0; i < n; ++i) {
        const double a = a0 + (a1 - a0) * i / (n > 1 ? n - 1 : 1);
        v.push_back(Point2D(cx + r * std::cos(a), cy + r * std::sin(a)));
    }
    return v;
}

static void TestCircleFitter()
{
    std::vector<Point2D> v;
    CircleFitResult f = CircleFitter::Fit(v);
    Check(f.status == FitTooFewPoints, "0 points -> too few");
    v.push_back(Point2D(1, 1));
    Check(CircleFitter::Fit(v).status == FitTooFewPoints, "1 point -> too few");
    v.push_back(Point2D(4, 2));
    Check(CircleFitter::Fit(v).status == FitTooFewPoints, "2 points -> too few");
    v.push_back(Point2D(4, 2)); v.push_back(Point2D(1, 1));
    Check(CircleFitter::Fit(v).status == FitTooFewPoints, "repeated points (only 2 distinct) -> too few");

    v.clear(); v.push_back(Point2D(0, 0)); v.push_back(Point2D(1, 1)); v.push_back(Point2D(2, 2));
    Check(CircleFitter::Fit(v).status == FitCollinear, "3 collinear (diagonal) -> collinear");
    v.clear(); for (int i = 0; i < 20; ++i) v.push_back(Point2D(i, 7));
    Check(CircleFitter::Fit(v).status == FitCollinear, "20 collinear (row) -> collinear");
    v.clear(); v.push_back(Point2D(0, 0)); v.push_back(Point2D(3, 1)); v.push_back(Point2D(6, 2)); v.push_back(Point2D(9, 3));
    Check(CircleFitter::Fit(v).status == FitCollinear, "4 collinear (slope 1/3) -> collinear");

    v.clear(); v.push_back(Point2D(0, 0)); v.push_back(Point2D(10, 1)); v.push_back(Point2D(19, 0));
    f = CircleFitter::Fit(v);
    Check(f.ok() && f.radius > 30, "nearly collinear but valid -> big circle accepted");

    // Exact circle, full and partial arcs, various positions/scales.
    int ok = 0, total = 0;
    double worstC = 0, worstR = 0;
    for (int t = 0; t < 2000; ++t) {
        const double r = RandRange(0.5, 30), cx = RandRange(-20, 40), cy = RandRange(-20, 40);
        const double span = RandRange(0.6, 6.28);
        const double a0 = RandRange(0, 6.28);
        std::vector<Point2D> pts = ArcPoints(cx, cy, r, a0, a0 + span, 3 + std::rand() % 30);
        const CircleFitResult fr = CircleFitter::Fit(pts);
        ++total;
        if (fr.ok()) {
            worstC = std::max(worstC, GeometryUtils::Distance(fr.center, Point2D(cx, cy)) / r);
            worstR = std::max(worstR, std::fabs(fr.radius - r) / r);
            if (GeometryUtils::Distance(fr.center, Point2D(cx, cy)) / r < 1e-5 && std::fabs(fr.radius - r) / r < 1e-5) ++ok;
        }
    }
    char buf[160];
    std::snprintf(buf, sizeof buf, "(%d/%d exact; worst rel. center err %.1e, radius err %.1e)", ok, total, worstC, worstR);
    Check(ok >= total - 5, "exact points on arcs of 0.6..6.28 rad recovered", buf);

    // Noisy partial arc: geometric refinement must beat (or tie) the algebraic estimate.
    int better = 0, worse = 0;
    for (int t = 0; t < 300; ++t) {
        const double r = 8.0;
        std::vector<Point2D> pts = ArcPoints(10, 10, r, 0.2, 1.6, 12);
        for (size_t i = 0; i < pts.size(); ++i) { pts[i].x += RandRange(-0.15, 0.15); pts[i].y += RandRange(-0.15, 0.15); }
        const CircleFitResult fr = CircleFitter::Fit(pts);
        if (!fr.ok()) continue;
        const double eAlg = std::fabs(fr.algebraicRadius - r), eGeo = std::fabs(fr.radius - r);
        if (eGeo <= eAlg) ++better; else ++worse;
    }
    std::snprintf(buf, sizeof buf, "(refined closer to truth in %d of %d trials)", better, better + worse);
    Check(better > worse, "geometric refinement improves on algebraic fit for noisy arcs", buf);

    // Real use case: grid points picked on a rasterized circle.
    RasterizedCircle rc = CircleRasterizer::Rasterize(Point2D(9.3, 10.1), 6.2, 20);
    std::vector<Point2D> gp;
    for (size_t i = 0; i < rc.points.size(); ++i) gp.push_back(Point2D(rc.points[i].col, rc.points[i].row));
    f = CircleFitter::Fit(gp);
    std::snprintf(buf, sizeof buf, "(center %.3f,%.3f r=%.3f rms=%.3f iters=%d)", f.center.x, f.center.y, f.radius, f.rmsError, f.refinementIterations);
    Check(f.ok() && GeometryUtils::Distance(f.center, Point2D(9.3, 10.1)) < 0.2 && std::fabs(f.radius - 6.2) < 0.2,
          "fit of rasterized circle points recovers the original circle", buf);

    // Non-finite input.
    v.clear(); v.push_back(Point2D(0, 0)); v.push_back(Point2D(1, 0)); v.push_back(Point2D(std::nan(""), 1));
    Check(CircleFitter::Fit(v).status == FitUnstable, "NaN input rejected safely");
}

// ---------------------------------------------------------------- ellipse fitter
static std::vector<Point2D> EllipsePoints(double cx, double cy, double a, double b, double rot, int n, double span = 6.283185307179586)
{
    std::vector<Point2D> v;
    for (int i = 0; i < n; ++i) {
        const double t = span * i / n + 0.3;
        const double ex = a * std::cos(t), ey = b * std::sin(t);
        v.push_back(Point2D(cx + ex * std::cos(rot) - ey * std::sin(rot), cy + ex * std::sin(rot) + ey * std::cos(rot)));
    }
    return v;
}

static double AngleDiffMod180(double a, double b)
{
    double d = std::fmod(std::fabs(a - b), GeometryUtils::kPi);
    return std::min(d, GeometryUtils::kPi - d);
}

static void TestEllipseFitter()
{
    std::vector<Point2D> v = EllipsePoints(5, 5, 4, 2, 0, 4);
    Check(EllipseFitter::Fit(v).status == FitTooFewPoints, "4 points -> too few for an ellipse");
    v.clear(); for (int i = 0; i < 8; ++i) v.push_back(Point2D(i, 2 * i + 1));
    Check(EllipseFitter::Fit(v).status == FitCollinear, "collinear points -> rejected");

    struct Case { const char* name; double cx, cy, a, b, rot; int n; };
    const Case cases[] = {
        { "horizontal ellipse", 10, 9, 6, 3, 0.0, 12 },
        { "vertical ellipse", 9, 10, 2, 7, 1.5707963267948966, 12 },
        { "rotated ellipse (30 deg)", 10, 10, 7, 3, 0.5235987755982988, 16 },
        { "rotated ellipse (-60 deg)", 8, 11, 6, 2.5, -1.0471975511965976, 16 },
        { "nearly circular ellipse", 10, 10, 5.0, 4.8, 0.7, 16 },
        { "exactly 5 points", 10, 10, 6, 3, 0.4, 5 },
    };
    for (size_t k = 0; k < sizeof cases / sizeof cases[0]; ++k) {
        const Case& c = cases[k];
        const EllipseFitResult e = EllipseFitter::Fit(EllipsePoints(c.cx, c.cy, c.a, c.b, c.rot, c.n));
        const double major = std::max(c.a, c.b), minor = std::min(c.a, c.b);
        const double rot = c.a >= c.b ? c.rot : c.rot + GeometryUtils::kPi / 2;
        bool ok = e.ok() && Near(e.center.x, c.cx, 1e-6) && Near(e.center.y, c.cy, 1e-6) &&
                  Near(e.semiMajor, major, 1e-6) && Near(e.semiMinor, minor, 1e-6);
        if (std::fabs(major - minor) > 0.5) ok = ok && AngleDiffMod180(e.rotation, rot) < 1e-6;
        char buf[160];
        std::snprintf(buf, sizeof buf, "(c=%.4f,%.4f a=%.4f b=%.4f rot=%.4f)", e.center.x, e.center.y, e.semiMajor, e.semiMinor, e.rotation);
        Check(ok, c.name, buf);
    }
    // Circle points through the ellipse fitter -> a ~= b.
    const EllipseFitResult e = EllipseFitter::Fit(ArcPoints(10, 10, 5, 0, 6.2, 12));
    Check(e.ok() && Near(e.semiMajor, 5, 1e-6) && Near(e.semiMinor, 5, 1e-6), "points on a circle -> equal axes");

    // Poorly distributed (partial arc) data must never crash and must give a finite ellipse or a clean rejection.
    int clean = 0, total = 0;
    for (int t = 0; t < 3000; ++t) {
        std::vector<Point2D> pts = EllipsePoints(RandRange(5, 15), RandRange(5, 15), RandRange(1, 9), RandRange(1, 9), RandRange(0, 3.1),
                                                 5 + std::rand() % 12, RandRange(0.4, 3.0));
        const EllipseFitResult r = EllipseFitter::Fit(pts);
        ++total;
        if (!r.ok() || (std::isfinite(r.semiMajor) && std::isfinite(r.semiMinor) && r.semiMinor > 0 && r.semiMajor >= r.semiMinor)) ++clean;
    }
    Check(clean == total, "3000 random partial-arc point sets: finite ellipse or clean rejection");

    // Integer grid points as the app would produce.
    std::vector<Point2D> gp;
    gp.push_back(Point2D(4, 9)); gp.push_back(Point2D(6, 6)); gp.push_back(Point2D(10, 5)); gp.push_back(Point2D(14, 6));
    gp.push_back(Point2D(16, 9)); gp.push_back(Point2D(14, 12)); gp.push_back(Point2D(10, 13)); gp.push_back(Point2D(6, 12));
    const EllipseFitResult g = EllipseFitter::Fit(gp);
    char buf[160];
    std::snprintf(buf, sizeof buf, "(c=%.3f,%.3f a=%.3f b=%.3f rot=%.3f)", g.center.x, g.center.y, g.semiMajor, g.semiMinor, g.rotation);
    Check(g.ok() && g.semiMajor > g.semiMinor && Near(g.center.x, 10, 0.5), "8 grid points around an ellipse", buf);
}

int main()
{
    TestGrid();
    TestRasterizer();
    TestCircleFitter();
    TestEllipseFitter();
    std::printf("\n%d checks, %d failed\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
