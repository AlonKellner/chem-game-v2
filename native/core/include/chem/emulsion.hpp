#pragma once

// Drops of one liquid in another that it does not mix with (GAME_SPEC §6 "Drops", Stage 560): the tension between the two
// (Fowkes), the size a power breaks them to (Hinze), how fast a swarm of them rises or falls (Pilhofer and Mewes), and how
// they merge (Henschke). What a column's drops are is its state (CellMeta::drop, CellMeta::drops); these are the laws, pure.

#include "chem/quantity.hpp"
#include "chem/species.hpp"
#include "chem/world.hpp"

namespace chem::emulsion {

inline constexpr double HINZE = 0.725; // d = C (sigma / rho_c)^(3/5) eps^(-2/5)
inline constexpr double TURNS = 60.0; // an e-fold of the drops' size every so many turns of an eddy as wide as the liquid
inline constexpr double SPREAD = 5.0; // turns of that eddy for a cloud of drops to spread through the whole liquid (design)
inline constexpr double HAMAKER = 1e-20; // N m: any pair's
inline constexpr double SWARM = 0.65, ASYMMETRY = 0.013; // a pair's own two, an alkane and water's (calibrated)
inline constexpr double PACKED = 0.9; // the drops' share of the packing at the boundary they merge over

// sigma_a + sigma_b - 2 sqrt(d_a d_b), N/m, each liquid's tension against its vapour and the dispersion part of it; nought at least
double tension_between(double a, double dispersion_a, double b, double dispersion_b);

// (Stage 605, GAME_SPEC §6 "Drops", Soap) A soap in the water: what is dissolved there that the laws of its film read
struct Film {
	Surfactant soap{}; // its constants; none (cmc nought): no soap
	double soap_mol_m3 = 0.0; // of it in the water, free and in micelles
	double counter_mol_m3 = 0.0; // its counter-ions there (every ion of the other sign, a charge each counted)
	double strength_mol_m3 = 0.0; // the water's ionic strength
	double kelvin = 298.15, dielectric = 78.3;
	bool any() const { return soap.cmc > 0.0 && soap_mol_m3 > 0.0; }
};
// (Stage 605; Stage 881: the lab's foam reads it too) what a water holds that a soap's film reads: the soap (an ion the
// solution model calls a surfactant: the first, where there were more), its counter-ions, the water's strength;
// `m3` the water's volume
Film film_of(const SpeciesTable &table, const CellState &water, double m3, double kelvin);
// a soap's critical micelle concentration in this water, mol/m^3: Corrin and Harkins' fall with its counter-ions beyond
// its own, and its curve with temperature
double cmc_mol_m3(const Film &film);
// the share of the boundary's most it holds (Langmuir's), and how far it lowers the tension, N/m (Szyszkowski's,
// 2 RT G ln(1 + K a), a the free soap's and its counter-ions' mean concentration: a salt crowds it to the boundary)
double covered(const Film &film);
double lowered(const Film &film);
// Two of its drops `radius_m` across and the flat film between two of them, by DLVO's law with its charge held (the
// share of the soap that keeps it, Grahame's potential in this water's strength) and an alkane's Hamaker constant across
// water: the most the drops' energy rises as they near, in kT (at or under nought: nothing keeps them apart), and the
// most pressure the film stands, Pa
struct Barrier {
	double energy_kt = 0.0, pressure_pa = 0.0;
};
Barrier barrier(const Film &film, double radius_m);
inline constexpr double LEAST_TENSION = 1e-4; // N/m: the least a soap lowers a boundary's tension to
inline constexpr double FILM_HAMAKER = 5.4e-21; // J: an alkane's across water
inline constexpr double HOLDS_M = 0.4986e-6; // m: what of DLVO's most a film stands, times this over the drop's radius (calibrated: 0.2 Pa m at 1 % of SDS)
// The pressure the films between drops `drop_m` across stand before they break, Pa: DLVO's most times HOLDS_M over the
// radius; nought where there is no soap, or nothing keeps them apart
double holds_pa(const Film &film, double drop_m);
// The two liquids, at their temperature, and the field they part in
struct Pair {
	double light_kg_m3 = 0.0, dense_kg_m3 = 0.0;
	double light_pa_s = 0.0, dense_pa_s = 0.0;
	double tension = 0.0; // N/m (Stage 605: as the soap lowers it)
	double field = STANDARD_GRAVITY; // m/s^2
	Film film{}; // (Stage 605)
	bool known() const { return light_kg_m3 > 0.0 && dense_kg_m3 > light_kg_m3 && light_pa_s > 0.0 && dense_pa_s > 0.0 && tension > 0.0 && field > 0.0; }
};
// sqrt(sigma / (drho g)), m: no drop is wider, and past it nothing is dispersed
double capillary_m(const Pair &pair);
// the size `watts_kg` breaks drops to, m; `rising`: the lighter liquid's, in the denser
double broken_m(const Pair &pair, double watts_kg, bool rising);
// the drops' size after `seconds` at that power in `volume_m3` of liquid, from `drop_m` (nought: not yet drops, the capillary
// length); the same over one step as over many
double stirred_m(const Pair &pair, double drop_m, double watts_kg, double volume_m3, double seconds, bool rising);
// how long a cloud at its fastest takes to spread through two liquids lying over one another at that power, s: SPREAD turns of an eddy as wide as they
double spread_s(double watts_kg, double volume_m3);
// how fast the front of a swarm of drops `drop_m` across, `share` of its volume, leaves clear liquid behind it, m/s
double front_m_s(const Pair &pair, double drop_m, double share, bool rising);
// how long a drop takes to join its own liquid over the boundary, and one of its own size, s, under `packed_m` of drops
struct Merging {
	double boundary = 0.0, each_other = 0.0;
};
Merging merging_s(const Pair &pair, double drop_m, double packed_m, bool rising);

inline constexpr double SCATTERED = 0.15; // drops over less of the boundary than this are parted

// A layer of drops as it parts: what it holds of each liquid, its cross-section, its drops
struct Batch {
	double light_m3 = 0.0, dense_m3 = 0.0, area_m2 = 0.0;
	double drop_m = 0.0, share = 0.0; // as the stirring left them: their size, and their share of the layer where the front has not come
	double grown_m = 0.0; // their size in the packing under the boundary, where they merge (nought: as they were made)
	bool rising = true; // the drops are the lighter liquid's
};
// After `seconds`: what has left it as clear liquid of each, and its packed drops' size. `done`: nothing of it is left dispersed
struct Parted {
	double light_m3 = 0.0, dense_m3 = 0.0, grown_m = 0.0;
	bool done = false;
};
Parted part(const Pair &pair, const Batch &batch, double seconds);
// what of the layer is the packing under (over) its boundary, m^3: what the front has gathered; the rest is as it was stirred
double packed_m3(const Batch &batch);

} // namespace chem::emulsion
