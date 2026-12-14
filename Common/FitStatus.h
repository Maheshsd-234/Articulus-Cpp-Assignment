#ifndef FitStatus_h
#define FitStatus_h

//! Outcome of a circle or ellipse fit. Fitters never throw or crash on bad input; they report
//! one of these values so the caller can show a message.
enum FitStatus
{
    FitOk = 0,
    FitTooFewPoints,    //!< fewer distinct points than the model needs (3 circle / 5 ellipse)
    FitCollinear,       //!< all points lie on one line: no circle/ellipse exists
    FitUnstable         //!< numerically ill-conditioned or non-finite result; rejected
};

inline const char* FitStatusText(FitStatus status)
{
    switch (status) {
    case FitOk:             return "ok";
    case FitTooFewPoints:   return "not enough distinct points";
    case FitCollinear:      return "points are collinear";
    case FitUnstable:       return "numerically unstable fit";
    }
    return "unknown";
}

#endif // FitStatus_h
