#include "CircleFitter.h"
#include <algorithm>
#include <cmath>
#include "GeometryUtils.h"

namespace
{
    const double kDuplicateTolerance = 1e-12;       // relative to the data scale
    const double kCollinearEigenRatio = 1e-10;      // minor/major covariance eigenvalue
    const double kMaxNormalizedRadius = 1e6;        // beyond this a circle is a line for all purposes
    const int kMaxRefineIterations = 100;

    //! Number of distinct points (O(n^2) is fine: n <= 400 on this grid).
    size_t CountDistinct(const std::vector<Point2D>& pts, double tol)
    {
        size_t distinct = 0;
        for (size_t i = 0; i < pts.size(); ++i) {
            bool seen = false;
            for (size_t j = 0; j < i && !seen; ++j) {
                seen = GeometryUtils::DistanceSquared(pts[i], pts[j]) <= tol * tol;
            }
            if (!seen) {
                ++distinct;
            }
        }
        return distinct;
    }

    //! Sum of squared orthogonal residuals for the circle (a, b, r).
    double Cost(const std::vector<Point2D>& pts, double a, double b, double r)
    {
        double cost = 0.0;
        for (size_t i = 0; i < pts.size(); ++i) {
            const double res = std::sqrt((pts[i].x - a) * (pts[i].x - a) + (pts[i].y - b) * (pts[i].y - b)) - r;
            cost += res * res;
        }
        return cost;
    }
}

CircleFitResult CircleFitter::Fit(const std::vector<Point2D>& input)
{
    CircleFitResult out;
    const size_t n = input.size();
    for (size_t i = 0; i < n; ++i) {
        if (!GeometryUtils::IsFinite(input[i])) {
            out.status = FitUnstable;
            return out;
        }
    }
    if (n < 3) {
        out.status = FitTooFewPoints;
        return out;
    }

    // ---- Normalize: translate the centroid to the origin and scale to unit RMS radius. -------
    Point2D mean;
    for (size_t i = 0; i < n; ++i) { mean.x += input[i].x; mean.y += input[i].y; }
    mean.x /= n; mean.y /= n;
    double meanSq = 0.0;
    for (size_t i = 0; i < n; ++i) { meanSq += GeometryUtils::DistanceSquared(input[i], mean); }
    const double scale = std::sqrt(meanSq / n);
    if (!(scale > 0.0)) {                       // all points identical
        out.status = FitTooFewPoints;
        return out;
    }
    std::vector<Point2D> pts(n);
    for (size_t i = 0; i < n; ++i) {
        pts[i] = Point2D((input[i].x - mean.x) / scale, (input[i].y - mean.y) / scale);
    }
    if (CountDistinct(pts, kDuplicateTolerance) < 3) {
        out.status = FitTooFewPoints;           // repeated points do not add information
        return out;
    }

    // ---- Collinearity test: eigenvalues of the 2x2 covariance matrix. Since the RMS radius is 1
    // the trace is 1, so lambda_min = (1 - sqrt(1 - 4 det)) / 2 and lambda_max = 1 - lambda_min.
    double sxx = 0.0, syy = 0.0, sxy = 0.0;
    for (size_t i = 0; i < n; ++i) { sxx += pts[i].x * pts[i].x; syy += pts[i].y * pts[i].y; sxy += pts[i].x * pts[i].y; }
    sxx /= n; syy /= n; sxy /= n;
    const double det = sxx * syy - sxy * sxy;
    const double lambdaMin = 0.5 * (1.0 - std::sqrt(std::max(0.0, 1.0 - 4.0 * det)));
    const double lambdaMax = 1.0 - lambdaMin;
    if (lambdaMin <= kCollinearEigenRatio * lambdaMax) {
        out.status = FitCollinear;
        return out;
    }

    // ---- Stage 1: algebraic least squares (normal equations). ----------------------------------
    // Residual_i = z_i + A x_i + B y_i + C with z = x^2 + y^2.  Setting the gradient to zero gives
    //   [sum x^2  sum xy  sum x] [A]     [sum x z]
    //   [sum xy  sum y^2  sum y] [B] = - [sum y z]
    //   [sum x    sum y     n  ] [C]     [sum z  ]
    double sx = 0.0, sy = 0.0, sz = 0.0, sxz = 0.0, syz = 0.0;
    for (size_t i = 0; i < n; ++i) {
        const double z = pts[i].x * pts[i].x + pts[i].y * pts[i].y;
        sx += pts[i].x; sy += pts[i].y; sz += z;
        sxz += pts[i].x * z; syz += pts[i].y * z;
    }
    const double normal[3][3] = { { sxx * n, sxy * n, sx }, { sxy * n, syy * n, sy }, { sx, sy, static_cast<double>(n) } };
    const double rhs[3] = { -sxz, -syz, -sz };
    double abc[3];
    if (!GeometryUtils::SolveLinearSystem<3>(normal, rhs, abc)) {
        out.status = FitUnstable;
        return out;
    }
    double a = -abc[0] / 2.0;
    double b = -abc[1] / 2.0;
    const double radiusSq = (abc[0] * abc[0] + abc[1] * abc[1]) / 4.0 - abc[2];
    if (!std::isfinite(radiusSq) || !(radiusSq > 0.0) || !std::isfinite(a) || !std::isfinite(b)) {
        out.status = FitUnstable;
        return out;
    }
    double r = std::sqrt(radiusSq);
    if (r > kMaxNormalizedRadius) {
        out.status = FitUnstable;               // practically collinear
        return out;
    }
    out.algebraicCenter = Point2D(a * scale + mean.x, b * scale + mean.y);
    out.algebraicRadius = r * scale;

    // ---- Stage 2: Levenberg-Marquardt refinement of the geometric error. ----------------------
    double cost = Cost(pts, a, b, r);
    double lambda = 1e-3;
    int iter = 0;
    for (; iter < kMaxRefineIterations && cost > 1e-30; ++iter) {
        double jtj[3][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
        double jtr[3] = { 0, 0, 0 };
        for (size_t i = 0; i < n; ++i) {
            const double dx = pts[i].x - a, dy = pts[i].y - b;
            const double d = std::sqrt(dx * dx + dy * dy);
            const double res = d - r;
            // d(res)/d(a,b,r); a point exactly at the center has no defined direction.
            const double j[3] = { d > 1e-12 ? -dx / d : 0.0, d > 1e-12 ? -dy / d : 0.0, -1.0 };
            for (int p = 0; p < 3; ++p) {
                jtr[p] += j[p] * res;
                for (int q = 0; q < 3; ++q) { jtj[p][q] += j[p] * j[q]; }
            }
        }
        bool accepted = false;
        double step = 0.0;
        for (int attempt = 0; attempt < 30 && !accepted; ++attempt) {
            double damped[3][3];
            for (int p = 0; p < 3; ++p) {
                for (int q = 0; q < 3; ++q) { damped[p][q] = jtj[p][q]; }
                damped[p][p] += lambda * std::max(jtj[p][p], 1e-12);
            }
            const double negGrad[3] = { -jtr[0], -jtr[1], -jtr[2] };
            double delta[3];
            if (GeometryUtils::SolveLinearSystem<3>(damped, negGrad, delta)) {
                const double na = a + delta[0], nb = b + delta[1], nr = r + delta[2];
                if (nr > 0.0) {
                    const double newCost = Cost(pts, na, nb, nr);
                    if (newCost < cost) {
                        step = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
                        a = na; b = nb; r = nr;
                        cost = newCost;
                        lambda = std::max(lambda * 0.3, 1e-12);
                        accepted = true;
                        continue;
                    }
                }
            }
            lambda *= 10.0;
        }
        if (!accepted || step < 1e-13 * (1.0 + r)) {
            break;                              // converged (or cannot improve any further)
        }
    }

    if (!std::isfinite(a) || !std::isfinite(b) || !(r > 0.0) || !std::isfinite(r)) {
        out.status = FitUnstable;
        return out;
    }
    out.status = FitOk;
    out.center = Point2D(a * scale + mean.x, b * scale + mean.y);
    out.radius = r * scale;
    out.rmsError = std::sqrt(cost / n) * scale;
    out.refinementIterations = iter;
    return out;
}
