// Instant reactions (GAME_SPEC §7 "Instant and inert reactions", §13.19 "Model knobs"; Stage 386,
// docs/TDD_386_INSTANT_REACTIONS.md): a rated reaction given to the simulation as a fast equilibrium is taken to its
// affinity's zero every step; one left out (inert) never runs. A change of the lists between steps carries each rated
// reaction's state in each cell (its remainders, its tally) by its id; with the lists as they were, nothing moves.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <string>
#include <vector>

using namespace chem;

namespace {

int64_t quanta(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a.quanta;
}

// the table's reactions, each at its own law but those named: `instant` given as fast equilibria, `inert` left out
std::vector<Reaction> laws(const std::vector<std::string> &instant, const std::vector<std::string> &inert = {}) {
	std::vector<Reaction> out;
	for (const Reaction &r : builtin_reactions()) {
		const std::string id(r.id());
		if (std::find(inert.begin(), inert.end(), id) != inert.end()) {
			continue;
		}
		const bool fast = std::find(instant.begin(), instant.end(), id) != instant.end();
		std::string why;
		std::optional<Reaction> again = Reaction::make(builtin_species(), r.id(), r.terms(), &why, fast ? equilibrium() : r.kinetics());
		REQUIRE_MESSAGE(again.has_value(), why);
		out.push_back(std::move(*again));
	}
	return out;
}

// a kilogram of water at 25 C holding potassium chloride at `m` mol/kg, dissolved (its solubility some 4.8)
Simulation brine(double m, std::vector<Reaction> reactions) {
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("beaker");
	b.set_amount(cell, builtin::water, Amount{ quanta(1.0 / 0.018015) });
	b.set_amount(cell, builtin::potassium_ion, Amount{ quanta(m) });
	b.set_amount(cell, builtin::chloride_ion, Amount{ quanta(m) });
	b.set_temperature(cell, 298.15);
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Simulation(std::move(*world), std::move(reactions));
}

// the affinity of potassium chloride's crystallization in cell 0 at its temperature, J/mol
double crystallizing(const Simulation &sim) {
	const Reaction &r = builtin_reactions()[builtin::reaction::potassium_chloride_crystallization];
	double kelvin = 0.0;
	REQUIRE(sim.world().temperature(CellId{ 0 }, kelvin));
	bool defined = false;
	const double a = affinity(sim.world().species(), sim.world().snapshot_cell(CellId{ 0 }), r.terms(), kelvin, defined);
	REQUIRE(defined);
	return a;
}

int64_t crystals(const Simulation &sim) {
	return sim.world().snapshot_cell(CellId{ 0 }).amount[static_cast<size_t>(builtin::potassium_chloride.index)];
}

const char *const KCL = "potassium_chloride_crystallization";

} // namespace

TEST_CASE("instant reactions: potassium chloride's crystallization given as a fast equilibrium takes a supersaturated solution to its solubility in a step, a lump of crystals made; rated, it is still supersaturated; both conserve (Stage 386)") {
	Simulation rated = brine(5.6, laws({}));
	Simulation instant = brine(5.6, laws({ KCL }));
	CHECK(instant.rated().size() + 1 == rated.rated().size());
	CHECK(instant.equilibria().size() == rated.equilibria().size() + 1);
	REQUIRE(crystallizing(rated) > 100.0); // (supersaturated: it would crystallize)
	for (Simulation *sim : { &rated, &instant }) {
		const StepTrace trace = sim->step();
		const Violations v = check_all(builtin_species(), trace, sim->equilibria());
		CHECK_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	MESSAGE("a step on: rated " << crystallizing(rated) << " J/mol, " << crystals(rated) << " quanta of crystals; instant " << crystallizing(instant) << " J/mol, "
								<< crystals(instant) << " quanta");
	CHECK(crystallizing(rated) > 100.0);
	CHECK(std::fabs(crystallizing(instant)) < 1.0);
	CHECK(crystals(instant) > quanta(0.5));
}

TEST_CASE("instant reactions: a reaction left out (inert) never runs: the supersaturated solution stays so; a fast one left out is not P1's to check (Stage 386)") {
	Simulation inert = brine(5.6, laws({}, { KCL, "water_vaporization" }));
	for (int i = 0; i < 30; ++i) {
		const StepTrace trace = inert.step();
		const Violations v = check_all(builtin_species(), trace, inert.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
	CHECK(crystals(inert) == 0);
	CHECK(crystallizing(inert) > 100.0);
}

TEST_CASE("instant reactions: the lists changed between steps carry each rated reaction's remainders by its id, the one made instant's left behind; the lists as they were, every remainder as it was, to the bit (Stage 386)") {
	Simulation sim = brine(4.0, laws({}));
	for (int i = 0; i < 10; ++i) {
		sim.step();
	}
	const std::vector<double> before = sim.reaction_remainders();
	const std::vector<Reaction> rated_before(sim.rated().begin(), sim.rated().end());
	REQUIRE(sim.retable(builtin_species(), laws({})));
	CHECK(sim.reaction_remainders() == before); // (the same lists: nothing moved)
	REQUIRE(sim.retable(builtin_species(), laws({ KCL })));
	const std::vector<double> &after = sim.reaction_remainders();
	const size_t was = rated_before.size(), now = sim.rated().size();
	REQUIRE(now + 1 == was);
	REQUIRE(after.size() == (before.size() / was) * now);
	for (size_t r = 0; r < now; ++r) {
		size_t k = 0;
		while (rated_before[k].id() != sim.rated()[r].id()) {
			++k;
		}
		CHECK(after[r] == before[k]); // (cell 0's)
	}
	for (int i = 0; i < 5; ++i) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(builtin_species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
}

namespace {

// two kilograms of water at 25 C side by side, each with potassium persulfate at 0.01 mol/kg and potassium iodide at
// 0.02, in sodium nitrate at 0.5 (the salt that speeds two like ions' meeting); the second's rates read at ideal
// concentrations (K6) when `ideal`
Simulation iodine_clock(bool ideal) {
	World::Builder b(builtin_species());
	for (int c = 0; c < 2; ++c) {
		const CellId cell = b.add_cell(c == 0 ? "real" : "ideal");
		b.set_amount(cell, builtin::water, Amount{ quanta(1.0 / 0.018015) });
		b.set_amount(cell, builtin::persulfate_ion, Amount{ quanta(0.01) });
		b.set_amount(cell, builtin::iodide_ion, Amount{ quanta(0.02) });
		b.set_amount(cell, builtin::potassium_ion, Amount{ quanta(0.04) });
		b.set_amount(cell, builtin::sodium_ion, Amount{ quanta(0.5) });
		b.set_amount(cell, builtin::nitrate_ion, Amount{ quanta(0.5) });
		b.set_temperature(cell, 298.15);
		if (c == 1 && ideal) {
			b.set_ideal(cell, ideal_bit(Ideal::Concentrations));
		}
	}
	std::string why;
	std::optional<World> world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Simulation(std::move(*world), laws({}));
}

int64_t persulfate(const Simulation &sim, int c) {
	return sim.world().snapshot_cell(CellId{ c }).amount[static_cast<size_t>(builtin::persulfate_ion.index)];
}

} // namespace

TEST_CASE("instant reactions: K6, a vessel's rates in solution read at its concentrations: persulfate and iodide, two like ions, meet slower without the salt's help, a vessel beside it as it was; the rate's form is the same but for the activity factor (Stage 386)") {
	const Reaction &clock = builtin_reactions()[builtin::reaction::persulfate_iodide];
	Simulation sim = iodine_clock(true);
	const CellState &cell = sim.world().snapshot_cell(CellId{ 0 });
	const double salted = solution_rate(builtin_species(), cell, clock.kinetics(), 298.15), plain = solution_rate(builtin_species(), cell, clock.kinetics(), 298.15, false);
	CHECK(plain > 0.0);
	CHECK(salted / plain == doctest::Approx(std::exp(rate_activity(builtin_species(), cell, clock.kinetics(), 298.15))).epsilon(1e-12));
	CHECK(salted > 2.0 * plain); // (Brønsted: two ions of charge -2 and -1 in half-molal salt)
	Simulation same = iodine_clock(false);
	const int64_t start = persulfate(sim, 0);
	for (int i = 0; i < 20; ++i) {
		for (Simulation *s : { &sim, &same }) {
			const StepTrace trace = s->step();
			const Violations v = check_all(builtin_species(), trace, s->equilibria());
			REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		}
	}
	const int64_t real = start - persulfate(sim, 0), ideal = start - persulfate(sim, 1);
	MESSAGE("persulfate used in 20 steps: real " << real << " quanta, at ideal concentrations " << ideal);
	CHECK(ideal > 0);
	CHECK(real > 2 * ideal);
	CHECK(persulfate(sim, 0) == persulfate(same, 0)); // (the bit is the vessel's: its neighbour as it was)
	CHECK(persulfate(same, 1) == persulfate(same, 0));
}
