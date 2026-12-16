// A table ten times the size (chemdata::padded, Stage 525, docs/TDD_525_COST_BY_WHAT_IS_HELD.md): the table itself to
// whatever a bench holds, so that what it costs more is what a table's size costs (ctest table_cost measures it).
#include "doctest/doctest.h"

#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/species.hpp"
#include "chemdata/padded.hpp"
#include "lab/lab.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <fstream>
#include <optional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace chem;

TEST_CASE("a table ten times the size holds the table itself, and a world on it goes as on the table (Stage 525)") {
	const SpeciesTable &table = builtin_species();
	std::string why;
	const auto made = chemdata::padded(table, builtin_reactions(), 10, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	REQUIRE(made->table().species_count() == 10 * table.species_count());
	REQUIRE(made->reactions.size() == 10 * builtin_reactions().size());
	for (int s = 0; s < table.species_count(); ++s) {
		CHECK(made->table().species(SpeciesId{ s }).id == table.species(SpeciesId{ s }).id);
	}
	// a flask of copper sulfate's solution over its crystals, and the room's air, a hundred steps
	const auto run = [](const SpeciesTable &on, std::vector<Reaction> reactions) {
		World::Builder b(on);
		bool ok = false;
		const CellId flask = b.add_cell("flask");
		b.set_amount(flask, builtin::water, amount_from_mol(5.0, ok));
		b.set_amount(flask, builtin::copper_sulfate_pentahydrate, amount_from_mol(0.2, ok));
		b.set_particles(flask, builtin::copper_sulfate_pentahydrate, 100);
		b.set_temperature(flask, 310.0);
		std::string refused;
		std::optional<World> world = b.build(&refused);
		REQUIRE_MESSAGE(world, refused);
		Simulation sim(std::move(*world), std::move(reactions));
		for (int step = 0; step < 100; ++step) {
			sim.step();
		}
		return sim.world().snapshot_cell(flask);
	};
	const CellState one = run(table, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	const CellState many = run(made->table(), made->reactions);
	CHECK(one.energy == many.energy);
	CHECK(one.amount.held() > 3); // (it dissolved: ions, hydrogen ion's and hydroxide's among them)
	CHECK(one.amount.held() == many.amount.held());
	one.amount.each([&](size_t s, int64_t n) { CHECK(many.amount[s] == n); });
	one.particles.each([&](size_t s, int64_t n) { CHECK(many.particles[s] == n); });
	CHECK(chemdata::padded(table, builtin_reactions(), 0, why) == nullptr);
}

TEST_CASE("a meter, a power supply, an electrode in nothing: an item with no cell holds nothing, and the notices end (Stage 525)") {
	// (as a lab of them opens its notices are asked what each holds: of a cell that is not there the walk never ended)
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/battery.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	const auto lab = lab::Lab::open(text.str(), why);
	REQUIRE_MESSAGE(lab != nullptr, why);
	CHECK(lab->advance(30, why));
	const lab::LabView view = lab->view();
	CHECK(std::any_of(view.items.begin(), view.items.end(), [](const lab::ItemView &v) { return v.kind == "multimeter" && v.contents.empty(); }));
}
