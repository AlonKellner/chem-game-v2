// The head in a column (GAME_SPEC §6 "The head in a column", Stage 428; T-SEP-6): each layer of a column stands at its
// top's pressure and the weight over its mean depth. In a cylinder that is g/A times the mass over it and half its own;
// a field's surface value and its rise scale it as their potential does; the knob V5 (Ideal::Level) takes it to none; a
// layer's water boils hotter by it; P3 holds the heads rising down a column, and fires on a trace with one out of order.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/equilibrium.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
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

// a beaker of 250 mL open to the room, its column of four layers: 100 g of water in its first, 100 g of mercury in its
// last (the water over it); `ideal` its Level held or not
Bench beaker(bool level = false) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Bench out;
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, 293.15);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08)).set_temperature(out.top, 293.15);
	CellId over = out.top;
	for (int i = 0; i < 4; ++i) {
		const CellId layer = b.add_layer_cell("beaker layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.layers.push_back(layer);
		over = layer;
	}
	b.set_column(out.top, AREA);
	b.set_amount(out.layers[0], builtin::water, amount_of(100.0 / 18.015)).set_temperature(out.layers[0], 293.15);
	b.set_amount(out.layers[3], builtin::mercury, amount_of(100.0 / 200.59)).set_temperature(out.layers[3], 293.15);
	if (level) {
		b.set_ideal(out.top, ideal_bit(Ideal::Level));
	}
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

StepTrace step(Bench &b) {
	const StepTrace trace = b.sim->step();
	const Violations v = check_all(builtin_species(), trace, equilibria());
	REQUIRE_MESSAGE(v.empty(), v.front());
	return trace;
}

// what a cell holds that is neither gas nor wall, kg
double kg_of(const Bench &b, CellId c) {
	const SpeciesTable &table = builtin_species();
	const CellState &x = b.sim->world().snapshot_cell(c);
	double kg = 0.0;
	for (size_t s = 0; s < x.amount.size(); ++s) {
		const SpeciesId id{ static_cast<int32_t>(s) };
		if (x.amount[s] > 0 && !table.species(id).wall && table.species(id).phase != Phase::Gas) {
			kg += static_cast<double>(x.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(id)) * 1e-9;
		}
	}
	return kg;
}

double head_of(const Bench &b, CellId c) {
	return b.sim->world().meta(c).head;
}

// the cell of the column that holds the most of a species
CellId in(const Bench &b, SpeciesId s) {
	CellId out = b.top;
	int64_t most = b.sim->world().snapshot_cell(b.top).amount[static_cast<size_t>(s.index)];
	for (const CellId c : b.layers) {
		const int64_t held = b.sim->world().snapshot_cell(c).amount[static_cast<size_t>(s.index)];
		if (held > most) {
			most = held;
			out = c;
		}
	}
	return out;
}

} // namespace

TEST_CASE("head: a cylinder's layers stand at the weight over their mean depth, g/A times the mass over each and half its own: water over mercury (Stage 428)") {
	Bench b = beaker();
	for (int i = 0; i < 3; ++i) {
		step(b);
	}
	double over = kg_of(b, b.top); // (the top's liquid over every layer; its glass a wall)
	double last = 0.0;
	for (const CellId c : b.layers) {
		const double own = kg_of(b, c);
		const double expected = STANDARD_GRAVITY * (over + 0.5 * own) / AREA;
		CAPTURE(c.index);
		CHECK(head_of(b, c) == doctest::Approx(expected).epsilon(1e-9));
		CHECK(head_of(b, c) >= last);
		last = head_of(b, c);
		over += own;
	}
	// 100 g of water over 100 g of mercury on 34.2 cm^2 (the column keeps its liquids together under its top, the water
	// the top's own): the mercury's at 430 Pa, the empty layers under it at the whole 200 g's 573 Pa
	MESSAGE("heads down the column: ", head_of(b, b.layers[0]), ", ", head_of(b, b.layers[1]), ", ", head_of(b, b.layers[2]), ", ", head_of(b, b.layers[3]), " Pa");
	const CellId mercury = in(b, builtin::mercury);
	CHECK(head_of(b, mercury) == doctest::Approx(STANDARD_GRAVITY * 0.150 / AREA).epsilon(0.01));
	CHECK(head_of(b, b.layers[3]) == doctest::Approx(STANDARD_GRAVITY * 0.200 / AREA).epsilon(0.01));
}

TEST_CASE("head: a field scales a column's heads as it does its weight: twice the surface's acceleration twice the head; a rise with depth as its potential's mean (Stage 428)") {
	Bench one = beaker(), two = beaker(), rising = beaker();
	REQUIRE(two.sim->world().set_field(two.top, 2.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	constexpr double W2 = 4000.0; // 1/s^2: a swing bucket's w^2 at some 600 rpm
	REQUIRE(rising.sim->world().set_field(rising.top, STANDARD_GRAVITY, W2) == Refusal::None);
	for (int i = 0; i < 3; ++i) {
		step(one);
		step(two);
		step(rising);
	}
	for (size_t k = 0; k < one.layers.size(); ++k) {
		CHECK(head_of(two, two.layers[k]) == doctest::Approx(2.0 * head_of(one, one.layers[k])).epsilon(1e-9));
	}
	// the mercury's: the water's whole weight in g + W2 d at its middle, and half its own in g + W2 (its top + a third of its depth) (a
	// cylinder's heights its volumes over its area; the potential quadratic in depth, its mean over a slab exact)
	const SpeciesTable &table = builtin_species();
	const auto height = [&](const Bench &x, CellId c) {
		double t = 0.0;
		REQUIRE(x.sim->world().temperature(c, t));
		return cell_liquid_volume(table, x.sim->world().snapshot_cell(c), t, true) / AREA;
	};
	const CellId water = in(rising, builtin::water), mercury = in(rising, builtin::mercury);
	REQUIRE(water.index != mercury.index);
	const double h_water = height(rising, water), h_mercury = height(rising, mercury);
	const double expected = STANDARD_GRAVITY * kg_of(rising, water) / AREA * (1.0 + W2 * 0.5 * h_water / STANDARD_GRAVITY) +
			0.5 * STANDARD_GRAVITY * kg_of(rising, mercury) / AREA * (1.0 + W2 * (h_water + h_mercury / 3.0) / STANDARD_GRAVITY);
	MESSAGE("water ", h_water * 1e3, " mm, mercury ", h_mercury * 1e3, " mm: the mercury's head ", head_of(rising, mercury), " Pa in the rising field, ", head_of(one, in(one, builtin::mercury)), " at 1 g");
	CHECK(head_of(rising, mercury) == doctest::Approx(expected).epsilon(1e-6));
}

TEST_CASE("head: with its Level held ideal (V5) a column has no head: every layer at its top's pressure (Stage 428)") {
	Bench b = beaker(true);
	for (int i = 0; i < 3; ++i) {
		step(b);
	}
	for (const CellId c : b.layers) {
		CHECK(head_of(b, c) == 0.0);
	}
	CHECK(b.sim->world().set_head(b.top, 10.0) == Refusal::BadValue); // (a top has none)
	CHECK(b.sim->world().set_head(b.layers[0], -1.0) == Refusal::BadValue);
}

TEST_CASE("head: water under a head boils hotter: at the room's boiling point its vaporization goes at the surface and not under 10 kPa of head (Stage 428)") {
	Bench b = beaker();
	step(b);
	const SpeciesTable &table = builtin_species();
	const Reaction &boil = builtin_reactions()[static_cast<size_t>(builtin::reaction::water_vaporization)];
	// a layer's water with a trace of steam its only gas (the steam's activity its pressure over the standard's)
	CellState water = b.sim->world().snapshot_cell(b.layers[0]);
	water.amount.assign(water.amount.size());
	water.amount[static_cast<size_t>(builtin::water.index)] = amount_of(5.0).quanta;
	water.amount[static_cast<size_t>(builtin::steam.index)] = amount_of(1e-6).quanta;
	CellMeta meta = b.sim->world().meta(b.layers[0]);
	// the temperature at which it goes at the room's pressure: its affinity's nought, by halves
	const auto affinity_at = [&](double kelvin, double head) {
		meta.head = head;
		bool defined = false;
		const double a = affinity(table, water, boil.terms(), kelvin, defined, &meta);
		REQUIRE(defined);
		return a;
	};
	double lo = 360.0, hi = 390.0;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo + hi);
		(affinity_at(mid, 0.0) > 0.0 ? hi : lo) = mid;
	}
	const double boils = 0.5 * (lo + hi);
	CHECK(affinity_at(boils + 0.01, 0.0) > 0.0);
	CHECK(affinity_at(boils + 0.01, 10000.0) < 0.0);
	// Clausius and Clapeyron: 10 kPa over 101 kPa raises it by R T^2 / L ln(1.1), some 2.6 K
	double lo2 = boils, hi2 = boils + 10.0;
	for (int i = 0; i < 60; ++i) {
		const double mid = 0.5 * (lo2 + hi2);
		(affinity_at(mid, 10000.0) > 0.0 ? hi2 : lo2) = mid;
	}
	const double rise = 0.5 * (lo2 + hi2) - boils;
	MESSAGE("water boils at ", boils - 273.15, " C at its surface, ", rise, " K hotter under 10 kPa of head");
	CHECK(rise == doctest::Approx(GAS_CONSTANT * boils * boils / 40650.0 * std::log((P_ATMOSPHERE + 10000.0) / P_ATMOSPHERE)).epsilon(0.05));
}

TEST_CASE("head: in a sealed vessel, where the pressure moves with the gas, a layer's settling is judged by each species' share, not by a difference of totals (T1) (Stage 1853)") {
	Bench b = beaker();
	step(b);
	const SpeciesTable &table = builtin_species();
	const auto at_of = [](SpeciesId s) { return static_cast<size_t>(s.index); };
	CellState cell = b.sim->world().snapshot_cell(b.layers[0]);
	// a mole of water with a millimole or so of steam in it, tens of mL, and 10 mL of its vessel free: most of what gives is its own steam
	cell.amount.assign(cell.amount.size());
	cell.amount[at_of(builtin::water)] = amount_of(1.0).quanta;
	cell.amount[at_of(builtin::steam)] = amount_of(1e-3).quanta;
	const SpeciesDef &water = table.species(builtin::water), &steam = table.species(builtin::steam);
	cell.energy = std::llround(1e9 * ((water.hf + water.cp * (375.0 - 298.15)) + 1e-3 * (steam.hf + steam.cp * (375.0 - 298.15))));
	CellMeta meta = b.sim->world().meta(b.layers[0]);
	meta.head = 2000.0;
	meta.pressed = true;
	meta.over = 0.0;
	meta.volume = 5e-5;
	meta.cushion = 1e-5;
	EquilibriumSolver solver(equilibria());
	const Settling first = solver.settle(table, cell, &meta);
	REQUIRE_MESSAGE(first.solved, first.why);
	// its balance at its volume, by its own affinity (the solve's is at a given pressure): halved to the quantum
	const auto with = [&](const CellState &of, int64_t boiled) {
		CellState c = of;
		c.amount[at_of(builtin::water)] -= boiled;
		c.amount[at_of(builtin::steam)] += boiled;
		return c;
	};
	const auto boils = [&](const CellState &c) {
		const Term terms[] = { { builtin::water, -1 }, { builtin::steam, 1 } };
		const AffinityProbe probe(table, c, terms, thermal_state(table, c, &meta), &meta);
		double a = 0.0;
		REQUIRE(probe.at(0.0, a));
		return a > 0.0;
	};
	int64_t less = 1000000 - first.after.amount[at_of(builtin::steam)], more = amount_of(5e-3).quanta;
	REQUIRE(boils(with(first.after, less)));
	REQUIRE(!boils(with(first.after, more)));
	while (more - less > 1) {
		const int64_t mid = less + (more - less) / 2;
		(boils(with(first.after, mid)) ? less : more) = mid;
	}
	const CellState rest = with(first.after, less);
	REQUIRE(rest.amount[at_of(builtin::steam)] > 100000000);
	const auto moved = [&](int64_t boiled) {
		CellState c = rest;
		c.amount[at_of(builtin::water)] -= boiled;
		c.amount[at_of(builtin::steam)] += boiled;
		return c;
	};
	const auto told = [&](const CellState &from, const CellState &to) {
		StepTrace t;
		t.thermal = true;
		t.before.cells = { from };
		t.after.cells = { to };
		t.meta = { meta };
		const int64_t boiled = to.amount[at_of(builtin::steam)] - from.amount[at_of(builtin::steam)];
		t.ledger = { LedgerEntry{ LedgerEntry::Kind::Transform, EdgeId{}, CellId{ 0 }, CellId{}, { { builtin::water, Amount{ -boiled } }, { builtin::steam, Amount{ boiled } } }, Energy{}, 0 } };
		return check_T1(table, t);
	};
	CellState none = rest;
	none.amount.assign(none.amount.size());
	int wrong = 0; // what a difference of totals would call a loss
	for (const int64_t from : { int64_t{ 1000000 }, int64_t{ -1000000 } }) {
		CAPTURE(from);
		const CellState off = moved(from);
		CHECK(told(off, rest).empty());
		CHECK(!told(rest, off).empty());
		CHECK(!told(off, moved(-2 * from)).empty());
		const double t0 = thermal_state(table, off, &meta).temperature, t1 = thermal_state(table, rest, &meta).temperature;
		const double gained = entropy(table, rest, t1, &meta) - entropy(table, off, t0, &meta);
		CAPTURE(gained);
		CAPTURE(head_potential(table, off, rest, t1, &meta) / t1);
		const double totals = (head_potential(table, none, rest, t1, &meta) - head_potential(table, none, off, t1, &meta)) / t1;
		CAPTURE(totals);
		wrong += gained - totals < -1e-9 ? 1 : 0;
	}
	CHECK(wrong == 1);
}

TEST_CASE("head: P3 holds a column's heads rising down it, and fires on one under the layer over it or under nought (Stage 428)") {
	Bench b = beaker();
	step(b);
	const StepTrace clean = step(b);
	const SpeciesTable &table = builtin_species();
	CHECK(check_P3(table, clean).empty());
	REQUIRE(clean.meta[static_cast<size_t>(b.layers[2].index)].head > 0.0);
	StepTrace under = clean;
	under.meta[static_cast<size_t>(b.layers[3].index)].head = 0.5 * under.meta[static_cast<size_t>(b.layers[2].index)].head;
	CHECK(!check_P3(table, under).empty());
	StepTrace negative = clean;
	negative.meta[static_cast<size_t>(b.layers[0].index)].head = -1.0;
	CHECK(!check_P3(table, negative).empty());
}

TEST_CASE("head: a layer's water settles at its own pressure, and T1 reads it there: to its balance from either side is no loss, past it is one (Stage 1852)") {
	Bench b = beaker();
	step(b);
	const SpeciesTable &table = builtin_species();
	const auto at_of = [](SpeciesId s) { return static_cast<size_t>(s.index); };
	CellState cell = b.sim->world().snapshot_cell(b.layers[0]);
	// 5 mol of water and a millimole of steam under 2 kPa of head, its energy that of the liquid at 374.5 K, 0.8 K past
	// where it boils there
	cell.amount.assign(cell.amount.size());
	cell.amount[at_of(builtin::water)] = amount_of(5.0).quanta;
	cell.amount[at_of(builtin::steam)] = amount_of(1e-3).quanta;
	CellMeta meta = b.sim->world().meta(b.layers[0]);
	meta.head = 2000.0;
	const SpeciesDef &water = table.species(builtin::water), &steam = table.species(builtin::steam);
	const double kelvin = 374.5;
	cell.energy = std::llround(1e9 * (5.0 * (water.hf + water.cp * (kelvin - 298.15)) + 1e-3 * (steam.hf + steam.cp * (kelvin - 298.15))));
	EquilibriumSolver solver(equilibria());
	const Settling first = solver.settle(table, cell, &meta);
	REQUIRE_MESSAGE(first.solved, first.why);
	const CellState rest = first.after;
	REQUIRE(rest.amount[at_of(builtin::steam)] > 0);
	// a settling as the step tells it: a transform of no one reaction
	const auto told = [&](const CellState &from, const CellState &to) {
		StepTrace t;
		t.thermal = true;
		t.before.cells = { from };
		t.after.cells = { to };
		t.meta = { meta };
		LedgerEntry e{ LedgerEntry::Kind::Transform, EdgeId{}, CellId{ 0 }, CellId{}, {}, Energy{}, 0 };
		for (size_t s = 0; s < to.amount.size(); ++s) {
			if (to.amount[s] != from.amount[s]) {
				e.delta.push_back(SpeciesAmount{ SpeciesId{ static_cast<int32_t>(s) }, Amount{ to.amount[s] - from.amount[s] } });
			}
		}
		REQUIRE(!e.delta.empty());
		t.ledger = { e };
		return check_T1(table, t);
	};
	const auto moved = [&](int64_t boiled) {
		CellState c = rest;
		c.amount[at_of(builtin::water)] -= boiled;
		c.amount[at_of(builtin::steam)] += boiled;
		return c;
	};
	const int64_t part = rest.amount[at_of(builtin::steam)] / 20;
	REQUIRE(part > 1000000);
	// the entropy at the top's pressure alone stands higher at the steamier cell: what T1 read until now
	const CellState steamier = moved(part);
	const auto at_top = [&](const CellState &c) { return entropy(table, c, thermal_state(table, c, &meta).temperature, &meta); };
	CHECK(at_top(rest) < at_top(steamier) - 1e-9);
	for (const int64_t from : { part, -part }) {
		CAPTURE(from);
		const CellState off = moved(from);
		const Settling again = solver.settle(table, off, &meta);
		REQUIRE(again.solved);
		REQUIRE(again.moved);
		CHECK(told(off, again.after).empty());
		CHECK(!told(off, moved(-2 * from)).empty()); // past its balance, further than it began
		CHECK(!told(rest, off).empty()); // and away from it, either way
	}
	// with no head the measure is the entropy's own
	meta.head = 0.0;
	CHECK(head_potential(table, rest, moved(part), kelvin, &meta) == 0.0);
}
