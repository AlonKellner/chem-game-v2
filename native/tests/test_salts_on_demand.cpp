// Salts by their solubility (GAME_SPEC §8 "A salt by its solubility"; Stage 539, docs/TDD_539_SALTS_ON_DEMAND.md): each gives back the
// constant its row was given, and comes out of a solution of its two ions, where nothing happened before.
#include "chem/equilibrium.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <string_view>
#include <vector>

using namespace chem;

namespace {

const Reaction &named(std::string_view id) {
	for (const Reaction &r : builtin_reactions()) {
		if (r.id() == id) {
			return r;
		}
	}
	FAIL("no reaction " << id);
	return builtin_reactions()[0];
}

} // namespace

TEST_CASE("salts: the table gives back the solubility product a salt's row was given (Stage 539)") {
	const SpeciesTable &table = builtin_species();
	const Reaction &r = named("silver_iodide_precipitation");
	double h = 0.0, s = 0.0;
	for (const Term &t : r.terms()) {
		const SpeciesDef &def = table.species(t.species);
		h += t.nu * def.hf;
		s += t.nu * def.s0;
	}
	const double log_k = (h - 298.15 * s) / (GAS_CONSTANT * 298.15 * std::log(10.0)); // (of going into the solution)
	CHECK(std::abs(log_k - -16.08) < 1e-9);
	CHECK(std::abs(-h - 110e3) < 1e-6);
}
