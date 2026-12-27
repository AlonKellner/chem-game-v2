#pragma once

#include <array>
#include <vector>

// A balloon's rubber simulated (GAME_SPEC §13 "A balloon's shape", Stage 1429): an axisymmetric thin membrane of an
// incompressible hyperelastic rubber (Gent-Gent, Mangan & Destrade 2015, eq. 3.2), its rest shape a sphere with an opening
// at its foot whose rim is held at a mouth's radius, holding a volume: the least of its strain energy at that volume, the
// pressure its Lagrange multiplier (a membrane's balance, Yang & Feng's equations, in their weak form). Run at build time
// (native/datagen/balloongen.cpp) and by the tests at the source's own conditions. Lengths in cm, pressures and moduli in
// Pa, volumes in mL (cm^3).
namespace lab::balloon::solve {

// the rubber: W = -c1 Jm ln(1 - (I1 - 3) / Jm) + c2 ln(I2 / 3) (Pa)
struct Rubber {
	double c1 = 0.0, c2 = 0.0, jm = 0.0;
};
// dW/dl1 at the principal stretches (l1, l2), the third 1 / (l1 l2), Pa
double w1(const Rubber &rubber, double l1, double l2);
// a thin sphere's inflation by the same law (Mangan & Destrade's eq. 2.14): P = delta W'(l) / l^2, delta its thickness
// over its radius, at rest
double sphere_pressure(const Rubber &rubber, double delta, double stretch);

// the rest shape: a sphere of `radius` with an opening at its foot of radius `neck`, `thickness` thick
struct Rest {
	double radius = 0.0, neck = 0.0, thickness = 0.0;
};
// one membrane solved: its pressure (the volume's Lagrange multiplier), its top's stretch, its volume (mL), its rim's radius
// and its height (its rim under its top)
struct Solved {
	bool ok = false;
	double pressure = 0.0, top = 1.0, ml = 0.0, rim = 0.0, height = 0.0;
	// its nodes from its top to its rim, SEGMENTS + 1: r and y (down from its top), and the stretches there
	std::vector<double> r, y, l1, l2;
};
// The shell as SEGMENTS pieces of equal rest length along its meridian (a cone's frustum each), its strain energy the law's
// over each piece's rest volume; its balance the least of that energy at its volume (the pressure the multiplier), found
// by Newton's on the Lagrangian (its Hessian by differences, a step halved till it lessens the imbalance; a fixed most of
// rounds). Its top and its rim's radius held, its rim free to move up and down.
inline constexpr int SEGMENTS = 96;
Solved rest_state(const Rest &rest);
// settled on a mouth of radius `mouth` holding `ml` (none: at no pressure), from a state near it (its rim moved to the
// mouth); ok false where Newton's does not meet it within 1e-11 of the rest's forces
Solved settle(const Rubber &rubber, const Rest &rest, double mouth, double ml, const Solved &from);

// The few-parameter shape (GAME_SPEC §6 Cells and profiles: a few numbers, never a grid of points): its meridian's length
// (cm), its angle from across along it (0 at its top, turning down) a Chebyshev series in the share of its length of
// PHI_TERMS terms, and its rubber's thinning 1 / (l1 l2) along it a series of THIN_TERMS. The profile is that angle
// integrated, its rim moved onto the mouth.
inline constexpr int PHI_TERMS = 12, THIN_TERMS = 5;
inline constexpr int SHAPE_NUMBERS = 1 + PHI_TERMS + THIN_TERMS; // length, the angle's terms, the thinning's terms
using Shape = std::array<double, SHAPE_NUMBERS>;
// fitted by least squares to a solved membrane on a mouth (its rim's radius); `worst` the fit's greatest distance from it, cm
Shape fit(const Solved &solved, double mouth, double &worst);
// the shape's profile at n + 1 places from its top to its rim: r, y (down from its top), and the thinning
void profile_of(const Shape &shape, double mouth, int n, std::vector<double> &r, std::vector<double> &y, std::vector<double> &thinned, int substeps = 16);
// the volume a profile holds over its rim's plane, mL
double volume_of(const std::vector<double> &r, const std::vector<double> &y);

// (under its least taut volume) the membrane slack, a limp sleeve (no pressure holds it; how slack rubber folds is not
// simulated, data/simplifications.json): its least taut profile's heights by k, its radii k of its own and 1 - k of a flat
// disc's on the mouth; its thinning as there. k from 1 (taut) to 0 (empty, flat on the mouth), its volume rising with k.
Solved limp(const Solved &taut, double mouth, double k);

} // namespace lab::balloon::solve
