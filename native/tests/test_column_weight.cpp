// A column's weight (GAME_SPEC §6 Its weight, Stage 426; T-SEP-7): what a column's process moves is booked by its
// potential energy on gravity's edges. A solid sinking through water warms it by its weight, less that of what it displaces, times its fall, gravity's
// reservoir giving it; a stir that mixes a stratified column pays the potential energy it raises out of the liquid's
// heat; a field scales it; Z1 holds it, and fires on a trace corrupted in each part of it.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <span>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.033; // m: a 250 mL beaker's inside
constexpr double AREA = PI * RADIUS * RADIUS;

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Bench {
	CellId air, top;
	std::vector<CellId> layers;
	std::unique_ptr<Simulation> sim;
};

// a beaker of 250 mL open to the room, its column of seven layers; `fill` puts what each holds (0 the top)
template <typename Fill>
Bench beaker(Fill fill) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Bench out;
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, 293.15);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	CellId over = out.top;
	for (int i = 0; i < 7; ++i) {
		const CellId layer = b.add_layer_cell("beaker layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.layers.push_back(layer);
		over = layer;
	}
	b.set_column(out.top, AREA);
	fill(b, out);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false); // (each step held to every invariant below)
	return out;
}

std::vector<Reaction> equilibria() {
	std::vector<Reaction> out;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			out.push_back(r);
		}
	}
	return out;
}

// a step, held to every invariant
StepTrace step(Bench &b) {
	const StepTrace trace = b.sim->step();
	const Violations v = check_all(builtin_species(), trace, equilibria());
	REQUIRE_MESSAGE(v.empty(), v.front());
	return trace;
}

void water(World::Builder &w, CellId c, double grams, double kelvin) {
	w.set_amount(c, builtin::water, amount_of(grams / 18.015)).set_temperature(c, kelvin);
}

double mol(const Bench &b, CellId c, SpeciesId s) {
	return static_cast<double>(b.sim->world().snapshot_cell(c).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

// copper oxide in the top's 100 g of water, over 50 g of copper sulfate solution in the first layer (Stage 47's)
Bench sinking(double copper_oxide_mol) {
	Bench b = beaker([&](World::Builder &w, Bench &x) {
		water(w, x.top, 100.0, 293.15);
		w.set_amount(x.top, builtin::copper_oxide, amount_of(copper_oxide_mol));
		w.set_amount(x.layers[0], builtin::water, amount_of(50.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.075)).set_temperature(x.layers[0], 293.15);
	});
	// (Stage 909) the water and its solution long met: what diffuses between them meanwhile their middles' law, a millionth
	// of the fall's weight (a front made as the step begins moves a thousand times as much)
	const std::span<const Edge> edges = b.sim->world().edges();
	for (size_t i = 0; i < edges.size(); ++i) {
		if (edges[i].column) {
			REQUIRE(b.sim->world().set_age(EdgeId{ static_cast<int32_t>(i) }, SETTLED) == Refusal::None);
		}
	}
	return b;
}

// a cell's solution's volume, m^3 (none: none)
double solution_of(const Bench &b, CellId c) {
	const World &world = b.sim->world();
	const CellState &state = world.snapshot_cell(c);
	double t = 0.0;
	if (!world.temperature(c, t)) {
		return 0.0;
	}
	return cell_liquid_volume(builtin_species(), state, t, true);
}

// psi at a height h over the floor, in a field g + w2 d under the surface at H: psi(h) = g h + w2 (H h - h^2 / 2)
double psi(double g, double w2, double surface, double h) { return g * h + w2 * (surface * h - 0.5 * h * h); }

// the oxide's weight in its fall from the foot of the top's water to the foot of the solution it lies in now, less that
// of the solution it takes the room of (Stage 508: m psi + V p, p's rise between them the solution's density times
// psi's fall; its solutions' heights as they are: a solid takes none), J
double fall_joules(const Bench &b, double mol, double g, double w2) {
	std::vector<CellId> cells{ b.top };
	cells.insert(cells.end(), b.layers.begin(), b.layers.end());
	std::vector<double> from(cells.size()), to(cells.size());
	double below = 0.0;
	for (size_t k = cells.size(); k-- > 0;) {
		from[k] = below / AREA;
		below += solution_of(b, cells[k]);
		to[k] = below / AREA;
	}
	const double surface = to[0];
	size_t lies = 0;
	for (size_t k = 0; k < cells.size(); ++k) {
		if (b.sim->world().snapshot_cell(cells[k]).amount[static_cast<size_t>(builtin::copper_oxide.index)] > 0) {
			lies = k;
		}
	}
	REQUIRE(lies > 0);
	const SpeciesTable &table = builtin_species();
	const SpeciesDef &oxide = table.species(builtin::copper_oxide);
	const double kg = mol * static_cast<double>(table.molar_mass_ug(builtin::copper_oxide)) * 1e-9, m3 = mol * oxide.molar_volume;
	double solution_kg = 0.0; // what it lies in: its liquids and solutes
	const CellState &state = b.sim->world().snapshot_cell(cells[lies]);
	for (size_t s = 0; s < state.amount.size(); ++s) {
		const SpeciesDef &def = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (def.phase == Phase::Liquid || def.phase == Phase::Aqueous) {
			solution_kg += static_cast<double>(state.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9;
		}
	}
	const double density = solution_kg / solution_of(b, cells[lies]);
	// it lay on the foot of the top's water, all of what is over its solution now (as the step began: the water one cell)
	return (kg - density * m3) * (psi(g, w2, surface, to[lies]) - psi(g, w2, surface, from[lies]));
}

int64_t weight_of(const StepTrace &trace) {
	int64_t w = 0;
	for (const Weighed &x : trace.weighed) {
		w += x.weight;
	}
	return w;
}

} // namespace

TEST_CASE("column weight: every column's top and layer has gravity's edge, its reservoir made with the first; a world with no column has none (Stage 426)") {
	Bench b = beaker([](World::Builder &w, Bench &x) { water(w, x.top, 100.0, 293.15); });
	step(b);
	const World &world = b.sim->world();
	REQUIRE(world.gravity_cell().index >= 0);
	CHECK(world.gravity_edge(b.top).index >= 0);
	for (const CellId layer : b.layers) {
		CHECK(world.gravity_edge(layer).index >= 0);
	}
	CHECK(world.gravity_edge(b.air).index < 0);
	// (Stage 316) and the stirrers' work's reservoir with it, its edge to gravity's
	CHECK(world.stirs_cell().index >= 0);
	CHECK(world.stirs_edge().index >= 0);
	// still water, one cell, moves nothing: no weight, no row
	const StepTrace still = step(b);
	CHECK(still.weighed.empty());
	// (as a command leaves it: its transfer already in the step's ledger) the reservoir is made all the same
	Bench c = beaker([](World::Builder &w, Bench &x) { water(w, x.top, 100.0, 320.0); }); // (warmer than its air: heat leaves it)
	const EdgeId mouth = c.sim->world().edges_of(c.top).empty() ? EdgeId{} : EdgeId{ c.sim->world().edges_of(c.top).front() };
	REQUIRE(mouth.index >= 0);
	REQUIRE(c.sim->world().transfer(mouth, c.top, {}, Energy{ 1000 }) == Refusal::None); // (a little heat out of its mouth)
	step(c);
	CHECK(c.sim->world().gravity_cell().index >= 0);
	CHECK(c.sim->world().gravity_edge(c.top).index >= 0);
	// a world of cells and no column takes no reservoir
	World::Builder w(builtin_species());
	const CellId flask = w.add_rigid_cell("flask", 250e-6);
	w.set_amount(flask, builtin::water, amount_of(1.0)).set_temperature(flask, 293.15);
	std::string why;
	auto plain = w.build(&why);
	REQUIRE_MESSAGE(plain, why);
	Simulation sim(std::move(*plain), {});
	sim.step();
	CHECK(sim.world().gravity_cell().index < 0);
	CHECK(sim.world().stirs_cell().index < 0);
}

TEST_CASE("column weight: a solid sinking through water warms it by its weight less that of what it displaces times its fall, from the water's foot to its solution's; gravity's reservoir gives it (Stage 426, Stage 508)") {
	const double n = 0.05; // mol of copper oxide: 3.98 g
	Bench b = sinking(n);
	const World &world = b.sim->world();
	const StepTrace trace = step(b);
	REQUIRE(mol(b, b.top, builtin::copper_oxide) == 0.0); // (sunk, to the floor)
	REQUIRE(trace.weighed.size() == 1);
	const Weighed &row = trace.weighed[0];
	CHECK(row.top == b.top);
	// from the water's foot to its solution's (what diffuses between them meanwhile: a millionth of it)
	const double joules = fall_joules(b, n, STANDARD_GRAVITY, 0.0);
	MESSAGE("weight " << static_cast<double>(row.weight) * JOULE_PER_QUANTUM * 1e6 << " uJ; m g dh " << joules * 1e6 << " uJ");
	CHECK(static_cast<double>(row.weight) * JOULE_PER_QUANTUM / joules == doctest::Approx(1.0).epsilon(1e-4));
	CHECK(row.weight > 0);
	// gravity gave it, and the cells it changed took it
	const CellId gravity = world.gravity_cell();
	int64_t from_gravity = 0, shared = 0;
	for (const LedgerEntry &e : trace.ledger) {
		if (e.kind == LedgerEntry::Kind::Transfer && e.from == gravity) {
			from_gravity += e.energy.quanta;
		}
	}
	for (const int64_t s : row.shares) {
		CHECK(s >= 0);
		shared += s;
	}
	CHECK(shared == row.weight);
	CHECK(from_gravity == row.weight);
	CHECK(world.energy(gravity).quanta == -row.weight);
}

TEST_CASE("column weight: in a field ten times gravity's the same fall weighs ten times; a field's rise down the depth adds its own (Stage 426)") {
	const double n = 0.05;
	Bench one = sinking(n), ten = sinking(n), rising = sinking(n);
	REQUIRE(ten.sim->world().set_field(ten.top, 10.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	const double w2 = 4000.0; // 1/s^2: a swing bucket's w^2 sin^2 theta at some 600 rpm
	REQUIRE(rising.sim->world().set_field(rising.top, STANDARD_GRAVITY, w2) == Refusal::None);
	const int64_t w_one = weight_of(step(one)), w_ten = weight_of(step(ten)), w_rising = weight_of(step(rising));
	REQUIRE(w_one > 0);
	CHECK(static_cast<double>(w_ten) / static_cast<double>(w_one) == doctest::Approx(10.0).epsilon(1e-6));
	// psi(h) = g h + w2 (H h - h^2 / 2): the same fall gains w2's part (the layers' heights after the step, as at it)
	const double ratio = fall_joules(one, n, STANDARD_GRAVITY, w2) / fall_joules(one, n, STANDARD_GRAVITY, 0.0);
	MESSAGE("w2's fall over g's alone: " << ratio);
	CHECK(ratio > 1.0);
	CHECK(static_cast<double>(w_rising) / static_cast<double>(w_one) == doctest::Approx(ratio).epsilon(1e-4));
}

TEST_CASE("column weight: a stir mixing a stratified column raises its potential energy by Linden's 0.2 of the turning, paid by the stirrers' work, not the liquid's heat (Stage 426, Stage 316)") {
	// the green nickel sulfate over the blue copper sulfate, 80 g of water each (test_column's two liquids, Stage 49)
	Bench b = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 80.0, 293.15);
		w.set_amount(x.top, builtin::nickel_sulfate_aq, amount_of(0.064));
		w.set_amount(x.layers[0], builtin::water, amount_of(80.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.112)).set_temperature(x.layers[0], 293.15);
	});
	step(b);
	step(b);
	const double watts = 1e-3;
	// (Stage 697) the work's law alone, at once (M12 off): blending in its own time, the work pays for less (test_blending.cpp)
	REQUIRE(b.sim->world().set_ideal(b.top, ideal_bit(Ideal::Blended)) == Refusal::None);
	REQUIRE(b.sim->world().set_stirring(b.top, watts) == Refusal::None);
	const int steps = 6;
	int64_t taken = 0;
	const CellId stirs = b.sim->world().stirs_cell();
	REQUIRE(stirs.index >= 0);
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = step(b);
		taken -= weight_of(trace);
		for (const Weighed &x : trace.weighed) { // (Stage 316) each rise the stirrers' reservoir's, no cell's heat
			CHECK(x.weight < 0);
			REQUIRE(x.cells.size() == 1);
			CHECK(x.cells[0] == stirs);
		}
	}
	const double paid = 0.2 * watts * steps * STEP_SECONDS;
	MESSAGE("gravity took " << static_cast<double>(taken) * JOULE_PER_QUANTUM * 1e6 << " uJ of " << paid * 1e6 << " uJ the stir paid");
	CHECK(static_cast<double>(taken) * JOULE_PER_QUANTUM / paid == doctest::Approx(1.0).epsilon(0.05));
}

TEST_CASE("invariant Z1: a column's weight is its potential energy's fall, shared among its cells the way it goes; it fires on a trace corrupted in each (Stage 426)") {
	const SpeciesTable &table = builtin_species();
	Bench b = sinking(0.05);
	const StepTrace trace = step(b);
	REQUIRE(trace.weighed.size() == 1);
	REQUIRE(trace.weighed[0].cells.size() >= 1);
	REQUIRE(check_Z1(table, trace).empty());
	const auto fires = [&](const StepTrace &bad) { return !check_Z1(table, bad).empty(); };
	{
		StepTrace bad = trace; // more than its fall
		bad.weighed[0].weight += 5;
		bad.weighed[0].shares[0] += 5;
		CHECK(fires(bad));
	}
	{
		StepTrace bad = trace; // a fall it did not have
		bad.weighed[0].after -= 1e-3;
		CHECK(fires(bad));
	}
	{
		StepTrace bad = trace; // shares that do not add to it
		bad.weighed[0].shares[0] -= 1;
		CHECK(fires(bad));
	}
	{
		StepTrace bad = trace; // a share against it
		bad.weighed[0].shares.push_back(-3);
		bad.weighed[0].cells.push_back(b.layers[6]);
		bad.weighed[0].shares[0] += 3;
		CHECK(fires(bad));
	}
	{
		StepTrace bad = trace; // a share named to a cell that took none
		bad.weighed[0].cells[0] = b.layers[6];
		CHECK(fires(bad));
	}
	{
		StepTrace bad = trace; // gravity's work with no row
		bad.weighed.clear();
		CHECK(fires(bad));
	}
}
