#include "SplineMagneticField.hh"
#include "G4SystemOfUnits.hh" // Include this header for unit definitions
#include <algorithm>
#include <stdexcept>
#include <iostream> // Include for printing to console

// --- CubicSpline1D Implementation ---
CubicSpline1D::CubicSpline1D(const std::vector<double>& x, const std::vector<double>& y)
    : x_(x), y_(y) { computeSpline(); }

void CubicSpline1D::computeSpline() {
    size_t n = x_.size();
    a_ = y_;
    b_.resize(n); c_.resize(n); d_.resize(n);
    std::vector<double> h(n-1), alpha(n-1), l(n), mu(n), z(n);
    for (size_t i = 0; i < n-1; ++i) h[i] = x_[i+1] - x_[i];
    for (size_t i = 1; i < n-1; ++i)
        alpha[i] = (3.0/h[i])*(a_[i+1]-a_[i]) - (3.0/h[i-1])*(a_[i]-a_[i-1]);
    l[0]=1; mu[0]=z[0]=0;
    for (size_t i=1; i<n-1; ++i) {
        l[i]=2*(x_[i+1]-x_[i-1])-h[i-1]*mu[i-1];
        mu[i]=h[i]/l[i];
        z[i]=(alpha[i]-h[i-1]*z[i-1])/l[i];
    }
    l[n-1]=1; z[n-1]=c_[n-1]=0;
    for (int j=n-2; j>=0; --j) {
        c_[j]=z[j]-mu[j]*c_[j+1];
        b_[j]=(a_[j+1]-a_[j])/h[j]-h[j]*(c_[j+1]+2*c_[j])/3.0;
        d_[j]=(c_[j+1]-c_[j])/(3.0*h[j]);
    }
}

double CubicSpline1D::eval(double xval) const {
    // Clamp to range
    if (xval <= x_.front()) return y_.front();
    if (xval >= x_.back()) return y_.back();
    // Find interval
    auto it = std::upper_bound(x_.begin(), x_.end(), xval);
    size_t i = std::distance(x_.begin(), it) - 1;
    double dx = xval - x_[i];
    return a_[i] + b_[i]*dx + c_[i]*dx*dx + d_[i]*dx*dx*dx;
}

// --- SplineMagneticField Implementation ---
SplineMagneticField::SplineMagneticField(const std::vector<double>& z_mm, const std::vector<double>& Bx_tesla)
    : spline_(z_mm, Bx_tesla) {}

void SplineMagneticField::GetFieldValue(const G4double Point[4], G4double* Bfield) const {
    double z = Point[2] / mm; // z in mm
    double Bx = spline_.eval(z); // Bx in Tesla
    Bfield[0] = Bx;
    Bfield[1] = 0.0;
    Bfield[2] = 0.0;
}

// New method to print z and Bx values
void SplineMagneticField::PrintFieldValues(double z_min, double z_max, double step) const {
    std::cout << "z (mm), Bx (Tesla)" << std::endl;
    for (double z = z_min; z <= z_max; z += step) {
        double Bx = spline_.eval(z); // Evaluate Bx at z
        std::cout << z << ", " << Bx << std::endl; // Print z and Bx
    }
}
