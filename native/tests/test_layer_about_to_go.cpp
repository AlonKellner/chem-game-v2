// A liquid about to form a layer of its own, or to lose it (Stage 1401, docs/TDD_1401_A_LAYER_ABOUT_TO_GO.md; GAME_SPEC §10)
#include <doctest/doctest.h>

#include "chem/builtin_ids.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

using namespace chem;

TEST_CASE("invariant: entropy runs smoothly in a third liquid's amount where its layer begins, by water, dodecane and mercury a quantum at a time (Stage 1401)") {
	// Year1's stop: at 309841 to 309843 quanta of mercury, all that 0.5 L of water and 0.1 mol of dodecane dissolve of it, the
	// flash gave a mixture 2.6e-4 J/K short of its neighbours', and a pour settled into it (T1). A quantum of mercury carries
	// some 1e-10 J/K; the limit, written before the run: no step between neighbours over 1e-8
	const SpeciesTable &table = builtin_species();
	const double t = 298.15;
	double last = 0.0, most = 0.0;
	bool first = true;
	for (int64_t hg = 309700; hg <= 310000; ++hg) {
		const auto n = static_cast<size_t>(table.species_count());
		CellState cell{ std::vector<int64_t>(n, 0), 0, std::vector<int64_t>(n, 0) };
		cell.amount[static_cast<size_t>(builtin::water.index)] = 27822483947734;
		cell.amount[static_cast<size_t>(builtin::dodecane.index)] = 99987141021;
		cell.amount[static_cast<size_t>(builtin::mercury.index)] = hg;
		const double s = entropy(table, cell, t, nullptr);
		most = first ? 0.0 : std::max(most, std::fabs(s - last));
		last = s;
		first = false;
	}
	MESSAGE("the most between neighbours: " << most << " J/K");
	CHECK(most < 1e-8);
}
