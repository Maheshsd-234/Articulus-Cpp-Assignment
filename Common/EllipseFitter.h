#ifndef EllipseFitter_h
#define EllipseFitter_h

#include <vector>
#include "FitStatus.h"
#include "GeometryUtils.h"

//! Result of an ellipse fit. Lengths are in the units of the input points. No drawing code here.
struct EllipseFitResult
{
    FitStatus status;
    Point2D center;
    double semiMajor;       //!< half length of the longer axis
    double semiMinor;       //!< half length of the shorter axis
    double rotation;        //!< angle of the major axis from the +X axis, radians, in [0, pi)
    EllipseFitResult() : status(FitTooFewPoints), semiMajor(0.0), semiMinor(0.0), rotation(0.0) {}
    bool ok() const { return status == FitOk; }
};

//! Direct least-squares ellipse fit (Fitzgibbon-Pilu-Fisher) in the numerically stable
//! partitioned form of Halir and Flusser. The conic  A x^2 + B xy + C y^2 + D x + E y + F = 0
//! is fitted under the constraint 4AC - B^2 = 1, which makes the result an ELLIPSE by
//! construction (never a hyperbola or parabola). The constrained problem reduces to the
//! eigenproblem of a 3x3 matrix; its eigenvalues are the roots of a cubic, solved in closed form
//! (trigonometric / Cardano) and polished with Newton steps - no linear algebra library needed.
//! Needs at least 5 distinct points. Points are centered and scaled first for conditioning.
class EllipseFitter
{
public:
    static EllipseFitResult Fit(const std::vector<Point2D>& points);
};

#endif // EllipseFitter_h
