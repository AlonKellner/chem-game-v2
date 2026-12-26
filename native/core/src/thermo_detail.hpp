#pragma once

#include "chem/species.hpp"

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

// What the solve of a cell's equilibrium reads of the thermodynamics (Stage 152, GAME_SPEC §8; chem/equilibrium.hpp):
// the same activities the step's affinities are made of (thermo.cpp's own mixture), of amounts in real numbers.
namespace chem {
struct Liquids;
}
namespace chem::detail {

enum class Presence : uint8_t { Present, Absent, Undefined };

// a composition's mixtures, in quanta: its gas, its liquids, the liquids that dissolve (each by its weight), what
// is dissolved (its particles)
struct Totals {
	double gas = 0.0, liquid = 0.0, solvent = 0.0, dissolved = 0.0;
};

// Each species' ln activity in a composition (`quanta[s]`, real, a species of the table each; walls and what is not
// over nought are in no mixture) at the cell's pressure over the standard's: `ln_activity[s]` and `presence[s]` for
// every species that is no wall, as the step's affinities read them (log_activity). The mixture's sums are returned.
Totals activities(const SpeciesTable &table, std::span<const double> quanta, double pressure_ratio, double kelvin, std::span<double> ln_activity, std::span<Presence> presence);
// The same, to the bit, of a composition known to hold nothing but `held` (species' indices, ascending), for the
// species `wanted` alone: the others' `ln_activity` and `presence` are left as they were.
Totals activities(const SpeciesTable &table, std::span<const double> quanta, double pressure_ratio, double kelvin, std::span<double> ln_activity, std::span<Presence> presence,
		std::span<const size_t> held, std::span<const size_t> wanted);

// (Stage 341, GAME_SPEC §10, The excess with temperature) A composition's energy and its species' own sums (J: sum
// n Hf; J/K: sum n Cp), and what its solution's excess makes of them: the temperature its energy holds, the heat
// capacity there (the excess's with the species'), `defined` false where it has none.
struct Heat {
	double energy = 0.0, formation = 0.0, capacity = 0.0; // given
	bool defined = false;
	double kelvin = 0.0, total_capacity = 0.0; // found
};
// The same as the above at the temperature `heat`'s energy holds; each wanted species' partial molar excess enthalpy
// there too, J/mol (`excess_enthalpy[s]`: the change of its ln gamma with T, times -R T^2). (Stage 532) `strata`, where
// given, the liquids the mixture stands as: `count` 1 where it is one (nothing else of it set), or each one's shares.
Totals activities(const SpeciesTable &table, std::span<const double> quanta, double pressure_ratio, Heat &heat, std::span<double> ln_activity, std::span<Presence> presence,
		std::span<double> excess_enthalpy, std::span<const size_t> held, std::span<const size_t> wanted, Liquids *strata = nullptr);

// (Stage 1589, GAME_SPEC §8, The solve's slope) How the potentials (over RT) of a composition's liquids and of what is
// dissolved in them move with their amounts, per quantum: the second derivatives H of their Gibbs energy, ideal part and
// excess, of the species `members` lists. What a mixture is taken in proportion moves none of its potentials, so H has no
// inverse: it is given as D - E M^-1 E^T, E each species' share of each stratum (its solutes in the one that holds most of
// the solvent), M the strata's amounts, D of an inverse where the mixture is stable.
struct SolutionBend {
	size_t strata = 0;
	std::vector<double> d; // members by members, row-major, 1/quantum
	std::vector<double> e; // members by strata
	std::vector<double> m; // strata by strata, quanta
};
// `excess` false: the ideal part alone (stable at every composition). `strata`: what activities() told of the composition
void solution_bend(const SpeciesTable &table, std::span<const double> quanta, double kelvin, std::span<const size_t> held, std::span<const size_t> members, bool excess, const Liquids &strata,
		SolutionBend &out);

} // namespace chem::detail
