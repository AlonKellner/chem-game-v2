#pragma once
// Steam over a mouth (GAME_SPEC §11, Stage 369; the roadmap's T-LIQ-7, R-LIQ-7, R-LIQ-8). What a vessel's mouth sends
// out rises in a plume (Plume, below) and mixes with the room's air. A share s of the mouth's gas in the room's lies
// on a straight line between the two in temperature and in each vapour's fraction (the mixing line); where that line
// passes a vapour's saturation, the excess condenses as fine droplets (its heat warming the mixture back toward
// saturation), and the mixture is a fog that scatters the room's light. Hot water's steam is visible a little over its
// mouth and gone a little higher, where the room's air has taken it under saturation again.
//
// Its picture is a field as a flame's is (lab/flame_field.hpp: a grid of columns over a box, and its cycle's
// harmonics), made here from the plume's closed forms rather than ahead at build: the plume's Gaussian profile turns
// each line of sight's column into the plume's width times one function of the share on its line's nearest point,
// tabulated once for the source. Its wisps: the share on the axis fluctuates about its mean by a few tens of per
// cent, in puffs carried up at the axis's speed and swaying across it, a closed form of the phase (decision 3); its
// mean the cloud at rest, so an instrument reads what it read before. Derived from the state, never state.

#include "lab/flame_field.hpp"
#include <cstdint>
#include <vector>

namespace lab::cloud {

// A round turbulent plume over a source (GAME_SPEC §11 Steam over a mouth). Morton,
// Taylor and Turner's (1956) entrainment model in still, unstratified air: what rises from a round source of a radius
// with a buoyancy flux F (m^4/s^3: g times the volume a second of the air its lightness displaces) entrains the air
// around it at alpha times its own speed, so its width grows as 6 alpha z / 5, its volume a second as z^(5/3) and its
// speed falls as z^(-1/3). The source's own width is met by a virtual origin under it (the far field's pure plume
// from a point as wide as the source at its height), its own momentum left out (a lazy source: a vessel's mouth, which
// sends its gas out slower than its buoyancy soon moves it). Top-hat quantities; the profiles across are Gaussian, of
// the same fluxes (half the top-hat's radius squared twice: b_g = b / sqrt 2, centreline excess and speed twice the
// top-hat's). Pure: what a source sends out gives all of it; nothing here is state.
// the entrainment coefficient of a round turbulent plume, top-hat (Carazzo, Kaminski and Tait 2006, their review's
// plumes 0.12 to 0.13; Morton, Taylor and Turner's 0.093 Gaussian, 0.13 top-hat)
inline constexpr double ALPHA = 0.12;

struct Plume {
	double radius_m = 0.0; // the source's
	double buoyancy = 0.0; // F, m^4/s^3
	// the virtual origin's depth under the source, m: where a point source's plume is as wide as the source at it
	double origin_m() const;
	// at a height z over the source (m): the top-hat radius (m), the volume a second (m^3/s), the top-hat speed (m/s)
	double radius_at(double z) const;
	double flow_at(double z) const;
	double speed_at(double z) const;
	// the Gaussian profile's width and centreline speed there (b_g, the radius where the excess is 1/e of the axis's)
	double gauss_at(double z) const { return radius_at(z) * 0.70710678118654752; }
	double axis_speed_at(double z) const { return 2.0 * speed_at(z); }
	// the time what is on the axis takes from the source to z, s (the integral of dz over the axis's speed, in closed
	// form); none while the plume has no buoyancy
	double rise_s(double z) const;
	// the axis's share of what the source sends, of a quantity carried with it (a gas's excess, a heat's): a flux
	// `sent` (its unit a second) over the plume's volume a second there, twice the top-hat's on the axis, its unit a m^3
	double axis_excess(double sent, double z) const { return 2.0 * sent / flow_at(z); }
};

// the buoyancy flux of a source (m^4/s^3): g times the volume a second its lightness stands for, from `sensible_w` of
// heat over the room's (W: Q rho c_p T at the room's air, `room_k`, `air_kg_m3`, `air_cp`) and `light_kg_s`, what its
// gases weigh less than the room's air of the same moles (the sum over each gas of mol_s (M_air - M); a gas heavier
// than air takes from it); never under nought (a heavy source's gas falls: no plume)
double buoyancy(double sensible_w, double room_k, double air_kg_m3, double air_cp_j_kg_k, double light_kg_s);

// the fog's droplets (GAME_SPEC §20: one size): radius, m; their extinction efficiency (far larger than the
// wavelength: the extinction paradox's 2)
inline constexpr double DROPLET_M = 5e-6;
inline constexpr double EFFICIENCY = 2.0;
// the plume's fluctuation of the share on its axis, its root mean square over its mean, in its far field
// (Papanicolaou and List 1988: about 0.4 of a round plume's concentration on its axis), reached over a source's
// diameter or two; its sway, a share of its width
inline constexpr double INTENSITY = 0.4;
inline constexpr double SWAY = 0.25;

// a condensable gas the mouth sends out (a liquid's vapour: water's steam, ethanol's, ...)
struct Vapour {
	double mol_s = 0.0; // out of the mouth
	double x_mouth = 0.0, x_room = 0.0; // its mole fractions in the mouth's gas and the room's
	// its evaporation from the table, liquid to gas, at 298.15 K: enthalpy (J/mol), entropy (J/mol K), heat capacity
	// (J/mol K, constant)
	double dh = 0.0, ds = 0.0, dcp = 0.0;
	double molar_kg = 0.018, liquid_kg_m3 = 1000.0;
	double saturation_pa(double kelvin) const;
	double latent_j_mol(double kelvin) const;
};

// what a mouth sends out, as the state gives it (Lab's ItemView::cloud)
struct Source {
	double mouth_m = 0.0; // the mouth's inside radius
	double mouth_k = 0.0, room_k = 0.0, pressure_pa = 101325.0; // its gas's temperature, the room's
	double sensible_w = 0.0; // the heat its gases carry out over the room's (W)
	double light_kg_s = 0.0; // what those gases weigh less than as many moles of the room's air (kg/s)
	double air_kg_m3 = 1.2, air_cp = 1005.0; // the room's air
	std::vector<Vapour> vapours;
	// every gas the mouth sends out, condensable or not (a vapour is here too): its species' index in the table, mol/s
	// out, its mole fractions in the mouth's gas and the room's. For what reads a gas's composition over a mouth (its
	// light's bending); the cloud itself reads only the vapours and the sums above, so its key leaves these out
	struct Gas {
		int32_t species = -1;
		double mol_s = 0.0, x_mouth = 0.0, x_room = 0.0;
	};
	std::vector<Gas> gases;
	bool any() const;
};

// at a share s of the mouth's gas in the room's air (0 to 1): what has condensed, mol a mol of the mixture, each
// vapour's summed; and the fog's extinction, 1/m
double condensed(const Source &source, double s);
double extinction(const Source &source, double s);

// the plume over the source (its buoyancy from what the source sends out)
Plume plume_of(const Source &source);

// A cloud: its field over its box (flame_field's: one channel, INNER, its optical depth through each line of sight;
// its grid across its whole width, -half to +half, not from its axis), its puffs' frequency (its mouth's diameter's,
// flame_field::puff_hz, fixed: a change of what is sent never shifts the phase), and the share on its axis at its mouth
struct Cloud {
	flame_field::Field field;
	double hz = 0.0;
	double share_mouth = 0.0;
	bool empty() const { return field.height_m <= 0.0; }
};
// `seed`: the cloud's own sway and puffs' shapes (two vessels' clouds differ)
Cloud make(const Source &source, uint64_t seed);

// The source as the screen makes its cloud from it: each flow to 4 % of itself, each fraction (and the room's pressure
// and air) to 2 %, each temperature to half a kelvin; and its key, never nought. The screen makes a cloud again only
// where the key moved: a beaker heating moved the exact source at every frame, and a cloud costs some 2 ms to make
Source rounded(const Source &source);
uint64_t key(const Source &rounded);

} // namespace lab::cloud
