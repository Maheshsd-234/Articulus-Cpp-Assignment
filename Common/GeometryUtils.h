#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <cmath>

//! A point (or vector) in a 2D space. Used for both canvas (pixel) space and grid space; which
//! space a value lives in is always stated in the documentation of the function using it.
struct Point2D
{
    double x;
    double y;
    Point2D() : x(0.0), y(0.0) {}
    Point2D(double px, double py) : x(px), y(py) {}
};

namespace GeometryUtils
{
    const double kPi = 3.14159265358979323846;

    inline double DistanceSquared(const Point2D& a, const Point2D& b)
    {
        const double dx = a.x - b.x;
        const double dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    inline double Distance(const Point2D& a, const Point2D& b)
    {
        return std::sqrt(DistanceSquared(a, b));
    }

    inline bool IsFinite(const Point2D& p)
    {
        return std::isfinite(p.x) && std::isfinite(p.y);
    }

    //! Solve the N x N linear system  matrix * solution = rhs  by Gaussian elimination with
    //! partial (row) pivoting. Pivoting keeps the elimination numerically stable: at every step
    //! the row with the largest remaining entry in the current column becomes the pivot row.
    //! \return false if the matrix is (numerically) singular or the solution is not finite.
    //!         The tolerance is relative to the largest matrix entry, so it is scale independent.
    template <int N>
    bool SolveLinearSystem(const double (&matrix)[N][N], const double (&rhs)[N], double (&solution)[N])
    {
        static const double kRelativeSingularTolerance = 1e-12;
        double a[N][N + 1];                       // augmented matrix [matrix | rhs]
        double largest = 0.0;
        for (int r = 0; r < N; ++r) {
            for (int c = 0; c < N; ++c) {
                a[r][c] = matrix[r][c];
                largest = std::fmax(largest, std::fabs(matrix[r][c]));
            }
            a[r][N] = rhs[r];
        }
        if (!(largest > 0.0)) {
            return false;
        }
        for (int col = 0; col < N; ++col) {
            int pivot = col;
            for (int r = col + 1; r < N; ++r) {
                if (std::fabs(a[r][col]) > std::fabs(a[pivot][col])) {
                    pivot = r;
                }
            }
            if (!(std::fabs(a[pivot][col]) > kRelativeSingularTolerance * largest)) {
                return false;                     // singular (or NaN)
            }
            if (pivot != col) {
                for (int c = col; c <= N; ++c) {
                    const double tmp = a[col][c];
                    a[col][c] = a[pivot][c];
                    a[pivot][c] = tmp;
                }
            }
            for (int r = col + 1; r < N; ++r) {
                const double factor = a[r][col] / a[col][col];
                for (int c = col; c <= N; ++c) {
                    a[r][c] -= factor * a[col][c];
                }
            }
        }
        for (int r = N - 1; r >= 0; --r) {        // back substitution
            double sum = a[r][N];
            for (int c = r + 1; c < N; ++c) {
                sum -= a[r][c] * solution[c];
            }
            solution[r] = sum / a[r][r];
            if (!std::isfinite(solution[r])) {
                return false;
            }
        }
        return true;
    }
}

#endif // GeometryUtils_h
