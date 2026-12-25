#pragma once

#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chem/world.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

// A membrane's crossing between two liquids (GAME_SPEC §6 "A membrane", Stages 785, 882; Stage 900: out of `sideways`),
// one facing pair at a time: Kedem and Katchalsky's water by its chemical potential, its solutes by their own reflection
// and permeability, what is heavier than its cut-off held. A split vessel's sides (Simulation::sideways) and a vessel's
// mouth set in another's liquid (Simulation::across_mouths) cross by these alone: each a lift of what sideways did, its
// floating-point operations in the same order.
namespace chem {

// no move across takes more than this share of a layer (a layer beside another is never emptied by it)
inline constexpr double ACROSS_AT_MOST = 0.5;

namespace membrane {

// what the two sides hold that drives the water: each side's water, its osmotic moles (-n_w ln a_w), its liquid's
// volume and each solute's moles
struct Sums {
	double held_mol[2] = { 0.0, 0.0 }, osmotic_mol[2] = { 0.0, 0.0 }, liquid_m3[2] = { 0.0, 0.0 };
	std::vector<double> solute_mol[2];
	explicit Sums(size_t species_n) : solute_mol{ std::vector<double>(species_n, 0.0), std::vector<double>(species_n, 0.0) } {}
};

// a layer of side k (`m3` its liquid) added to the sums, its water's ln a set; false (and nothing added) where its water
// has no activity
bool gather(const SpeciesTable &table, const CellState &c, SpeciesId water, double m3, int k, Sums &sums, double &ln_a);

// the share of each side's osmotic pressure that drives the water: its solutes' reflections (a crossing one's the
// membrane's, a listed one's its own, a held one's whole), each by its share of the moles dissolved on that side
// (Stage 1463: a share a side; one for the two took a solute's difference without its sign)
struct Driving {
	double share[2] = { 1.0, 1.0 };
};
Driving driving(const SpeciesTable &table, const CellMeta::Divider &divider, const Sums &sums);

// this step's water across a width of membrane (m^3, the first side's to the second's where above nought)
inline double flow(const CellMeta::Divider &divider, double drive, double width, double dt) { return divider.water_permeability * drive * width * dt; }

// one side's share of the drive's fall a cubic metre carried across, Pa/m^3: its head's (the field times `rho_sum` / 2
// over its area at its surface) and its activity's
double stiffness(double field, double rho_sum, double across_m2, double rt_v, double driving, double osmotic_mol, double held_mol, double v_w);

// the share of the flow that takes it at most half the way to one potential (1: all of it)
double half_way(double net, double drive_mean, double stiff);

// `scale` held so what comes in (`in`, m^3) takes at most half the receiving side's room
double room_cap(double scale, double in, double room);

// the water of a cell that crosses as `m3` (scaled), quanta: never more than ACROSS_AT_MOST of what it holds
int64_t water_quanta(const CellState &from, SpeciesId water, double m3, double v_w);

// (Stage 882) what is carried with the water's `carried_m3` at 1 - its reflection, at the two layers' mean concentration
// (Kedem and Katchalsky's (1 - sigma) c J_v), added to `amounts`
void drag(const SpeciesTable &table, const CellMeta::Divider &divider, const CellState &from, const CellState &to, double v_from, double v_to, double carried_m3,
		std::vector<SpeciesAmount> &amounts);

// (Stage 882) a solute of the membrane's own list crosses at its own permeability, J = P_s dc over the faces' overlap
// (`height` by `chord`), at most half the way to one concentration a step, not by its D over the slab: the listed ones
// taken out of what diffusion moved, theirs put in
void own_solutes(const CellMeta::Divider &divider, const CellState &a, const CellState &b, double va, double vb, double height, double chord, double dt,
		std::vector<SpeciesAmount> &to_b, std::vector<SpeciesAmount> &to_a);

// (Stage 785) what is heavier than its cut-off held back
void hold(const SpeciesTable &table, const CellMeta::Divider &divider, std::vector<SpeciesAmount> &to_b, std::vector<SpeciesAmount> &to_a);

} // namespace membrane
} // namespace chem
