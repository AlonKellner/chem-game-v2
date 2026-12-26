// Heat conducted through a network of cells of any size (GAME_SPEC §4.3, §5; Stage 1461, docs/TDD_1461_LARGE_NETWORKS.md)
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

// a chain of `cells` moles of water, 5 W/K between neighbours, the first at 80 C and the rest at 20 C, stepped 600 times
// with every check on: each cell's temperature, K
std::vector<double> chain(int cells) {
	World::Builder b(builtin_species());
	std::vector<CellId> ids;
	for (int i = 0; i < cells; ++i) {
		const CellId c = b.add_cell("c" + std::to_string(i));
		bool ok = false;
		b.set_amount(c, builtin::water, amount_from_mol(1.0, ok)).set_temperature(c, i == 0 ? 353.15 : 293.15);
		REQUIRE(ok);
		if (i > 0) {
			b.add_edge(ids.back(), c, PHASES_NONE, 5.0);
		}
		ids.push_back(c);
	}
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), {});
	sim.set_checking(false);
	for (int s = 0; s < 600; ++s) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(sim.world().species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << s << ": " << v[0]);
	}
	std::vector<double> kelvin;
	for (const CellId c : ids) {
		double t = 0.0;
		REQUIRE(sim.world().temperature(c, t));
		kelvin.push_back(t);
	}
	return kelvin;
}

} // namespace

TEST_CASE("conduction: a network conducts whatever its size: a chain of 65, 100 or 300 cells warms as one of 64 does (Stage 1461)") {
	// In 600 steps the heat of the first cell reaches some twenty cells along (the last of 64 has not moved), so every
	// chain long enough is the same chain: its first 32 cells within 1e-9 K of the 64-cell chain's (a direct solve: the
	// orders of elimination differ in the last bits alone). A network over 64 cells was skipped: its first cell stood at
	// 80 C and its second at 20 C for ever
	const std::vector<double> held = chain(64);
	REQUIRE(held[0] < 353.15 - 20.0); // it has cooled, into its neighbours
	REQUIRE(held[1] > 293.15 + 10.0);
	REQUIRE(held[63] == doctest::Approx(293.15).epsilon(1e-9));
	for (const int cells : { 65, 100, 300 }) {
		const std::vector<double> t = chain(cells);
		double worst = 0.0;
		for (size_t i = 0; i < 32; ++i) {
			worst = std::max(worst, std::fabs(t[i] - held[i]));
		}
		MESSAGE(cells << " cells: the first at " << t[0] - 273.15 << " C, the second at " << t[1] - 273.15 << " C; the most a cell of the first 32 is off the 64-cell chain's: " << worst << " K");
		CHECK(worst < 1e-9);
	}
}
