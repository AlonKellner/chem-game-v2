// The vertical dimension (GAME_SPEC §6, Stage 47): a vessel's column of layers. Mixed it is one cell, as every
// vessel was; layered it keeps a denser liquid under a lighter one, passes heat and what is dissolved between them,
// overturns where the lower is the lighter, lets gas rise and solids sink, and resolves a steep step into thinner
// layers. Every invariant holds at every step.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <limits>
#include <span>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.033; // m: a 250 mL beaker's inside
constexpr int LAYERS = 7;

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
Bench beaker(Fill fill, bool column = true, int layers = LAYERS) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Bench out;
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, 293.15);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	CellId over = out.top;
	if (column) {
		for (int i = 0; i < layers; ++i) {
			const CellId layer = b.add_layer_cell("beaker layer " + std::to_string(i + 1));
			b.add_column_edge(layer, over);
			out.layers.push_back(layer);
			over = layer;
		}
		b.set_column(out.top, PI * RADIUS * RADIUS);
	}
	fill(b, out);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	// (Stage 70: the simulation's own checking off; run() holds every step to every invariant, and fails the test where
	// the simulation's would only report: each step was checked twice)
	out.sim->set_checking(false);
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

// steps, each held to every invariant
void run(Bench &b, int steps) {
	const std::vector<Reaction> eq = equilibria();
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = b.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
}

// what is dissolved of an element (Stage 63: in each of its ions)
double dissolved(const Bench &b, CellId c, std::string_view element) {
	return testing::element_mol(builtin_species(), b.sim->world().snapshot_cell(c), element, Phase::Aqueous);
}

double mol(const Bench &b, CellId c, SpeciesId s) {
	return static_cast<double>(b.sim->world().snapshot_cell(c).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

bool empty(const Bench &b, CellId c) {
	for (const int64_t a : b.sim->world().snapshot_cell(c).amount) {
		if (a != 0) {
			return false;
		}
	}
	return true;
}

// the column's layers as it is now (it grows as it needs: Stage 47), from the top down
std::vector<CellId> column(const Bench &b) {
	std::vector<CellId> out;
	for (CellId at = b.top;;) {
		CellId next{};
		for (const Edge &e : b.sim->world().edges()) {
			if (e.open && e.column && e.b == at) {
				next = e.a;
			}
		}
		if (next.index < 0) {
			return out;
		}
		out.push_back(next);
		at = next;
	}
}

// the lowest layer that holds anything (the top when none does)
CellId lowest(const Bench &b) {
	CellId out = b.top;
	for (const CellId c : column(b)) {
		if (!empty(b, c)) {
			out = c;
		}
	}
	return out;
}

int used(const Bench &b) {
	int n = 0;
	for (const CellId c : column(b)) {
		n += empty(b, c) ? 0 : 1;
	}
	return n;
}

double kelvin(const Bench &b, CellId c) {
	double t = 0.0;
	REQUIRE(b.sim->world().temperature(c, t));
	return t;
}

double density(const Bench &b, CellId c) {
	double d = 0.0;
	REQUIRE(liquid_density(builtin_species(), b.sim->world().snapshot_cell(c), kelvin(b, c), d));
	return d;
}

void water(World::Builder &w, CellId c, double grams, double kelvin) {
	w.set_amount(c, builtin::water, amount_of(grams / 18.015)).set_temperature(c, kelvin);
}

} // namespace

TEST_CASE("column: mixed, a vessel is one cell as before: its layers stay empty, and its water warms as one without them (Stage 47)") {
	const auto fill = [](World::Builder &w, Bench &b) { water(w, b.top, 150.0, 330.0); };
	Bench with = beaker(fill), without = beaker(fill, false);
	run(with, 600);
	run(without, 600);
	CHECK(used(with) == 0);
	CHECK(kelvin(with, with.top) == kelvin(without, without.top));
	CHECK(with.sim->world().meta(with.top).volume == 250e-6);
}

TEST_CASE("column: a denser solution under water stays under it, and what is dissolved crosses at Fick's rate, as two uniform media meeting (Stage 47, Stage 909)") {
	// 50 g of 1.5 mol/kg copper sulfate under 100 g of water, both at 20 C
	Bench b = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 100.0, 293.15);
		w.set_amount(x.layers[0], builtin::water, amount_of(50.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.075)).set_temperature(x.layers[0], 293.15);
	});
	const SpeciesTable &table = builtin_species();
	CHECK(density(b, b.layers[0]) > density(b, b.top) * 1.1);
	// the first step: (Stage 909) a front made as the step begins, A (c_lower - c_upper) sqrt(D dt / pi) of the copper
	// sulfate rises (two uniform media meeting: their boundary at the two's mean; Stage 47 had D A dc / dz, the middles')
	const CellState &top = b.sim->world().snapshot_cell(b.top), &low = b.sim->world().snapshot_cell(b.layers[0]);
	const auto volume = [&](const CellState &c) {
		double v = 0.0;
		for (size_t s = 0; s < c.amount.size(); ++s) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
				v += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
			}
		}
		return v + volume_of_mixing(table, c, T0); // (Stage 427) with its volume of mixing
	};
	const double area = PI * RADIUS * RADIUS, vl = volume(low);
	(void)volume(top);
	const double expected = area * (0.075 / vl) * std::sqrt(diffusion(table, builtin::copper_sulfate_aq, 293.15) * STEP_SECONDS / PI);
	run(b, 1);
	// (the step may split the water over it: what rose is in every cell over the dense layer)
	// (and some of it the trace of hydroxide its hydrolysis makes in pure water, Stage 44)
	const auto copper = [&](CellId c) { return dissolved(b, c, "Cu") + mol(b, c, builtin::copper_hydroxide); };
	double rose = copper(b.top);
	for (const CellId c : column(b)) {
		rose += c == lowest(b) ? 0.0 : copper(c);
	}
	MESSAGE("the first step moves " << rose << " mol up; Fick's, two media meeting: " << expected);
	CHECK(rose / expected == doctest::Approx(1.0).epsilon(0.02)); // (a ratio: Approx's tolerance is absolute below 1)
	// an hour on: still layered, the denser under, the total the same, every layer in order of density
	run(b, 60 * 3600);
	CHECK(used(b) >= 1);
	// all the copper still there
	double total = copper(b.top);
	for (const CellId c : column(b)) {
		total += copper(c);
	}
	CHECK(total == doctest::Approx(0.075).epsilon(1e-9));
	double over = density(b, b.top);
	for (const CellId c : column(b)) {
		if (!empty(b, c)) {
			const double d = density(b, c);
			CHECK(d >= over * (1.0 - 1e-6));
			over = d;
		}
	}
	MESSAGE("after an hour " << used(b) << " layers under the top hold the gradient");
}

TEST_CASE("column: a denser liquid over a lighter overturns at once; warm over cold stays, cold over warm overturns (Stage 47)") {
	Bench dense_on_top = beaker([](World::Builder &w, Bench &x) {
		water(w, x.layers[0], 100.0, 293.15);
		w.set_amount(x.top, builtin::water, amount_of(50.0 / 18.015)).set_amount(x.top, builtin::copper_sulfate_aq, amount_of(0.075)).set_temperature(x.top, 293.15);
	});
	run(dense_on_top, 1);
	CHECK(used(dense_on_top) == 0);
	CHECK(dissolved(dense_on_top, dense_on_top.top, "Cu") == doctest::Approx(0.075));
	Bench warm_on_cold = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 60.0, 333.15);
		water(w, x.layers[0], 60.0, 288.15);
	});
	run(warm_on_cold, 60);
	CHECK(used(warm_on_cold) >= 1);
	CHECK(kelvin(warm_on_cold, warm_on_cold.top) > kelvin(warm_on_cold, lowest(warm_on_cold)) + 10.0);
	Bench cold_on_warm = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 60.0, 288.15);
		water(w, x.layers[0], 60.0, 333.15);
	});
	run(cold_on_warm, 1);
	CHECK(used(cold_on_warm) == 0);
}

TEST_CASE("column: gas in a layer rises, solids in the top sink into the liquid under them, and stirring makes the column one (Stage 47, Stage 49)") {
	Bench b = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 100.0, 293.15);
		w.set_amount(x.top, builtin::copper_oxide, amount_of(0.01));
		w.set_amount(x.layers[0], builtin::water, amount_of(50.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.075));
		w.set_amount(x.layers[0], builtin::carbon_dioxide, amount_of(0.001)).set_temperature(x.layers[0], 293.15);
	});
	run(b, 2);
	CHECK(mol(b, b.layers[0], builtin::carbon_dioxide) == 0.0);
	// (Stage 1192) its 24 mL of gas through the two layers stirs them, 0.2 of rho g V h (some 3.9 mJ) against the 2.7 mJ their
	// step takes to make one: as fast as the blend time lets it; the oxide in the lowest liquid either way
	CHECK(mol(b, lowest(b), builtin::copper_oxide) / 0.01 == doctest::Approx(1.0).epsilon(1e-3));
	REQUIRE(b.sim->world().set_mixing(b.top, 3.0) == Refusal::None);
	REQUIRE(b.sim->world().set_stirring(b.top, 0.01) == Refusal::None); // (Stage 49: as far as the turning pays)
	run(b, 600);
	CHECK(used(b) == 0);
}

// ---- stirred (Stage 49)

namespace {

// the column's potential energy, J: each layer's liquid mass (as dense as it is, over its volume) at the height of
// its middle, from the bottom up
double potential(const Bench &b) {
	const SpeciesTable &table = builtin_species();
	const double area = b.sim->world().meta(b.top).column_area;
	std::vector<CellId> cells{ b.top };
	for (const CellId c : column(b)) {
		cells.push_back(c);
	}
	double z = 0.0, out = 0.0;
	for (size_t k = cells.size(); k-- > 0;) {
		const CellState &c = b.sim->world().snapshot_cell(cells[k]);
		double v = 0.0;
		for (size_t s = 0; s < c.amount.size(); ++s) {
			const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
			if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
				v += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
			}
		}
		if (v > 0.0) { // (Stage 427) and its volume of mixing, as its density has it
			v += volume_of_mixing(table, c, T0);
		}
		if (!(v > 0.0)) {
			continue;
		}
		const double h = v / area;
		out += density(b, cells[k]) * v * 9.80665 * (z + 0.5 * h);
		z += h;
	}
	return out;
}

Bench two_liquids() {
	return beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 80.0, 293.15);
		w.set_amount(x.top, builtin::nickel_sulfate_aq, amount_of(0.064));
		w.set_amount(x.layers[0], builtin::water, amount_of(80.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.112)).set_temperature(x.layers[0], 293.15);
	});
}

} // namespace

TEST_CASE("measured: stirred, a layered column's potential energy rises at Linden's 0.2 of what the turning dissipates (Stage 49)") {
	// Linden 1979 (Geophys. Astrophys. Fluid Dyn. 13, 3-23): of the work that stirs a stable stratification, at most
	// 0.2 +- 0.05 goes to its potential energy; the column takes the most (docs/DATA_SOURCES.md). Two layers, the
	// green nickel sulfate over the blue copper sulfate, 80 g of water each: still and stirred side by side, the
	// difference is the stirring's.
	Bench still = two_liquids(), stirred = two_liquids();
	run(still, 2);
	run(stirred, 2);
	const double watts = 1e-3;
	// (Stage 697) the work's law alone, at once (M12 off): blending in its own time, the work pays for less (test_blending.cpp)
	REQUIRE(stirred.sim->world().set_ideal(stirred.top, ideal_bit(Ideal::Blended)) == Refusal::None);
	REQUIRE(stirred.sim->world().set_stirring(stirred.top, watts) == Refusal::None);
	const double before_still = potential(still), before_stirred = potential(stirred);
	const int steps = 6;
	run(still, steps);
	run(stirred, steps);
	const double gained = (potential(stirred) - before_stirred) - (potential(still) - before_still);
	const double paid = 0.2 * watts * steps * STEP_SECONDS;
	MESSAGE("gained " << gained * 1e6 << " uJ of " << paid * 1e6 << " uJ paid");
	CHECK(used(stirred) >= 1); // (not yet one: it is paying for the exchange)
	CHECK(gained / paid == doctest::Approx(1.0).epsilon(0.05)); // (a ratio: Approx's own tolerance is absolute below 1)
}

TEST_CASE("column: stirred, two layers become one in the time the turning pays for; a stir stopped short leaves them part mixed (Stage 49)") {
	// the user's test: stirred, the layers merged at once. The stirrer stands on the floor: the layer it stirs deepens
	// up the column, through the gradient and into the green.
	Bench b = two_liquids();
	run(b, 2);
	const double start = potential(b);
	// (Stage 697) the work's law alone, at once (M12 off; in its own time, test_blending.cpp)
	REQUIRE(b.sim->world().set_ideal(b.top, ideal_bit(Ideal::Blended)) == Refusal::None);
	REQUIRE(b.sim->world().set_stirring(b.top, 0.002) == Refusal::None); // a fifth of a stirrer's full turning
	run(b, 30); // half a second: 0.2 mJ of the 0.7 that make them one
	const double partly = potential(b);
	CHECK((partly - start) / (0.2 * 0.002 * 0.5) == doctest::Approx(1.0).epsilon(0.05));
	CHECK(used(b) >= 1);
	CHECK(dissolved(b, lowest(b), "Ni") > 1e-3); // the green down in the blue
	REQUIRE(b.sim->world().set_stirring(b.top, 0.0) == Refusal::None);
	run(b, 60); // stopped: it stays as it was mixed (diffusion's micro-joules aside)
	CHECK(std::fabs(potential(b) - partly) < 0.01 * (partly - start));
	CHECK(used(b) >= 1);
	REQUIRE(b.sim->world().set_stirring(b.top, 0.01) == Refusal::None);
	run(b, 600); // ten seconds at a stirrer's full turning: one
	CHECK(used(b) == 0);
	CHECK(dissolved(b, b.top, "Ni") == doctest::Approx(0.064).epsilon(1e-6));
	CHECK(dissolved(b, b.top, "Cu") > 0.11);
	MESSAGE("mixed: " << (potential(b) - start) * 1e3 << " mJ over the layered column's");
}

TEST_CASE("column: a steep step is held on the two layers' link, a front ten minutes old, no thinner layers resolving it; in order of density (Stage 47, Stage 909)") {
	Bench b = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 100.0, 293.15);
		w.set_amount(x.layers[0], builtin::water, amount_of(100.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.15)).set_temperature(x.layers[0], 293.15);
	});
	run(b, 60 * 600);
	// (Stage 47, 63: the step resolved by thinner layers next to it, six or more; Stage 909: its front on their link)
	CHECK(used(b) == 1);
	MESSAGE("after ten minutes " << used(b) << " layers under the top");
	for (const Edge &e : b.sim->world().edges()) {
		if (e.column && e.a == b.layers[0] && e.b == b.top) {
			CHECK(e.age == doctest::Approx(600.0).epsilon(1e-9));
		}
	}
	double over = density(b, b.top);
	for (const CellId c : column(b)) {
		if (!empty(b, c)) {
			CHECK(density(b, c) >= over * (1.0 - 1e-6));
			over = density(b, c);
		}
	}
}

TEST_CASE("invariants: CL1 fires on a layer holding something under an empty one, and on a column holding more than its vessel; T3 on an empty cell holding energy (Stage 47)") {
	Bench b = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 100.0, 293.15);
		w.set_amount(x.layers[0], builtin::water, amount_of(50.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.075)).set_temperature(x.layers[0], 293.15);
	});
	const StepTrace good = b.sim->step();
	REQUIRE(check_CL1(builtin_species(), good).empty());
	StepTrace gap = good;
	std::swap(gap.after.cells[static_cast<size_t>(b.layers[0].index)], gap.after.cells[static_cast<size_t>(b.layers[2].index)]);
	CHECK_FALSE(check_CL1(builtin_species(), gap).empty());
	StepTrace full = good;
	full.after.cells[static_cast<size_t>(b.layers[3].index)] = full.after.cells[static_cast<size_t>(b.top.index)];
	full.after.cells[static_cast<size_t>(b.layers[1].index)] = full.after.cells[static_cast<size_t>(b.top.index)];
	full.after.cells[static_cast<size_t>(b.layers[2].index)] = full.after.cells[static_cast<size_t>(b.top.index)];
	CHECK_FALSE(check_CL1(builtin_species(), full).empty());
	StepTrace warm = good;
	warm.after.cells[static_cast<size_t>(b.layers[6].index)].energy = 5;
	CHECK_FALSE(check_T3(builtin_species(), warm).empty());
}

TEST_CASE("column: a column grows as it needs, a block of four layers at a time, and a mixed one never does (Stage 47, Stage 909)") {
	// built with one layer: a dense solution under water. (Stage 909) Its steep step wants no layer: its front is held on
	// the link (Stage 47's column grew a block at its first step, for a layer to split into, and more within the minute)
	const auto fill = [](World::Builder &w, Bench &x) {
		water(w, x.top, 100.0, 293.15);
		w.set_amount(x.layers[0], builtin::water, amount_of(100.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.15)).set_temperature(x.layers[0], 293.15);
	};
	Bench b = beaker(fill, true, 1);
	CHECK(column(b).size() == 1);
	run(b, 60 * 60);
	CHECK(column(b).size() == 1);
	// a layer of two liquids wants one to part into: a block of four
	Bench parts = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 50.0, 293.15);
		w.set_amount(x.top, builtin::dodecane, amount_of(30.0 / 170.335));
	}, true, 0);
	CHECK(column(parts).empty());
	run(parts, 30);
	CHECK(column(parts).size() == COLUMN_BLOCK);
	CHECK(column(parts).size() % COLUMN_BLOCK == 0);
	MESSAGE("parted: the column has " << column(parts).size() << " layers, " << used(parts) << " in use");
	// a mixed vessel: none
	Bench mixed = beaker([](World::Builder &w, Bench &x) { water(w, x.top, 150.0, 330.0); }, true, 0);
	run(mixed, 600);
	CHECK(column(mixed).empty());
}


// ---- a pour's stream (Stage 51)

TEST_CASE("measured: a round jet entrains at Ricou and Spalding's 0.32 Q0 x / d0; one driven into a denser liquid plunges to Turner's 2.46 M^(3/4) B^(-1/2) (Stage 51)") {
	// Ricou and Spalding 1961 (J. Fluid Mech. 11, 21-32): a jet of volume flux Q0 from a nozzle of diameter d0 carries
	// 0.32 Q0 x / d0 at x diameters down (of the same density as what it passes). Turner 1966 (J. Fluid Mech. 26,
	// 779-792): a forced fountain rises to 2.46 M^(3/4) B^(-1/2). Each at its source's own form, for a few jets
	// (docs/DATA_SOURCES.md).
	for (const double d0 : { 0.002, 0.005, 0.01 }) {
		for (const double u0 : { 0.3, 1.2, 3.0 }) {
			const double q0 = 3.14159265358979323846 * d0 * d0 / 4.0 * u0;
			const double x = 20.0 * d0;
			CHECK(jet_entrains(q0, u0) * x / (0.32 * q0 * x / d0) == doctest::Approx(1.0).epsilon(1e-12));
			const double buoyancy = 9.80665 * 0.08 * q0, momentum = q0 * u0;
			CHECK(fountain_reach(momentum, buoyancy) / (2.46 * std::pow(momentum, 0.75) / std::sqrt(buoyancy)) == doctest::Approx(1.0).epsilon(1e-12));
		}
	}
	CHECK(jet_entrains(0.0, 1.0) == 0.0);
	CHECK(fountain_reach(1e-5, 0.0) == 0.0);
}

TEST_CASE("measured: a stream landing on a layered column raises its potential energy by Linden's 0.2 of its kinetic energy (Stage 51)") {
	// The stream's kinetic energy, half its mass times its landing speed squared, is the work it does on the column;
	// 0.2 of it (Linden 1979, as a stirrer's, Stage 49) goes to the column's potential energy, its entrainment first.
	// Water at 20 mL/s landing at 1.2 m/s (a 7 cm fall) on water over copper sulfate, a step; against a copy with the
	// same pour landing at no speed.
	const auto bench = [](double speed) {
		EdgeId into;
		Bench b = beaker([&](World::Builder &w, Bench &x) {
			water(w, x.top, 60.0, 293.15);
			w.set_amount(x.layers[0], builtin::water, amount_of(80.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.112)).set_temperature(x.layers[0], 293.15);
			const CellId bottle = w.add_cell("bottle");
			water(w, bottle, 200.0, 293.15);
			into = w.add_drain(bottle, x.top);
		});
		REQUIRE(b.sim->world().set_drain(into, 20e-6, 0.0) == Refusal::None);
		REQUIRE(b.sim->world().set_landing(b.top, speed) == Refusal::None);
		return b;
	};
	Bench jet = bench(1.2), still = bench(0.0);
	const double before = potential(jet);
	REQUIRE(potential(still) == doctest::Approx(before).epsilon(1e-12));
	run(jet, 1);
	run(still, 1);
	const double gained = potential(jet) - potential(still);
	const double landed_kg = 20e-6 * STEP_SECONDS * 18.015e-3 / builtin_species().species(builtin::water).molar_volume;
	const double paid = 0.2 * 0.5 * landed_kg * 1.2 * 1.2;
	MESSAGE("gained " << gained * 1e6 << " uJ of " << paid * 1e6 << " uJ paid; lifted " << dissolved(jet, jet.top, "Cu") << " mol of copper sulfate");
	CHECK(gained / paid == doctest::Approx(1.0).epsilon(0.05)); // (a ratio: Approx's own tolerance is absolute below 1)
	CHECK(dissolved(jet, jet.top, "Cu") > 0.0);
}

TEST_CASE("measured: a layer heated from below entrains the layer over it at Deardorff, Willis and Stockton's w_e / w* = 0.25 / Ri* (Stage 1192)") {
	// Deardorff, Willis and Stockton 1980 (J. Fluid Mech. 100, 41-64): a convectively mixed layer of depth h under a density
	// step g' entrains at w_e = 0.25 w* / Ri*, w* = (B h)^(1/3) its convective velocity, B = g alpha F / (rho c_p) its floor's
	// buoyancy flux, Ri* = g' h / w*^2; what it entrains (g' w_e a second over its area) is mixed through its height, its
	// potential energy rising by rho g' w_e h / 2 a second and square metre. At their form, for a few layers and steps
	for (const double h : { 0.005, 0.02, 0.1 }) {
		for (const double flux : { 50.0, 1e3, 3e4 }) { // W/m^2 into the floor
			for (const double step : { 1e-3, 0.05 }) { // g' m/s^2
				const double rho = 980.0, alpha = 6e-4, cp = 4.2e3, g = 9.80665, area = 3e-3;
				const double b = g * alpha * flux / (rho * cp), w = std::cbrt(b * h), ri = step * h / (w * w), we = 0.25 * w / ri;
				const double expected = rho * step * we * h / 2.0 * area;
				CHECK(penetrative_power(flux * area, alpha, h, cp, g) / expected == doctest::Approx(1.0).epsilon(1e-12));
			}
		}
	}
	CHECK(penetrative_power(0.0, 6e-4, 0.01, 4.2e3, 9.8) == 0.0);
	CHECK(penetrative_power(-5.0, 6e-4, 0.01, 4.2e3, 9.8) == 0.0);
}

TEST_CASE("column: gas rising through a layered column stirs it as a stirrer's work, Linden's 0.2 of rho g V h in each layer it rises through (Stage 1192)") {
	// 1 mL of nitrogen in the copper sulfate under 60 mL of water rises through both layers in a step: rho g V h in each
	// (a bubble column's power input, Deckwer 1992), 0.2 of it the column's potential energy (Linden 1979, Stage 49).
	// Against a copy holding no gas
	const double mol = 101325.0 * 1e-6 / (GAS_CONSTANT * 293.15);
	const auto bench = [&](bool gas) {
		return beaker([&](World::Builder &w, Bench &x) {
			water(w, x.top, 60.0, 293.15);
			w.set_amount(x.layers[0], builtin::water, amount_of(80.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.112)).set_temperature(x.layers[0], 293.15);
			if (gas) {
				w.set_amount(x.layers[0], builtin::nitrogen, amount_of(mol));
			}
		});
	};
	Bench bubbled = bench(true), still = bench(false);
	// (as far as the work pays at once, M12 off: the blend time's cap on a step is BL1's, tested with the stirrer's)
	REQUIRE(bubbled.sim->world().set_ideal(bubbled.top, ideal_bit(Ideal::Blended)) == Refusal::None);
	REQUIRE(still.sim->world().set_ideal(still.top, ideal_bit(Ideal::Blended)) == Refusal::None);
	const double area = bubbled.sim->world().meta(bubbled.top).column_area;
	const double v_upper = 60e-6, v_lower = 80e-6; // m^3: the heights near enough (the salt adds some 2 %; the check is 10 %)
	const double rho_u = density(bubbled, bubbled.top), rho_l = density(bubbled, bubbled.layers[0]);
	const double paid = 0.2 * 9.80665 * 1e-6 * (rho_u * v_upper / area + rho_l * v_lower / area);
	run(bubbled, 1);
	run(still, 1);
	const double gained = potential(bubbled) - potential(still);
	MESSAGE("gained " << gained * 1e6 << " uJ of " << paid * 1e6 << " uJ paid; lifted " << dissolved(bubbled, bubbled.top, "Cu") << " mol of copper sulfate");
	CHECK(gained / paid == doctest::Approx(1.0).epsilon(0.1)); // (a ratio)
	CHECK(dissolved(bubbled, bubbled.top, "Cu") > dissolved(still, still.top, "Cu"));
}

TEST_CASE("column: a stream landing slowly, or on a liquid much denser, plunges less far: Turner's fountain (Stage 51)") {
	// a trickle at 2 mL/s landing at 0.3 m/s into the water over the blue: the fountain's reach, 2.46 M^(3/4) B^(-1/2),
	// is under the blue's depth; it lifts less than the whole depth's share
	EdgeId into;
	Bench b = beaker([&](World::Builder &w, Bench &x) {
		water(w, x.top, 60.0, 293.15);
		w.set_amount(x.layers[0], builtin::water, amount_of(80.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.112)).set_temperature(x.layers[0], 293.15);
		const CellId bottle = w.add_cell("bottle");
		water(w, bottle, 200.0, 293.15);
		into = w.add_drain(bottle, x.top);
	});
	REQUIRE(b.sim->world().set_drain(into, 2e-6, 0.0) == Refusal::None);
	REQUIRE(b.sim->world().set_landing(b.top, 0.3) == Refusal::None);
	run(b, 1);
	const double area = b.sim->world().meta(b.top).column_area;
	const double whole = 0.112 * 0.32 * 0.8862269254527580 * std::sqrt(2e-6 * 0.3) * STEP_SECONDS / area;
	const double lifted = dissolved(b, b.top, "Cu");
	MESSAGE("a trickle lifts " << lifted << " mol; through the whole blue it would " << whole);
	CHECK(lifted > 0.0);
	CHECK(lifted < 0.8 * whole);
}

// ---- a column's shape (Stage 51)

TEST_CASE("column: a column that narrows takes its layers' heights and its interfaces' areas from its shape: diffusion across a narrow neck is slower (Stage 51)") {
	// A column of the floor's area A0 for 2 cm, then of half of it. Copper sulfate fills it to 3 cm (2 cm of the wide,
	// 1 cm of the narrow), water over it 2 cm more. By its shape the interface is in the neck (A0 / 2) and the middles
	// 2.75 cm apart (1.25 cm and 4 cm); as a cylinder of A0 the same volumes stand 1.75 cm apart across A0. Fick's
	// first step moves D A dc / dz: the narrowing's (1/2 / 2.75) / (1 / 1.75) of the cylinder's.
	const double a0 = PI * RADIUS * RADIUS, rise = 0.001;
	const double lower = a0 * 0.02 + 0.5 * a0 * 0.01, upper = 0.5 * a0 * 0.02; // m^3
	const auto bench = [&](bool shaped) {
		return beaker([&](World::Builder &w, Bench &x) {
			const double water_l = lower / builtin_species().species(builtin::water).molar_volume, water_u = upper / builtin_species().species(builtin::water).molar_volume;
			w.set_amount(x.top, builtin::water, amount_of(water_u)).set_temperature(x.top, 293.15);
			w.set_amount(x.layers[0], builtin::water, amount_of(water_l)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.05)).set_temperature(x.layers[0], 293.15);
			if (shaped) {
				std::vector<double> volumes;
				for (int k = 0; k <= 80; ++k) {
					const double z = k * rise;
					volumes.push_back(z <= 0.02 ? a0 * z : a0 * 0.02 + 0.5 * a0 * (z - 0.02));
				}
				w.set_column_shape(x.top, rise, volumes);
			}
		});
	};
	Bench narrow = bench(true), straight = bench(false);
	// (Stage 909) their fronts long aged: the middles' law, which the shapes set (a front made as the step begins crosses
	// by the interface's area alone)
	for (Bench *x : { &narrow, &straight }) {
		const std::span<const Edge> edges = x->sim->world().edges();
		for (size_t i = 0; i < edges.size(); ++i) {
			if (edges[i].column) {
				REQUIRE(x->sim->world().set_age(EdgeId{ static_cast<int32_t>(i) }, SETTLED) == Refusal::None);
			}
		}
	}
	// the layers' own volumes (the solute's adds to the water's), stacked by each shape
	const auto volume_of = [&](CellId c) {
		double v = 0.0;
		const CellState &state = narrow.sim->world().snapshot_cell(c);
		for (size_t k = 0; k < state.amount.size(); ++k) {
			const SpeciesDef &d = builtin_species().species(SpeciesId{ static_cast<int32_t>(k) });
			if (state.amount[k] > 0 && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
				v += static_cast<double>(state.amount[k]) * MOL_PER_QUANTUM * d.molar_volume;
			}
		}
		return v;
	};
	const double vl = volume_of(narrow.layers[0]), vu = volume_of(narrow.top);
	const auto height = [&](double v) { return v <= a0 * 0.02 ? v / a0 : 0.02 + (v - a0 * 0.02) / (0.5 * a0); };
	const double dz_narrow = height(vl + 0.5 * vu) - height(0.5 * vl), across = height(vl) <= 0.02 ? a0 : 0.5 * a0;
	const double dz_straight = (vl + 0.5 * vu) / a0 - 0.5 * vl / a0;
	const double expected = (across / dz_narrow) / (a0 / dz_straight);
	run(narrow, 1);
	run(straight, 1);
	// (the copper that crosses, in both its forms: some hydrolyses in the water it reaches, Stage 47)
	const auto copper = [&](const Bench &b) { return dissolved(b, b.top, "Cu") + mol(b, b.top, builtin::copper_hydroxide); };
	const double ratio = copper(narrow) / copper(straight);
	MESSAGE("through the neck " << ratio << " of the cylinder's; by the shapes " << expected << " (" << dz_narrow * 100.0 << " cm against " << dz_straight * 100.0 << " cm)");
	CHECK(expected < 0.4); // (the neck's)
	CHECK(ratio / expected == doctest::Approx(1.0).epsilon(0.01));
}

// ---- Stage 99 (GAME_SPEC §6, Layers of liquids that do not mix)

namespace {

// the cells of the column that hold a liquid, from the top down, the top first
std::vector<CellId> wet(const Bench &b) {
	std::vector<CellId> out;
	std::vector<CellId> all = column(b);
	all.insert(all.begin(), b.top);
	for (const CellId c : all) {
		const CellState &s = b.sim->world().snapshot_cell(c);
		for (size_t k = 0; k < s.amount.size(); ++k) {
			const SpeciesDef &d = builtin_species().species(SpeciesId{ static_cast<int32_t>(k) });
			if (s.amount[k] > 0 && d.phase == Phase::Liquid && !d.wall) {
				out.push_back(c);
				break;
			}
		}
	}
	return out;
}

// the room's air made moist: water's vapour at `humidity` of its saturation at 20 C (2339 Pa), so that a layer's
// water stays where the liquids put it (a dry room's air draws it out through the oil)
void moist(World::Builder &w, const Bench &at, double humidity = 1.0) {
	const double y = humidity * 2339.0 / 101325.0;
	w.set_amount(at.air, builtin::steam, amount_of(12.6 * y / (1.0 - y)));
}

// what part of the liquid's moles in a cell is this species
double share(const Bench &b, CellId c, SpeciesId s) {
	double total = 0.0;
	const CellState &state = b.sim->world().snapshot_cell(c);
	for (size_t k = 0; k < state.amount.size(); ++k) {
		const SpeciesDef &d = builtin_species().species(SpeciesId{ static_cast<int32_t>(k) });
		total += state.amount[k] > 0 && d.phase == Phase::Liquid && !d.wall ? static_cast<double>(state.amount[k]) : 0.0;
	}
	return total > 0.0 ? static_cast<double>(state.amount[static_cast<size_t>(s.index)]) / total : 0.0;
}

} // namespace

TEST_CASE("column: dodecane and water in one cell part into two layers, the oil over the water, each holding its trace of the other; every invariant held (Stage 99)") {
	Bench b = beaker([](World::Builder &w, Bench &at) {
		water(w, at.top, 50.0, 293.15);
		w.set_amount(at.top, builtin::dodecane, amount_of(30.0 / 170.335));
		moist(w, at);
	});
	run(b, 30);
	const std::vector<CellId> cells = wet(b);
	REQUIRE(cells.size() == 2);
	CHECK(cells[0] == b.top);
	CHECK(share(b, cells[0], builtin::dodecane) > 0.999);
	CHECK(share(b, cells[1], builtin::water) > 0.999999);
	// the oil took its water with it: at its saturation, six parts in ten thousand (IUPAC-NIST SDS 81)
	CHECK(share(b, cells[0], builtin::water) == doctest::Approx(6.1e-4).scale(0.0).epsilon(0.03));
	CHECK(share(b, cells[1], builtin::dodecane) == doctest::Approx(4.0e-10).scale(0.0).epsilon(0.05));
	CHECK(density(b, cells[0]) < density(b, cells[1]));
	// the two layers hold all of both, but for what the air over them took (dodecane's vapour: 18 Pa)
	CHECK(mol(b, cells[0], builtin::water) + mol(b, cells[1], builtin::water) == doctest::Approx(50.0 / 18.015).scale(0.0).epsilon(1e-4));
	CHECK(mol(b, cells[0], builtin::dodecane) + mol(b, cells[1], builtin::dodecane) == doctest::Approx(30.0 / 170.335).scale(0.0).epsilon(1e-4));
	// and they stay so
	run(b, 600);
	CHECK(wet(b).size() == 2);
	CHECK(share(b, b.top, builtin::dodecane) > 0.999);
}

TEST_CASE("column: water put over dodecane goes under it; mercury, water and dodecane in one cell stand as three layers by their densities; stirred hard, they stay three (Stage 99)") {
	// the denser over the lighter
	Bench wrong = beaker([](World::Builder &w, Bench &at) {
		water(w, at.top, 50.0, 293.15);
		w.set_amount(at.layers[0], builtin::dodecane, amount_of(30.0 / 170.335)).set_temperature(at.layers[0], 293.15);
	});
	run(wrong, 60);
	{
		const std::vector<CellId> cells = wet(wrong);
		REQUIRE(cells.size() == 2);
		CHECK(share(wrong, cells[0], builtin::dodecane) > 0.999);
		CHECK(share(wrong, cells[1], builtin::water) > 0.999999);
	}
	// three liquids in one cell
	Bench three = beaker([](World::Builder &w, Bench &at) {
		water(w, at.top, 40.0, 293.15);
		w.set_amount(at.top, builtin::dodecane, amount_of(20.0 / 170.335)).set_amount(at.top, builtin::mercury, amount_of(200.0 / 200.59));
	});
	run(three, 60);
	const auto ordered = [&]() {
		const std::vector<CellId> cells = wet(three);
		REQUIRE(cells.size() == 3);
		CHECK(share(three, cells[0], builtin::dodecane) > 0.999);
		CHECK(share(three, cells[1], builtin::water) > 0.999999);
		CHECK(share(three, cells[2], builtin::mercury) > 0.99999999);
		CHECK(density(three, cells[0]) < density(three, cells[1]));
		CHECK(density(three, cells[1]) < density(three, cells[2]));
	};
	ordered();
	// a stirrer's full turning for ten seconds: each liquid stirred in itself
	REQUIRE(three.sim->world().set_stirring(three.top, 0.01) == Refusal::None);
	run(three, 600);
	ordered();
	REQUIRE(three.sim->world().set_stirring(three.top, 0.0) == Refusal::None);
	run(three, 60);
	ordered();
	// (all the mercury but its traces in the water and the oil, and what of those the air took)
	CHECK(mol(three, wet(three)[2], builtin::mercury) == doctest::Approx(200.0 / 200.59).scale(0.0).epsilon(1e-5));
}

TEST_CASE("column: dodecane over salt water holds water at its saturation and no more, the water takes up dodecane at the rate the crossing's law gives, the salt stays in the water; copper sinks through water to float on mercury (Stage 99)") {
	// a gram of dry dodecane on 50 g of water with salt in it
	Bench b = beaker([](World::Builder &w, Bench &at) {
		w.set_amount(at.top, builtin::dodecane, amount_of(1.0 / 170.335)).set_temperature(at.top, 293.15);
		water(w, at.layers[0], 50.0, 293.15);
		w.set_amount(at.layers[0], builtin::sodium_ion, amount_of(0.05)).set_amount(at.layers[0], builtin::chloride_ion, amount_of(0.05));
		moist(w, at, 0.9966); // (the air as moist as this brine's water makes it)
	});
	const double oil = 1.0 / 170.335;
	run(b, 600);
	b.sim->set_step_seconds(5.0);
	run(b, 2000); // near three hours
	const double late = mol(b, b.top, builtin::water) / (oil + mol(b, b.top, builtin::water));
	// the brine's water is at an activity a little under 1 (0.1 mol/kg of salt: 0.9966): the oil's water with it (by the
	// air over it too, which is as moist)
	CHECK(late == doctest::Approx(6.1e-4 * 0.9966).scale(0.0).epsilon(0.02));
	// dodecane into the water, which no air touches: D A / dz C x_sat a second while the water holds next to none of it,
	// D Stokes and Einstein's for a sphere of dodecane's molar volume in the two layers' mean viscosity
	{
		const SpeciesTable &table = builtin_species();
		const double seconds = 10.0 + 2000.0 * 5.0, kelvin_ = 293.15, area = PI * RADIUS * RADIUS;
		const CellState &up = b.sim->world().snapshot_cell(b.top), &low = b.sim->world().snapshot_cell(b.layers[0]);
		const double v_up = cell_liquid_volume(table, up, kelvin_, true), v_low = cell_liquid_volume(table, low, kelvin_, true);
		const double dz = 0.5 * (v_up + v_low) / area; // between the two layers' middles, in a cylinder
		const double n_up = oil + mol(b, b.top, builtin::water), n_low = mol(b, b.layers[0], builtin::water);
		const double conc = 0.5 * (n_up / v_up + n_low / v_low);
		const double eta = 0.5 * (cell_liquid_viscosity(table, up, kelvin_) + cell_liquid_viscosity(table, low, kelvin_));
		const double radius = std::cbrt(3.0 * table.species(builtin::dodecane).molar_volume / (4.0 * PI * 6.02214076e23));
		const double diffuses = 1.380649e-23 * kelvin_ / (6.0 * PI * eta * radius);
		const double law = diffuses * area / dz * conc * 4.0e-10 * seconds; // mol (IUPAC-NIST SDS 81: x 4.0e-10 at saturation)
		const double crossed = mol(b, b.layers[0], builtin::dodecane);
		MESSAGE("water in the dodecane: x " << late << "; dodecane in the water after " << seconds << " s: " << crossed << " mol, the law's " << law << " (saturated: " << 4.0e-10 * n_low << ")");
		CHECK(crossed == doctest::Approx(law).scale(0.0).epsilon(0.1));
		CHECK(crossed < 0.1 * 4.0e-10 * n_low);
	}
	CHECK(dissolved(b, b.top, "Na") == 0.0);
	CHECK(dissolved(b, b.layers[0], "Na") == doctest::Approx(0.05).scale(0.0).epsilon(1e-9));
	CHECK(wet(b).size() == 2);
	// copper in water over mercury: through the water, onto the mercury
	Bench metal = beaker([](World::Builder &w, Bench &at) {
		water(w, at.top, 40.0, 293.15);
		w.set_amount(at.top, builtin::copper, amount_of(0.05));
		w.set_amount(at.layers[0], builtin::mercury, amount_of(200.0 / 200.59)).set_temperature(at.layers[0], 293.15);
	});
	run(metal, 120);
	const std::vector<CellId> cells = wet(metal);
	REQUIRE(cells.size() == 2);
	CHECK(share(metal, cells[1], builtin::mercury) > 0.99999999);
	// (it floats on the mercury: in the water over it, not in the mercury)
	CHECK(mol(metal, cells[0], builtin::copper) == doctest::Approx(0.05).scale(0.0).epsilon(1e-9));
	CHECK(mol(metal, cells[1], builtin::copper) == 0.0);
}

TEST_CASE("column: a little salt water churned up into an oil parts from it with its salt, however small its share of the water the oil holds: no solution is left stronger than it came (T2) (Stage 569)") {
	// 20 g of cyclohexane over a brine of 1 mol/kg; the oil holds half as much water again as it can keep, as brine
	constexpr double MOLAL = 1.0;
	Bench b = beaker([](World::Builder &w, Bench &at) {
		water(w, at.layers[0], 50.0, 293.15);
		w.set_amount(at.layers[0], builtin::sodium_ion, amount_of(0.05 * MOLAL)).set_amount(at.layers[0], builtin::chloride_ion, amount_of(0.05 * MOLAL));
		const double oil = 20.0 / 84.16, wet_mol = 1.5 * 3.5e-4 * oil;
		w.set_amount(at.top, builtin::cyclohexane, amount_of(oil)).set_temperature(at.top, 293.15);
		w.set_amount(at.top, builtin::water, amount_of(wet_mol));
		w.set_amount(at.top, builtin::sodium_ion, amount_of(wet_mol * 0.018015 * MOLAL)).set_amount(at.top, builtin::chloride_ion, amount_of(wet_mol * 0.018015 * MOLAL));
		moist(w, at, 0.97);
	});
	const double before = mol(b, b.top, builtin::water), salt = dissolved(b, b.top, "Na"), damp = mol(b, b.top, builtin::steam) + mol(b, b.air, builtin::steam);
	run(b, 1);
	const double after = mol(b, b.top, builtin::water);
	MESSAGE("water in the oil: " << before << " mol, then " << after << "; its salt: " << salt << " mol, then " << dissolved(b, b.top, "Na"));
	CHECK(after < 0.9 * before); // some parted
	CHECK(after > 0.5 * before); // and under half of what the oil held
	// each part as strong as it was, but for the water that left the oil alone for the air over it in the same step
	const double aired = mol(b, b.top, builtin::steam) + mol(b, b.air, builtin::steam) - damp;
	MESSAGE("water into the air: " << aired << " mol");
	CHECK(dissolved(b, b.top, "Na") / (after + aired) == doctest::Approx(salt / before).scale(0.0).epsilon(0.01));
	run(b, 120);
}

TEST_CASE("column: a film of oil a micrometre thick cleared in a stoppered vessel has its temperature and its vessel's pressure (T3) (Stage 560)") {
	// (the film as a shake's cloud left it: 0.8 uL of cyclohexane on a 100 mL cylinder's breadth, its state a part in 1e9 from where it
	// was sized, and none where the pressure was looked for first)
	const SpeciesTable &table = builtin_species();
	CellState film;
	film.amount.assign(static_cast<size_t>(table.species_count()), 0);
	film.amount[static_cast<size_t>(builtin::cyclohexane.index)] = 7275096;
	film.amount[static_cast<size_t>(builtin::water.index)] = 2693;
	film.amount[static_cast<size_t>(builtin::copper_ion.index)] = 10;
	film.amount[static_cast<size_t>(builtin::sulfate_ion.index)] = 10;
	film.energy = -1142876384;
	CellMeta meta;
	meta.layer = meta.pressed = true;
	meta.over = 35.776953323100926;
	meta.volume = 7.863231594431798e-10;
	meta.cushion = 2.116301615981153e-05;
	for (const double volume : { meta.volume, meta.volume * (1.0 + 1e-9), meta.volume * (1.0 - 1e-9), meta.volume * 1.001, meta.volume * 0.999 }) {
		meta.volume = volume;
		const Thermal t = thermal_state(table, film, &meta);
		REQUIRE(t.defined);
		CHECK(t.temperature == doctest::Approx(293.11).scale(0.0).epsilon(1e-4));
		CHECK(t.pressure == doctest::Approx(101360.777).scale(0.0).epsilon(1e-6));
	}
}

TEST_CASE("an oil's last film dries to nothing, whatever is left of it as a step begins: the trace of water it holds is under a quantum, and its vapour is at its balance (P1) (Stage 560)") {
	const auto wetted = [](double mol_) {
		return beaker(
				[&](World::Builder &w, Bench &at) {
					w.set_amount(at.top, builtin::cyclohexane, amount_of(mol_)).set_temperature(at.top, 293.15);
					w.set_amount(at.top, builtin::cyclohexane_vapour, amount_of(1.0e-3)).set_amount(at.top, builtin::steam, amount_of(1.0e-4));
					w.set_amount(at.top, builtin::nitrogen, amount_of(9.2e-3)); // (250 mL of gas at the room's pressure)
					moist(w, at, 0.45);
				},
				false);
	};
	// what a step takes into the air over it, where there is plenty
	constexpr double PLENTY = 1e-4;
	Bench plenty = wetted(PLENTY);
	run(plenty, 1);
	const double dries = PLENTY - mol(plenty, plenty.top, builtin::cyclohexane);
	REQUIRE(dries > 0.0);
	REQUIRE(mol(plenty, plenty.top, builtin::water) > 0.0); // (it holds water)
	// and that with a few hundred to some ten thousand quanta more: a step ends with about so much left, or none
	for (const double left : { 300.0, 500.0, 1000.0, 2000.0, 3000.0, 5000.0, 8000.0, 12000.0, 20000.0 }) {
		Bench b = wetted(dries + left * MOL_PER_QUANTUM);
		CAPTURE(left);
		run(b, 1);
		CAPTURE(mol(b, b.top, builtin::cyclohexane));
		run(b, 20);
	}
}

TEST_CASE("column: ethanol laid on water is a layer of its own, which the two liquids' crossing blurs and a stir makes one (Stage 99)") {
	Bench b = beaker([](World::Builder &w, Bench &at) {
		w.set_amount(at.top, builtin::ethanol, amount_of(20.0 / 46.068)).set_temperature(at.top, 293.15);
		water(w, at.layers[0], 60.0, 293.15);
	});
	run(b, 120);
	CHECK(wet(b).size() >= 2); // not one at once, as it was before Stage 99
	CHECK(share(b, b.top, builtin::ethanol) > 0.9);
	// some of each has crossed
	CHECK(mol(b, b.top, builtin::water) > 0.0);
	CHECK(mol(b, lowest(b), builtin::ethanol) >= 0.0);
	const double ethanol_low = [&]() {
		double n = 0.0;
		for (const CellId c : column(b)) {
			n += mol(b, c, builtin::ethanol);
		}
		return n;
	}();
	CHECK(ethanol_low > 0.0);
	// stirred: one liquid
	REQUIRE(b.sim->world().set_stirring(b.top, 0.01) == Refusal::None);
	run(b, 1200);
	CHECK(wet(b).size() == 1);
	// (less what the room's air took of the two in half a minute, the ethanol more)
	CHECK(share(b, b.top, builtin::ethanol) == doctest::Approx((20.0 / 46.068) / (20.0 / 46.068 + 60.0 / 18.015)).scale(0.0).epsilon(2e-3));
}

TEST_CASE("field: a column feels standard gravity until its field is set; set, it is read at each depth; what is no field is refused (Stage 420)") {
	Bench b = two_liquids();
	World &w = b.sim->world();
	CHECK(w.meta(b.top).field == STANDARD_GRAVITY);
	CHECK(w.meta(b.top).field_gradient == 0.0);
	for (const double depth : { 0.0, 0.05, -1.0, 1e3 }) {
		CHECK(field_at(w.meta(b.top), depth) == STANDARD_GRAVITY); // (its own bits: every law as it was)
	}
	const double nan = std::nan(""), inf = std::numeric_limits<double>::infinity();
	CHECK(w.set_field(b.top, 0.0, 0.0) == Refusal::BadValue);
	CHECK(w.set_field(b.top, -STANDARD_GRAVITY, 0.0) == Refusal::BadValue);
	CHECK(w.set_field(b.top, nan, 0.0) == Refusal::BadValue);
	CHECK(w.set_field(b.top, inf, 0.0) == Refusal::BadValue);
	CHECK(w.set_field(b.top, STANDARD_GRAVITY, -1.0) == Refusal::BadValue);
	CHECK(w.set_field(b.top, STANDARD_GRAVITY, nan) == Refusal::BadValue);
	CHECK(w.set_field(CellId{ 100000 }, STANDARD_GRAVITY, 0.0) == Refusal::UnknownCell);
	CHECK(w.meta(b.top).field == STANDARD_GRAVITY); // (a refusal changes nothing)
	// a swing bucket's: linear in depth
	REQUIRE(w.set_field(b.top, 2.0 * STANDARD_GRAVITY, 400.0) == Refusal::None);
	CHECK(field_at(w.meta(b.top), 0.0) == 2.0 * STANDARD_GRAVITY);
	CHECK(field_at(w.meta(b.top), 0.05) == doctest::Approx(2.0 * STANDARD_GRAVITY + 20.0));
	run(b, 30); // (every invariant on every step)
}

TEST_CASE("field: stirred at twice standard gravity a column mixes as it does at standard gravity with half the turning, to a few quanta; deeper and stronger, it mixes less (Stage 420)") {
	// a stirrer's work pays for g (rho_lower - rho_upper) v d: at 2 g each exchange costs twice, so twice the turning
	// makes the same exchanges (the work and the field both doubled, every quotient's bits as they were)
	Bench twice = two_liquids(), half = two_liquids(), same = two_liquids(), deep = two_liquids();
	for (Bench *x : { &twice, &half, &same, &deep }) {
		run(*x, 2);
	}
	REQUIRE(twice.sim->world().set_field(twice.top, 2.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	REQUIRE(deep.sim->world().set_field(deep.top, 2.0 * STANDARD_GRAVITY, 2000.0) == Refusal::None);
	REQUIRE(twice.sim->world().set_stirring(twice.top, 0.002) == Refusal::None);
	REQUIRE(half.sim->world().set_stirring(half.top, 0.001) == Refusal::None);
	REQUIRE(same.sim->world().set_stirring(same.top, 0.002) == Refusal::None);
	REQUIRE(deep.sim->world().set_stirring(deep.top, 0.002) == Refusal::None);
	for (Bench *x : { &twice, &half, &same, &deep }) {
		run(*x, 30);
	}
	// (Stage 426) to a few quanta, no longer to the bit: the column's weight is booked as its cells' heat, in proportion
	// to the field, so at 2 g the same exchanges take twice the heat they take at g (some 31 uJ more here), and the
	// cells' equilibria at their temperatures move by a quantum or four in 1e9 to 1e13
	const World &a = twice.sim->world(), &b = half.sim->world();
	REQUIRE(a.cell_count() == b.cell_count());
	for (int c = 0; c < a.cell_count(); ++c) {
		const auto &x = a.snapshot_cell(CellId{ c }).amount, &y = b.snapshot_cell(CellId{ c }).amount;
		REQUIRE(x.size() == y.size());
		for (size_t s = 0; s < x.size(); ++s) {
			const double most = 16.0 + 1e-8 * std::fabs(static_cast<double>(x[s]));
			CHECK(std::fabs(static_cast<double>(x[s] - y[s])) <= most);
		}
	}
	const double ni_same = dissolved(same, lowest(same), "Ni"), ni_twice = dissolved(twice, lowest(twice), "Ni"), ni_deep = dissolved(deep, lowest(deep), "Ni");
	MESSAGE("nickel down in the blue: " << ni_same * 1e3 << " mmol at g, " << ni_twice * 1e3 << " at 2 g, " << ni_deep * 1e3 << " at 2 g growing with depth");
	CHECK(ni_twice < ni_same);
	CHECK(ni_deep < ni_twice);
}

namespace {

// (Stage 560) 60 mL of water under `oil_mol` of dodecane, in the beaker's column, two layers
Bench oil_on_water(double oil_mol) {
	return beaker([&](World::Builder &b, const Bench &x) {
		b.set_amount(x.top, builtin::dodecane, amount_of(oil_mol)).set_temperature(x.top, 293.15);
		b.set_amount(x.layers[0], builtin::water, amount_of(3.32)).set_temperature(x.layers[0], 293.15);
	});
}

// how many of the column's cells hold both liquids, more than the one dissolves of the other
int cloudy(const Bench &b) {
	int n = mol(b, b.top, builtin::dodecane) > 1e-5 && mol(b, b.top, builtin::water) > 1e-3 ? 1 : 0;
	for (const CellId c : column(b)) {
		n += mol(b, c, builtin::dodecane) > 1e-5 && mol(b, c, builtin::water) > 1e-3 ? 1 : 0;
	}
	return n;
}

double drop_of(const Bench &b) { return b.sim->world().meta(b.top).drop; }

// the seconds it takes to part once the shaking has stopped
double clears_in(Bench &b, int most) {
	for (int s = 1; s <= most * 60; ++s) {
		run(b, 1);
		if (drop_of(b) == 0.0 && cloudy(b) == 0) {
			return s / 60.0;
		}
	}
	return -1.0;
}

} // namespace

TEST_CASE("column: oil and water shaken are one cloudy layer of Hinze's drops, which part in time into two clear ones, the water under the oil, every quantum kept (Stage 560)") {
	Bench b = oil_on_water(0.13); // some 30 mL
	run(b, 30);
	CHECK(cloudy(b) == 0);
	CHECK(drop_of(b) == 0.0);
	// shaken by hand, 10 W/kg, for six seconds
	b.sim->world().set_stirring(b.top, 0.83);
	run(b, 6 * 60);
	CHECK(cloudy(b) == 1);
	CHECK(mol(b, b.top, builtin::water) > 3.3); // (one layer)
	CHECK(drop_of(b) > 6e-4);
	CHECK(drop_of(b) < 1.6e-3);
	CHECK(b.sim->world().meta(b.top).drops == doctest::Approx(0.33).epsilon(0.05));
	b.sim->world().set_stirring(b.top, 0.0);
	// a second on: clear water stands under it
	run(b, 60);
	CHECK(cloudy(b) == 1);
	double under = 0.0;
	for (const CellId c : column(b)) {
		under += mol(b, c, builtin::dodecane) < 1e-5 ? mol(b, c, builtin::water) : 0.0;
	}
	CHECK(under > 0.1);
	const double t = clears_in(b, 120);
	INFO("parted in ", t + 1.0, " s");
	CHECK(t > 2.0);
	CHECK(t < 90.0);
	run(b, 3);
	CHECK(mol(b, b.top, builtin::dodecane) > 0.129); // the oil on top again, whole
	CHECK(mol(b, b.top, builtin::water) < 1e-3);
}

TEST_CASE("column: a gentle stirrer disperses nothing, a harder shake parts later, water's drops sink through oil; M10 off, two liquids part at once (Stage 560)") {
	Bench gentle = oil_on_water(0.13);
	gentle.sim->world().set_stirring(gentle.top, 0.001);
	run(gentle, 120);
	CHECK(drop_of(gentle) == 0.0);
	CHECK(cloudy(gentle) == 0);
	double after[2];
	for (const int hard : { 0, 1 }) {
		Bench b = oil_on_water(0.13);
		b.sim->world().set_stirring(b.top, hard ? 4.0 : 0.3);
		run(b, 20 * 60);
		b.sim->world().set_stirring(b.top, 0.0);
		after[hard] = clears_in(b, 200);
	}
	INFO("parted in ", after[0], " s and ", after[1], " s");
	CHECK(after[0] > 0.0);
	CHECK(after[1] > 1.1 * after[0]);
	Bench oily = oil_on_water(0.6); // some 136 mL of oil over 60 of water: the water in drops
	oily.sim->world().set_stirring(oily.top, 2.0);
	run(oily, 5 * 60);
	CHECK(oily.sim->world().meta(oily.top).drops_sink);
	oily.sim->world().set_stirring(oily.top, 0.0);
	CHECK(clears_in(oily, 200) > 0.5);
	run(oily, 3);
	CHECK(mol(oily, oily.top, builtin::dodecane) > 0.599);
	Bench ideal = oil_on_water(0.13);
	REQUIRE(ideal.sim->world().set_ideal(ideal.top, ideal_bit(Ideal::Parting)) == Refusal::None);
	ideal.sim->world().set_stirring(ideal.top, 0.83);
	run(ideal, 60);
	CHECK(drop_of(ideal) == 0.0);
	CHECK(cloudy(ideal) == 0);
}

TEST_CASE("column: EM1 holds through an emulsion, and fires on drops that fill their layer, that are on a layer, that are packed smaller than made (Stage 560)") {
	Bench b = oil_on_water(0.13);
	b.sim->world().set_stirring(b.top, 0.83);
	run(b, 60);
	const StepTrace trace = b.sim->step();
	CHECK(check_EM1(builtin_species(), trace).empty());
	const auto top = static_cast<size_t>(b.top.index), layer = static_cast<size_t>(b.layers[0].index);
	REQUIRE(trace.meta[top].drop > 0.0);
	StepTrace full = trace;
	full.meta[top].drops = 1.0;
	CHECK(check_EM1(builtin_species(), full).size() == 1);
	StepTrace below = trace;
	below.meta[layer].drop = 1e-3;
	below.meta[layer].drops = 0.3;
	CHECK(check_EM1(builtin_species(), below).size() == 1);
	StepTrace shrunk = trace;
	shrunk.meta[top].grown = 0.5 * shrunk.meta[top].drop;
	CHECK(check_EM1(builtin_species(), shrunk).size() == 1);
}

namespace {

// (Stage 572) 50 g of water holding 1 mmol/kg of iodine under 10 mL of cyclohexane at 20 C, as layers or as one shaken cell
Bench iodine_water(bool column) {
	return beaker(
			[column](World::Builder &w, Bench &at) {
				const CellId under = column ? at.layers[0] : at.top;
				water(w, under, 50.0, 293.15);
				w.set_amount(under, builtin::iodine_aq, amount_of(5.0e-5));
				w.set_amount(at.top, builtin::cyclohexane, amount_of(7.74 / 84.16)).set_temperature(at.top, 293.15);
				moist(w, at, 0.97);
			},
			column);
}

// the vessel's iodine as the liquid (in its oil) and as the aqueous species (in its water), mol
double iodine_as(const Bench &b, SpeciesId s) {
	double out = mol(b, b.top, s);
	for (const CellId c : b.layers) {
		out += mol(b, c, s);
	}
	return out;
}

} // namespace

TEST_CASE("column: iodine water shaken with cyclohexane as one cell shares its iodine at once, some sixty to one by volume; left as layers, the oil takes it across the still boundary, slowly, every quantum kept (Stage 572)") {
	Bench shaken = iodine_water(false);
	run(shaken, 2);
	const double oil = iodine_as(shaken, builtin::iodine_l), water_ = iodine_as(shaken, builtin::iodine_aq);
	const double share = (oil / 10.0e-3) / (water_ / 50.0e-3);
	MESSAGE("shaken: " << oil << " mol in the oil, " << water_ << " in the water: " << share << " to 1");
	CHECK(share > 45.0);
	CHECK(share < 80.0);
	Bench still = iodine_water(true);
	still.sim->set_step_seconds(60.0);
	run(still, 60);
	const double crossed = iodine_as(still, builtin::iodine_l);
	MESSAGE("still, an hour: " << crossed << " mol in the oil");
	CHECK(crossed > 2.5e-7); // a part in two hundred, of 5e-5
	CHECK(crossed < 0.5 * 5.0e-5);
}

TEST_CASE("column: crystals of iodine in cyclohexane dissolve to its measured solubility, x 0.00918 at 25 C, and no further; the oil violet (Stage 572)") {
	Bench b = beaker(
			[](World::Builder &w, Bench &at) {
				w.set_amount(at.top, builtin::cyclohexane, amount_of(20.0 / 84.16)).set_temperature(at.top, 298.15);
				w.set_amount(at.top, builtin::iodine, amount_of(1.0 / 253.809)); // a gram: twice what it takes
				moist(w, at, 0.45);
			},
			false);
	b.sim->set_step_seconds(10.0);
	double x = 0.0;
	for (int round = 0; round < 12; ++round) {
		run(b, 30);
		const double i2 = mol(b, b.top, builtin::iodine_l), oil = mol(b, b.top, builtin::cyclohexane);
		x = i2 / (i2 + oil);
		MESSAGE("after " << (round + 1) * 300 << " s: x " << x << ", " << mol(b, b.top, builtin::iodine) * 253.809 << " g of crystals left, " << kelvin(b, b.top) << " K");
	}
	// at its own temperature (the beaker's air is at 20 C): the measured 0.00918 at 25 C as the ideal part moves it
	const double t = kelvin(b, b.top);
	const SpeciesDef &l = builtin_species().species(builtin::iodine_l), &c = builtin_species().species(builtin::iodine);
	const auto ideal = [&](double k) {
		const auto g = [&](const SpeciesDef &d) { return d.hf + d.cp * (k - T0) - k * (d.s0 + d.cp * std::log(k / T0)); };
		return std::exp(-(g(l) - g(c)) / (GAS_CONSTANT * k));
	};
	CHECK(x == doctest::Approx(0.00918 * ideal(t) / ideal(T0)).scale(0.0).epsilon(0.03));
	CHECK(mol(b, b.top, builtin::iodine) > 0.0);
}

namespace {

// (Stage 623) 50 g of water at its temperature with 5e-5 mol of iodine and `ki` mol/kg of potassium iodide, under 10 mL of
// cyclohexane: shaken, one cell (the top); still, the water a layer under the oil
Bench iodide_water(bool column, double ki, double kelvin) {
	return beaker(
			[column, ki, kelvin](World::Builder &w, Bench &at) {
				const CellId under = column ? at.layers[0] : at.top;
				water(w, under, 50.0, kelvin);
				w.set_amount(under, builtin::iodine_aq, amount_of(5.0e-5));
				if (ki > 0.0) {
					w.set_amount(under, builtin::potassium_ion, amount_of(ki * 0.05));
					w.set_amount(under, builtin::iodide_ion, amount_of(ki * 0.05));
				}
				w.set_amount(at.top, builtin::cyclohexane, amount_of(7.74 / 84.16)).set_temperature(at.top, kelvin);
				moist(w, at, 0.97);
			},
			column);
}

// the oil's iodine per litre over all the water's (as I2 and as I3-) per litre: the share a titration of each reads
double shared(const Bench &b) {
	return (iodine_as(b, builtin::iodine_l) / 10.0e-3) / ((iodine_as(b, builtin::iodine_aq) + iodine_as(b, builtin::triiodide_ion)) / 50.0e-3);
}

} // namespace

TEST_CASE("measured: iodine shaken between cyclohexane and potassium iodide water shares as triiodide's balance has it: the constant its distribution gives is Palmer, Ramette and Mesmer's 698 at 25 C, the oil's share of the water's iodine 1 / (1 + K [I-]) of its own (Stage 623)") {
	// Palmer, Ramette and Mesmer 1984 (J. Solution Chem. 13, 673): K = 698 at 25 C, I2(aq) + I- = I3-, at infinite dilution;
	// the distribution method (iodine shared between an oil and water, and an oil and iodide water) reads it as the textbook has
	Bench none = iodide_water(false, 0.0, T0);
	run(none, 2);
	const double own = shared(none);
	for (const double ki : { 0.025, 0.05, 0.1 }) {
		Bench b = iodide_water(false, ki, T0);
		run(b, 2);
		const double oil_m = iodine_as(b, builtin::iodine_l) / 10.0e-3, aq_m = (iodine_as(b, builtin::iodine_aq) + iodine_as(b, builtin::triiodide_ion)) / 50.0e-3; // mol/m^3
		// the textbook's working: the water's free iodine the oil's over the share with no iodide; the rest triiodide
		const double free_i2 = oil_m / own, tri = aq_m - free_i2, iodide = ki * 0.99705e3 - tri; // mol/m^3 (the water's litre 0.99705 kg)
		const double k = tri / (free_i2 * iodide) * 1e3; // L/mol
		MESSAGE(ki << " M iodide: shared " << shared(b) << " (" << own << " with none), K " << k);
		CHECK(k == doctest::Approx(698.0).scale(0.0).epsilon(0.08));
		CHECK(shared(b) == doctest::Approx(own / (1.0 + 698.0 * iodide * 1e-3)).scale(0.0).epsilon(0.08));
	}
}

TEST_CASE("column: across a still boundary iodide's triiodide carries iodine to the oil: in 0.1 M iodide the water comes to the shaken share within two days, where with none it is a sixth of the way; every quantum kept, some of it in the air (Stage 623)") {
	const auto way = [](double ki) {
		Bench shaken = iodide_water(false, ki, 293.15), still = iodide_water(true, ki, 293.15);
		run(shaken, 2);
		still.sim->set_step_seconds(600.0);
		run(still, 6 * 48);
		const double end = iodine_as(shaken, builtin::iodine_l), now = iodine_as(still, builtin::iodine_l);
		MESSAGE(ki << " M iodide: the oil " << now << " mol of its " << end << " shaken, shared " << shared(still) << " of " << shared(shaken));
		const double held = iodine_as(still, builtin::iodine_l) + iodine_as(still, builtin::iodine_aq) + iodine_as(still, builtin::triiodide_ion) + iodine_as(still, builtin::iodine_vapour)
			+ mol(still, still.air, builtin::iodine_vapour);
		CHECK(held == doctest::Approx(5.0e-5).epsilon(1e-9)); // (some in the air over it, and some gone out into the room's)
		return now / end;
	};
	const double none = way(0.0), with = way(0.1);
	CHECK(with > 0.98);
	CHECK(none < 0.8);
}

TEST_CASE("column: a layer that rises into a dry place takes the vapour it kept with it: no dry layer is left holding gas alone, which the kernel once went round for ever on; every quantum kept (Stage 1671)") {
	const auto vapour = static_cast<size_t>(builtin::steam.index);
	for (const int64_t trace : { int64_t{ 1 }, int64_t{ 48 }, int64_t{ 1000000 } }) {
		for (const size_t at : { size_t{ 0 }, size_t{ 1 } }) { // the wet layer, and nothing over it
			Bench b = beaker([&](World::Builder &w, const Bench &o) {
				w.set_temperature(o.top, 293.15); // (the beaker's own glass)
				w.set_amount(o.layers[at], builtin::water, amount_of(2.0)).set_amount(o.layers[at], builtin::steam, Amount{ trace }).set_temperature(o.layers[at], 293.15);
			});
			REQUIRE(b.sim->world().snapshot_cell(b.layers[at]).amount[vapour] == trace);
			run(b, 3); // (it ended: before, its first step never did)
			// all of it, what has dried into the air over it too (its ions some 1e-9 mol)
			const double wet = mol(b, b.top, builtin::water), damp = mol(b, b.top, builtin::steam) + mol(b, b.air, builtin::steam);
			CHECK(wet + damp == doctest::Approx(2.0 + static_cast<double>(trace) * MOL_PER_QUANTUM).epsilon(1e-7));
			CHECK(wet > 1000.0 * damp);
			CHECK(kelvin(b, b.top) == doctest::Approx(293.15).epsilon(1e-3));
			for (const CellId c : column(b)) {
				CHECK(empty(b, c));
			}
		}
	}
}
