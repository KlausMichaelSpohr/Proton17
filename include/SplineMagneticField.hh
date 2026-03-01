#pragma once
#include "G4MagneticField.hh"
#include <vector>

// Simple cubic spline interpolator for 1D data
class CubicSpline1D {
public:
    CubicSpline1D(const std::vector<double>& x, const std::vector<double>& y);
    double eval(double xval) const;
private:
    std::vector<double> x_, y_, a_, b_, c_, d_;
    void computeSpline();
};

class SplineMagneticField : public G4MagneticField {
public:
    SplineMagneticField(const std::vector<double>& z_mm, const std::vector<double>& Bx_tesla);
    virtual void GetFieldValue(const G4double Point[4], G4double* Bfield) const override;

    // New method to print z and Bx values
    void PrintFieldValues(double z_min, double z_max, double step) const;

private:
    CubicSpline1D spline_;
};


