#pragma once

#include "chem/species.hpp"

#include <cstddef>
#include <cstdint>
#include <span>

// What the solve of a cell's equilibrium reads of the thermodynamics (Stage 152, GAME_SPEC §8; chem/equilibrium.hpp):
// the same activities the step's affinities are made of (thermo.cpp's own mixture), of amounts in real numbers.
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

} // namespace chem::detail
