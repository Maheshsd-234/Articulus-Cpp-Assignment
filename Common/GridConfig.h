#ifndef GridConfig_h
#define GridConfig_h

//! Central place for every tunable constant of the grid and its presentation, so that no magic
//! numbers are scattered through the code.
namespace GridConfig
{
    //! Number of grid points along each axis (the grid is kDimension x kDimension).
    const int kDimension = 20;
    //! Empty border around the grid as a fraction of the smaller window dimension (per side).
    const double kMarginFraction = 0.08;
    //! A click selects a grid point only if it lands within this fraction of the grid spacing.
    const double kPickToleranceFraction = 0.40;

    // Colors (RGB, 0-255).
    struct Rgb { unsigned char r, g, b; };
    const Rgb kGray = { 127, 127, 127 };
    const Rgb kBlue = { 0, 70, 220 };
    const Rgb kRed = { 220, 0, 0 };
    const Rgb kGreen = { 0, 150, 60 };
    const Rgb kText = { 70, 70, 70 };

    // Sizes in pixels.
    const float kGridPointSize = 10.0f;
    const float kSelectedPointSize = 12.0f;
    const float kThinLine = 1.0f;
    const float kThickLine = 3.5f;
}

#endif // GridConfig_h
