// The ideal limits a cell's rates are read at (GAME_SPEC §4.7, Stage 270): set between steps, refused where they are
// none, taken by a layer grown under a cell, and each at its limit: a grain's pace its surface's alone (Transport).
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

} // namespace

TEST_CASE("ideals: a cell's ideal limits are set between steps, none that is not one; a world built with one that is not is refused; a layer grown under a cell takes its limits (Stage 270)") {
	World::Builder b(builtin_species());
	const CellId beaker = b.add_rigid_cell("beaker", 250e-6);
	const CellId room = b.add_reservoir("room", 293.15);
	b.add_edge(beaker, room, PHASES_NONE, 0.5);
	b.set_amount(beaker, builtin::water, mol(100.0 / 18.015)).set_temperature(beaker, 293.15);
	b.set_column(beaker, 2.5e-3, 250e-6);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	World &w = *world;
	CHECK(w.meta(beaker).ideal == 0);
	const uint64_t before = w.revision(beaker);
	CHECK(w.set_ideal(beaker, ALL_IDEALS + 1) == Refusal::BadValue);
	CHECK(w.set_ideal(CellId{ 99 }, 0) == Refusal::UnknownCell);
	CHECK(w.set_ideal(beaker, ideal_bit(Ideal::Mixed) | ideal_bit(Ideal::Transport)) == Refusal::None);
	CHECK(w.ideal(Ideal::Mixed, beaker));
	CHECK(w.ideal(Ideal::Transport, beaker));
	CHECK_FALSE(w.ideal(Ideal::Diffusion, beaker));
	CHECK(w.revision(beaker) != before);
	const CellId layer = w.add_layer_under(beaker);
	REQUIRE(layer.index >= 0);
	CHECK(w.meta(layer).ideal == w.meta(beaker).ideal);
	// a world stated with a limit that is none
	World::Builder bad(builtin_species());
	const CellId c = bad.add_cell("c");
	bad.set_ideal(c, static_cast<uint16_t>(1u << IDEALS));
	CHECK_FALSE(bad.build(&why).has_value());
}

TEST_CASE("ideals: with transport at its limit, a salt crystal dissolving goes at its surface's pace alone, still or stirred; at its own, transport holds it back (Stage 270)") {
	const SpeciesTable &table = builtin_species();
	const Reaction &salt = builtin_reactions()[static_cast<size_t>(builtin::reaction::sodium_chloride_crystallization)];
	REQUIRE(salt.kinetics().in == builtin::sodium_chloride);
	CellState cell{ std::vector<int64_t>(static_cast<size_t>(table.species_count()), 0), 0, std::vector<int64_t>(static_cast<size_t>(table.species_count()), 0) };
	cell.amount[static_cast<size_t>(builtin::water.index)] = mol(100.0 / 18.015).quanta;
	cell.amount[static_cast<size_t>(builtin::sodium_ion.index)] = mol(0.1).quanta;
	cell.amount[static_cast<size_t>(builtin::chloride_ion.index)] = mol(0.1).quanta;
	cell.amount[static_cast<size_t>(builtin::sodium_chloride.index)] = mol(5.0 / 58.44).quanta;
	cell.particles[static_cast<size_t>(builtin::sodium_chloride.index)] = 50;
	const double a = -2000.0; // J/mol: undersaturated, the crystals dissolving
	CellMeta own, limit;
	limit.ideal = ideal_bit(Ideal::Transport);
	for (const double stirred : { 0.0, 0.5 }) {
		const SurfaceSteps held = surface_steps(table, cell, salt, 293.15, a, stirred, &own);
		const SurfaceSteps free = surface_steps(table, cell, salt, 293.15, a, stirred, &limit);
		MESSAGE("at " << stirred << " W/kg: surface " << held.surface << ", transport " << held.transport << ", both " << held.both << "; at its limit, both " << free.both);
		CHECK(held.transported);
		CHECK(held.both < held.surface);
		CHECK_FALSE(free.transported);
		CHECK(free.transport == HUGE_VAL);
		CHECK(free.surface == held.surface);
		CHECK(free.both == free.surface);
	}
}
