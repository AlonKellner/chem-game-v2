// Over the brim (GAME_SPEC §6 Overflow, §11 Over the brim; Stage 264): an open rigid cell's liquid may stand over its
// volume by its brim, and what is past both spills to the cell's own spill (its vessel's coat), or the world's where it
// has none. A cell with neither spills as it always did.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <optional>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double BEAKER = 100e-6; // m^3
constexpr double BRIM = 5e-6; // m^3

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

double water_ml(const World &w, CellId c) {
	const CellState &s = w.snapshot_cell(c);
	const SpeciesDef &water = w.species().species(builtin::water);
	return static_cast<double>(s.amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * water.molar_volume * 1e6;
}

struct Bench {
	Simulation sim;
	CellId beaker, jug, tray, coat;
	EdgeId pour;
};

// a beaker holding 95 mL of water, a jug that pours 12 mL more into it at 10 mL/s; the bench's tray the world's spill;
// with `own`, a coat the beaker's own spill and `brim` over its volume
std::optional<Bench> bench(double brim, bool own) {
	World::Builder b(builtin_species());
	const CellId beaker = b.add_rigid_cell("beaker", BEAKER);
	const CellId jug = b.add_cell("jug");
	const CellId tray = b.add_cell("tray");
	const CellId coat = b.add_cell("coat");
	const SpeciesDef &water = builtin_species().species(builtin::water);
	b.set_amount(beaker, builtin::water, mol(95e-6 / water.molar_volume)).set_temperature(beaker, 298.15);
	b.set_amount(jug, builtin::water, mol(12e-6 / water.molar_volume)).set_temperature(jug, 298.15);
	b.set_amount(tray, builtin::nitrogen, mol(1.0)).set_temperature(tray, 298.15);
	b.add_edge(beaker, tray, PHASES_GAS); // (open to the room)
	b.set_spill(tray);
	if (own) {
		b.set_spill_to(beaker, coat);
	}
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), {});
	EdgeId pour;
	REQUIRE(sim.world().connect_drain(jug, beaker, &pour) == Refusal::None);
	REQUIRE(sim.world().set_drain(pour, 10e-6, 1.0) == Refusal::None);
	REQUIRE(sim.world().set_brim(beaker, brim) == Refusal::None);
	return Bench{ std::move(sim), beaker, jug, tray, coat, pour };
}

void pour_all(Bench &x) {
	for (int i = 0; i < 60 * 2; ++i) {
		const StepTrace trace = x.sim.step();
		const Violations v = check_all(x.sim.world().species(), trace, x.sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
	}
	REQUIRE(water_ml(x.sim.world(), x.jug) < 1e-6);
}

} // namespace

TEST_CASE("brim: an open cell's liquid stands over its volume by its brim, what is past it spills to its own spill, every invariant held (Stage 264)") {
	auto x = bench(BRIM, true);
	REQUIRE(x.has_value());
	pour_all(*x);
	const World &w = x->sim.world();
	MESSAGE("95 + 12 mL into 100 mL with a 5 mL brim: the beaker " << water_ml(w, x->beaker) << " mL, its coat " << water_ml(w, x->coat) << ", the tray " << water_ml(w, x->tray));
	CHECK(water_ml(w, x->beaker) == doctest::Approx(105.0).epsilon(1e-6));
	CHECK(water_ml(w, x->coat) == doctest::Approx(2.0).epsilon(1e-5));
	CHECK(water_ml(w, x->tray) == 0.0);
}

TEST_CASE("brim: with no brim and no spill of its own a cell spills to the world's, as before (Stage 264)") {
	auto x = bench(0.0, false);
	REQUIRE(x.has_value());
	pour_all(*x);
	const World &w = x->sim.world();
	CHECK(water_ml(w, x->beaker) == doctest::Approx(100.0).epsilon(1e-6));
	CHECK(water_ml(w, x->tray) == doctest::Approx(7.0).epsilon(1e-5));
	CHECK(water_ml(w, x->coat) == 0.0);
}

TEST_CASE("brim: a brim with no spill of its own holds over the volume and spills the rest to the world's (Stage 264)") {
	auto x = bench(BRIM, false);
	REQUIRE(x.has_value());
	pour_all(*x);
	const World &w = x->sim.world();
	CHECK(water_ml(w, x->beaker) == doctest::Approx(105.0).epsilon(1e-6));
	CHECK(water_ml(w, x->tray) == doctest::Approx(2.0).epsilon(1e-5));
}

TEST_CASE("brim: a brim lowered spills what no longer stands over it, at the step's end (Stage 264)") {
	auto x = bench(BRIM, true);
	REQUIRE(x.has_value());
	pour_all(*x);
	REQUIRE(x->sim.world().set_brim(x->beaker, 1e-6) == Refusal::None);
	const StepTrace trace = x->sim.step();
	const Violations v = check_all(x->sim.world().species(), trace, x->sim.equilibria());
	REQUIRE_MESSAGE(v.empty(), v[0]);
	CHECK(water_ml(x->sim.world(), x->beaker) == doctest::Approx(101.0).epsilon(1e-6));
	CHECK(water_ml(x->sim.world(), x->coat) == doctest::Approx(6.0).epsilon(1e-5));
}

TEST_CASE("brim: a cell's own spill is an elastic cell other than itself; a brim is at least nothing and finite (Stage 264)") {
	auto x = bench(0.0, false);
	REQUIRE(x.has_value());
	World &w = x->sim.world();
	CHECK(w.set_spill_to(x->beaker, x->beaker) == Refusal::BadValue);
	CHECK(w.set_brim(x->beaker, -1e-6) == Refusal::BadValue);
	CHECK(w.set_spill_to(x->beaker, x->coat) == Refusal::None);
	CHECK(w.meta(x->beaker).spill_to == x->coat.index);
	CHECK(w.set_spill_to(x->beaker, CellId{}) == Refusal::None);
	CHECK(w.meta(x->beaker).spill_to == -1);
}

TEST_CASE("brim: V2 holds an open cell to its volume and its brim; V1 to no gas while its liquid is over its volume (Stage 264)") {
	auto x = bench(BRIM, true);
	REQUIRE(x.has_value());
	pour_all(*x);
	StepTrace t = x->sim.step();
	REQUIRE(check_V2(x->sim.world().species(), t).empty()); // 105 mL in 100 with 5 over its brim
	const size_t beaker = static_cast<size_t>(x->beaker.index);
	t.meta[beaker].brim = 4e-6; // its brim less than what stands over it
	CHECK(!check_V2(x->sim.world().species(), t).empty());
	t.meta[beaker].brim = BRIM;
	REQUIRE(check_V1(x->sim.world().species(), t).empty());
	t.after.cells[beaker].amount[static_cast<size_t>(builtin::nitrogen.index)] += 1000000000; // a millimole of air in it
	CHECK(!check_V1(x->sim.world().species(), t).empty());
}
