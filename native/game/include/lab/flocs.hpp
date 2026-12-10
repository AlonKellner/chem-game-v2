#pragma once
// A precipitate's flocs (GAME_SPEC §11, A precipitate's flocs; Stage 316). A liquid's fine grains clump: they meet by
// their Brownian motion, by the liquid's shear and by falling at different speeds (Smoluchowski's three rates), and
// those that are cohesive (fine) stick. A floc is fractal (Kranenburg): its excess density falls as its size to the
// power D - 3, so a floc a thousand grains across weighs little more than the liquid it holds, and falls at a speed by
// Ferguson and Church's drag (Stokes' where it is slow, a drag coefficient's where it is fast). A floc grows until the
// shear breaks it (its cap, smaller the harder the liquid is stirred) or until the flocs fill the liquid (they gel).
// What a vessel's flocs are is its state (lab's `Item::floc_m`); this is their laws. Pure.

#include <cstdint>

namespace lab::flocs {

// data/flocs.json
struct Constants {
	double fractal = 2.1; // a floc's fractal dimension D
	double cap_m = 1.9e-3; // the most a floc grows to in a liquid sheared at cap_shear_s or less
	double cap_shear_s = 30.0; // (a jar test's slow stir's mean velocity gradient, 1/s)
	double breakup = 0.5; // past it, the cap goes as the shear to minus this
	double cohesive_m = 20e-6; // grains finer than this stick when they meet; a grain this size sticks half the time
	double spread = 0.5; // the share of a floc's fall that one floc falls past another of its suspension at
	double c1 = 18.0, c2 = 1.0; // Ferguson and Church's drag: Stokes' 18, a natural grain's drag coefficient past it
};
const Constants &constants();

// the speed a grain of `excess_kg_m3` over a liquid of `liquid_kg_m3` and `viscosity` (Pa s) falls at, `diameter_m`
// across, m/s (Ferguson and Church: R g d^2 / (C1 nu + sqrt(0.75 C2 R g d^3)))
double fall_m_s(double excess_kg_m3, double diameter_m, double liquid_kg_m3, double viscosity);

// a floc's excess density over its liquid, `diameter_m` across, of grains `grain_m` across and `grain_excess_kg_m3`
// (Kranenburg's fractal floc; a floc no larger than its grain is the grain)
double excess_kg_m3(double diameter_m, double grain_m, double grain_excess_kg_m3);

// the share of meetings that stick for grains this size (1 / (1 + (d / cohesive)^4): a grain's cohesion goes as its size
// and its weight as its cube, so coarse grains part again)
double sticks(double grain_m);

// the most a floc grows to: the shear's cap (cap_m up to cap_shear_s, then as G^-breakup), and where the flocs, each
// holding the liquid of its whole size, fill the liquid (its grains' volume share `grains_share`, Kranenburg's
// phi (d / d0)^(3 - D) at 1)
double cap_m(double shear_s, double grain_m, double grains_share);

// What a liquid's suspension is, for its flocs' growth
struct Suspension {
	double grain_m = 0.0; // its grains' diameter (their volume's mean)
	double grain_excess_kg_m3 = 0.0; // their excess density over the liquid
	double grains_m3 = 0.0; // grains a cubic metre of the liquid, held up
	double liquid_kg_m3 = 1000.0, viscosity = 1.0016e-3, kelvin = 293.15;
	double shear_s = 0.0; // its mean velocity gradient, 1/s (a stirred liquid's sqrt(P / (mu V)))
};
// a floc `floc_m` across after `seconds` in it: grown by Smoluchowski's three rates (Brownian 8 kT / 3 mu, the shear's
// 4/3 G d^3, the falling's pi d^2 spread v) at the stickiness of its grains, dk/dt = sticks rate n / 2 for k grains a
// floc, k = (d / d0)^D; broken at once to its cap. A floc no larger than a grain is a grain. Its steps are its own
// (midpoints' steps of a tenth of k at most, so it is the same over one long step as over many short ones).
double grown_m(double floc_m, double seconds, const Suspension &s);

// how fast a floc `floc_m` across of this suspension's grains falls, m/s (a grain's, where it is no larger)
double floc_fall_m_s(double floc_m, const Suspension &s);

} // namespace lab::flocs
