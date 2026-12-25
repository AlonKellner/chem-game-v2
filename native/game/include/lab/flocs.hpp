#pragma once

#include "chem/quantity.hpp"
// A precipitate's flocs (GAME_SPEC §11, A precipitate's flocs; Stage 316). A liquid's fine grains clump: they meet by
// their Brownian motion, by the liquid's shear and by falling at different speeds (Smoluchowski's three rates), and
// those that are cohesive (fine) stick. A floc is fractal (Kranenburg): its excess density falls as its size to the
// power D - 3, so a floc a thousand grains across weighs little more than the liquid it holds, and falls at a speed by
// Ferguson and Church's drag (Stokes' where it is slow, a drag coefficient's where it is fast). A floc grows until the
// shear breaks it (its cap, smaller the harder the liquid is stirred) or until the flocs fill the liquid (they gel).
// Crowded, they fall slower (Richardson and Zaki's hindrance on the flocs' share of the liquid); gelled, they are a
// network that drains as a packed bed does (Kozeny and Carman), its mesh the flocs' size where they fill the liquid,
// and settles to a sludge that packs ever slower as its mesh closes (Stage 316's zone settling).
// What a vessel's flocs are is its state (lab's `Item::floc_m`, `bed_share`); this is their laws. Pure.

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace lab::flocs {

// data/flocs.json
struct Constants {
	double fractal = 2.1; // a floc's fractal dimension D
	double cap_m = 0.995e-3; // the most a floc grows to in a liquid sheared at cap_shear_s or less
	double cap_shear_s = 30.0; // (a jar test's slow stir's mean velocity gradient, 1/s)
	double breakup = 0.5; // past it, the cap goes as the shear to minus this
	double cohesive_m = 20e-6; // grains finer than this stick when they meet; a grain this size sticks half the time
	std::map<std::string, double, std::less<>> cohesive_of; // (Stage 522) m: a solid's own, where it has one (0: its grains never stick, their surfaces holding them apart)
	// (Stage 1166) what a solid's own surface charge holds apart in a liquid of few salts: how much of a counter-ion of one
	// charge lets every meeting stick (its critical coagulation concentration), how much less a more charged one takes
	// (as z^-valence), and how fast the sticking falls under it (as the concentration to `slope`)
	struct Charged {
		double critical_mol_m3 = 0.0, valence = 0.0, slope = 0.0;
	};
	std::map<std::string, Charged, std::less<>> charged; // a solid not in it sticks as its size says, whatever is dissolved
	double spread = 0.5; // the share of a floc's fall that one floc falls past another of its suspension at
	double c1 = 18.0, c2 = 1.0; // Ferguson and Church's drag: Stokes' 18, a natural grain's drag coefficient past it
	double hindered = 4.65; // Richardson and Zaki's exponent at a small Reynolds number: (1 - phi)^n of a free fall
	double porosity = 0.37, kozeny = 180.0; // a packed bed's: randomly packed spheres', and Kozeny and Carman's constant
	// (Stage 1167) a drained bed's (Brownell and Katz): how high its pores hold their liquid, in tension / (weight sqrt(K));
	// and past that its film, (K weight / tension)^-power / film of its pores
	double drained_rise = 0.275, drained_film = 86.3, drained_power = 0.264;
	double packing = 0.5; // the most a sludge packs to: a heap's (lab/contents.hpp PACKING)
};
const Constants &constants();

// the speed a grain of `excess_kg_m3` over a liquid of `liquid_kg_m3` and `viscosity` (Pa s) falls at, `diameter_m`
// across, m/s (Ferguson and Church: R g d^2 / (C1 nu + sqrt(0.75 C2 R g d^3)))
// (Stage 468) in a field `field` m/s^2 (a column's acceleration where it falls; standard gravity unless given)
double fall_m_s(double excess_kg_m3, double diameter_m, double liquid_kg_m3, double viscosity, double field = chem::STANDARD_GRAVITY);

// a floc's excess density over its liquid, `diameter_m` across, of grains `grain_m` across and `grain_excess_kg_m3`
// (Kranenburg's fractal floc; a floc no larger than its grain is the grain)
double excess_kg_m3(double diameter_m, double grain_m, double grain_excess_kg_m3);

// the share of meetings that stick for grains this size (1 / (1 + (d / cohesive)^4): a grain's cohesion goes as its size
// and its weight as its cube, so coarse grains part again)
double sticks(double grain_m);
// (Stage 522) of a solid's grains: by its own cohesive size where it has one (data/flocs.json `cohesive_um_of`; 0: none stick)
double sticks(std::string_view solid, double grain_m);

// (Stage 1166) a solid whose surface charge holds its grains apart (data/flocs.json `charged`), or none
const Constants::Charged *charged(std::string_view solid);
// what one kind of dissolved ion of charge `z` (over 0) at `mol_m3` counts for against its critical concentration: the
// sum of these over the ions is what `attachment` reads (1: the critical concentration)
double screening(const Constants::Charged &c, int32_t z, double mol_m3);
// the share of meetings of its cohesive grains that hold: all of them from the critical concentration up, under it
// screened^slope (the inverse of the stability ratio W, whose logarithm falls straight with the concentration's)
double attachment(const Constants::Charged &c, double screened);

// the most a floc grows to: the shear's cap (cap_m up to cap_shear_s, then as G^-breakup), and where the flocs, each
// holding the liquid of its whole size, fill the liquid (its grains' volume share `grains_share`, Kranenburg's
// phi (d / d0)^(3 - D) at 1)
double cap_m(double shear_s, double grain_m, double grains_share);

// the share of the liquid flocs `floc_m` across fill, of grains `grain_m` across filling `grains_share` of it
// (Kranenburg's phi (d / d0)^(3 - D))
double floc_share(double floc_m, double grain_m, double grains_share);

// What a liquid's suspension is, for its flocs' growth
struct Suspension {
	double grain_m = 0.0; // its grains' diameter (their volume's mean)
	double grain_excess_kg_m3 = 0.0; // their excess density over the liquid
	double grains_m3 = 0.0; // grains a cubic metre of the liquid, held up
	double liquid_kg_m3 = 1000.0, viscosity = 1.0016e-3, kelvin = 293.15;
	double shear_s = 0.0; // its mean velocity gradient, 1/s (a stirred liquid's sqrt(P / (mu V)))
	double attaches = 1.0; // (Stage 1166) the share of its cohesive grains' meetings that hold in this liquid (`attachment`)
	double field = chem::STANDARD_GRAVITY; // (Stage 468) the acceleration it settles in, m/s^2 (a column's field, §6)
};
// a floc `floc_m` across after `seconds` in it: grown by Smoluchowski's three rates (Brownian 8 kT / 3 mu, the shear's
// 4/3 G d^3, the falling's pi d^2 spread v) at the stickiness of its grains, dk/dt = sticks rate n / 2 for k grains a
// floc, k = (d / d0)^D; broken at once to its cap. A floc no larger than a grain is a grain. Its steps are its own
// (midpoints' steps of a tenth of k at most, so it is the same over one long step as over many short ones).
double grown_m(double floc_m, double seconds, const Suspension &s);

// how fast a floc `floc_m` across of this suspension's grains falls, m/s (a grain's, where it is no larger), alone
double floc_fall_m_s(double floc_m, const Suspension &s);

// its grains' share of the liquid
double grains_share(const Suspension &s);

// how fast a gelled network of its grains at `share` of the liquid settles, m/s: Darcy's flow up through it, its
// weight in the liquid over its permeability, a packed bed's (Kozeny and Carman, randomly packed) of its mesh, the
// flocs' size where they fill the liquid at that share
double network_m_s(double share, const Suspension &s);

// how fast its flocs `floc_m` across settle together, m/s: their free fall hindered by their share of the liquid
// (Richardson and Zaki's (1 - phi)^n), or, where they near filling it, as the network they make drains (by phi^n); the
// faster of the two
double settling_m_s(double floc_m, const Suspension &s);

// the share of its volume a sludge of flocs `floc_m` across fills where they come to lie: where they fill it, (d /
// d0)^(D - 3), the packing's at most
double sludge_share(double floc_m, const Suspension &s);

// a sludge at `share` of its volume after `seconds`, `solids_m` of solid on each square metre of its floor: its top
// settles as its network drains, ever slower as its mesh closes; the packing's at most. Closed form: d(share)/dt =
// share^2 w(share) / solids, w = c share^(1 - 2 / (3 - D))
double packed_share(double share, double seconds, double solids_m, const Suspension &s);

// (Stage 1167, GAME_SPEC §11 A wet solid) the share of its pores' liquid a bed keeps when what is over it has run off:
// its pores stay full to where the liquid's tension holds it against its weight, and over that keep a film (Brownell and
// Katz). `grain_m` its grains' diameter, `solids` their share of its bulk, `height_m` the bed's, `wetting` the liquid's
// tension times its angle's cosine, N/m (not over 0: it wets nothing, and none stays), `weight` its rho g, N/m^3
double drained_share(double grain_m, double solids, double height_m, double wetting, double weight);

// A settling law (Kynch's zones, a vessel's: lab/lab_pouring.cpp): how fast its solids settle together at each share of
// the volume they are in, at SETTLING_POINTS shares evenly in their logarithm from SETTLING_LEAST to SETTLING_MOST (a
// heap's packing: none settles into a layer that full)
inline constexpr size_t SETTLING_POINTS = 24;
inline constexpr double SETTLING_LEAST = 1e-5, SETTLING_MOST = 0.5;
using Law = std::array<double, SETTLING_POINTS>;
double settling_share(size_t k);
// the speed a law gives at a share `phi`, m/s: between its points by phi's logarithm, its first under them
double settling_speed(const Law &law, double phi);
// a solid of fewer grains than this in a vessel is a lump (a granule, turnings, a few crystals): whole, it lies on the
// floor whatever a suspension beside it does, and is no part of one
inline constexpr int64_t SETTLING_GRAINS = 1000;

} // namespace lab::flocs
