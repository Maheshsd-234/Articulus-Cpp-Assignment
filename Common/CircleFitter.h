#ifndef CircleFitter_h
#define CircleFitter_h

#include <vector>
#include "FitStatus.h"
#include "GeometryUtils.h"

//! Result of a circle fit. Lengths are in the units of the input points. Contains no drawing code.
struct CircleFitResult
{
    FitStatus status;
    Point2D center;             //!< final (geometric) best-fit center
    double radius;              //!< final (geometric) best-fit radius
    double rmsError;            //!< RMS of |distance to center - radius| over the points
    Point2D algebraicCenter;    //!< intermediate algebraic (Kasa) solution, kept for reporting
    double algebraicRadius;
    int refinementIterations;   //!< Levenberg-Marquardt iterations performed
    CircleFitResult() : status(FitTooFewPoints), radius(0.0), rmsError(0.0),
                        algebraicRadius(0.0), refinementIterations(0) {}
    bool ok() const { return status == FitOk; }
};

//! Best-fit circle through a set of 2D points, in two stages:
//!  1. Algebraic least squares: minimize sum (x^2 + y^2 + A x + B y + C)^2. This is LINEAR in
//!     (A, B, C), giving a 3x3 normal-equation system solved by Gaussian elimination with
//!     partial pivoting. Fast, closed form, and an excellent starting point - but it minimizes an
//!     algebraic quantity, which is biased towards smaller circles when the points cover only an arc.
//!  2. Geometric refinement: Levenberg-Marquardt on the true objective sum (dist_i - r)^2, i.e.
//!     the actual orthogonal distances from the points to the circle. Each iteration reuses the
//!     same 3x3 solver. Typically converges in a handful of iterations.
//! Inputs are centered and scaled first so the linear systems are well conditioned regardless of
//! where the points are. Degenerate inputs are reported through FitStatus, never by crashing.
class CircleFitter
{
public:
    static CircleFitResult Fit(const std::vector<Point2D>& points);
};

#endif // CircleFitter_h
