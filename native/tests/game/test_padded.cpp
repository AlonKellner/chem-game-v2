// A table ten times the size (chemdata::padded, Stage 525, docs/TDD_525_COST_BY_WHAT_IS_HELD.md): the table itself to
// whatever a bench holds, so that what it costs more is what a table's size costs (ctest table_cost measures it).
#include "doctest/doctest.h"

#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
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

namespace {

// a flask of copper sulfate's solution over its crystals, and the room's air, a hundred steps
CellState copper_flask(const SpeciesTable &on, std::vector<Reaction> reactions) {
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
}

} // namespace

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
	const CellState one = copper_flask(table, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	const CellState many = copper_flask(made->table(), made->reactions);
	CHECK(one.energy == many.energy);
	CHECK(one.amount.held() > 3); // (it dissolved: ions, hydrogen ion's and hydroxide's among them)
	CHECK(one.amount.held() == many.amount.held());
	one.amount.each([&](size_t s, int64_t n) { CHECK(many.amount[s] == n); });
	one.particles.each([&](size_t s, int64_t n) { CHECK(many.particles[s] == n); });
	CHECK(chemdata::padded(table, builtin_reactions(), 0, why) == nullptr);
}

TEST_CASE("a table four times the size, each copy's particles and liquids its own: past the caps, a world on it goes as on the table (Stage 575)") {
	const SpeciesTable &table = builtin_species();
	const std::span<const Reaction> reactions = builtin_reactions();
	std::string why;
	const auto made = chemdata::padded(table, reactions, 4, why, chemdata::Copies::Own);
	REQUIRE_MESSAGE(made != nullptr, why);
	const SpeciesTable &four = made->table();
	// (T-FND-6) as many particles and liquids as the table has, past what was a table's most (128 and 8)
	CHECK(particle_count(four) == 4 * particle_count(table));
	CHECK(particle_count(four) > PARTICLES_IN_PLACE);
	CHECK(liquid_groups(four) == 4 * (liquid_groups(table) - 1) + 1);
	CHECK(liquid_groups(four) > static_cast<size_t>(LIQUIDS_IN_PLACE));
	// what the first copy's species do there is what they do on the table, to the bit
	const CellState one = copper_flask(table, std::vector<Reaction>(reactions.begin(), reactions.end()));
	const CellState many = copper_flask(four, made->reactions);
	CHECK(one.energy == many.energy);
	CHECK(one.amount.held() == many.amount.held());
	one.amount.each([&](size_t s, int64_t n) { CHECK(many.amount[s] == n); });
	// the last copy's salt in the last copy's liquids, its particles past the 128th and its ethanol past the eighth liquid:
	// it dissolves, and every invariant holds each step
	const auto last = [&](std::string_view id) {
		const SpeciesId s = four.find(std::string(id) + "~4");
		REQUIRE_MESSAGE(s.index >= 0, id);
		return s;
	};
	const SpeciesId water = last("water"), ethanol = last("ethanol"), salt = last("copper_sulfate_pentahydrate");
	CHECK(four.species(ethanol).liquid > LIQUIDS_IN_PLACE);
	World::Builder b(four);
	bool ok = false;
	const CellId flask = b.add_cell("flask");
	b.set_amount(flask, water, amount_from_mol(4.0, ok));
	b.set_amount(flask, ethanol, amount_from_mol(0.5, ok));
	b.set_amount(flask, salt, amount_from_mol(0.1, ok));
	b.set_particles(flask, salt, 100);
	b.set_temperature(flask, 310.0);
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	Simulation sim(std::move(*world), made->reactions);
	sim.set_checking(true);
	std::vector<Reaction> equilibria;
	for (const Reaction &r : made->reactions) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			equilibria.push_back(r);
		}
	}
	const Totals genesis = totals(four, sim.world().snapshot());
	for (int step = 0; step < 100; ++step) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(four, trace, equilibria);
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	CHECK(totals(four, sim.world().snapshot()) == genesis);
	const CellState end = sim.world().snapshot_cell(flask);
	const SpeciesId copper = last("copper_ion");
	CHECK(end.amount[static_cast<size_t>(copper.index)] > 0);
	CHECK(four.species(copper).ions[0].ion >= static_cast<int32_t>(PARTICLES_IN_PLACE));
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
