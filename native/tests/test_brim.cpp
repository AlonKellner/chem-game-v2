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

TEST_CASE("brim: a column's top holds its column's volume and its brim; CL1 holds it there (Stage 264)") {
	// a 250 mL beaker of three layers, 245 mL of water in it, 20 mL more poured in; its brim 10 mL, its coat its spill
	World::Builder b(builtin_species());
	const CellId air = b.add_cell("air");
	const CellId top = b.add_rigid_cell("beaker", 250e-6);
	const CellId jug = b.add_cell("jug");
	const CellId coat = b.add_cell("coat");
	const SpeciesDef &water = builtin_species().species(builtin::water);
	b.set_amount(air, builtin::nitrogen, mol(10.0)).set_temperature(air, 298.15);
	b.add_edge(top, air, PHASES_GAS);
	b.set_amount(top, builtin::water, mol(245e-6 / water.molar_volume)).set_temperature(top, 298.15);
	b.set_amount(jug, builtin::water, mol(20e-6 / water.molar_volume)).set_temperature(jug, 298.15);
	CellId over = top;
	for (int i = 0; i < 3; ++i) {
		const CellId layer = b.add_layer_cell("beaker layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		over = layer;
	}
	b.set_column(top, 3.14159265358979 * 0.033 * 0.033);
	b.set_spill(air);
	b.set_spill_to(top, coat);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), {});
	EdgeId pour;
	REQUIRE(sim.world().connect_drain(jug, top, &pour) == Refusal::None);
	REQUIRE(sim.world().set_drain(pour, 10e-6, 1.0) == Refusal::None);
	REQUIRE(sim.world().set_brim(top, 10e-6) == Refusal::None);
	StepTrace last;
	for (int i = 0; i < 60 * 3; ++i) {
		last = sim.step();
		const Violations v = check_all(sim.world().species(), last, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
	}
	const World &w = sim.world();
	// (the column: every cell but the room's air, the jug and the coat; it grows its layers as it needs)
	double held = 0.0;
	for (size_t c = 0; c < last.after.cells.size(); ++c) {
		const CellId id{ static_cast<int32_t>(c) };
		held += id == air || id == jug || id == coat ? 0.0 : water_ml(w, id);
	}
	MESSAGE("245 + 20 mL into a 250 mL column with a 10 mL brim: the column " << held << " mL, its coat " << water_ml(w, coat));
	CHECK(held == doctest::Approx(260.0).epsilon(1e-6));
	CHECK(water_ml(w, coat) == doctest::Approx(5.0).epsilon(1e-5));
	// CL1's self-test: its brim less than what stands over the column's volume
	last.meta[static_cast<size_t>(top.index)].brim = 5e-6;
	CHECK(!check_CL1(w.species(), last).empty());
}

TEST_CASE("brim: a warm solution far past its vessel (a plunger pushed home) spills to its volume, read again at the temperature the spill leaves: V2 held (Stage 411)") {
	// (Stage 411) a syringe's 2.8 mL of warm carbonated water pushed home to 0.57 mL: its ions some thousand quanta, each
	// rounded, the spill's excess heat was not its share's and moved the rest's temperature by some 3e-7 K, its water
	// grown by it past the volume by 3.6e-11 (V2); here the same spill by a brim lowered to nothing from under a
	// solution several times the vessel's volume (without the second reading: V2 at 70 C, three times)
	constexpr double SYRINGE = 0.5732e-6; // m^3 (a syringe fully in: its dead volume)
	for (const double kelvin : { 329.175, 343.15, 353.15 }) {
	for (const double times : { 2.0, 3.0, 4.86, 6.0, 10.0 }) {
		CAPTURE(kelvin);
		CAPTURE(times);
		World::Builder b(builtin_species());
		const CellId syringe = b.add_rigid_cell("syringe", SYRINGE);
		const CellId jug = b.add_cell("jug");
		const CellId tray = b.add_cell("tray");
		const SpeciesDef &water = builtin_species().species(builtin::water);
		const Amount water_q = mol(times * SYRINGE * 0.99 / water.molar_volume);
		const auto share = [&](double of) { return static_cast<int64_t>(static_cast<double>(water_q.quanta) * of); };
		const int64_t bicarbonate = share(3.05e-8), hydroxide = share(7.3e-10); // (neutral: H+ their sum)
		b.set_amount(jug, builtin::water, water_q)
		    .set_amount(jug, builtin::carbon_dioxide_aq, Amount{ share(1.12e-7) })
		    .set_amount(jug, builtin::bicarbonate_ion, Amount{ bicarbonate })
		    .set_amount(jug, builtin::hydroxide_ion, Amount{ hydroxide })
		    .set_amount(jug, builtin::hydrogen_ion, Amount{ bicarbonate + hydroxide })
		    .set_temperature(jug, kelvin);
		b.set_amount(syringe, builtin::nitrogen, mol(1e-6)).set_temperature(syringe, kelvin);
		b.set_amount(tray, builtin::nitrogen, mol(1.0)).set_temperature(tray, 298.15);
		b.add_edge(syringe, tray, PHASES_GAS);
		b.set_spill(tray);
		std::string why;
		auto built = b.build(&why);
		REQUIRE_MESSAGE(built.has_value(), why);
		Simulation sim(std::move(*built), {});
		World &w = sim.world();
		EdgeId pour;
		REQUIRE(w.connect_drain(jug, syringe, &pour) == Refusal::None);
		REQUIRE(w.set_drain(pour, 1e-3, 1.0) == Refusal::None);
		REQUIRE(w.set_brim(syringe, times * SYRINGE) == Refusal::None);
		const auto steps = [&](int n) {
			for (int i = 0; i < n; ++i) {
				const StepTrace trace = sim.step();
				const Violations v = check_all(w.species(), trace, sim.equilibria());
				REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
			}
		};
		steps(20);
		REQUIRE(w.snapshot_cell(jug).amount[static_cast<size_t>(builtin::water.index)] == 0);
		REQUIRE(w.set_brim(syringe, 0.0) == Refusal::None);
		steps(1);
		const Thermal at = thermal_state(w.species(), w.snapshot_cell(syringe), &w.meta(syringe));
		const Fill fill = fill_of(w.species(), w.snapshot_cell(syringe), at.temperature, &w.open_meta());
		CHECK(fill.condensed <= SYRINGE);
		CHECK(fill.condensed > SYRINGE * (1.0 - 1e-9));
	}
	}
}

TEST_CASE("brim: a solution smaller than its liquid alone (aluminium sulfate's, its ions' volume below nought) poured past a beaker's brim spills to it: V2 held (Stage 1478)") {
	// (Stage 1478, the red team's C-19) 341.6 g of water with 0.108 mol of aluminium sulfate, poured into a 50 mL beaker
	// (74.55 mL to its rim, 5.77 mL over it). Its ions' volume is below nought (Al3+ -45.3 mL/mol), so the solution is
	// smaller than its water alone, by 0.6 %. The spill took its excess as a share of the LARGER of the two, so each
	// round left 0.6 % of the excess in the beaker, and three rounds left it over its brim (V2) once a step's pour was
	// past some 0.04 mL. Sodium chloride (its ions' volume above nought) beside it, as it always was
	constexpr double RIM = 74.5539e-6, OVER = 5.77e-6; // m^3
	for (const bool salt : { false, true }) {
		CAPTURE(salt);
		World::Builder b(builtin_species());
		const CellId beaker = b.add_rigid_cell("beaker", RIM);
		const CellId jug = b.add_cell("jug");
		const CellId tray = b.add_cell("tray");
		b.set_amount(jug, builtin::water, mol(341.62 / 18.01528)).set_temperature(jug, 298.15);
		if (salt) {
			b.set_amount(jug, builtin::sodium_ion, mol(0.34)).set_amount(jug, builtin::chloride_ion, mol(0.34));
		} else {
			b.set_amount(jug, builtin::aluminium_ion, mol(0.216)).set_amount(jug, builtin::sulfate_ion, mol(0.324));
		}
		b.set_amount(beaker, builtin::nitrogen, mol(1e-4)).set_temperature(beaker, 298.15);
		b.set_amount(tray, builtin::nitrogen, mol(1.0)).set_temperature(tray, 298.15);
		b.add_edge(beaker, tray, PHASES_GAS); // (open to the room)
		b.set_spill(tray);
		std::string why;
		auto built = b.build(&why);
		REQUIRE_MESSAGE(built.has_value(), why);
		Simulation sim(std::move(*built), {});
		World &w = sim.world();
		EdgeId pour;
		REQUIRE(w.connect_drain(jug, beaker, &pour) == Refusal::None);
		REQUIRE(w.set_drain(pour, 10e-6, 1.0) == Refusal::None);
		REQUIRE(w.set_brim(beaker, OVER) == Refusal::None);
		int i = 0;
		for (; i < 6000 && w.snapshot_cell(jug).amount[static_cast<size_t>(builtin::water.index)] > 0; ++i) {
			const StepTrace trace = sim.step();
			const Violations v = check_all(w.species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
		}
		REQUIRE(w.snapshot_cell(jug).amount[static_cast<size_t>(builtin::water.index)] == 0);
		const Thermal at = thermal_state(w.species(), w.snapshot_cell(beaker), &w.meta(beaker));
		const Fill fill = fill_of(w.species(), w.snapshot_cell(beaker), at.temperature, &w.open_meta());
		MESSAGE(std::string(salt ? "sodium chloride" : "aluminium sulfate") << ": the beaker holds " << fill.condensed * 1e6 << " mL of " << (RIM + OVER) * 1e6 << " after " << i << " steps");
		CHECK(fill.condensed <= (RIM + OVER) * (1.0 + 1e-12));
		CHECK(fill.condensed > (RIM + OVER) * (1.0 - 1e-9));
	}
}

TEST_CASE("brim: a wall's film of ethanol and water, smaller than the two apart, runs off to its hold and keeps it: the wall is not left dry (Stage 1478)") {
	// a ring of glass wet with 2 uL of ethanol and water, one to one by moles (some 2 % under their parts' volume), over
	// a hold of 0.02 uL, less than the film's shrinking, its spill a pool below: what stays is the hold, by the film's
	// own volume (by its parts the film's worth over the hold was more than the whole film)
	const double HOLD = 0.02e-9;
	const SpeciesTable &table = builtin_species();
	const SpeciesId glass = table.find("glass"), ethanol = table.find("ethanol");
	REQUIRE(glass.index >= 0);
	REQUIRE(ethanol.index >= 0);
	World::Builder b(table);
	const CellId ring = b.add_cell("ring"), pool = b.add_cell("pool"), room = b.add_cell("room");
	const double v_water = table.species(builtin::water).molar_volume, v_ethanol = table.species(ethanol).molar_volume;
	const double each = 2.0e-9 / (v_water + v_ethanol); // mol of each
	b.set_amount(ring, glass, mol(0.01)).set_amount(ring, builtin::water, mol(each)).set_amount(ring, ethanol, mol(each)).set_temperature(ring, 298.15);
	b.set_amount(pool, builtin::water, mol(1e-3)).set_temperature(pool, 298.15);
	b.set_amount(room, builtin::nitrogen, mol(1.0)).set_temperature(room, 298.15);
	b.set_spill(room);
	b.set_spill_to(ring, pool);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	Simulation sim(std::move(*built), {});
	REQUIRE(sim.world().set_brim(ring, HOLD) == Refusal::None);
	const auto film = [&] {
		const World &w = sim.world();
		const Thermal at = thermal_state(w.species(), w.snapshot_cell(ring), &w.meta(ring));
		const Fill fill = fill_of(w.species(), w.snapshot_cell(ring), at.temperature, &w.open_meta());
		REQUIRE(fill.defined);
		return fill.condensed;
	};
	const double before = film();
	REQUIRE(before < 0.99 * 2.0e-9); // the mixture is smaller than its parts, by more than a hundredth
	REQUIRE(before > 0.96 * 2.0e-9);
	for (int i = 0; i < 3; ++i) {
		const StepTrace trace = sim.step();
		const Violations v = check_all(sim.world().species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
		// the wall keeps its hold: not nothing (the spill's measure against the caller's), nor the hold by its parts
		CHECK(film() == doctest::Approx(HOLD).epsilon(0.002));
	}
}

TEST_CASE("brim: a boiling liquid's swell takes its room under the brim: what it lifts past runs to its own spill, every invariant held, and V2 fires on a cell holding more (Stage 768)") {
	auto x = bench(BRIM, true);
	REQUIRE(x.has_value());
	pour_all(*x);
	World &w = x->sim.world();
	CHECK(w.set_swell(x->beaker, -1e-6) == Refusal::BadValue);
	// 105 mL in 100 mL with its 5 mL brim; its vapour takes 8 mL: 8 mL more run over
	REQUIRE(w.set_swell(x->beaker, 8e-6) == Refusal::None);
	const StepTrace trace = x->sim.step();
	const Violations v = check_all(x->sim.world().species(), trace, x->sim.equilibria());
	REQUIRE_MESSAGE(v.empty(), v[0]);
	CHECK(water_ml(x->sim.world(), x->beaker) == doctest::Approx(97.0).epsilon(1e-6));
	CHECK(water_ml(x->sim.world(), x->coat) == doctest::Approx(10.0).epsilon(1e-5));
	// V2 self-test: the trace's cell swollen by more than it was when it stepped (a corrupted trace) holds too much
	StepTrace bad = trace;
	bad.meta[static_cast<size_t>(x->beaker.index)].swell = 20e-6;
	bool fired = false;
	for (const std::string &m : check_all(x->sim.world().species(), bad, x->sim.equilibria())) {
		fired = fired || m.rfind("V2:", 0) == 0;
	}
	CHECK(fired);
}

TEST_CASE("drain: a solution poured off to its last is gone or still a solution: no quantum of an ion left beside a quantum of water (X3, X2; Stage 1252)") {
	// 2 mmol of water with calcium chloride at 0.4 mol/kg, a drain whose step takes all but `left` quanta of it: each species
	// is rounded down for itself, so a quantum of each ion stayed beside a quantum of water, an ionic strength of 222
	const int64_t calcium = 4'851'133, water = 2'160'170'183;
	int kept = 0, gone = 0;
	for (const int64_t left : { 0, 1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 1000, 100000 }) {
		World::Builder b(builtin_species());
		const CellId film = b.add_cell("film"), tray = b.add_cell("tray");
		b.set_amount(film, builtin::water, Amount{ water }).set_amount(film, builtin::calcium_ion, Amount{ calcium }).set_amount(film, builtin::chloride_ion, Amount{ 2 * calcium }).set_temperature(film, 293.15);
		b.set_amount(tray, builtin::nitrogen, mol(1.0)).set_temperature(tray, 293.15);
		std::string why;
		auto built = b.build(&why);
		REQUIRE_MESSAGE(built.has_value(), why);
		Simulation sim(std::move(*built), {});
		World &w = sim.world();
		EdgeId drain;
		REQUIRE(w.connect_drain(film, tray, &drain) == Refusal::None);
		const Thermal at = thermal_state(w.species(), w.snapshot_cell(film), &w.open_meta());
		// (the volume a drain reads: its liquids', their mixing's with it, its solutes' own not)
		const double holds = static_cast<double>(water) * MOL_PER_QUANTUM * molar_volume_at(w.species(), w.species().species(builtin::water), at.temperature) +
				volume_of_mixing(w.species(), w.snapshot_cell(film), at.temperature, false);
		REQUIRE(w.set_drain(drain, holds * (1.0 - static_cast<double>(left) / static_cast<double>(water)) / sim.step_seconds(), 1.0) == Refusal::None);
		const StepTrace trace = sim.step();
		const Violations v = check_all(w.species(), trace, sim.equilibria());
		CHECK_MESSAGE(v.empty(), "all but " << left << " quanta: " << (v.empty() ? "" : v[0]));
		const CellState &after = w.snapshot_cell(film);
		const int64_t stays = after.amount[static_cast<size_t>(builtin::water.index)];
		if (stays == 0) {
			++gone;
			CHECK(after.amount[static_cast<size_t>(builtin::calcium_ion.index)] == 0);
			CHECK(after.amount[static_cast<size_t>(builtin::chloride_ion.index)] == 0);
		} else {
			++kept;
			CHECK(ionic_strength(w.species(), after) <= MOST_IONIC_STRENGTH);
		}
		if (left >= 1000) { // (what is worth a quantum's rounding is kept: 1,000 quanta are 2e-8 g)
			CHECK(stays >= left / 2);
		}
	}
	MESSAGE(gone << " gone whole, " << kept << " still a solution");
	CHECK(kept >= 2);
	CHECK(gone >= 2);
}
