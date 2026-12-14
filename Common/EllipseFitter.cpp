#include "EllipseFitter.h"
#include <algorithm>
#include <cmath>

namespace
{
    typedef double Mat3[3][3];
    typedef double Vec3[3];

    const double kMaxNormalizedAxis = 1e5;

    void Cross(const Vec3 u, const Vec3 v, Vec3 out)
    {
        out[0] = u[1] * v[2] - u[2] * v[1];
        out[1] = u[2] * v[0] - u[0] * v[2];
        out[2] = u[0] * v[1] - u[1] * v[0];
    }

    double Norm(const Vec3 v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

    //! Real roots of lambda^3 + c2 lambda^2 + c1 lambda + c0 = 0 (candidates; see notes inline).
    std::vector<double> CubicRoots(double c2, double c1, double c0)
    {
        std::vector<double> roots;
        // Depressed cubic t^3 + p t + q = 0 with lambda = t - c2/3.
        const double p = c1 - c2 * c2 / 3.0;
        const double q = 2.0 * c2 * c2 * c2 / 27.0 - c2 * c1 / 3.0 + c0;
        const double shift = -c2 / 3.0;
        const double disc = (q / 2.0) * (q / 2.0) + (p / 3.0) * (p / 3.0) * (p / 3.0);
        if (disc < 0.0) {                       // three distinct real roots: trigonometric form
            const double m = 2.0 * std::sqrt(-p / 3.0);
            const double arg = std::max(-1.0, std::min(1.0, 3.0 * q / (p * m)));
            const double theta = std::acos(arg) / 3.0;
            for (int k = 0; k < 3; ++k) {
                roots.push_back(m * std::cos(theta - 2.0 * GeometryUtils::kPi * k / 3.0) + shift);
            }
        } else {                                // one real root (+ a double root if disc ~ 0)
            const double s = std::sqrt(disc);
            const double u = std::cbrt(-q / 2.0 + s);
            const double v = std::cbrt(-q / 2.0 - s);
            roots.push_back(u + v + shift);
            roots.push_back(-(u + v) / 2.0 + shift);
        }
        // Newton polish on the original cubic.
        for (size_t i = 0; i < roots.size(); ++i) {
            double x = roots[i];
            for (int it = 0; it < 4; ++it) {
                const double f = ((x + c2) * x + c1) * x + c0;
                const double df = (3.0 * x + 2.0 * c2) * x + c1;
                if (std::fabs(df) < 1e-300) { break; }
                x -= f / df;
            }
            if (std::isfinite(x)) { roots[i] = x; }
        }
        return roots;
    }

    //! Unit eigenvector of m for eigenvalue lambda via the cross product of the two most
    //! independent rows of (m - lambda I). Returns false if the eigenspace is not 1-dimensional.
    bool Eigenvector(const Mat3 m, double lambda, Vec3 out)
    {
        Vec3 rows[3];
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) { rows[r][c] = m[r][c] - (r == c ? lambda : 0.0); }
        }
        Vec3 best = { 0, 0, 0 };
        double bestNorm = 0.0;
        for (int i = 0; i < 3; ++i) {
            Vec3 cr;
            Cross(rows[i], rows[(i + 1) % 3], cr);
            const double nrm = Norm(cr);
            if (nrm > bestNorm) { bestNorm = nrm; best[0] = cr[0]; best[1] = cr[1]; best[2] = cr[2]; }
        }
        if (!(bestNorm > 1e-14)) { return false; }
        for (int c = 0; c < 3; ++c) { out[c] = best[c] / bestNorm; }
        // Verify it really is an eigenvector (guards against a root that is not an eigenvalue).
        double scale = 0.0;
        for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c) scale = std::max(scale, std::fabs(m[r][c]));
        for (int r = 0; r < 3; ++r) {
            const double resid = rows[r][0] * out[0] + rows[r][1] * out[1] + rows[r][2] * out[2];
            if (std::fabs(resid) > 1e-6 * std::max(1.0, scale)) { return false; }
        }
        return true;
    }
}

EllipseFitResult EllipseFitter::Fit(const std::vector<Point2D>& input)
{
    EllipseFitResult out;
    const size_t n = input.size();
    for (size_t i = 0; i < n; ++i) {
        if (!GeometryUtils::IsFinite(input[i])) { out.status = FitUnstable; return out; }
    }
    // Count distinct points (an ellipse has 5 degrees of freedom).
    size_t distinct = 0;
    for (size_t i = 0; i < n; ++i) {
        bool seen = false;
        for (size_t j = 0; j < i && !seen; ++j) { seen = GeometryUtils::DistanceSquared(input[i], input[j]) < 1e-24; }
        if (!seen) { ++distinct; }
    }
    if (distinct < 5) { out.status = FitTooFewPoints; return out; }

    // ---- Normalize (translate to centroid, scale to unit RMS radius). ---------------------------
    Point2D mean;
    for (size_t i = 0; i < n; ++i) { mean.x += input[i].x; mean.y += input[i].y; }
    mean.x /= n; mean.y /= n;
    double meanSq = 0.0;
    for (size_t i = 0; i < n; ++i) { meanSq += GeometryUtils::DistanceSquared(input[i], mean); }
    const double s = std::sqrt(meanSq / n);
    if (!(s > 0.0)) { out.status = FitTooFewPoints; return out; }

    // ---- Scatter matrices of the quadratic part D1 = [x^2 xy y^2] and linear part D2 = [x y 1]. --
    Mat3 S1 = {}, S2 = {}, S3 = {};
    for (size_t i = 0; i < n; ++i) {
        const double x = (input[i].x - mean.x) / s, y = (input[i].y - mean.y) / s;
        const Vec3 d1 = { x * x, x * y, y * y };
        const Vec3 d2 = { x, y, 1.0 };
        for (int p = 0; p < 3; ++p) {
            for (int q = 0; q < 3; ++q) {
                S1[p][q] += d1[p] * d1[q];
                S2[p][q] += d1[p] * d2[q];
                S3[p][q] += d2[p] * d2[q];
            }
        }
    }

    // T = -S3^-1 S2^T  (maps the quadratic coefficients to the linear ones: a2 = T a1).
    // Column c of T solves S3 * T[:,c] = -(S2^T)[:,c] = -S2[c,:].
    Mat3 T;
    for (int c = 0; c < 3; ++c) {
        const Vec3 rhs = { -S2[c][0], -S2[c][1], -S2[c][2] };
        Vec3 col;
        if (!GeometryUtils::SolveLinearSystem<3>(S3, rhs, col)) {
            out.status = FitCollinear;          // S3 singular <=> all points on one line
            return out;
        }
        for (int r = 0; r < 3; ++r) { T[r][c] = col[r]; }
    }

    // Reduced scatter Q = S1 + S2 T (symmetric, a Schur complement), then M = C1^-1 Q where
    // C1 encodes the constraint 4AC - B^2 = 1 and C1^-1 = [[0,0,.5],[0,-1,0],[.5,0,0]].
    Mat3 Q;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            Q[r][c] = S1[r][c];
            for (int k = 0; k < 3; ++k) { Q[r][c] += S2[r][k] * T[k][c]; }
        }
    }
    Mat3 M;
    for (int c = 0; c < 3; ++c) {
        M[0][c] = 0.5 * Q[2][c];
        M[1][c] = -Q[1][c];
        M[2][c] = 0.5 * Q[0][c];
    }

    // ---- Eigen-decomposition of M: characteristic polynomial l^3 - tr l^2 + m l - det = 0. ------
    const double tr = M[0][0] + M[1][1] + M[2][2];
    const double minors = (M[0][0] * M[1][1] - M[0][1] * M[1][0]) + (M[0][0] * M[2][2] - M[0][2] * M[2][0]) +
                          (M[1][1] * M[2][2] - M[1][2] * M[2][1]);
    const double detM = M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) -
                        M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) +
                        M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]);
    const std::vector<double> lambdas = CubicRoots(-tr, minors, -detM);

    // Exactly one eigenvector satisfies the ellipse condition 4 a c - b^2 > 0 (Fitzgibbon et al.).
    Vec3 a1 = { 0, 0, 0 };
    double bestCondition = 0.0;
    for (size_t i = 0; i < lambdas.size(); ++i) {
        Vec3 v;
        if (!Eigenvector(M, lambdas[i], v)) { continue; }
        const double condition = 4.0 * v[0] * v[2] - v[1] * v[1];
        if (condition > bestCondition) { bestCondition = condition; a1[0] = v[0]; a1[1] = v[1]; a1[2] = v[2]; }
    }
    if (!(bestCondition > 0.0)) { out.status = FitUnstable; return out; }

    // Full conic in normalized coordinates: (A,B,C) = a1, (D,E,F) = T a1.
    const double A = a1[0], B = a1[1], C = a1[2];
    const double D = T[0][0] * a1[0] + T[0][1] * a1[1] + T[0][2] * a1[2];
    const double E = T[1][0] * a1[0] + T[1][1] * a1[1] + T[1][2] * a1[2];
    const double F = T[2][0] * a1[0] + T[2][1] * a1[1] + T[2][2] * a1[2];

    // ---- Conic -> geometric parameters. ----------------------------------------------------------
    const double delta = 4.0 * A * C - B * B;               // > 0 for an ellipse
    const double x0 = (B * E - 2.0 * C * D) / delta;         // center: gradient of the conic = 0
    const double y0 = (B * D - 2.0 * A * E) / delta;
    const double f0 = F + 0.5 * (D * x0 + E * y0);           // conic value at the center
    // In centered coordinates:  A u^2 + B uv + C v^2 = -f0. Eigenvalues of [[A, B/2],[B/2, C]]:
    const double mid = 0.5 * (A + C);
    const double rad = std::sqrt(0.25 * (A - C) * (A - C) + 0.25 * B * B);
    const double lMax = mid + rad, lMin = mid - rad;
    if (!(lMax > 0.0) && !(lMin < 0.0)) { out.status = FitUnstable; return out; }
    if (lMax == 0.0 || lMin == 0.0) { out.status = FitUnstable; return out; }
    const double axisA = -f0 / lMax;     // squared semi-axis along the direction of lMax
    const double axisB = -f0 / lMin;     // squared semi-axis along the perpendicular direction
    if (!(axisA > 0.0) || !(axisB > 0.0) || !std::isfinite(axisA) || !std::isfinite(axisB)) {
        out.status = FitUnstable;
        return out;
    }
    double phi = 0.5 * std::atan2(B, A - C);                 // direction where the form is largest
    double a = std::sqrt(axisA), b = std::sqrt(axisB);
    if (a < b) { std::swap(a, b); phi += 0.5 * GeometryUtils::kPi; }   // make "a" the major axis
    phi = std::fmod(phi, GeometryUtils::kPi);
    if (phi < 0.0) { phi += GeometryUtils::kPi; }
    if (a > kMaxNormalizedAxis) { out.status = FitUnstable; return out; }

    out.status = FitOk;
    out.center = Point2D(x0 * s + mean.x, y0 * s + mean.y);
    out.semiMajor = a * s;
    out.semiMinor = b * s;
    out.rotation = phi;
    return out;
}
