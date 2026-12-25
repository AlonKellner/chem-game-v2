// Side by side (GAME_SPEC §6, Stage 112): a vessel's liquid split into a left and a right column under its one top,
// each with its share of the cross-section and its own layers. A split divides each layer by its share and a join puts
// the two together again, every quantum kept; what differs across relaxes as what differs over and under does: the
// heavier side runs under the lighter at a lock exchange's rate (Rotunno, Klemp, Bryan and Muraki 2011), heat is conducted
// across the overlap of two layers, the surfaces stand at one level, and two sides alike are one again unless held
// apart. Every invariant holds at every step; CL2 fires on a corrupted trace.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "support/approx.hpp"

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
	std::vector<CellId> layers, left, right; // one column's; or a split one's two
	std::unique_ptr<Simulation> sim;
};

std::unique_ptr<Simulation> simulate(World::Builder &b) {
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	auto sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim->set_checking(false); // (run() holds every step to every invariant)
	return sim;
}

CellId beaker_top(World::Builder &b, Bench &out, bool open = true) {
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, 293.15);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	if (open) {
		b.add_edge(out.top, out.air, PHASES_GAS);
	}
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	// its air, at the room's pressure and temperature (as a bench's vessel holds)
	const double n = P_ATMOSPHERE * 250e-6 / (GAS_CONSTANT * 293.15);
	b.set_amount(out.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(out.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(out.top, 293.15);
	return out.top;
}

std::vector<CellId> chain(World::Builder &b, CellId top, const std::string &name, int layers) {
	std::vector<CellId> out;
	CellId over = top;
	for (int i = 0; i < layers; ++i) {
		const CellId layer = b.add_layer_cell(name + " " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.push_back(layer);
		over = layer;
	}
	return out;
}

// a 250 mL beaker open to the room with one column of seven layers; `fill` puts what each holds
template <typename Fill>
Bench beaker(Fill fill, bool open = true) {
	World::Builder b(builtin_species());
	Bench out;
	beaker_top(b, out, open);
	out.layers = chain(b, out.top, "beaker layer", 7);
	b.set_column(out.top, AREA);
	fill(b, out);
	out.sim = simulate(b);
	return out;
}

// the same beaker split at `share` as it is built: a left and a right column of four layers each
template <typename Fill>
Bench split_beaker(double share, Fill fill, bool held = true) {
	World::Builder b(builtin_species());
	Bench out;
	beaker_top(b, out);
	out.left = chain(b, out.top, "left", 4);
	out.right = chain(b, out.top, "right", 4);
	for (const CellId c : out.left) {
		b.set_side(c, share, 0, held);
	}
	for (const CellId c : out.right) {
		b.set_side(c, 1.0 - share, 1, held);
	}
	b.set_column(out.top, AREA);
	fill(b, out);
	out.sim = simulate(b);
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

void water(World::Builder &w, CellId c, double grams, double kelvin) {
	w.set_amount(c, builtin::water, amount_of(grams / 18.015)).set_temperature(c, kelvin);
}

// every species summed over the world, and its energy
struct Sums {
	std::vector<int64_t> amount;
	int64_t energy = 0;
	bool operator==(const Sums &) const = default;
};

Sums totals(const Bench &b) {
	const World &w = b.sim->world();
	Sums out{ std::vector<int64_t>(static_cast<size_t>(w.species().species_count()), 0), 0 };
	for (int32_t c = 0; c < w.cell_count(); ++c) {
		const CellState &x = w.snapshot_cell(CellId{ c });
		for (size_t s = 0; s < x.amount.size(); ++s) {
			out.amount[s] += x.amount[s];
		}
		out.energy += x.energy;
	}
	return out;
}

double copper(const Bench &b, CellId c) {
	return testing::element_mol(builtin_species(), b.sim->world().snapshot_cell(c), "Cu", Phase::Aqueous);
}

bool empty(const Bench &b, CellId c) {
	for (const int64_t a : b.sim->world().snapshot_cell(c).amount) {
		if (a != 0) {
			return false;
		}
	}
	return true;
}

// a top's columns as they are now (they grow as they need), each from the top down: one, or a split vessel's left
// and right
std::vector<std::vector<CellId>> columns(const Bench &b) {
	const World &w = b.sim->world();
	std::vector<std::vector<CellId>> out;
	for (const Edge &e : w.edges()) {
		if (e.open && e.column && e.b == b.top) {
			std::vector<CellId> col{ e.a };
			for (bool more = true; more;) {
				more = false;
				for (const Edge &f : w.edges()) {
					if (f.open && f.column && f.b == col.back()) {
						col.push_back(f.a);
						more = true;
						break;
					}
				}
			}
			out.push_back(col);
		}
	}
	std::sort(out.begin(), out.end(), [&](const auto &x, const auto &y) { return w.meta(x[0]).side < w.meta(y[0]).side; });
	return out;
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

// a cell's liquid's volume at its temperature, m^3
double liquid_m3(const Bench &b, CellId c) {
	const SpeciesTable &table = builtin_species();
	const CellState &x = b.sim->world().snapshot_cell(c);
	double v = 0.0;
	for (size_t s = 0; s < x.amount.size(); ++s) {
		const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
		if (x.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
			v += static_cast<double>(x.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
		}
	}
	double t = 0.0;
	return v != 0.0 && b.sim->world().temperature(c, t) ? v * expansion(table, t) + volume_of_mixing(table, x, t) : 0.0; // (Stage 427: with its volume of mixing)
}

double state_kpa(const Bench &b, CellId c) {
	const Thermal t = thermal_state(builtin_species(), b.sim->world().snapshot_cell(c), &b.sim->world().meta(c));
	return t.defined ? t.pressure / 1000.0 : -1.0;
}

double side_m3(const Bench &b, const std::vector<CellId> &col) {
	double v = 0.0;
	for (const CellId c : col) {
		v += liquid_m3(b, c);
	}
	return v;
}

} // namespace

TEST_CASE("sides: the partition at a share of a round cross-section, its offset and its length by the disc's segment (Stage 112)") {
	for (const double share : { 0.5, 0.3, 0.7, 0.05, 0.95 }) {
		const double u = split_offset(share);
		// the share left of the chord at u: (acos(-u) + u sqrt(1 - u^2)) / pi, the segment's closed form
		CHECK((std::acos(-u) + u * std::sqrt(1.0 - u * u)) / PI == doctest::Approx(share).epsilon(1e-9));
		CHECK(split_chord(AREA, share) == doctest::Approx(2.0 * RADIUS * std::sqrt(1.0 - u * u)).epsilon(1e-9));
	}
	CHECK(split_offset(0.5) == testing_support::within(0.0, 1e-12, 1e-15)); // (to rounding: Stage 128)
	CHECK(split_chord(AREA, 0.5) == doctest::Approx(2.0 * RADIUS).epsilon(1e-9));
	CHECK(split_offset(0.3) == doctest::Approx(-split_offset(0.7)).epsilon(1e-12));
}

TEST_CASE("sides: a split divides each layer by its share, and a join puts the two together again, every species and the energy exact (Stage 112)") {
	// 100 g of water over 50 g of 1.5 mol/kg copper sulfate, at 20 C
	Bench b = beaker([](World::Builder &w, Bench &x) {
		water(w, x.top, 100.0, 293.15);
		w.set_amount(x.layers[0], builtin::water, amount_of(50.0 / 18.015)).set_amount(x.layers[0], builtin::copper_sulfate_aq, amount_of(0.075)).set_temperature(x.layers[0], 293.15);
	});
	run(b, 1);
	const Sums before = totals(b);
	double cu = 0.0;
	for (int32_t c = 0; c < b.sim->world().cell_count(); ++c) {
		cu += copper(b, CellId{ c });
	}
	REQUIRE(b.sim->split_vessel(b.top, 0.3, true) == Refusal::None);
	CHECK(b.sim->is_split(b.top));
	CHECK(totals(b) == before);
	const auto cols = columns(b);
	REQUIRE(cols.size() == 2);
	double left = 0.0;
	for (const CellId c : cols[0]) {
		left += copper(b, c);
	}
	// (Stage 909: of what the layers hold; the film the top keeps is both sides', and its step's front carried some
	// thousandths of the copper up into it)
	CHECK(left / (cu - copper(b, b.top)) == doctest::Approx(0.3).epsilon(1e-6));
	// the layering kept on each side: the water over the copper sulfate
	for (const auto &col : cols) {
		CHECK(copper(b, col.front()) < 1e-3 * copper(b, col.back()) + 1e-3 * [&] {
			double most = 0.0;
			for (const CellId c : col) {
				most = std::max(most, copper(b, c));
			}
			return most;
		}());
	}
	run(b, 120);
	CHECK(b.sim->is_split(b.top)); // (held apart)
	const Sums split = totals(b);
	REQUIRE(b.sim->join_vessel(b.top) == Refusal::None);
	CHECK(b.sim->is_split(b.top)); // (over the next step)
	run(b, 1);
	CHECK_FALSE(b.sim->is_split(b.top));
	CHECK(columns(b).size() == 1); // (what moved, held to every invariant)
	run(b, 120);
	CHECK(b.sim->split_vessel(b.top, 1.0, true) == Refusal::BadValue);
}

TEST_CASE("measured: copper sulfate beside water runs under it as a lock exchange's current, half the depth at 0.4746 sqrt(g' H), as Rotunno et al. solved it (Stage 112)") {
	// 50 g of 1.5 mol/kg copper sulfate on the left, 50 g of water on the right, at 20 C
	Bench b = split_beaker(0.5, [](World::Builder &w, Bench &x) {
		water(w, x.left[0], 50.0, 293.15);
		w.set_amount(x.left[0], builtin::copper_sulfate_aq, amount_of(0.075));
		water(w, x.right[0], 50.0, 293.15);
	});
	const double rho_h = density(b, b.left[0]), rho_l = density(b, b.right[0]), vh = liquid_m3(b, b.left[0]), vl = liquid_m3(b, b.right[0]);
	const double mean = 0.5 * (rho_h + rho_l), depth = (vh + vl) / AREA;
	// the volume each current carries in a step: Rotunno et al. 2011's constant state at the lock, half the depth at
	// 0.4746 sqrt(g' H), across the partition's length (a diameter)
	const double expected = 0.4746 * std::sqrt(9.80665 * (rho_h - rho_l) / mean * depth) * 0.5 * depth * 2.0 * RADIUS * STEP_SECONDS;
	const double cu = copper(b, b.left[0]);
	run(b, 1);
	// what ran under the water stands as a layer of its own at the right's floor, and with it (Stage 704: landing where
	// its density belongs, no longer mixed into the water over it) what leveled the two surfaces, half their difference
	const auto right = columns(b)[1];
	REQUIRE(right.size() >= 2);
	const double under = copper(b, right[1]) / cu * vh, leveled = 0.5 * (vh - vl);
	MESSAGE("a step's current: " << (under - leveled) * 1e6 << " mL (and " << leveled * 1e6 << " mL leveled), against " << expected * 1e6 << " mL");
	CHECK(under - leveled == doctest::Approx(expected).epsilon(0.02));
	CHECK(copper(b, right[0]) < 1e-4 * cu); // (the water over it clear but for what diffuses: it held 0.47 % before Stage 704)
	CHECK(density(b, right[1]) > density(b, right[0]) * 1.05);
	// a minute on: each side layered, the dense under the light, and the copper on both
	run(b, 60 * 60);
	const auto cols = columns(b);
	REQUIRE(cols.size() == 2);
	double on[2] = { 0.0, 0.0 };
	for (int k = 0; k < 2; ++k) {
		CellId high{}, low{};
		for (const CellId c : cols[static_cast<size_t>(k)]) {
			on[k] += copper(b, c);
			if (!empty(b, c) && liquid_m3(b, c) > 0.0) {
				high = high.index < 0 ? c : high;
				low = c;
			}
		}
		REQUIRE(high.index >= 0);
		CHECK(density(b, low) > density(b, high) * 1.05);
	}
	const double share = on[1] / (on[0] + on[1]);
	MESSAGE("after a minute the right holds " << share * 100.0 << " % of the copper");
	CHECK(share > 0.3);
	CHECK(share < 0.7);
}

TEST_CASE("sides: what comes into a split vessel's top is shared out by share past its surface film, and the two surfaces stand at one level (Stage 112)") {
	Bench b = split_beaker(0.3, [](World::Builder &w, Bench &x) { water(w, x.top, 100.0, 293.15); });
	run(b, 2);
	const auto cols = columns(b);
	REQUIRE(cols.size() == 2);
	const double left = side_m3(b, cols[0]), right = side_m3(b, cols[1]), film = liquid_m3(b, b.top);
	CHECK(left / (left + right) == doctest::Approx(0.3).epsilon(1e-6));
	CHECK(film > 0.0);
	CHECK(film <= 2.5e-4 * AREA * (1.0 + 1e-9)); // (a quarter of a millimetre at most)
	const double hl = left / (0.3 * AREA), hr = right / (0.7 * AREA);
	CHECK(std::fabs(hl - hr) < 1e-5);
	run(b, 600);
	CHECK(std::fabs(side_m3(b, columns(b)[0]) / (0.3 * AREA) - side_m3(b, columns(b)[1]) / (0.7 * AREA)) < 1e-5);
}

TEST_CASE("sides: two layers side by side conduct heat across their overlap, k A / dx, and the warmer side's heat goes to the cooler (Stage 112)") {
	Bench b = split_beaker(0.5, [](World::Builder &w, Bench &x) {
		water(w, x.left[0], 50.0, 303.15);
		water(w, x.right[0], 50.0, 293.15);
	});
	const double hl = liquid_m3(b, b.left[0]) / (0.5 * AREA), hr = liquid_m3(b, b.right[0]) / (0.5 * AREA);
	const double k = solvent_at(builtin_species(), 0.5 * (303.15 + 293.15)).k;
	const double dx = AREA / (2.0 * 2.0 * RADIUS);
	const double expected = k * std::min(hl, hr) * 2.0 * RADIUS / dx;
	run(b, 1);
	double g = -1.0;
	for (const Edge &e : b.sim->world().edges()) {
		if (e.open && e.side && ((e.a == b.left[0] && e.b == b.right[0]) || (e.a == b.right[0] && e.b == b.left[0]))) {
			g = e.conductance;
		}
	}
	CHECK(g == doctest::Approx(expected).epsilon(1e-9));
	run(b, 60 * 60);
	// a minute on, nothing made or lost, and the two sides' liquids closer
	const auto cols = columns(b);
	double warm = 0.0, cool = 0.0, mw = 0.0, mc = 0.0;
	for (int k2 = 0; k2 < 2; ++k2) {
		for (const CellId c : cols[static_cast<size_t>(k2)]) {
			if (liquid_m3(b, c) > 0.0) {
				(k2 == 0 ? warm : cool) += kelvin(b, c) * liquid_m3(b, c);
				(k2 == 0 ? mw : mc) += liquid_m3(b, c);
			}
		}
	}
	MESSAGE("a minute on, the sides' mean temperatures " << warm / mw - cool / mc << " K apart (10 K at first)");
	CHECK(std::fabs(warm / mw - cool / mc) < 0.5);
}

TEST_CASE("sides: two sides alike are one again, unless they are held apart; a sealed vessel is never split (Stage 112)") {
	Bench b = beaker([](World::Builder &w, Bench &x) { water(w, x.top, 100.0, 293.15); });
	run(b, 1);
	REQUIRE(b.sim->split_vessel(b.top, 0.5) == Refusal::None);
	run(b, 1);
	CHECK_FALSE(b.sim->is_split(b.top));
	REQUIRE(b.sim->split_vessel(b.top, 0.5, true) == Refusal::None);
	run(b, 60);
	CHECK(b.sim->is_split(b.top));
	REQUIRE(b.sim->hold_sides(b.top, false) == Refusal::None);
	run(b, 1);
	CHECK_FALSE(b.sim->is_split(b.top));
	run(b, 60);
	Bench sealed = beaker([](World::Builder &w, Bench &x) { water(w, x.top, 100.0, 293.15); }, false);
	CHECK(sealed.sim->split_vessel(sealed.top, 0.5, true) == Refusal::BadValue);
}

TEST_CASE("invariants: CL2 fires on a layer on another side than its column's, a side past its share, and a side edge within one side (Stage 112)") {
	Bench b = split_beaker(0.5, [](World::Builder &w, Bench &x) {
		water(w, x.left[0], 50.0, 293.15);
		w.set_amount(x.left[0], builtin::copper_sulfate_aq, amount_of(0.075));
		water(w, x.right[0], 50.0, 293.15);
	});
	const StepTrace good = b.sim->step();
	REQUIRE(check_CL2(builtin_species(), good).empty());
	StepTrace other = good;
	other.meta[static_cast<size_t>(b.left[1].index)].side = 1;
	CHECK_FALSE(check_CL2(builtin_species(), other).empty());
	StepTrace past = good;
	CellId fullest = b.left[0];
	for (const CellId c : b.left) {
		const auto water = [&](CellId x) { return past.after.cells[static_cast<size_t>(x.index)].amount[static_cast<size_t>(builtin::water.index)]; };
		fullest = water(c) > water(fullest) ? c : fullest;
	}
	for (const CellId c : b.left) {
		past.after.cells[static_cast<size_t>(c.index)] = past.after.cells[static_cast<size_t>(fullest.index)];
	}
	CHECK_FALSE(check_CL2(builtin_species(), past).empty());
	StepTrace within = good;
	Edge e{ b.left[0], b.left[1], PHASES_LIQUID, true, 0.0 };
	e.side = true;
	within.edges.push_back(e);
	CHECK_FALSE(check_CL2(builtin_species(), within).empty());
}

TEST_CASE("sides: a syringe on a tube from a split beaker's foot draws what stands lowest there, from both sides, every invariant on every step (Stage 112)") {
	// the closure (Stage 89) reads an open vessel at a conduit's end by its parts: a split one's are both sides'
	World::Builder b(builtin_species());
	Bench x;
	beaker_top(b, x);
	x.left = chain(b, x.top, "left", 4);
	x.right = chain(b, x.top, "right", 4);
	for (const CellId c : x.left) {
		b.set_side(c, 0.5, 0, true);
	}
	for (const CellId c : x.right) {
		b.set_side(c, 0.5, 1, true);
	}
	b.set_column(x.top, AREA);
	water(b, x.left[0], 20.0, 298.15);
	water(b, x.right[0], 20.0, 298.15);
	const CellId mains = b.add_reservoir("mains", WORK_KELVIN);
	const CellId syringe = b.add_rigid_cell("syringe", 1e-6 * (1.0 + 1e-7));
	b.set_amount(syringe, builtin::water, amount_of(1e-6 / molar_volume_at(builtin_species(), builtin_species().species(builtin::water), 298.15))).set_temperature(syringe, 298.15);
	const EdgeId work = b.add_edge(mains, syringe, PHASES_NONE, 0.0);
	const EdgeId tube = b.add_edge(x.top, syringe, PHASES_GAS | PHASES_LIQUID, 0.0);
	x.sim = simulate(b);
	Conduit c;
	c.pieces[0] = Piece{ 2e-3, 10e-3 };
	c.pieces[1] = Piece{ 3e-3, 200e-3 };
	c.count = 2;
	REQUIRE(x.sim->world().set_conduit(tube, c, 3) == Refusal::None); // (at the beaker's foot, and the syringe's)
	Piston p;
	p.area = 100e-6 / 0.12;
	p.friction = 1.0;
	p.drag = 70.0;
	p.least = 0.5e-6;
	p.most = 100e-6;
	p.hand_most = 80.0;
	p.work = work;
	p.held = true;
	p.target = 20e-6; // pulled out to 20 mL
	p.hand_speed = 0.02;
	REQUIRE(x.sim->world().set_piston(syringe, p) == Refusal::None);
	const auto side_water = [&](const std::vector<CellId> &side) {
		double g = 0.0;
		for (const CellId c : side) {
			g += static_cast<double>(x.sim->world().snapshot_cell(c).amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * 18.015;
		}
		return g;
	};
	run(x, 60 * 8);
	const auto cols = columns(x);
	REQUIRE(cols.size() == 2);
	const double drawn = static_cast<double>(x.sim->world().snapshot_cell(syringe).amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * 18.015;
	const double cu = copper(x, syringe);
	MESSAGE("the syringe holds " << drawn << " g of water and " << cu << " mol of copper; at " << x.sim->world().piston_volume(syringe) * 1e6 << " mL, " << state_kpa(x, syringe) << " kPa; misses " << x.sim->closure_misses());
	CHECK(drawn > 10.0); // (it began with a millilitre)
	CHECK(cu == 0.0);
	// what it drew came from both sides (each side's lowest stands at the foot; what is left stands at one level)
	CHECK(side_water(cols[0]) < 15.0);
	CHECK(side_water(cols[1]) < 15.0);
	CHECK(x.sim->closure_misses() == 0);
	CHECK(x.sim->is_split(x.top));
}



namespace {

// copper sulfate on the left of a split beaker, water on its right as much as stands at the same level, a divider
// between them (its slab: `thickness`)
Bench divided(double thickness, double formation = 3.4) {
	const auto fill = [](double right_g) {
		return [right_g](World::Builder &w, Bench &x) {
			water(w, x.left[0], 50.0, 293.15);
			w.set_amount(x.left[0], builtin::copper_sulfate_aq, amount_of(0.075));
			water(w, x.right[0], right_g, 293.15);
		};
	};
	const Bench probe = split_beaker(0.5, fill(50.0));
	Bench b = split_beaker(0.5, fill(50.0 * liquid_m3(probe, probe.left[0]) / liquid_m3(probe, probe.right[0])));
	REQUIRE(b.sim->set_divider(b.top, CellMeta::Divider{ thickness, formation, 0.8 }) == Refusal::None);
	return b;
}

double side_copper(const Bench &b, size_t side) {
	double out = 0.0;
	const auto cols = columns(b);
	for (const CellId c : side < cols.size() ? cols[side] : std::vector<CellId>{}) {
		out += copper(b, c);
	}
	return out;
}

} // namespace

TEST_CASE("measured: a porous divider holds two solutions side by side, what is dissolved crossing its slab at D over its formation factor, 3.4 as Boleve et al. measured glass beads' (Stage 112)") {
	// with a divider, no liquid runs across: the copper sulfate stands beside the water
	Bench b = divided(3e-3);
	run(b, 60 * 10);
	CHECK(b.sim->is_split(b.top));
	const double crossed = side_copper(b, 1), total = side_copper(b, 0) + crossed;
	MESSAGE("ten seconds behind a 3 mm divider: " << crossed / total * 100.0 << " % of the copper across");
	CHECK(crossed / total < 1e-3);
	// what crosses in a step once the gradient has spread past the two sides' middles (an old one: as two cells' law):
	// a 3 mm slab at D / 3.4 in series with the half-widths' distance in the liquid, against a divider of next to no
	// thickness (the same liquids, nothing running across). (Stage 444) Both from the same state: the drift across is the
	// activity's too (Δ ln γ between the strong side and the water's trace), so the two water sides hold the same trace
	// as the step compared begins: the thin divider's first step, then the slab put in one of them
	Bench thin = divided(1e-9), slab = divided(1e-9);
	double before[2] = { 0.0, 0.0 };
	for (Bench *x : { &thin, &slab }) {
		run(*x, 1); // (its side edges made as its first step starts)
		for (int32_t e = 0; e < static_cast<int32_t>(x->sim->world().edges().size()); ++e) {
			if (x->sim->world().edges()[static_cast<size_t>(e)].side) {
				REQUIRE(x->sim->world().set_age(EdgeId{ e }, 1e7) == Refusal::None);
			}
		}
		if (x == &slab) {
			REQUIRE(x->sim->set_divider(x->top, CellMeta::Divider{ 3e-3, 3.4, 0.8 }) == Refusal::None);
		}
		before[x == &thin ? 0 : 1] = side_copper(*x, 1);
		run(*x, 1);
	}
	const double dx = AREA / (2.0 * 2.0 * RADIUS); // half the cross-section over the partition's length
	const double expected = (dx + 3e-3 * 3.4) / dx, a = side_copper(thin, 1) - before[0], c = side_copper(slab, 1) - before[1];
	MESSAGE("a step's copper across an old gradient: " << a << " mol with next to no divider, " << c << " with 3 mm; ratio " << a / c << " against " << expected);
	CHECK(a / c == doctest::Approx(expected).epsilon(0.02));
	// lifted, the blue runs under the water: the two sides one column within seconds, or the right holding its share
	REQUIRE(b.sim->set_divider(b.top, CellMeta::Divider{}) == Refusal::None);
	run(b, 60 * 3);
	CHECK((!b.sim->is_split(b.top) || side_copper(b, 1) / total > 0.3));
}

TEST_CASE("sides: a divider's slab conducts heat in series with the liquid on either side; CL2 fires on a layer whose divider is not its column's (Stage 112)") {
	Bench b = split_beaker(0.5, [](World::Builder &w, Bench &x) {
		water(w, x.left[0], 50.0, 303.15);
		water(w, x.right[0], 50.0, 293.15);
	});
	REQUIRE(b.sim->set_divider(b.top, CellMeta::Divider{ 3e-3, 3.4, 0.8 }) == Refusal::None);
	const double hl = liquid_m3(b, b.left[0]) / (0.5 * AREA), hr = liquid_m3(b, b.right[0]) / (0.5 * AREA);
	const double k = solvent_at(builtin_species(), 0.5 * (303.15 + 293.15)).k;
	const double dx = AREA / (2.0 * 2.0 * RADIUS);
	const double expected = std::min(hl, hr) * 2.0 * RADIUS / (dx / k + 3e-3 / 0.8);
	const StepTrace good = b.sim->step();
	double g = -1.0;
	for (const Edge &e : b.sim->world().edges()) {
		if (e.open && e.side && ((e.a == b.left[0] && e.b == b.right[0]) || (e.a == b.right[0] && e.b == b.left[0]))) {
			g = e.conductance;
		}
	}
	CHECK(g == doctest::Approx(expected).epsilon(1e-9));
	REQUIRE(check_CL2(builtin_species(), good).empty());
	StepTrace other = good;
	other.meta[static_cast<size_t>(b.right[2].index)].divider.thickness = 1e-3;
	CHECK_FALSE(check_CL2(builtin_species(), other).empty());
	run(b, 60);
	CHECK(b.sim->is_split(b.top)); // (held while it stands, though water is beside water)
	Bench unsplit = beaker([](World::Builder &w, Bench &x) { water(w, x.top, 50.0, 293.15); });
	CHECK(unsplit.sim->set_divider(unsplit.top, CellMeta::Divider{ 3e-3, 3.4, 0.8 }) == Refusal::BadValue);
}

TEST_CASE("sides: green over blue beside water, the divider lifted: the two sides' layers come to the same heights and are one layered column, the water over the green over the blue (Stage 112)") {
	// the user's test: lifted, the two sides kept their layers at different heights and their boundary crisp
	Bench b = split_beaker(0.5, [](World::Builder &w, Bench &x) {
		water(w, x.left[0], 60.0, 293.15);
		w.set_amount(x.left[0], builtin::nickel_sulfate_aq, amount_of(0.048));
		water(w, x.left[1], 60.0, 293.15);
		w.set_amount(x.left[1], builtin::copper_sulfate_aq, amount_of(0.084));
		water(w, x.right[0], 120.0, 293.15);
	});
	REQUIRE(b.sim->set_divider(b.top, CellMeta::Divider{ 3e-3, 3.4, 0.8 }) == Refusal::None);
	run(b, 60);
	CHECK(b.sim->is_split(b.top));
	REQUIRE(b.sim->set_divider(b.top, CellMeta::Divider{}) == Refusal::None);
	int seconds = 0;
	while (b.sim->is_split(b.top) && seconds < 120) {
		run(b, 60);
		++seconds;
	}
	MESSAGE("lifted: one column after " << seconds << " s");
	double top_k = 0.0;
	REQUIRE(b.sim->world().temperature(b.top, top_k));
	CHECK(top_k == doctest::Approx(293.15).epsilon(1e-3)); // (a stale column once heated it to boiling)
	// one column, from the top down: the green's nickel highest, the copper lowest, the water between
	const auto col = columns(b);
	REQUIRE(col.size() == 1);
	const auto element = [&](CellId c, const char *e) { return testing::element_mol(builtin_species(), b.sim->world().snapshot_cell(c), e, Phase::Aqueous); };
	double nickel_height = 0.0, copper_height = 0.0, nickel = 0.0, cu = 0.0, below = 0.0;
	std::vector<CellId> cells{ b.top };
	cells.insert(cells.end(), col[0].begin(), col[0].end());
	for (size_t k = cells.size(); k-- > 0;) { // (from the bottom up)
		const double v = liquid_m3(b, cells[k]), z = (below + 0.5 * v) / AREA;
		nickel_height += element(cells[k], "Ni") * z;
		copper_height += element(cells[k], "Cu") * z;
		nickel += element(cells[k], "Ni");
		cu += element(cells[k], "Cu");
		below += v;
	}
	nickel_height /= nickel;
	copper_height /= cu;
	MESSAGE("the nickel's mean height " << nickel_height * 100.0 << " cm, the copper's " << copper_height * 100.0 << " cm, of " << below / AREA * 100.0 << " cm");
	// (the water over them both: the top half; the green under it; the blue at the floor)
	CHECK(copper_height < 0.2 * below / AREA);
	CHECK(nickel_height > 0.3 * below / AREA);
	CHECK(nickel_height < 0.45 * below / AREA);
}


TEST_CASE("measured: what is dissolved crosses between two liquids side by side as the closed form of two uniform media meeting, dc A sqrt(D t / pi), no cells between them (Stage 112)") {
	// ammonia water on the left, water on the right, at one level; a divider of next to no thickness, so that nothing
	// runs across (the closed form is diffusion's alone)
	const auto fill = [](double right_g) {
		return [right_g](World::Builder &w, Bench &x) {
			water(w, x.left[0], 50.0, 293.15);
			w.set_amount(x.left[0], builtin::ammonia_aq, amount_of(0.025));
			water(w, x.right[0], right_g, 293.15);
		};
	};
	const Bench probe = split_beaker(0.5, fill(50.0));
	Bench b = split_beaker(0.5, fill(50.0 * liquid_m3(probe, probe.left[0]) / liquid_m3(probe, probe.right[0])));
	REQUIRE(b.sim->set_divider(b.top, CellMeta::Divider{ 1e-9, 1.0, 0.8 }) == Refusal::None);
	const double vl = liquid_m3(b, b.left[0]), depth = vl / (0.5 * AREA);
	const double c = 0.025 / vl, d = diffusion(builtin_species(), builtin::ammonia_aq, 293.15);
	const auto nitrogen = [&](CellId cell) { return testing::element_mol(builtin_species(), b.sim->world().snapshot_cell(cell), "N", Phase::Aqueous); };
	const double seconds = 120.0;
	run(b, static_cast<int>(seconds * 60.0));
	double across = 0.0;
	const auto cols = columns(b);
	REQUIRE(cols.size() == 2);
	for (const CellId cell : cols[1]) {
		across += nitrogen(cell);
	}
	// (their boundary at the two's mean: dc sqrt(D t / pi) through each square metre of it)
	const double expected = c * depth * 2.0 * RADIUS * std::sqrt(d * seconds / PI), cells = d * c * depth * 2.0 * RADIUS * seconds / (AREA / (4.0 * RADIUS));
	MESSAGE("two minutes on: " << across << " mol of ammonia across, against " << expected << " by the closed form (two cells' law alone: " << cells << ")");
	CHECK(across == doctest::Approx(expected).epsilon(0.03));
}

TEST_CASE("field: at four times standard gravity a split vessel's current runs twice as fast, Rotunno et al.'s 0.4746 sqrt(g' H) at the vessel's field (Stage 420)") {
	Bench b = split_beaker(0.5, [](World::Builder &w, Bench &x) {
		water(w, x.left[0], 50.0, 293.15);
		w.set_amount(x.left[0], builtin::copper_sulfate_aq, amount_of(0.075));
		water(w, x.right[0], 50.0, 293.15);
	});
	REQUIRE(b.sim->world().set_field(b.top, 4.0 * STANDARD_GRAVITY, 0.0) == Refusal::None);
	const double rho_h = density(b, b.left[0]), rho_l = density(b, b.right[0]), vh = liquid_m3(b, b.left[0]), vl = liquid_m3(b, b.right[0]);
	const double mean = 0.5 * (rho_h + rho_l), depth = (vh + vl) / AREA;
	const double expected = 0.4746 * std::sqrt(4.0 * 9.80665 * (rho_h - rho_l) / mean * depth) * 0.5 * depth * 2.0 * RADIUS * STEP_SECONDS;
	const double cu = copper(b, b.left[0]);
	run(b, 1);
	const auto right = columns(b)[1];
	REQUIRE(right.size() >= 2);
	// (Stage 704: with it what leveled the two surfaces, half their difference, landed where its density belongs)
	const double under = copper(b, right[1]) / cu * vh, leveled = 0.5 * (vh - vl);
	MESSAGE("a step's current at 4 g: " << (under - leveled) * 1e6 << " mL (and " << leveled * 1e6 << " mL leveled), against " << expected * 1e6 << " mL");
	CHECK(under - leveled == doctest::Approx(expected).epsilon(0.02));
	// and growing with depth: what runs deeper runs faster still, every invariant held
	Bench d = split_beaker(0.5, [](World::Builder &w, Bench &x) {
		water(w, x.left[0], 50.0, 293.15);
		w.set_amount(x.left[0], builtin::copper_sulfate_aq, amount_of(0.075));
		water(w, x.right[0], 50.0, 293.15);
	});
	REQUIRE(d.sim->world().set_field(d.top, 4.0 * STANDARD_GRAVITY, 4000.0) == Refusal::None);
	run(d, 1);
	const auto deeper = columns(d)[1];
	REQUIRE(deeper.size() >= 2);
	CHECK(copper(d, deeper[1]) / cu * vh > under);
	run(d, 60);
}
