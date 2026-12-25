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

#include "chem/species.hpp"
#include "lab/flame_field.hpp"
#include "lab/plume.hpp"
#include <cstdint>
#include <utility>
#include <vector>

namespace lab::cloud {

// The plume it rises in is lab::plume's (Stage 319's): one plume for all the heat that rises over the mouth, its heat
// the same through every height, so the higher, the wider and the cooler (GAME_SPEC §11 Steam over a mouth, "The heat
// it rises by"). What the source sends is a tracer on it: its share on the axis is what the source sends a second over
// what the plume carries there, with the plume's own profiles.
//
// a condensing steam plume's buoyancy, measured: B = beta g mdot (Fourcade et al. 2026, arXiv 2609.14787: beta 5.3,
// its steam's heat and lightness and the latent heat its partial condensation releases; 8.5 its most, all condensed).
// As heat for lab::plume: beta mdot c_p T_room
inline constexpr double STEAM_BETA = 5.3;
// the room's air's condensation nuclei a cubic metre: each droplet grows on one, so their size is the water condensed
// over their number, d ~ (rho_liquid / (Psi rho_water))^(1/3) (Fourcade et al. 2026: their filtered chamber's 6.4e9, its
// incense-laden air 1.3e12); the steam brings none, the room's air entrained brings them
inline constexpr double NUCLEI_M3 = 6.4e9;
// their extinction efficiency (droplets far larger than the wavelength: the extinction paradox's 2)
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
	bool water = false; // (water's: its plume's buoyancy the measured STEAM_BETA's)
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
	// the heater under its vessel: what its burning's gas carries past the vessel into the plume, its heat over the
	// room's (W), its moles a second, the water among them (a Bunsen's methane burnt with the air it takes: 10.52 mol of
	// gas a mol, 2 of them water; a spirit burner's ethanol: 16.28, 3). One plume: it mixes with what the mouth sends
	double heater_w = 0.0, heater_mol_s = 0.0, heater_water_mol_s = 0.0;
	std::vector<Vapour> vapours;
	// every gas the mouth sends out, condensable or not (a vapour is here too): its species' index in the table, mol/s
	// out, its mole fractions in the mouth's gas and the room's. For what reads a gas's composition over a mouth (its
	// light's bending); (Stage 382) the cloud reads those that absorb light (chem::optics::Kind::Absorb: iodine's
	// vapour) as a tint of its own, carried as the vapours are
	struct Gas {
		int32_t species = -1;
		double mol_s = 0.0, x_mouth = 0.0, x_room = 0.0;
		// (Stage 813) its fraction at the mouth's height, by the vessel's layer (§6 Gas layers): what the plumes' reader
		// sends (lab/gas_share.hpp); not in the cloud's key, so no picture moves by it
		double x_top = 0.0;
	};
	std::vector<Gas> gases;
	// (Stage 478) the table those indices are of (lab/tables.hpp: none named, the built-in one): what a gas does to light
	// is its table's (chem::SpeciesTable::media)
	const chem::SpeciesTable *table = nullptr;
	bool any() const;
};

// What rises: the mouth's gas and the heater's mixed (its temperature by their heats, each vapour's fraction by their
// moles: the mixing line's far end), all the heat the plume rises by, and the plume
struct Rise {
	double moles_s = 0.0; // the mixture's, a second: the mouth's gas that carries the vapours sent, and the heater's
	double kelvin = 0.0; // its temperature
	std::vector<double> x; // each vapour's fraction in it
	// (Stage 382) each gas that absorbs light: its species' index and its fraction in it over the room's
	std::vector<std::pair<int32_t, double>> tinted;
	double heat_w = 0.0; // all the plume rises by: the heater's, the mouth's gases' heat and lightness (water's measured)
	plume::Plume plume;
	double origin_m = 0.0; // the mouth's height over the plume's virtual origin (as wide as the mouth there)
	// at a height z over the mouth (m): the share of the mixture on the axis (what it sends a second over what the plume
	// carries there, by its profiles; at most 1), the plume's 1/e radius, its axis's speed, and the time to rise to z
	double share_at(double z) const;
	double radius_at(double z) const;
	double speed_at(double z) const;
	double rise_s(double z) const;
};
Rise rise_of(const Source &source);

// at a share s of what rises in the room's air (0 to 1): what has condensed, mol a mol of the mixture, each vapour's
// summed; and the fog's extinction, 1/m
double condensed(const Source &source, double s);
double extinction(const Source &source, double s);

// A cloud: its field over its box (flame_field's: one channel, INNER, its optical depth through each line of sight;
// its grid across its whole width, -half to +half, not from its axis), its puffs' frequency (its mouth's diameter's,
// flame_field::puff_hz, fixed: a change of what is sent never shifts the phase), and the share on its axis at its mouth.
// (Stage 382, GAME_SPEC §11 A coloured gas) Its tint: a second channel, MANTLE, the column of what rises through each
// line of sight (mol/L cm of the mixture's moles), and what each mol/L cm of it takes from the light at 1 nm
// (`absorb`: its tinted gases' Σ ε_i ln 10 x_i), as a share of the most it takes anywhere (`absorb_most`, 1/(mol/L cm))
struct Cloud {
	flame_field::Field field;
	double hz = 0.0;
	double share_mouth = 0.0;
	bool fog = false; // its INNER channel holds a fog somewhere
	std::vector<float> absorb; // empty: no tint
	double absorb_most = 0.0;
	// (Stage 382) its grid's rows the wider the higher, as a plume is: a row at a share h of its height spans its box's
	// width times foot + (1 - foot) h (a tint seen high up, where its plume is wide, left its mouth a cell or two
	// across); a fog's 1, its rows as wide as its box
	double foot = 1.0;
	bool empty() const { return field.height_m <= 0.0; }
};
// `seed`: the cloud's own sway and puffs' shapes (two vessels' clouds differ)
Cloud make(const Source &source, uint64_t seed);

// The source as the screen makes its cloud from it: each flow to 4 % of itself, each fraction (and the room's pressure
// and air) to 2 %, each temperature to half a kelvin; and its key, never nought. The screen makes a cloud again only
// where the key moved: a beaker heating moved the exact source at every frame, and a cloud costs some 2 ms to make
Source rounded(const Source &source);
uint64_t key(const Source &rounded);

// (Stage 664, GAME_SPEC §18 SM1) What a mouth sends out as its cloud is drawn from it. A cloud is what its source sends
// at rest; a source that changes at once (a burner shut under a boil: its hot gas, which held the fog off, gone in a
// step) takes the time its gas takes to rise through its cloud to show, SETTLE_S of the lab's clock: over it the drawn
// source goes from what it was to the lab's, in a line. A change slower than that is drawn as it is, at once.
inline constexpr double SETTLE_S = 1.4; // (a boil's steam through its cloud: test_steam_cloud.cpp holds it to Rise::rise_s)
class Settle {
public:
	// the source to draw, `seconds` of the lab's clock after the last asked for; the first: `now` itself
	Source shown(const Source &now, double seconds);
	void reset() { *this = Settle{}; }

private:
	bool seen = false;
	Source from, last; // where it goes from, and the lab's as last given
	double share = 1.0; // how far it has gone
};
// a source a share of the way from one to another: each flow, fraction and temperature (a gas one of them lacks: none of it there)
Source between(const Source &from, const Source &to, double share);

} // namespace lab::cloud
