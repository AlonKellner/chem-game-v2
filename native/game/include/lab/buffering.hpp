#pragma once

#include "chem/species.hpp"

#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

// How far a change of a solution's species moves its pH (GAME_SPEC §13.24 "What it does to its vessel"; Stage 1928;
// docs/TDD_1928_WHAT_A_SIGN_DOES_TO_THE_PH.md).
namespace lab {

// What a change adds to the sums the equilibria among dissolved species conserve (chem/components.hpp), shared out again
// among those species at their ideal slopes: dn_i = n_i sum_c C_ci dl_c, with sum_i C_ci dn_i what it added. A change that
// is itself one of those equilibria adds nothing and moves no pH: the liquid stands at it already.
class Buffering {
public:
	// `quanta`: the liquid's speciation, real numbers, by species. Only reactions all of whose species are there are read
	Buffering(const chem::SpeciesTable &table, std::span<const chem::Reaction> equilibria, std::span<const double> quanta);
	// pH units a second, of each species' change, mol/s; none: no water there, or no ionisation of it
	std::optional<double> ph_per_second(std::span<const std::pair<int32_t, double>> mol_s) const;

private:
	std::vector<int32_t> species_; // the sums' columns, by species
	std::vector<std::vector<double>> sums_; // a row a sum, over species_
	std::vector<double> weight_; // what -ln(10) dpH is of each sum's change: the system solved once, for H+ less water
	bool ok_ = false;
};

} // namespace lab
