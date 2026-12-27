// The step guide's dry grains (GAME_SPEC §3, The step guide; Stage 773): a solid is measured by its own share where a
// surface law reading its grains could run in its cell (its driver there, or for one that makes or takes a dissolved
// species, a solution), its first grains being what its salt grows on; elsewhere, in a dry cell no such law reads them,
// by the cell's trace (GUIDE_TRACE), as a liquid is.
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <algorithm>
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

// a dish of 0.95 g of copper oxide and a trace of copper sulfate, held at `kelvin` (an oven's dish, or the room's), with
// `water_g` of a solution of `molality` copper sulfate on it (none: dry)
Simulation dish(double kelvin, double water_g, double molality, CellId &cell) {
	World::Builder b(builtin_species());
	cell = b.add_cell("dish");
	const CellId oven = b.add_reservoir("oven", kelvin);
	b.add_edge(cell, oven, PHASES_NONE, 1e6);
	b.set_amount(cell, builtin::glass, Amount{ quanta(0.5) }).set_amount(cell, builtin::nitrogen, Amount{ quanta(1e-3) });
	b.set_amount(cell, builtin::copper_oxide, Amount{ quanta(0.95 / 79.545) }).set_particles(cell, builtin::copper_oxide, 1'000'000);
	b.set_amount(cell, builtin::copper_sulfate_pentahydrate, Amount{ quanta(0.82e-3 / 249.685) }).set_particles(cell, builtin::copper_sulfate_pentahydrate, 1000);
	if (water_g > 0.0) {
		b.set_amount(cell, builtin::water, Amount{ quanta(water_g / 18.015) }).set_amount(cell, builtin::copper_sulfate_aq, Amount{ quanta(molality * water_g * 1e-3) });
	}
	b.set_temperature(cell, kelvin);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	return Simulation(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
}

struct Guided {
	int steps = 0, by_hydrate = 0;
	double most = 0.0; // the most of a step a hydrate took
};

// `seconds` in guided steps, as the lab's follow_guide takes them: the step after one that changed `share` of what a
// step may is the last times GUIDE_AIM (0.8) over it, a quarter to twice it, from 1/240 s to the 10x speed's cap (1/6 s)
Guided guided(Simulation &sim, CellId cell, double seconds) {
	Guided out;
	sim.set_guiding(true);
	double h = 1.0 / 60.0, t = 0.0;
	while (t < seconds) {
		sim.set_step_seconds(h);
		sim.step();
		t += h;
		++out.steps;
		const Simulation::Change &c = sim.changed();
		const bool hydrate = c.species == builtin::copper_sulfate_pentahydrate.index || c.species == builtin::copper_sulfate_trihydrate.index;
		if (c.cell == cell.index && hydrate) { // (the guide's measure of the step: a hydrate's)
			++out.by_hydrate;
			out.most = std::max(out.most, c.share);
		}
		h = std::clamp(h * (c.share > 0.0 ? std::clamp(0.8 / c.share, 0.25, 2.0) : 2.0), 1.0 / 240.0, 1.0 / 6.0);
	}
	return out;
}

} // namespace

TEST_CASE("guide: a dry dish's trace of a hydrate, its trihydrate grown from nothing by its pentahydrate's dehydration, no longer holds the step; a drop of its solution arriving makes its grains its own measure again (Stage 773)") {
	// (separate's dish at 88 C in its 110 C oven, Stage 773: 0.82 mg of copper sulfate dried out of the last film of its
	// wash water on 0.95 g of copper oxide; its trihydrate grew from 4e-7 g a step at 2 % of itself, 152 of a sample's 270
	// steps, though no law grew it on its grains: no solution was there)
	CellId cell;
	// (with the 2.5e-10 g of water, 14 quanta, the dried dish kept on its salt: under the guide's floor, no solution)
	Simulation dry = dish(361.15, 2.5e-10, 0.0, cell);
	const Guided d = guided(dry, cell, 10.0);
	MESSAGE("dry: " << d.steps << " steps in 10 s, " << d.by_hydrate << " measured by a hydrate; trihydrate " << dry.world().amount(cell, builtin::copper_sulfate_trihydrate).mol() * 213.654 * 1e3 << " mg");
	CHECK(dry.world().amount(cell, builtin::copper_sulfate_trihydrate).quanta > 0); // (it dehydrates: the trihydrate is made)
	CHECK(d.by_hydrate == 0);
	CHECK(d.steps < 80); // (the 10 s at the cap's 60 steps, and its first from 1/60 s)

	// (GUIDE_TRACE, chem/sim.hpp) A wet cell keeps the grains' own measure: its first grains are what its salt grows on.
	// A drop of supersaturated solution (1.6 mol/kg at 25 C, over the model's 1.4) on the same trace: the pentahydrate
	// grows on its grains by its surface law, and the guide counts it by itself from the first step
	Simulation wet = dish(298.15, 0.05, 1.6, cell);
	const Guided w = guided(wet, cell, 10.0);
	MESSAGE("wet: " << w.steps << " steps in 10 s, " << w.by_hydrate << " measured by a hydrate, at most " << w.most << " of a step");
	CHECK(w.by_hydrate > 0);
	// (its own share: 0.2 % of itself a step against 2 %, 0.11 of a step; by the cell's trace, 1 % of the dish's matter
	// with its glass, it would be some 1e-4)
	CHECK(w.most > 0.05);
}
