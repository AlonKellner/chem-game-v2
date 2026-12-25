// (Stage 1499, GAME_SPEC §6 "Cells and profiles", "Tubes"; REDESIGN T-CORE-11's open rest; docs/TDD_1499_TUBE_RUNS_AS_PROFILES.md)
// A tube's runs and its ports as profiles on their links, solved over the step: on each run between two liquid slugs, and
// on each port, a front per dissolved species (its variance and Aris's shear memory), spreading by diffusion and by
// Taylor and Aris's dispersion in closed form over the step; the row of slugs and its two ports' layers exchanging by
// Stage 452's tridiagonal solve (each gap's law linear in the step's end amounts); a slug split only where its uniform
// shape cannot hold a front's tail, merged where one shape fits both.
//
// Written before the build. Every case is STAGE_1499_CASE, compiled only once `chem/profile.hpp` exists: the build
// renames each one TEST_CASE (CMake counts the lines that begin `TEST_CASE(`, and the file's `.count` entry fails while
// doctest finds cases CMake did not count). Until then the file holds no case and its ctest entries pass by counting
// nothing.
#if __has_include("chem/profile.hpp")

#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/path.hpp"
#include "chem/profile.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"
#include "support/approx.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

#define STAGE_1499_CASE(name) TEST_CASE(name)

using namespace chem;

namespace {

constexpr double CM = 1e-2, MM = 1e-3, CM2 = 1e-4; // m, m, m^2
constexpr double PI = 3.14159265358979323846;

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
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

StepTrace run(Simulation &sim, int steps) {
	sim.set_checking(false);
	StepTrace trace;
	for (int i = 0; i < steps; ++i) {
		trace = sim.step();
		const Violations v = check_all(sim.world().species(), trace, sim.equilibria());
		REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
	}
	return trace;
}

double water_m3(double kelvin = T0) {
	return molar_volume_at(builtin_species(), builtin_species().species(builtin::water), kelvin);
}

double quanta_mol(int64_t q) {
	return static_cast<double>(q) * MOL_PER_QUANTUM;
}

// a sealed span of `volume` full of water and, dissolved in it, each solute at its concentration (mol/m^3): the water
// what the solutes leave of the span, at the room's pressure
CellState solution(const SpeciesTable &table, double volume, double kelvin, const std::vector<std::pair<SpeciesId, double>> &solutes) {
	const auto species = static_cast<size_t>(table.species_count());
	CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	double water = volume / water_m3(kelvin);
	for (const auto &[id, c] : solutes) {
		s.amount[static_cast<size_t>(id.index)] = mol(c * volume).quanta;
	}
	for (int round = 0; round < 3; ++round) {
		s.amount[static_cast<size_t>(builtin::water.index)] = mol(water).quanta;
		const double held = held_at(table, content_of(table, s), kelvin, P_ATMOSPHERE).volume;
		water -= (held - volume) / water_m3(kelvin);
	}
	s.amount[static_cast<size_t>(builtin::water.index)] = mol(water).quanta;
	CellMeta m;
	m.rigid = true;
	m.sealed = true;
	m.volume = volume;
	double joule = 0.0;
	REQUIRE(energy_at(table, s, &m, kelvin, joule));
	s.energy = std::llround(joule / JOULE_PER_QUANTUM);
	return s;
}

CellId add_air(World::Builder &b) {
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, mol(79.0)).set_amount(air, builtin::oxygen, mol(21.0)).set_temperature(air, T0);
	return air;
}

// an upright cylinder of `area` and `tall`, water to `level` under air with each solute at its concentration (mol/m^3);
// open to `air`, in contact with the room
CellId add_cylinder(World::Builder &b, CellId room, CellId air, double area, double tall, double level, const std::vector<std::pair<SpeciesId, double>> &solutes,
		const std::string &name) {
	const double volume = area * tall, water = area * level;
	const CellId cell = b.add_rigid_cell(name, volume);
	b.set_column(cell, area);
	const double n = 0.999 * P_ATMOSPHERE * (volume - water) / (GAS_CONSTANT * T0);
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * n)).set_amount(cell, builtin::oxygen, mol(0.21 * n));
	b.set_amount(cell, builtin::water, mol(water / water_m3()));
	for (const auto &[id, c] : solutes) {
		b.set_amount(cell, id, mol(c * water));
	}
	b.set_temperature(cell, T0);
	b.add_edge(cell, room, PHASES_NONE, 2.0);
	b.add_edge(cell, air, PHASES_GAS, 0.0);
	return cell;
}

Simulation build(World::Builder &b) {
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	return Simulation(std::move(*built), equilibria());
}

// a tube's slugs laid in its first cells in order, each a filling and a span
int add_filled(World &w, const Path &path, double bore, int cells, const std::vector<std::pair<CellState, double>> &slugs) {
	const int tube = w.add_tube("tube", path, bore, cells);
	REQUIRE(tube >= 0);
	std::vector<double> spans(static_cast<size_t>(cells), 0.0);
	for (size_t k = 0; k < slugs.size(); ++k) {
		REQUIRE(w.supply(w.tubes()[static_cast<size_t>(tube)].cells[k], slugs[k].first) == Refusal::None);
		spans[k] = slugs[k].second;
	}
	REQUIRE(w.span_tube(tube, spans) == Refusal::None);
	return tube;
}

// a species' amount in a tube, mol, and its first two moments along the path (m, m^2): from each slug's amount, laid
// uniform over its span (the cells' own whole numbers: what the profile says of where in a slug it lies is not read)
struct Moments {
	double mol = 0.0, mean = 0.0, variance = 0.0;
	int slugs = 0; // the slugs that hold any of it
};
Moments moments(const World &w, int tube, SpeciesId s) {
	const Tube &t = w.tubes()[static_cast<size_t>(tube)];
	Moments out;
	double at = 0.0, first = 0.0, second = 0.0;
	for (const CellId c : t.cells) {
		const double span = w.meta(c).volume / t.section();
		if (!(span > 0.0)) {
			continue;
		}
		const double n = quanta_mol(w.snapshot_cell(c).amount[static_cast<size_t>(s.index)]);
		if (n > 0.0) {
			const double mid = at + 0.5 * span;
			out.mol += n;
			first += n * mid;
			second += n * (mid * mid + span * span / 12.0); // (a uniform span's own variance)
			++out.slugs;
		}
		at += span;
	}
	if (out.mol > 0.0) {
		out.mean = first / out.mol;
		out.variance = second / out.mol - out.mean * out.mean;
	}
	return out;
}

// the volume that crossed a tube's interfaces this step toward its end b, m^3, the mean of its interfaces' moves (all
// alike in a tube full of liquid)
double moved(const StepTrace &trace, int tube) {
	double sum = 0.0;
	int n = 0;
	for (const Slid &s : trace.slid) {
		if (s.tube == tube) {
			sum += s.volume;
			++n;
		}
	}
	return n > 0 ? sum / n : 0.0;
}

} // namespace

// ---- the front's law, alone (chem/profile.hpp) ----

STAGE_1499_CASE("tube profiles: a front with no flow spreads by diffusion alone, its variance 2 D t, the same in one step or in a thousand (Stage 1499)") {
	const double d = 5.2e-10, radius = 1 * MM; // (sucrose in water at 25 C; a bore of 2 mm)
	const Front one = front_after(Front{}, d, 0.0, radius, 1000.0);
	Front many{};
	for (int i = 0; i < 1000; ++i) {
		many = front_after(many, d, 0.0, radius, 1.0);
	}
	CHECK(one.variance == doctest::Approx(2.0 * d * 1000.0).epsilon(1e-12));
	CHECK(many.variance == doctest::Approx(one.variance).epsilon(1e-12));
	CHECK(one.memory == 0.0);
	CHECK(many.memory == 0.0);
}

STAGE_1499_CASE("tube profiles: at a steady speed a front spreads as Aris's ramp at first, u^2 t^2 / 3, and as Taylor's dispersion at last, 2 (D + u^2 a^2 / 48 D) t; closed form over any step (Stage 1499)") {
	const double d = 5.2e-10, radius = 0.5 * MM, u = 6e-4; // m^2/s, m, m/s
	const double tau = aris_time(d, radius); // a^2 / (16 D)
	CHECK(tau == doctest::Approx(radius * radius / (16.0 * d)).epsilon(1e-12));
	CHECK(taylor_dispersion(d, u, radius) == doctest::Approx(d + u * u * radius * radius / (48.0 * d)).epsilon(1e-12));
	// short: t a hundredth of tau, the shear's ramp (a parabola's fronts: from the wall to the axis at 2u)
	const double t_short = 0.01 * tau;
	const Front early = front_after(Front{}, d, u, radius, t_short);
	CHECK(early.variance == doctest::Approx(2.0 * d * t_short + u * u * t_short * t_short / 3.0).epsilon(0.01));
	// long: past a hundred tau, Taylor's slope
	const Front at_100 = front_after(Front{}, d, u, radius, 100.0 * tau);
	const Front at_101 = front_after(at_100, d, u, radius, tau);
	CHECK((at_101.variance - at_100.variance) / tau == doctest::Approx(2.0 * taylor_dispersion(d, u, radius)).epsilon(1e-6));
	// the step's length does not matter at a steady speed: one step or a thousand
	Front many{};
	for (int i = 0; i < 1000; ++i) {
		many = front_after(many, d, u, radius, 0.01 * tau);
	}
	const Front one = front_after(Front{}, d, u, radius, 10.0 * tau);
	CHECK(many.variance == doctest::Approx(one.variance).epsilon(1e-9));
	CHECK(many.memory == doctest::Approx(one.memory).epsilon(1e-9));
}

STAGE_1499_CASE("tube profiles: a flow turned back undoes its shear's spreading (Taylor's reversibility), and leaves diffusion's (Stage 1499)") {
	const double d = 5.2e-10, radius = 1 * MM, u = 3e-3;
	const double tau = aris_time(d, radius), t = 1e-4 * tau; // (far quicker than the bore's diffusion)
	const Front out = front_after(Front{}, d, u, radius, t);
	const Front back = front_after(out, d, -u, radius, t);
	CHECK(out.variance > 30.0 * 2.0 * d * t); // the shear spread it far more than diffusion did (some 36 times)
	CHECK(back.variance == doctest::Approx(2.0 * d * 2.0 * t).epsilon(0.02)); // and turned back, diffusion's alone is left
	CHECK(back.variance >= 2.0 * d * 2.0 * t * (1.0 - 1e-12)); // never under diffusion's own
	CHECK(std::fabs(back.memory) < 1e-3 * std::fabs(out.memory));
}

STAGE_1499_CASE("tube profiles: what a front carries across its place over a step is (sigma_end - sigma_start) / sqrt(2 pi) of its jump, Stage 909's law where nothing flows (Stage 1499)") {
	const double d = 1.0e-9, age = 50.0, dt = 2.0;
	const Front before = front_after(Front{}, d, 0.0, 1 * MM, age);
	const Front after = front_after(before, d, 0.0, 1 * MM, dt);
	// Stage 909: two uniform media meeting carry dc sqrt(D / pi) (sqrt(age + dt) - sqrt(age)) across a unit area
	const double stage_909 = std::sqrt(d / PI) * (std::sqrt(age + dt) - std::sqrt(age));
	CHECK(front_crossed(before, after) == doctest::Approx(stage_909).epsilon(1e-12));
	CHECK(front_crossed(Front{}, Front{}) == 0.0);
	// a front the shear alone spread (diffusion all but none): the ramp's, a quarter of its half-width past its centre
	const Front sheared = front_after(Front{}, 1e-15, 1e-3, 1 * MM, 10.0);
	CHECK(sheared.memory == doctest::Approx(1e-2).epsilon(1e-6));
	CHECK(front_crossed(Front{}, sheared) == doctest::Approx(sheared.memory / 4.0).epsilon(1e-3));
	// the path a chain's conductance is read over: dt D / crossed, no longer than the middles' distance
	CHECK(spread_path(before, after, d, dt, 1.0) == doctest::Approx(dt * d / stage_909).epsilon(1e-12));
	CHECK(spread_path(before, after, d, dt, 1e-6) == 1e-6);
}

// ---- the chain solve, alone (Stage 452's, made one for columns and tubes) ----

STAGE_1499_CASE("tube profiles: the chain's step keeps what it moves, sends nothing under nought at any step, and lands on the rest at a step past every mode (Stage 1499)") {
	// five cells, one of them (a port's layer) far larger; amounts mol, volumes m^3, conductances m^3/s
	const std::vector<double> volume = { 1e-4, 2e-7, 2e-7, 2e-7, 1e-4 };
	const std::vector<double> start = { 0.0, 1e-5, 0.0, 0.0, 0.0 };
	const double g = 3e-12;
	std::vector<double> a(volume.size() - 1), b(volume.size() - 1);
	for (size_t i = 0; i + 1 < volume.size(); ++i) {
		a[i] = g / volume[i];
		b[i] = g / volume[i + 1];
	}
	for (const double dt : { 1.0, 1e3, 1e6, 1e15 }) {
		std::vector<double> down;
		REQUIRE(chain_step(a, b, start, dt, down));
		REQUIRE(down.size() == volume.size() - 1);
		std::vector<double> end = start;
		for (size_t i = 0; i < down.size(); ++i) {
			end[i] -= down[i];
			end[i + 1] += down[i];
		}
		double sum = 0.0;
		for (const double n : end) {
			CHECK(n >= -1e-18);
			sum += n;
		}
		CHECK(sum == doctest::Approx(1e-5).epsilon(1e-12));
		if (dt >= 1e15) { // past every mode (the slowest some 1.5e-8 a second): one concentration
			for (size_t i = 0; i < end.size(); ++i) {
				CHECK(end[i] / volume[i] == doctest::Approx(1e-5 / (2e-4 + 6e-7)).epsilon(1e-6));
			}
		}
	}
	// two cells: their one mode falls by 1 / (1 + lambda dt), backward Euler's
	const std::vector<double> two_a = { g / 1e-6 }, two_b = { g / 1e-6 }, two = { 2e-6, 0.0 };
	std::vector<double> down;
	REQUIRE(chain_step(two_a, two_b, two, 100.0, down));
	const double lambda = 2.0 * g / 1e-6;
	CHECK((2e-6 - 2.0 * down[0]) == doctest::Approx(2e-6 / (1.0 + lambda * 100.0)).epsilon(1e-12));
}

// ---- a tube's runs ----

STAGE_1499_CASE("tube profiles: a little sugar fed into a tube full of water does not reach its far end before the fed water could: nothing of it leaves until half the tube's volume has (Stage 1499)") {
	// Today a solution this dilute is alike the water in the tube (the column's contrast under MERGE_BELOW): it joins the
	// end slug, which is the whole tube, and leaves at the far end in the first step.
	const double bore = 2 * MM, length = 0.30, c0 = 0.1; // m, m, mol/m^3 (1e-4 M)
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId feed = add_cylinder(bt, room, air, 20 * CM2, 30 * CM, 4 * CM, { { builtin::sucrose_aq, c0 } }, "feed");
	const CellId take = add_cylinder(bt, room, air, 20 * CM2, 30 * CM, 2 * CM, {}, "take");
	Simulation sim = build(bt);
	sim.set_step_seconds(0.25);
	World &w = sim.world();
	const double whole = 0.25 * PI * bore * bore * length;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 16, { { solution(w.species(), whole, T0, {}), whole } });
	REQUIRE(w.join_tube(tube, false, feed, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, take, 0.0) == Refusal::None);
	const double water0 = quanta_mol(w.snapshot_cell(take).amount[static_cast<size_t>(builtin::water.index)]);
	double out = 0.0;
	int steps = 0;
	for (; steps < 40000 && out < 2.0 * whole; ++steps) {
		run(sim, 1);
		out = (quanta_mol(w.snapshot_cell(take).amount[static_cast<size_t>(builtin::water.index)]) - water0) * water_m3();
		const double sugar = quanta_mol(w.snapshot_cell(take).amount[static_cast<size_t>(builtin::sucrose_aq.index)]);
		if (out < 0.45 * whole) {
			REQUIRE_MESSAGE(sugar < 1e-6 * c0 * whole, "sugar out at " << out / whole << " of the tube's volume: " << sugar << " mol");
		}
	}
	REQUIRE(out >= 2.0 * whole);
	// past twice the tube's volume most of what leaves is the feed's (the outlet's cup: 1 - (V / 2 v)^2; 1.125 c0 V in all)
	const double sugar = quanta_mol(w.snapshot_cell(take).amount[static_cast<size_t>(builtin::sucrose_aq.index)]);
	CHECK(sugar == doctest::Approx(1.125 * c0 * whole).epsilon(0.10));
	CHECK(moments(w, tube, builtin::sucrose_aq).slugs <= 5);
}

STAGE_1499_CASE("tube profiles: a strong solution fed into a tube of water spreads as the bore's shear spreads it: of the feed, a quarter of a tube's worth has left when a tube's volume has (Taylor's convective limit) (Stage 1499)") {
	// Today a 0.1 M feed is unlike the water (it begins a slug of its own) and runs as a plug: nothing of it leaves
	// until a whole tube's volume has.
	const double bore = 2 * MM, length = 0.30, c0 = 100.0; // mol/m^3 (0.1 M)
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId feed = add_cylinder(bt, room, air, 20 * CM2, 30 * CM, 4 * CM, { { builtin::sucrose_aq, c0 } }, "feed");
	const CellId take = add_cylinder(bt, room, air, 20 * CM2, 30 * CM, 2 * CM, {}, "take");
	Simulation sim = build(bt);
	sim.set_step_seconds(0.25);
	World &w = sim.world();
	const double whole = 0.25 * PI * bore * bore * length;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 16, { { solution(w.species(), whole, T0, {}), whole } });
	REQUIRE(w.join_tube(tube, false, feed, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, take, 0.0) == Refusal::None);
	const double water0 = quanta_mol(w.snapshot_cell(take).amount[static_cast<size_t>(builtin::water.index)]);
	double out = 0.0, seconds = 0.0;
	for (int steps = 0; steps < 40000 && out < whole; ++steps) {
		run(sim, 1);
		seconds += sim.step_seconds();
		out = (quanta_mol(w.snapshot_cell(take).amount[static_cast<size_t>(builtin::water.index)]) - water0) * water_m3();
	}
	REQUIRE(out >= whole);
	// the flow took far less than the bore's diffusion time (a^2 / D some 2,000 s): the convective limit holds
	REQUIRE(seconds < 0.05 * (bore * bore / 4.0) / diffusion(w.species(), builtin::sucrose_aq, T0));
	const double sugar = quanta_mol(w.snapshot_cell(take).amount[static_cast<size_t>(builtin::sucrose_aq.index)]);
	// the outlet's mixing cup carries 1 - (V / 2 v)^2 of the feed once v > V / 2 (Poiseuille's profile, no diffusion):
	// integrated to v = V, a quarter of V (a Gaussian front of the same variance would give 0.230)
	MESSAGE("of the feed out at one tube's volume: " << sugar / (c0 * whole) << " (convective limit 0.25)");
	CHECK(sugar / (c0 * whole) == doctest::Approx(0.25).epsilon(0.05));
}

STAGE_1499_CASE("tube profiles: a band of sugar in a tube of water travels with the water and spreads by its fronts' law, held in a few slugs; every invariant on every step (Stage 1499)") {
	const double bore = 1 * MM, length = 0.50, c0 = 50.0; // m, m, mol/m^3
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId high = add_cylinder(bt, room, air, 100 * CM2, 20 * CM, 10.1 * CM, {}, "high");
	const CellId low = add_cylinder(bt, room, air, 100 * CM2, 20 * CM, 10.0 * CM, {}, "low");
	Simulation sim = build(bt);
	sim.set_step_seconds(0.5);
	World &w = sim.world();
	const double section = 0.25 * PI * bore * bore;
	const SpeciesTable &table = w.species();
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 16,
			{ { solution(table, 0.10 * section, T0, {}), 0.10 * section }, { solution(table, 0.02 * section, T0, { { builtin::sucrose_aq, c0 } }), 0.02 * section },
					{ solution(table, 0.38 * section, T0, {}), 0.38 * section } });
	REQUIRE(w.join_tube(tube, false, high, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, low, 0.0) == Refusal::None);
	const Moments start = moments(w, tube, builtin::sucrose_aq);
	const double d = diffusion(table, builtin::sucrose_aq, T0);
	Front expected{ 0.02 * 0.02 / 12.0, 0.0 }; // (the band's own variance, as a front's that has that spread)
	double travelled = 0.0;
	for (int i = 0; i < 600; ++i) {
		const StepTrace t = run(sim, 1);
		const double u = moved(t, tube) / section / sim.step_seconds();
		travelled += u * sim.step_seconds();
		expected = front_after(expected, d, u, 0.5 * bore, sim.step_seconds());
		REQUIRE(moments(w, tube, builtin::sucrose_aq).slugs <= 5);
	}
	const Moments end = moments(w, tube, builtin::sucrose_aq);
	MESSAGE("travelled " << travelled / CM << " cm; the band's mean moved " << (end.mean - start.mean) / CM << " cm, its variance " << end.variance << " m^2 against " << expected.variance);
	REQUIRE(travelled > 5 * CM);
	CHECK(end.mol == doctest::Approx(start.mol).epsilon(1e-9));
	CHECK(end.mean - start.mean == doctest::Approx(travelled).epsilon(0.02));
	CHECK(end.variance == doctest::Approx(expected.variance).epsilon(0.15));
	CHECK(end.variance > 10.0 * (start.variance + 2.0 * d * 300.0)); // the shear's, far past diffusion's alone
}

STAGE_1499_CASE("tube profiles: a tube of one solution, end to end, carries no front and runs as before (Stage 1499)") {
	const double bore = 4 * MM, length = 0.20;
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId a = add_cylinder(bt, room, air, 20 * CM2, 30 * CM, 20 * CM, {}, "a");
	const CellId b = add_cylinder(bt, room, air, 5 * CM2, 30 * CM, 2 * CM, {}, "b");
	Simulation sim = build(bt);
	World &w = sim.world();
	const double whole = 0.25 * PI * bore * bore * length;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 4, { { solution(w.species(), whole, T0, {}), whole } });
	REQUIRE(w.join_tube(tube, false, a, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, b, 0.0) == Refusal::None);
	for (int i = 0; i < 600; ++i) {
		const StepTrace t = run(sim, 1);
		CHECK(t.spread.empty()); // nothing dissolved: no front moved anything
	}
	const Tube &tt = w.tubes()[static_cast<size_t>(tube)];
	for (const EdgeId run_edge : tt.runs) {
		CHECK(w.edges()[static_cast<size_t>(run_edge.index)].fronts.empty());
	}
	CHECK(moments(w, tube, builtin::sucrose_aq).slugs == 0);
	CHECK(sim.closure_misses() == 0);
}

// ---- a tube's ports ----

STAGE_1499_CASE("tube profiles: a gel tube of salt between two vessels of water gives it out at each port by the port's law (the tube's front in series with the vessel's disc), and its middle keeps its strength (Stage 1499)") {
	// Today the bridge is one slug: what leaves at either port is drawn from all of it at once, and its middle thins
	// from the first step.
	const double bore = 4 * MM, length = 0.15, c0 = 100.0; // mol/m^3 of KCl
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId left = add_cylinder(bt, room, air, 50 * CM2, 20 * CM, 8 * CM, {}, "left");
	const CellId right = add_cylinder(bt, room, air, 50 * CM2, 20 * CM, 8 * CM, {}, "right");
	Simulation sim = build(bt);
	sim.set_step_seconds(5.0);
	World &w = sim.world();
	const SpeciesTable &table = w.species();
	const double section = 0.25 * PI * bore * bore, whole = section * length;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 16,
			{ { solution(table, whole, T0, { { builtin::potassium_ion, c0 }, { builtin::chloride_ion, c0 } }), whole } });
	REQUIRE(w.set_tube_gel(tube, true) == Refusal::None);
	REQUIRE(w.join_tube(tube, false, left, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, right, 0.0) == Refusal::None);
	// the salt's own diffusion (its two ions together, no current): 2 D+ D- / (D+ + D-)
	const double dp = diffusion(table, builtin::potassium_ion, T0), dm = diffusion(table, builtin::chloride_ion, T0);
	const double d = 2.0 * dp * dm / (dp + dm);
	// the port's law: dM/dt = c0 / (1 / (A sqrt(D / pi t)) + 1 / (4 D a)), integrated
	double expected = 0.0;
	const double seconds = 3600.0, a = 0.5 * bore;
	for (int k = 0; k < 360000; ++k) {
		const double t = (k + 0.5) * 0.01;
		expected += 0.01 * c0 / (1.0 / (section * std::sqrt(d / (PI * t))) + 1.0 / (4.0 * d * a));
	}
	for (int i = 0; i < static_cast<int>(seconds / sim.step_seconds()); ++i) {
		const StepTrace t = run(sim, 1);
		REQUIRE(check_TF1(table, t).empty());
		REQUIRE(check_TF2(table, t).empty());
	}
	for (const CellId v : { left, right }) {
		const double out = quanta_mol(w.snapshot_cell(v).amount[static_cast<size_t>(builtin::potassium_ion.index)]);
		MESSAGE("out at a port: " << out << " mol, the port's law " << expected);
		CHECK(out == doctest::Approx(expected).epsilon(0.10));
	}
	// the middle third of the bridge as it was: no front reaches it in an hour (sqrt(2 D t) some 4 mm)
	const Tube &t = w.tubes()[static_cast<size_t>(tube)];
	double at = 0.0;
	for (const CellId c : t.cells) {
		const double span = w.meta(c).volume / section;
		if (span > 0.0 && at > length / 3.0 && at + span < 2.0 * length / 3.0) {
			CHECK(quanta_mol(w.snapshot_cell(c).amount[static_cast<size_t>(builtin::potassium_ion.index)]) / (span * section) == doctest::Approx(c0).epsilon(1e-6));
		}
		at += span;
	}
	CHECK(moments(w, tube, builtin::potassium_ion).slugs <= 5);
}

// ---- the invariants' self-tests ----

STAGE_1499_CASE("invariant TF1: a tube's fronts are fronts: on its runs and ports alone, each species' variance finite and at least diffusion's over its age, grown no more in a step than its law gives; it fires on each corruption (Stage 1499)") {
	const double bore = 1 * MM, length = 0.20;
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId high = add_cylinder(bt, room, air, 100 * CM2, 20 * CM, 10.1 * CM, {}, "high");
	const CellId low = add_cylinder(bt, room, air, 100 * CM2, 20 * CM, 10.0 * CM, {}, "low");
	Simulation sim = build(bt);
	World &w = sim.world();
	const SpeciesTable &table = w.species();
	const double section = 0.25 * PI * bore * bore;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 8,
			{ { solution(table, 0.08 * section, T0, {}), 0.08 * section }, { solution(table, 0.04 * section, T0, { { builtin::sucrose_aq, 50.0 } }), 0.04 * section },
					{ solution(table, 0.08 * section, T0, {}), 0.08 * section } });
	REQUIRE(w.join_tube(tube, false, high, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, low, 0.0) == Refusal::None);
	const StepTrace trace = run(sim, 20);
	REQUIRE(check_TF1(table, trace).empty());
	size_t with = trace.edges.size();
	for (size_t k = 0; k < trace.edges.size() && with == trace.edges.size(); ++k) {
		with = trace.edges[k].fronts.empty() ? with : k;
	}
	REQUIRE(with < trace.edges.size());
	{
		StepTrace bad = trace;
		bad.edges[with].fronts[0].front.variance = -1e-9; // under nought
		CHECK_FALSE(check_TF1(table, bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.edges[with].fronts[0].front.variance = std::nan("");
		CHECK_FALSE(check_TF1(table, bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.edges[with].fronts[0].front.variance *= 4.0; // grown past its law in the step
		CHECK_FALSE(check_TF1(table, bad).empty());
	}
	{
		StepTrace bad = trace;
		size_t gas = trace.edges.size(); // a front on an edge that is no tube's (the room's air)
		for (size_t k = 0; k < trace.edges.size() && gas == trace.edges.size(); ++k) {
			gas = trace.edges[k].tube < 0 && trace.edges[k].phases == PHASES_GAS ? k : gas;
		}
		REQUIRE(gas < trace.edges.size());
		bad.edges[gas].fronts = trace.edges[with].fronts;
		CHECK_FALSE(check_TF1(table, bad).empty());
	}
}

STAGE_1499_CASE("invariant TF2: what a tube's fronts moved is the chain's: down each species' difference at the step's end, no more than the middles' law passes over the step, and its ledger's; it fires on each corruption (Stage 1499)") {
	const double bore = 1 * MM, length = 0.20;
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId high = add_cylinder(bt, room, air, 100 * CM2, 20 * CM, 10.0 * CM, {}, "high");
	const CellId low = add_cylinder(bt, room, air, 100 * CM2, 20 * CM, 10.0 * CM, {}, "low");
	Simulation sim = build(bt);
	sim.set_step_seconds(10.0);
	World &w = sim.world();
	const SpeciesTable &table = w.species();
	const double section = 0.25 * PI * bore * bore;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 8,
			{ { solution(table, 0.10 * section, T0, {}), 0.10 * section }, { solution(table, 0.10 * section, T0, { { builtin::sucrose_aq, 50.0 } }), 0.10 * section } });
	REQUIRE(w.join_tube(tube, false, high, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, low, 0.0) == Refusal::None);
	const StepTrace trace = run(sim, 5);
	REQUIRE(check_TF2(table, trace).empty());
	REQUIRE_FALSE(trace.spread.empty());
	size_t row = trace.spread.size();
	for (size_t k = 0; k < trace.spread.size() && row == trace.spread.size(); ++k) {
		row = trace.spread[k].moved != 0.0 ? k : row;
	}
	REQUIRE(row < trace.spread.size());
	{
		StepTrace bad = trace;
		bad.spread[row].moved = -bad.spread[row].moved; // up its difference
		CHECK_FALSE(check_TF2(table, bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.spread[row].moved *= 1e6; // past the middles' law over the step
		CHECK_FALSE(check_TF2(table, bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.spread[row].quanta += 1; // not what its ledger moved
		CHECK_FALSE(check_TF2(table, bad).empty());
	}
}

STAGE_1499_CASE("invariant TF3: a tube's slugs are split only where a front's tail outgrows their shape and merged only where one shape fits both; it fires on a split or a merge the test did not ask for (Stage 1499)") {
	const double bore = 2 * MM, length = 0.30, c0 = 100.0;
	World::Builder bt(builtin_species());
	const CellId room = bt.add_reservoir("room", T0);
	const CellId air = add_air(bt);
	const CellId feed = add_cylinder(bt, room, air, 20 * CM2, 30 * CM, 4 * CM, { { builtin::sucrose_aq, c0 } }, "feed");
	const CellId take = add_cylinder(bt, room, air, 20 * CM2, 30 * CM, 2 * CM, {}, "take");
	Simulation sim = build(bt);
	sim.set_step_seconds(0.25);
	World &w = sim.world();
	const double whole = 0.25 * PI * bore * bore * length;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 16, { { solution(w.species(), whole, T0, {}), whole } });
	REQUIRE(w.join_tube(tube, false, feed, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, take, 0.0) == Refusal::None);
	StepTrace split_step;
	for (int i = 0; i < 4000 && split_step.parted.empty(); ++i) {
		const StepTrace t = run(sim, 1);
		REQUIRE(check_TF3(w.species(), t).empty());
		if (!t.parted.empty()) {
			split_step = t;
		}
	}
	REQUIRE_FALSE(split_step.parted.empty()); // a front's tail outgrew a slug's shape: it was split
	{
		StepTrace bad = split_step;
		bad.parted[0].residual = 0.0; // a split no test asked for
		CHECK_FALSE(check_TF3(w.species(), bad).empty());
	}
	{
		StepTrace bad = split_step;
		bad.parted[0].merged = true; // a merge where the front was narrower than the slugs' middles
		bad.parted[0].width = 0.01 * bad.parted[0].middles;
		CHECK_FALSE(check_TF3(w.species(), bad).empty());
	}
}

#endif // __has_include("chem/profile.hpp")
