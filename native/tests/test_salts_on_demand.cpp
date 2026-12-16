// Salts by their solubility (GAME_SPEC §8 "A salt by its solubility"; Stage 539, docs/TDD_539_SALTS_ON_DEMAND.md): each gives back the
// constant its row was given, and comes out of a solution of its two ions, where nothing happened before.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>
#include <vector>

using namespace chem;

namespace {

constexpr double NONE = 1e9; // (no measured heat)

// minteq.v4.dat's, in each salt's own ions (docs/DATA_SOURCES.md, "Salts by their solubility"): log K and kJ/mol at 25 C
struct Salt {
	const char *id;
	double log_k, kj;
};
constexpr Salt SALTS[] = {
	{ "silver_iodide", -16.08, 110 },
	{ "silver_chromate", -11.59, 62 },
	{ "barium_chromate", -9.67, 33 },
	{ "strontium_sulfate", -6.62, 2 },
	{ "silver_sulfate", -4.82, 17 },
	{ "silver_carbonate", -11.09, 42.15 },
	{ "zinc_carbonate", -10.0, -15.84 },
	{ "nickel_carbonate", -6.87, -41.589 },
	{ "cobalt_carbonate", -9.98, -12.761 },
	{ "manganese_carbonate", -10.58, -1.88 },
	{ "calcium_hydrogen_phosphate", -6.62, 8.0 },
	{ "magnesium_hydrogen_phosphate", -5.8, NONE },
	{ "zinc_phosphate", -35.42, NONE },
	{ "nickel_phosphate", -31.3, NONE },
	{ "nickel_hydroxide", -15.2, 15.66 },
	{ "manganese_hydroxide", -12.8, 14.61 },
};

const Reaction &named(const std::string &id) {
	for (const Reaction &r : builtin_reactions()) {
		if (r.id() == id) {
			return r;
		}
	}
	FAIL("no reaction " << id);
	return builtin_reactions()[0];
}

} // namespace

TEST_CASE("salts: the table gives back the solubility product each salt's row was given (Stage 539)") {
	const SpeciesTable &table = builtin_species();
	for (const Salt &salt : SALTS) {
		CAPTURE(salt.id);
		double h = 0.0, s = 0.0;
		for (const Term &t : named(std::string(salt.id) + "_precipitation").terms()) {
			const SpeciesDef &def = table.species(t.species);
			h += t.nu * def.hf;
			s += t.nu * def.s0;
			if (def.phase == Phase::Solid) {
				CHECK(def.id == salt.id);
				CHECK(def.s0 > 0.0);
				CHECK(def.cp > 0.0);
			}
		}
		CHECK(std::abs((h - 298.15 * s) / (GAS_CONSTANT * 298.15 * std::log(10.0)) - salt.log_k) < 1e-9); // (of going into the solution)
		CHECK((salt.kj == NONE || std::abs(-h * 1e-3 - salt.kj) < 1e-9));
		MESSAGE(salt.id << ": a mole takes " << -h * 1e-3 << " kJ going into the solution");
	}
}
