// (Stage 95, GAME_SPEC §6, Tubes) A tube is a vessel: a path, a bore and a row of cells along it; its contents slugs,
// each a sealed cell with its own pressure; an interface between two moved by their pressures, each one's friction
// and weight. Every invariant on every step.
#include "chem/builtin_ids.hpp"
#include "chem/conduit.hpp"
#include "chem/invariants.hpp"
#include "chem/path.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"
#include "support/approx.hpp"

#include <cstdlib>
#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double ML = 1e-6, CM = 1e-2, MM = 1e-3; // m^3, m, m
constexpr double GRAVITY = 9.80665;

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

// a room of air and nothing else
Simulation room() {
	World::Builder b(builtin_species());
	const CellId air = b.add_cell("room");
	b.set_amount(air, builtin::nitrogen, mol(31.6)).set_amount(air, builtin::oxygen, mol(8.4));
	b.set_temperature(air, T0);
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	return Simulation(std::move(*built), equilibria());
}

// what fills a sealed span of `volume` at a temperature: air at a pressure, or water
// (`oxygen`: its fraction of the gas, the rest nitrogen; 0: a gas none of which dissolves)
CellState filling(const SpeciesTable &table, double volume, double kelvin, double air_pa, double water_m3 = 0.0, double oxygen = 0.21) {
	const auto species = static_cast<size_t>(table.species_count());
	CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	if (air_pa > 0.0) {
		const double n = air_pa * (volume - water_m3) / (GAS_CONSTANT * kelvin);
		s.amount[static_cast<size_t>(builtin::nitrogen.index)] = mol((1.0 - oxygen) * n).quanta;
		s.amount[static_cast<size_t>(builtin::oxygen.index)] = mol(oxygen * n).quanta;
	}
	if (water_m3 > 0.0) {
		s.amount[static_cast<size_t>(builtin::water.index)] = mol(water_m3 / molar_volume_at(table, table.species(builtin::water), kelvin)).quanta;
	}
	if (!(air_pa > 0.0) && !(water_m3 > 0.0)) {
		s.energy = std::llround(P_ATMOSPHERE * volume / JOULE_PER_QUANTUM); // a void: E = U + P_atm V with nothing in it
		return s;
	}
	CellMeta m;
	m.rigid = true;
	m.sealed = true;
	m.volume = volume;
	double joule = 0.0;
	REQUIRE(energy_at(table, s, &m, kelvin, joule));
	s.energy = std::llround(joule / JOULE_PER_QUANTUM);
	return s;
}

// the tube's slugs as they lie: each one's cell, where it ends along the path, and whether it holds a liquid, a gas
struct Lies {
	CellId cell;
	double from = 0.0, to = 0.0;
	bool liquid = false, gas = false;
};

std::vector<Lies> lies(const World &w, int tube) {
	const Tube &t = w.tubes()[static_cast<size_t>(tube)];
	std::vector<Lies> out;
	double at = 0.0;
	for (const CellId c : t.cells) {
		const double volume = w.meta(c).volume;
		if (!(volume > 0.0)) {
			continue;
		}
		Lies l;
		l.cell = c;
		l.from = at;
		at += volume / t.section();
		l.to = at;
		const CellState &s = w.snapshot_cell(c);
		for (size_t k = 0; k < s.amount.size(); ++k) {
			if (s.amount[k] > 0) {
				(w.species().species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Gas ? l.gas : l.liquid) = true;
			}
		}
		out.push_back(l);
	}
	return out;
}

// an inverted U: up `rise`, across `span`, down `fall`, fillets of 2 cm (a siphon's shape)
Path arch(double rise, double span, double fall) {
	const Point3 pts[4] = { { 0, 0, 0 }, { 0, 0, rise }, { span, 0, rise }, { span, 0, rise - fall } };
	return bent_path(pts, 2 * CM);
}

} // namespace

TEST_CASE("tube: made between steps: a row of sealed cells along its path, joined by runs that are no gas path, each with gravity's edge; filled, its spans come to its volume and it stands, every invariant held (Stage 95)") {
	Simulation sim = room();
	World &w = sim.world();
	const Path path = arch(0.3, 0.2, 0.5);
	Refusal why = Refusal::None;
	const int tube = w.add_tube("tube", path, 4 * MM, 8, &why);
	REQUIRE(tube == 0);
	CHECK(why == Refusal::None);
	REQUIRE(w.tubes().size() == 1);
	const Tube t = w.tubes()[0];
	CHECK(t.cells.size() == 8);
	CHECK(t.runs.size() == 7);
	CHECK(t.end_a.index < 0);
	CHECK(t.end_b.index < 0);
	CHECK(t.volume() == doctest::Approx(0.25 * 3.14159265358979 * 16e-6 * path.length()).epsilon(1e-12));
	for (const CellId c : t.cells) {
		const CellMeta &m = w.meta(c);
		CHECK(m.rigid);
		CHECK(m.sealed); // (no gas path leads out of it)
		CHECK(m.tube == 0);
		CHECK(m.volume == 0.0);
		CHECK(w.gravity_edge(c).index >= 0);
	}
	for (size_t i = 0; i < t.runs.size(); ++i) {
		const Edge &e = w.edges()[static_cast<size_t>(t.runs[i].index)];
		CHECK(e.tube == 0);
		CHECK(e.a == t.cells[i]);
		CHECK(e.b == t.cells[i + 1]);
		CHECK(e.conduit.count == 1);
		CHECK(w.disconnect(t.runs[i]) == Refusal::BadValue); // a tube's runs are its own
	}
	// filled with the room's air, one slug
	const double whole = t.volume();
	REQUIRE(w.supply(t.cells[0], filling(w.species(), whole, T0, P_ATMOSPHERE)) == Refusal::None);
	std::vector<double> spans(8, 0.0);
	spans[0] = 0.5 * whole;
	CHECK(w.span_tube(tube, spans) == Refusal::BadValue); // its spans come to its volume
	spans[0] = whole;
	spans[3] = -1e-9;
	CHECK(w.span_tube(tube, spans) == Refusal::BadValue);
	spans[3] = 0.0;
	CHECK(w.span_tube(tube, std::span<const double>(spans).first(7)) == Refusal::BadValue); // one for each cell
	REQUIRE(w.span_tube(tube, spans) == Refusal::None);
	CHECK(w.meta(t.cells[0]).volume == whole);
	const StepTrace trace = run(sim, 120);
	REQUIRE(trace.tubes.size() == 1);
	CHECK(trace.tubes[0] == w.tubes()[0]);
	// (its one slug lies in the row's second cell now: each end's cell is kept free)
	REQUIRE(lies(w, tube).size() == 1);
	const CellId slug = lies(w, tube).front().cell;
	CHECK(slug == t.cells[1]);
	CHECK(w.meta(slug).volume == whole);
	double kelvin = 0.0;
	REQUIRE(w.temperature(slug, kelvin));
	CHECK(kelvin == doctest::Approx(T0).epsilon(1e-9));
	const Thermal state = thermal_state(w.species(), w.snapshot_cell(slug), &w.meta(slug));
	REQUIRE(state.defined);
	CHECK(state.pressure == doctest::Approx(P_ATMOSPHERE).epsilon(1e-6));
}

TEST_CASE("tube: refused: a path not good, no bore, too few or too many cells, a turn tighter than the bore, anything inside a step; an end joined once, to a vessel's cell (Stage 95)") {
	Simulation sim = room();
	World &w = sim.world();
	Refusal why = Refusal::None;
	CHECK(w.add_tube("t", Path(), 4 * MM, 8, &why) == -1);
	CHECK(why == Refusal::BadValue);
	const Path path = arch(0.3, 0.2, 0.5);
	CHECK(w.add_tube("t", path, 0.0, 8, &why) == -1);
	CHECK(w.add_tube("t", path, 4 * MM, 1, &why) == -1);
	CHECK(w.add_tube("t", path, 4 * MM, 65, &why) == -1);
	CHECK(w.add_tube("t", path, 3 * CM, 8, &why) == -1); // its turns' radius, 2 cm, under its bore
	CHECK(why == Refusal::BadValue);
	const Point3 corner[3] = { { 0, 0, 0 }, { 0.1, 0, 0 }, { 0.1, 0, 0.1 } };
	CHECK(w.add_tube("t", bent_path(corner, 0.0), 4 * MM, 8, &why) == -1); // a sharp corner
	CHECK(w.tubes().empty());
	CHECK(w.cell_count() == 1);
	const int tube = w.add_tube("t", path, 4 * MM, 4, &why);
	REQUIRE(tube == 0);
	const CellId air{ 0 };
	EdgeId end;
	CHECK(w.join_tube(tube, false, CellId{ 99 }, 0.0) == Refusal::UnknownCell);
	CHECK(w.join_tube(3, false, air, 0.0) == Refusal::BadValue);
	CHECK(w.join_tube(tube, false, w.tubes()[0].cells[2], 0.0) == Refusal::BadValue); // not to itself
	CHECK(w.join_tube(tube, false, w.gravity_cell(), 0.0) == Refusal::BadValue); // nor to a reservoir
	CHECK(w.join_tube(tube, false, air, -0.01) == Refusal::BadValue);
	REQUIRE(w.join_tube(tube, false, air, 0.0, &end) == Refusal::None);
	CHECK(w.tubes()[0].end_a == end);
	CHECK(w.edges()[static_cast<size_t>(end.index)].tube == 0);
	CHECK(w.edges()[static_cast<size_t>(end.index)].a == w.tubes()[0].cells[0]);
	CHECK(w.edges()[static_cast<size_t>(end.index)].b == air);
	CHECK(w.meta(w.tubes()[0].cells[0]).sealed); // (an end's edge is no gas path either)
	CHECK(w.join_tube(tube, false, air, 0.0) == Refusal::BadValue); // an end joined once
	REQUIRE(w.join_tube(tube, true, air, PORT_TOP, &end) == Refusal::None);
	CHECK(w.tubes()[0].end_b == end);
	CHECK(w.edges()[static_cast<size_t>(end.index)].a == w.tubes()[0].cells[3]);
	CHECK(w.edges()[static_cast<size_t>(end.index)].port_b == PORT_TOP);
	REQUIRE(w.disconnect(end) == Refusal::None); // parted
	CHECK(w.tubes()[0].end_b.index < 0);
	CHECK(w.resize_slug(air, 1e-6) == Refusal::BadValue); // a tube's cell alone
	CHECK(w.resize_slug(w.tubes()[0].cells[0], -1.0) == Refusal::BadValue);
}

TEST_CASE("invariant V4: a tube's slugs fill it; it fires on a span that leaves it short, one below nought, and a cell not marked its own (Stage 95)") {
	Simulation sim = room();
	World &w = sim.world();
	const int tube = w.add_tube("tube", arch(0.3, 0.2, 0.5), 4 * MM, 4);
	REQUIRE(tube == 0);
	const Tube t = w.tubes()[0];
	const double whole = t.volume();
	// air, then a void's span, then air again
	REQUIRE(w.supply(t.cells[0], filling(w.species(), 0.4 * whole, T0, P_ATMOSPHERE)) == Refusal::None);
	REQUIRE(w.supply(t.cells[1], filling(w.species(), 0.1 * whole, T0, 0.0)) == Refusal::None); // (a void holds what the room's pressure gives its span)
	REQUIRE(w.supply(t.cells[2], filling(w.species(), 0.5 * whole, T0, P_ATMOSPHERE)) == Refusal::None);
	const double spans[4] = { 0.4 * whole, 0.1 * whole, 0.5 * whole, 0.0 };
	REQUIRE(w.span_tube(tube, spans) == Refusal::None);
	const StepTrace trace = run(sim, 3);
	CHECK(check_V4(w.species(), trace).empty());
	REQUIRE(lies(w, tube).size() == 1); // (the two airs took the void between them: one slug)
	const CellId slug = lies(w, tube).front().cell;
	{
		StepTrace bad = trace;
		bad.meta[static_cast<size_t>(slug.index)].volume *= 0.99;
		CHECK_FALSE(check_V4(w.species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.meta[static_cast<size_t>(t.cells[3].index)].volume = -1e-7;
		bad.meta[static_cast<size_t>(slug.index)].volume += 1e-7;
		CHECK_FALSE(check_V4(w.species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.meta[static_cast<size_t>(t.cells[1].index)].tube = -1;
		CHECK_FALSE(check_V4(w.species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.tubes[0].bore *= 1.001; // (a tube wider than its slugs)
		CHECK_FALSE(check_V4(w.species(), bad).empty());
	}
}

namespace {

constexpr double CM2 = 1e-4;
constexpr PhaseMask FLUIDS = PHASES_GAS | phase_bit(Phase::Liquid) | phase_bit(Phase::Aqueous);

double water_m3(double kelvin = T0) {
	return molar_volume_at(builtin_species(), builtin_species().species(builtin::water), kelvin);
}

// an upright cylinder of `area` and `tall`, water to `level` under air; open to `air`, in contact with the room
CellId add_cylinder(World::Builder &b, CellId room, CellId air, double area, double tall, double level, const std::string &name) {
	const double volume = area * tall, water = area * level;
	const CellId cell = b.add_rigid_cell(name, volume);
	b.set_column(cell, area);
	const double n = 0.999 * P_ATMOSPHERE * (volume - water) / (GAS_CONSTANT * T0);
	b.set_amount(cell, builtin::nitrogen, mol(0.79 * n)).set_amount(cell, builtin::oxygen, mol(0.21 * n));
	if (water > 0.0) {
		b.set_amount(cell, builtin::water, mol(water / water_m3()));
	}
	b.set_temperature(cell, T0);
	b.add_edge(cell, room, PHASES_NONE, 2.0);
	b.add_edge(cell, air, PHASES_GAS, 0.0);
	return cell;
}

CellId add_air(World::Builder &b, double oxygen = 0.21) {
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, mol(100.0 * (1.0 - oxygen))).set_amount(air, builtin::oxygen, mol(100.0 * oxygen)).set_temperature(air, T0);
	return air;
}

Simulation build(World::Builder &b) {
	std::string why;
	auto built = b.build(&why);
	REQUIRE_MESSAGE(built.has_value(), why);
	return Simulation(std::move(*built), equilibria());
}

double level_of(const Simulation &sim, CellId cell, double area) {
	const World &world = sim.world();
	double kelvin = T0;
	world.temperature(cell, kelvin);
	return static_cast<double>(world.snapshot_cell(cell).amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * water_m3(kelvin) / area;
}

double pressure_of(const World &w, CellId cell) {
	const Thermal t = thermal_state(w.species(), w.snapshot_cell(cell), &w.meta(cell));
	REQUIRE(t.defined);
	return t.pressure;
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

// where a tube's interfaces lie along its path, m, from its end a
std::vector<double> interfaces(const World &w, int tube) {
	const Tube &t = w.tubes()[static_cast<size_t>(tube)];
	std::vector<double> out;
	double at = 0.0;
	for (const CellId c : t.cells) {
		if (w.meta(c).volume > 0.0) {
			at += w.meta(c).volume / t.section();
			out.push_back(at);
		}
	}
	out.pop_back(); // (the tube's end)
	return out;
}

} // namespace

TEST_CASE("tube: a slug of water between two of air, one at twice the other's pressure, in a level tube in the room's contact: it moves until the two stand at one pressure, Boyle's for both (Stage 95)") {
	Simulation sim = room();
	World &w = sim.world();
	const Path path = straight_path({ 0, 0, 0 }, { 0.6, 0, 0 });
	const double bore = 4 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, whole = section * 0.6;
	const double v1 = 0.25 * whole, vw = 0.2 * whole, v2 = whole - v1 - vw;
	const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), v1, T0, 2.0 * P_ATMOSPHERE), v1 }, { filling(w.species(), vw, T0, 0.0, vw), vw },
		{ filling(w.species(), v2, T0, P_ATMOSPHERE), v2 } });
	const Tube t = w.tubes()[static_cast<size_t>(tube)];
	for (const CellId c : t.cells) { // in the room's contact: what it does is slow enough to stay at the room's temperature
		REQUIRE(w.connect(c, CellId{ 0 }, PHASES_NONE, nullptr, 0.05) == Refusal::None);
	}
	CHECK(pressure_of(w, t.cells[0]) == doctest::Approx(2.0 * P_ATMOSPHERE).epsilon(1e-6));
	const double began = interfaces(w, tube)[0];
	double last = began;
	for (int i = 0; i < 1200; ++i) {
		const StepTrace trace = run(sim, 1);
		const double now = interfaces(w, tube)[0];
		CAPTURE(i);
		CAPTURE(last - now);
		REQUIRE(now >= last - 1e-9); // toward the lower pressure, never back
		last = now;
		if (i == 0) {
			REQUIRE(trace.slid.size() == 2); // both interfaces moved
			CHECK(trace.slid[0].volume > 0.0);
			// the water gives only by its compressibility, less than an atmosphere's worth of it (Stage 128)
			CHECK(trace.slid[1].volume == testing_support::within(trace.slid[0].volume, 1e-6, vw * compressibility(w.species(), T0) * P_ATMOSPHERE));
		}
	}
	const std::vector<Lies> now = lies(w, tube);
	REQUIRE(now.size() == 3);
	const double p1 = pressure_of(w, now[0].cell), p2 = pressure_of(w, now[2].cell);
	const double boyle = (2.0 * P_ATMOSPHERE * v1 + P_ATMOSPHERE * v2) / (v1 + v2);
	MESSAGE("the water moved " << (last - began) / CM << " cm; the two airs at " << p1 << " and " << p2 << " Pa, Boyle's " << boyle);
	CHECK(p1 == doctest::Approx(p2).epsilon(1e-6));
	CHECK(p1 == doctest::Approx(boyle).epsilon(2e-4));
	CHECK(w.meta(now[0].cell).volume == doctest::Approx(2.0 * P_ATMOSPHERE * v1 / boyle).epsilon(2e-4));
	CHECK(w.meta(now[1].cell).volume == doctest::Approx(vw).epsilon(1e-4)); // the water as it was
	CHECK(sim.closure_misses() == 0);
}

TEST_CASE("tube: a U of water between a flask of air a little over the room's pressure and the room: its two surfaces stand apart by the flask's pressure over the room's, rho g dh (Stage 95)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	// a flask of 250 mL of air at 600 Pa over the room's
	const CellId flask = b.add_rigid_cell("flask", 250 * ML);
	const double n = (P_ATMOSPHERE + 600.0) * 250 * ML / (GAS_CONSTANT * T0);
	b.set_amount(flask, builtin::nitrogen, mol(0.79 * n)).set_amount(flask, builtin::oxygen, mol(0.21 * n)).set_temperature(flask, T0);
	b.add_edge(flask, room, PHASES_NONE, 2.0);
	Simulation sim = build(b);
	World &w = sim.world();
	// down 25 cm, across 6, up 25: its ends at one height
	const Point3 pts[4] = { { 0, 0, 0.25 }, { 0, 0, 0 }, { 0.06, 0, 0 }, { 0.06, 0, 0.25 } };
	const Path path = bent_path(pts, 2 * CM);
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, length = path.length(), whole = section * length;
	// air, 30 cm of water in the bend, air
	const double va = section * (0.5 * length - 0.15), vw = section * 0.30, vb = whole - va - vw;
	const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), va, T0, P_ATMOSPHERE), va }, { filling(w.species(), vw, T0, 0.0, vw), vw },
		{ filling(w.species(), vb, T0, P_ATMOSPHERE), vb } });
	const Tube t = w.tubes()[static_cast<size_t>(tube)];
	for (const CellId c : t.cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.05) == Refusal::None);
	}
	REQUIRE(w.join_tube(tube, false, flask, PORT_TOP) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, air, PORT_TOP) == Refusal::None);
	CHECK(w.meta(flask).sealed); // a tube is no gas path: the flask is closed but for what the tube's law passes
	double gap = 0.0;
	for (int i = 0; i < 3000; ++i) {
		run(sim, 1);
		const std::vector<double> at = interfaces(w, tube);
		REQUIRE(at.size() == 2);
		const double now = path.height(at[1]) - path.height(at[0]); // the far surface over the near one
		REQUIRE(now >= gap - 1e-9); // rising to its stand, never past it and back
		gap = now;
	}
	const double over = pressure_of(w, flask) - P_ATMOSPHERE;
	const double density = 1.0 / water_m3() * 0.018015268;
	MESSAGE("the flask " << over << " Pa over the room; the surfaces " << gap / CM << " cm apart, rho g dh " << density * GRAVITY * gap);
	CHECK(over > 400.0); // (some of its air went into the tube as the water gave way: 0.4 mL of its 250)
	CHECK(over < 450.0);
	CHECK(density * GRAVITY * gap == doctest::Approx(over).epsilon(2e-3));
	CHECK(sim.closure_misses() == 0);
}

TEST_CASE("tube: full of water between two open vessels at their feet, it runs as Stage 89's conduit of its bore and length does, crossing for crossing, and the two come level (Stage 95)") {
	const double area_a = 20.0 * CM2, area_b = 5.0 * CM2, bore = 6 * MM, length = 0.10;
	// the conduit
	World::Builder bc(builtin_species());
	const CellId room_c = bc.add_reservoir("room", T0);
	const CellId air_c = add_air(bc);
	const CellId wide_c = add_cylinder(bc, room_c, air_c, area_a, 30 * CM, 20 * CM, "wide");
	const CellId narrow_c = add_cylinder(bc, room_c, air_c, area_b, 30 * CM, 2 * CM, "narrow");
	const EdgeId join = bc.add_edge(wide_c, narrow_c, FLUIDS, 0.0);
	Simulation conduit = build(bc);
	Conduit pipe;
	pipe.pieces[0] = Piece{ bore, length };
	pipe.count = 1;
	REQUIRE(conduit.world().set_conduit(join, pipe, 3) == Refusal::None);
	// the tube
	World::Builder bt(builtin_species());
	const CellId room_t = bt.add_reservoir("room", T0);
	const CellId air_t = add_air(bt);
	const CellId wide = add_cylinder(bt, room_t, air_t, area_a, 30 * CM, 20 * CM, "wide");
	const CellId narrow = add_cylinder(bt, room_t, air_t, area_b, 30 * CM, 2 * CM, "narrow");
	Simulation tubed = build(bt);
	World &w = tubed.world();
	const double whole = 0.25 * 3.14159265358979323846 * bore * bore * length;
	const int tube = add_filled(w, straight_path({ 0, 0, 0 }, { length, 0, 0 }), bore, 4, { { filling(w.species(), whole, T0, 0.0, whole), whole } });
	REQUIRE(w.join_tube(tube, false, wide, 0.0) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, narrow, 0.0) == Refusal::None);
	for (int i = 0; i < 5400; ++i) {
		const StepTrace c = run(conduit, 1), t = run(tubed, 1);
		if (i < 200) { // while the two have the same levels to the last place that matters: the same rate
			REQUIRE(c.crossed.size() == 1);
			REQUIRE(t.crossed.size() == 2); // in at one end, out at the other
			CHECK(t.crossed[0].kg == doctest::Approx(c.crossed[0].kg).epsilon(1e-5)); // (Stage 128: to a hundred-thousandth)
			CHECK(t.crossed[1].kg == doctest::Approx(c.crossed[0].kg).epsilon(1e-5)); // (Stage 128: to a hundred-thousandth)
		}
	}
	const double level = level_of(tubed, wide, area_a), other = level_of(tubed, narrow, area_b);
	MESSAGE("with a tube both at " << level / CM << " and " << other / CM << " cm; with a conduit " << level_of(conduit, wide_c, area_a) / CM);
	CHECK(level - other < 0.01 * CM);
	CHECK(level - other > -1e-7);
	CHECK(level == doctest::Approx(level_of(conduit, wide_c, area_a)).epsilon(1e-5));
	REQUIRE(lies(w, tube).size() == 1); // the tube still full, one slug
	CHECK(w.meta(lies(w, tube)[0].cell).volume == doctest::Approx(whole).epsilon(1e-12));
	CHECK(tubed.closure_misses() == 0);
}

TEST_CASE("tube: a siphon: an arch full of water from a vessel to a lower one runs over the top, at the rate its law gives for the weight between the two surfaces, and stops when they are level (Stage 95)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	const double area = 20.0 * CM2;
	const CellId high = add_cylinder(b, room, air, area, 30 * CM, 22 * CM, "high");
	const CellId low = add_cylinder(b, room, air, area, 30 * CM, 6 * CM, "low");
	Simulation sim = build(b);
	World &w = sim.world();
	// from 2 cm over one floor up over the rims at 35 cm and down to 2 cm over the other
	const Point3 pts[4] = { { 0, 0, 0.02 }, { 0, 0, 0.35 }, { 0.2, 0, 0.35 }, { 0.2, 0, 0.02 } };
	const Path path = bent_path(pts, 2 * CM);
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, whole = section * path.length();
	const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), whole, T0, 0.0, whole), whole } });
	REQUIRE(w.join_tube(tube, false, high, 2 * CM) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, low, 2 * CM) == Refusal::None);
	// the first step's rate: the whole tube's law, its two turns in it, for the weight of the 16 cm between the surfaces
	const StepTrace first = run(sim, 1);
	REQUIRE(first.crossed.size() == 2);
	const double density = 0.018015268 / water_m3(), viscosity = first.crossed[0].viscosity;
	Stretch all;
	all.bore = bore;
	all.to = path.length();
	all.out = true;
	for (const PathPiece &piece : path.pieces()) {
		if (piece.radius > 0.0) {
			all.turns.push_back(Turn{ piece.radius, piece.length });
		}
	}
	const double give = density * GRAVITY * sim.step_seconds() * 2.0 / area;
	const double law = stretch_rate(all, density * density * GRAVITY * 0.16, viscosity, give);
	MESSAGE("the siphon's first step: " << first.crossed[0].rate * 1e3 << " g/s, its law " << law * 1e3);
	CHECK(first.crossed[0].rate == doctest::Approx(law).epsilon(1e-4));
	CHECK(first.crossed[0].from == high); // out of the higher
	CHECK(first.crossed[1].to == low);
	double gap = level_of(sim, high, area) - level_of(sim, low, area);
	for (int i = 0; i < 9000; ++i) {
		run(sim, 1);
		const double now = level_of(sim, high, area) - level_of(sim, low, area);
		REQUIRE(now <= gap + 1e-9);
		REQUIRE(now >= -1e-7); // never past level
		gap = now;
	}
	MESSAGE("after 150 s: " << gap / CM << " cm apart, both at " << level_of(sim, high, area) / CM << " cm");
	CHECK(gap < 0.01 * CM);
	CHECK(level_of(sim, high, area) == doctest::Approx(14 * CM).epsilon(2e-3));
	// the water at the top of the arch stood under the room's pressure all the while: its middle's, by its weight
	REQUIRE(lies(w, tube).size() == 1);
	const double middle = pressure_of(w, lies(w, tube)[0].cell);
	const double surface = P_ATMOSPHERE + density * GRAVITY * (0.14 - (path.height(0.5 * path.length())));
	CHECK(middle == doctest::Approx(surface).epsilon(1e-3));
	CHECK(sim.closure_misses() == 0);
}

namespace {

// an open cylinder of a liquid (water, or mercury) under air
CellId add_dish(World::Builder &b, CellId room, CellId air, double area, double tall, double level, SpeciesId liquid, const std::string &name, double oxygen = 0.21) {
	const double volume = area * tall, holds = area * level;
	const CellId cell = b.add_rigid_cell(name, volume);
	b.set_column(cell, area);
	const double n = 0.999 * P_ATMOSPHERE * (volume - holds) / (GAS_CONSTANT * T0);
	b.set_amount(cell, builtin::nitrogen, mol((1.0 - oxygen) * n)).set_amount(cell, builtin::oxygen, mol(oxygen * n));
	b.set_amount(cell, liquid, mol(holds / molar_volume_at(builtin_species(), builtin_species().species(liquid), T0)));
	b.set_temperature(cell, T0);
	b.add_edge(cell, room, PHASES_NONE, 2.0);
	b.add_edge(cell, air, PHASES_GAS, 0.0);
	return cell;
}

CellState filling_of(const SpeciesTable &table, double volume, double kelvin, SpeciesId liquid) {
	const auto species = static_cast<size_t>(table.species_count());
	CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	s.amount[static_cast<size_t>(liquid.index)] = mol(volume / molar_volume_at(table, table.species(liquid), kelvin)).quanta;
	CellMeta m;
	m.rigid = true;
	m.sealed = true;
	m.volume = volume;
	double joule = 0.0;
	REQUIRE(energy_at(table, s, &m, kelvin, joule));
	s.energy = std::llround(joule / JOULE_PER_QUANTUM);
	return s;
}

} // namespace

TEST_CASE("tube: water let into a level tube of air: a front, its own slug from the first of it, crosses 30 cm in the time the tube's law gives, the air going out before it (Stage 95)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	// a wide vessel, its water 1 cm over the tube's mouth
	const double area = 100.0 * CM2, bore = 3 * MM, length = 0.30, section = 0.25 * 3.14159265358979323846 * bore * bore;
	const CellId vessel = add_cylinder(b, room, air, area, 10 * CM, 3 * CM, "vessel");
	Simulation sim = build(b);
	World &w = sim.world();
	const double whole = section * length;
	const int tube = add_filled(w, straight_path({ 0, 0, 2 * CM }, { length, 0, 2 * CM }), bore, 8, { { filling(w.species(), whole, T0, P_ATMOSPHERE), whole } });
	REQUIRE(w.join_tube(tube, false, vessel, 2 * CM) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, air, PORT_TOP) == Refusal::None);
	const double density = 0.018015268 / water_m3();
	// the law alone, in steps a hundredth of the game's: the front's place by the water's stretch behind it, driven by
	// the vessel's head and (Stage 100) by what the water's end pulls with in the bore, 4 sigma / D (it wets the glass)
	const double head = density * GRAVITY * 1 * CM + 4.0 * surface_tension(T0) / bore;
	double viscosity = 0.0, front = 0.0, law_seconds = 0.0;
	std::vector<double> crossed; // the front's place after each step
	for (int i = 0; i < 1200 && front < 0.9 * length; ++i) {
		const StepTrace trace = run(sim, 1);
		const std::vector<Lies> now = lies(w, tube);
		REQUIRE(now.size() >= 1);
		if (now.front().liquid) {
			REQUIRE(now.size() == 2); // water, then air: one front
			CHECK_FALSE(now.front().gas);
			CHECK(now.back().gas);
			REQUIRE(now.front().to >= front - 1e-9); // on, never back
			front = now.front().to;
		}
		for (const Crossed &x : trace.crossed) {
			viscosity = x.liquid ? x.viscosity : viscosity;
		}
		crossed.push_back(front);
	}
	REQUIRE(front >= 0.9 * length);
	const double took = static_cast<double>(crossed.size()) * sim.step_seconds();
	REQUIRE(viscosity > 0.0);
	double x = 1e-6;
	for (const double dt = sim.step_seconds() / 100.0; x < front; law_seconds += dt) {
		Stretch behind;
		behind.bore = bore;
		behind.to = x;
		x += stretch_rate(behind, density * head, viscosity) / (density * section) * dt;
	}
	MESSAGE("the front at " << front / CM << " cm after " << took << " s; the law alone " << law_seconds << " s");
	CHECK(took == doctest::Approx(law_seconds).epsilon(0.05));
	CHECK(level_of(sim, vessel, area) == doctest::Approx(3 * CM - front * section / area).epsilon(1e-4)); // what is in the tube left the vessel
	CHECK(sim.closure_misses() == 0);
}

TEST_CASE("tube: a siphon started empty does not run: the water rises in the deeper leg while the air goes out by the shallower, until the air shut in holds each leg's water under its own vessel's surface by the same weight, and nothing more moves (Stage 95)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	const double area = 20.0 * CM2;
	const CellId high = add_cylinder(b, room, air, area, 30 * CM, 22 * CM, "high");
	const CellId low = add_cylinder(b, room, air, area, 30 * CM, 6 * CM, "low");
	Simulation sim = build(b);
	World &w = sim.world();
	const Point3 pts[4] = { { 0, 0, 0.02 }, { 0, 0, 0.35 }, { 0.2, 0, 0.35 }, { 0.2, 0, 0.02 } };
	const Path path = bent_path(pts, 2 * CM);
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, whole = section * path.length();
	const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), whole, T0, P_ATMOSPHERE), whole } });
	for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.05) == Refusal::None);
	}
	REQUIRE(w.join_tube(tube, false, high, 2 * CM) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, low, 2 * CM) == Refusal::None);
	run(sim, 1800);
	// (what each vessel holds of water: its level goes on moving a little as it settles to the room's temperature after
	// the squeeze, 6e-8 m in 20 s, its water not at all)
	const auto water_g = [&](CellId c) { return static_cast<double>(w.snapshot_cell(c).amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * 18.015268; };
	const double high_then = water_g(high), low_then = water_g(low);
	run(sim, 1200);
	const std::vector<Lies> now = lies(w, tube);
	// water in the deeper leg, then the air it shut in; and, once that air has cooled from being squeezed, a little of
	// the other vessel's water in the foot of its own leg (less than would bridge the bore rides in the air as a drop)
	REQUIRE((now.size() == 2 || now.size() == 3));
	CHECK(now[0].liquid);
	CHECK_FALSE(now[0].gas);
	CHECK(now[1].gas);
	const double right = now.size() == 3 ? path.height(now[1].to) : 2 * CM; // the other leg's surface, or its port
	const double left = path.height(now[0].to); // the water's surface in its leg
	const double density = 0.018015268 / water_m3();
	const double shut = pressure_of(w, now[1].cell);
	MESSAGE("the legs' water at " << left / CM << " and " << right / CM << " cm, the vessels' at " << level_of(sim, high, area) / CM << " and " << level_of(sim, low, area) / CM
									<< "; the air shut in at " << shut - P_ATMOSPHERE << " Pa over the room");
	// it stands: nothing runs from one vessel to the other
	CHECK(water_g(high) == doctest::Approx(high_then).epsilon(1e-7));
	CHECK(water_g(low) == doctest::Approx(low_then).epsilon(1e-7));
	CHECK(level_of(sim, high, area) - level_of(sim, low, area) > 15 * CM);
	// each leg's surface under its own vessel's by what the shut air stands over the room there (in the shallower leg
	// the surface is at its port, or a little over it): the air's own pressure, at its middle, and under that the
	// weight of the water that rides in it as a drop, spread over its span as a tube weighs any slug
	const double drop = static_cast<double>(w.snapshot_cell(now[1].cell).amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * 0.018015268 / w.meta(now[1].cell).volume;
	const double middle = path.height(0.5 * (now[1].from + now[1].to));
	MESSAGE("a drop of " << drop * w.meta(now[1].cell).volume * 1e6 << " mg rides in the air: " << drop * GRAVITY * (middle - left) << " and " << drop * GRAVITY * (middle - right) << " Pa at its ends");
	CHECK(drop * w.meta(now[1].cell).volume < 0.5 * bore * section * density); // (less than would bridge the bore)
	// (Stage 100) less what each water's end pulls with in the bore: its side of the surface stands that much under the
	// air's
	const double pull = 4.0 * surface_tension(T0) / bore;
	CHECK(density * GRAVITY * (level_of(sim, high, area) - left) == doctest::Approx(shut - P_ATMOSPHERE - pull + drop * GRAVITY * (middle - left)).epsilon(5e-3));
	CHECK(density * GRAVITY * (level_of(sim, low, area) - right) == doctest::Approx(shut - P_ATMOSPHERE - pull + drop * GRAVITY * (middle - right)).epsilon(5e-3));
	CHECK(sim.closure_misses() == 0);
}

TEST_CASE("tube: a siphon breaks when the giver's surface passes its port: air follows the water in, the water in the tube goes over, and the taker's rises in its own leg to its level (Stage 95)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	const double area = 10.0 * CM2;
	const CellId high = add_cylinder(b, room, air, area, 30 * CM, 14 * CM, "high");
	const CellId low = add_cylinder(b, room, air, area, 30 * CM, 3 * CM, "low");
	Simulation sim = build(b);
	World &w = sim.world();
	// the giver's port 12 cm over its floor, the taker's 2 cm over its own
	const Point3 pts[4] = { { 0, 0, 0.12 }, { 0, 0, 0.35 }, { 0.2, 0, 0.35 }, { 0.2, 0, 0.02 } };
	const Path path = bent_path(pts, 2 * CM);
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, whole = section * path.length();
	const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), whole, T0, 0.0, whole), whole } });
	for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.05) == Refusal::None);
	}
	REQUIRE(w.join_tube(tube, false, high, 12 * CM) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, low, 2 * CM) == Refusal::None);
	const double water = level_of(sim, high, area) + level_of(sim, low, area) + whole / area;
	run(sim, 3600);
	const double high_then = level_of(sim, high, area);
	run(sim, 600);
	const std::vector<Lies> now = lies(w, tube);
	double in_tube = 0.0; // the water in the tube, wherever in it (a droplet rides in the air)
	for (const Lies &l : now) {
		in_tube += static_cast<double>(w.snapshot_cell(l.cell).amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * water_m3();
	}
	MESSAGE("the giver at " << level_of(sim, high, area) / CM << " cm (its port at 12), the taker at " << level_of(sim, low, area) / CM << " cm; " << now.size() << " slugs, "
								  << in_tube / ML << " mL of water in the tube");
	CHECK(level_of(sim, high, area) == doctest::Approx(12 * CM).epsilon(0.02)); // drained to its port, no further
	CHECK(level_of(sim, high, area) >= 12 * CM - 1e-4);
	CHECK(level_of(sim, high, area) == doctest::Approx(high_then).epsilon(1e-6)); // and it has stopped
	REQUIRE(now.size() == 2); // air from the giver, then the taker's water in its own leg
	CHECK(now[0].gas);
	CHECK(now[1].liquid);
	// at the taker's own level, and (Stage 100) Jurin's height over it: what its end pulls with holds 4 sigma / (rho g D)
	CHECK(path.height(now[0].to) == doctest::Approx(level_of(sim, low, area) + 4.0 * surface_tension(T0) / (0.018015268 / water_m3() * GRAVITY * bore)).epsilon(5e-3));
	CHECK(level_of(sim, high, area) + level_of(sim, low, area) + in_tube / area == doctest::Approx(water).epsilon(2e-4)); // all of it somewhere (but what the open vessels gave the room's air in 70 s)
	CHECK(sim.closure_misses() == 0);
}

TEST_CASE("tube: a column of water closed at its top over a dish stands as high as the room's pressure holds it over its own vapour: 10 m, with no rule for barometers (Stage 95)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	const double area = 50.0 * CM2;
	const CellId dish = add_dish(b, room, air, area, 20 * CM, 5 * CM, builtin::water, "dish");
	Simulation sim = build(b);
	World &w = sim.world();
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, tall = 11.0;
	const Path path = straight_path({ 0, 0, 1 * CM }, { 0, 0, 1 * CM + tall });
	const double whole = section * tall;
	const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), whole, T0, 0.0, whole), whole } });
	for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.2) == Refusal::None);
	}
	REQUIRE(w.join_tube(tube, false, dish, 1 * CM) == Refusal::None);
	run(sim, 3600);
	const double then = lies(w, tube).front().to;
	run(sim, 600);
	const std::vector<Lies> now = lies(w, tube);
	REQUIRE(now.size() == 2); // the water, and its vapour over it
	CHECK(now[0].liquid);
	// (no gas in the column to speak of: a quantum of its vapour may be left in its eleven moles, Stage 100)
	double in_column = 0.0;
	for (size_t k = 0; k < w.snapshot_cell(now[0].cell).amount.size(); ++k) {
		in_column += w.species().species(SpeciesId{ static_cast<int32_t>(k) }).phase == Phase::Gas ? static_cast<double>(w.snapshot_cell(now[0].cell).amount[k]) * MOL_PER_QUANTUM : 0.0;
	}
	CHECK(in_column < 1e-9);
	CHECK(now[1].gas);
	CHECK_FALSE(now[1].liquid);
	const double vapour = pressure_of(w, now[1].cell), density = 0.018015268 / water_m3();
	const double stands = path.height(now[0].to) - level_of(sim, dish, area); // the column over the dish's surface
	MESSAGE("the column " << stands << " m over the dish, its vapour at " << vapour << " Pa; (P_atm - p) / (rho g) = " << (P_ATMOSPHERE - vapour) / (density * GRAVITY));
	CHECK(now[0].to == doctest::Approx(then).epsilon(1e-5)); // it stands
	CHECK(vapour == doctest::Approx(3170.0).epsilon(0.03)); // water's vapour pressure at 25 C (IAPWS: 3169.9 Pa)
	// (Stage 100: and what its end pulls with under its vapour, 4 sigma / D: 5.9 mm more)
	CHECK(stands == doctest::Approx((P_ATMOSPHERE - vapour + 4.0 * surface_tension(T0) / bore) / (density * GRAVITY)).epsilon(2e-4));
	CHECK(stands == doctest::Approx(10.04).epsilon(5e-3));
	CHECK(sim.closure_misses() == 0);
}

TEST_CASE("tube: a tube of mercury closed at its top over a dish of it: the column falls to 760 mm (by the table's density) under a void, Torricelli's (Stage 95)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	const double area = 30.0 * CM2;
	const CellId dish = add_dish(b, room, air, area, 10 * CM, 3 * CM, builtin::mercury, "dish");
	Simulation sim = build(b);
	World &w = sim.world();
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, tall = 0.90;
	const Path path = straight_path({ 0, 0, 1 * CM }, { 0, 0, 1 * CM + tall });
	const double whole = section * tall;
	const int tube = add_filled(w, path, bore, 8, { { filling_of(w.species(), whole, T0, builtin::mercury), whole } });
	for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.2) == Refusal::None);
	}
	REQUIRE(w.join_tube(tube, false, dish, 1 * CM) == Refusal::None);
	run(sim, 2400);
	const double then = lies(w, tube).front().to;
	run(sim, 600);
	const Tube &t = w.tubes()[static_cast<size_t>(tube)];
	// the mercury, then a span with nothing in it
	double mercury = 0.0, nothing = 0.0;
	int slugs = 0;
	for (const CellId c : t.cells) {
		if (w.meta(c).volume > 0.0) {
			++slugs;
			const bool holds = w.snapshot_cell(c).amount[static_cast<size_t>(builtin::mercury.index)] > 0;
			(holds ? mercury : nothing) += w.meta(c).volume / section;
			CHECK((holds || slugs == 2));
		}
	}
	CHECK(slugs == 2);
	const double density = 0.20059 / molar_volume_at(w.species(), w.species().species(builtin::mercury), T0);
	const double surface = static_cast<double>(w.snapshot_cell(dish).amount[static_cast<size_t>(builtin::mercury.index)]) * MOL_PER_QUANTUM *
						   molar_volume_at(w.species(), w.species().species(builtin::mercury), T0) / area;
	const double stands = path.height(mercury) - surface;
	MESSAGE("the mercury " << stands * 1e3 << " mm over the dish under " << nothing * 1e3 << " mm of void; P_atm / (rho g) = " << P_ATMOSPHERE / (density * GRAVITY) * 1e3 << " mm");
	CHECK(mercury == doctest::Approx(then).epsilon(1e-5));
	// (Stage 100) less its capillary depression: mercury does not wet glass (133.5 degrees: NASA CR-54708), and its
	// end stands 4 sigma |cos| / D over the void: 267 Pa in this bore of 5 mm, 2.0 mm of mercury
	const double pushed = -4.0 * cell_liquid_wetting(w.species(), w.snapshot_cell(dish), T0) / bore;
	CHECK(pushed == doctest::Approx(267.0).epsilon(0.01));
	CHECK(stands == doctest::Approx((P_ATMOSPHERE - pushed) / (density * GRAVITY)).epsilon(2e-5));
	CHECK(stands == doctest::Approx(0.7614).epsilon(1e-3)); // 760 mm at 0 C, by mercury's density at 25 C (Stage 99: Holman and ten Seldam's 13.5336; under a true void: its vapour, a quarter of a pascal, stays with it), less the 2.0 mm
	CHECK(sim.closure_misses() == 0);
}





TEST_CASE("invariants F1 and Z1 for a tube: an interface moves down its drive and within its law, a tube's end crosses by the tube's law, gravity gives each slug its halves' weights; each fires on a trace corrupted in it (Stage 95)") {
	// a U of water between two airs, one pressed: both interfaces move, against the water's weight in the arms
	Simulation sim = room();
	World &w = sim.world();
	const Point3 pts[4] = { { 0, 0, 0.25 }, { 0, 0, 0 }, { 0.06, 0, 0 }, { 0.06, 0, 0.25 } };
	const Path path = bent_path(pts, 2 * CM);
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, whole = section * path.length();
	const double va = section * (0.5 * path.length() - 0.15), vw = section * 0.30, vb = whole - va - vw;
	const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), va, T0, 1.02 * P_ATMOSPHERE), va }, { filling(w.species(), vw, T0, 0.0, vw), vw },
		{ filling(w.species(), vb, T0, P_ATMOSPHERE), vb } });
	REQUIRE(w.join_tube(tube, true, CellId{ 0 }, PORT_TOP) == Refusal::None); // its far end open to the room
	const StepTrace trace = run(sim, 3);
	const SpeciesTable &table = w.species();
	REQUIRE(trace.slid.size() == 2);
	REQUIRE(trace.crossed.size() == 1); // the far air going out
	REQUIRE(trace.crossed[0].tube);
	REQUIRE(trace.slid[0].weight_b != 0); // the water's half, lifted
	REQUIRE(check_F1(table, trace).empty());
	REQUIRE(check_Z1(table, trace).empty());
	{ // against its drive
		StepTrace bad = trace;
		bad.slid[0].volume = -bad.slid[0].volume;
		CHECK_FALSE(check_F1(table, bad).empty());
	}
	{ // further than its law passes
		StepTrace bad = trace;
		bad.slid[0].volume *= 1.01;
		CHECK_FALSE(check_F1(table, bad).empty());
	}
	{ // a thicker liquid than it met
		StepTrace bad = trace;
		bad.slid[0].viscosity_b *= 2.0;
		CHECK_FALSE(check_F1(table, bad).empty());
	}
	{ // between no two cells of one tube
		StepTrace bad = trace;
		bad.slid[0].a = CellId{ 0 };
		CHECK_FALSE(check_F1(table, bad).empty());
	}
	{ // a tube's end's crossing held to a conduit's law
		StepTrace bad = trace;
		bad.crossed[0].tube = false;
		CHECK_FALSE(check_F1(table, bad).empty());
	}
	{ // a longer stretch than it crossed: over its law
		StepTrace bad = trace;
		bad.crossed[0].stretch.to += 50.0;
		CHECK_FALSE(check_F1(table, bad).empty());
	}
	{ // gravity's gift not the weight's
		StepTrace bad = trace;
		bad.slid[0].weight_b += 3;
		CHECK_FALSE(check_Z1(table, bad).empty());
	}
	{ // a weight the move was not met with
		StepTrace bad = trace;
		bad.slid[0].head_b *= 1.5;
		CHECK_FALSE(check_Z1(table, bad).empty());
	}
	{ // an interface's row gone: what gravity gave its slugs is owed by nothing
		StepTrace bad = trace;
		bad.slid.erase(bad.slid.begin());
		CHECK_FALSE(check_Z1(table, bad).empty());
	}
}

namespace {

// a syringe: a sealed upright cylinder of 100 mL at most with a plunger, air and water in it, standing at a height
struct Syringe {
	CellId cell;
	EdgeId work;
	double area = 0.0;
};

Syringe add_syringe(World::Builder &b, CellId mains, CellId room, double air_ml, double water_ml, double height, const std::string &name) {
	Syringe s;
	s.area = 100.0 * ML / 0.12;
	const double volume = (air_ml + water_ml) * ML;
	s.cell = b.add_rigid_cell(name, volume);
	b.set_column(s.cell, s.area);
	const double n = P_ATMOSPHERE * air_ml * ML / (GAS_CONSTANT * T0);
	if (air_ml > 0.0) {
		b.set_amount(s.cell, builtin::nitrogen, mol(0.79 * n)).set_amount(s.cell, builtin::oxygen, mol(0.21 * n));
	}
	if (water_ml > 0.0) {
		b.set_amount(s.cell, builtin::water, mol(water_ml * ML / water_m3()));
	}
	b.set_temperature(s.cell, T0);
	b.set_height(s.cell, height);
	b.add_edge(s.cell, room, PHASES_NONE, 2.0);
	s.work = b.add_edge(mains, s.cell, PHASES_NONE, 0.0);
	return s;
}

Piston plunger(const Syringe &s, double target_ml) {
	Piston p;
	p.area = s.area;
	p.friction = 1.0;
	p.drag = 70.0;
	p.least = 0.5 * ML;
	p.most = 150.0 * ML;
	p.hand_most = 79.8;
	p.hand_speed = 0.3;
	p.work = s.work;
	p.held = target_ml > 0.0;
	p.target = target_ml * ML;
	return p;
}

} // namespace

TEST_CASE("tube: hands jerked at random on two syringes joined by a U of tubing, and on one drawing from a beaker through an arch, of water, of air and of both: every invariant on every step, no solve left short (Stage 95)") {
	struct Setup {
		const char *name;
		double air_one, water_one, air_two, water_two; // mL in each syringe (the second: none, a beaker)
		int tube; // what the tube holds: 0 air, 1 water, 2 air, water, air
		bool beaker;
	};
	const Setup setups[] = { { "water through air", 2.0, 50.0, 30.0, 0.0, 0, false }, { "water and water, the tube full", 1.0, 50.0, 1.0, 30.0, 1, false },
		{ "air and air, a slug of water between", 40.0, 0.0, 40.0, 0.0, 2, false }, { "both, the tube of air", 20.0, 30.0, 10.0, 40.0, 0, false },
		{ "a syringe of air over a beaker, the tube of air", 20.0, 0.0, 0.0, 0.0, 0, true }, { "a syringe of water over a beaker, the tube full", 1.0, 30.0, 0.0, 0.0, 1, true },
		// (Stage 98: a hose laid between two syringes of water holds the room's air)
		{ "water and water with next to no air, the tube of air", 0.3, 40.0, 0.3, 40.0, 0, false } };
	// CHEM_SWEEP_WORLDS scales it as it does the conservation sweep (the sanitizer build runs fewer steps)
	const char *env = std::getenv("CHEM_SWEEP_WORLDS");
	const int steps = env != nullptr ? static_cast<int>(std::min(2400ll, 2 * std::atoll(env))) : 2400;
	for (size_t k = 0; k < std::size(setups); ++k) {
		const Setup &setup = setups[k];
		uint64_t seed = 0x9E3779B97F4A7C15ull * static_cast<uint64_t>(k + 95);
		const auto random = [&]() { // a number in [0, 1)
			seed = seed * 6364136223846793005ull + 1442695040888963407ull;
			return static_cast<double>(seed >> 11) / 9007199254740992.0;
		};
		const std::string name = setup.name;
		CAPTURE(name);
		World::Builder b(builtin_species());
		const CellId mains = b.add_reservoir("mains", WORK_KELVIN);
		const CellId room = b.add_reservoir("room", T0);
		const CellId air = add_air(b);
		const Syringe one = add_syringe(b, mains, room, setup.air_one, setup.water_one, 15 * CM, "one");
		Syringe two;
		CellId beaker;
		if (setup.beaker) {
			beaker = add_cylinder(b, room, air, 30.0 * CM2, 10 * CM, 6 * CM, "beaker");
		} else {
			two = add_syringe(b, mains, room, setup.air_two, setup.water_two, 15 * CM, "two");
		}
		Simulation sim = build(b);
		World &w = sim.world();
		// from the first syringe's foot down and across: up to the second's foot, or over into the beaker a centimetre
		// over its floor
		const Point3 u[4] = { { 0, 0, 0.15 }, { 0, 0, 0.05 }, { 0.2, 0, 0.05 }, { 0.2, 0, 0.15 } };
		const Point3 arch[4] = { { 0, 0, 0.15 }, { 0, 0, 0.20 }, { 0.2, 0, 0.20 }, { 0.2, 0, 0.01 } };
		const Path path = bent_path(setup.beaker ? arch : u, 2 * CM);
		const double bore = 4 * MM, whole = 0.25 * 3.14159265358979323846 * bore * bore * path.length();
		std::vector<std::pair<CellState, double>> slugs;
		if (setup.tube == 0) {
			slugs = { { filling(w.species(), whole, T0, P_ATMOSPHERE), whole } };
		} else if (setup.tube == 1) {
			slugs = { { filling(w.species(), whole, T0, 0.0, whole), whole } };
		} else {
			slugs = { { filling(w.species(), 0.4 * whole, T0, P_ATMOSPHERE), 0.4 * whole }, { filling(w.species(), 0.2 * whole, T0, 0.0, 0.2 * whole), 0.2 * whole },
				{ filling(w.species(), 0.4 * whole, T0, P_ATMOSPHERE), 0.4 * whole } };
		}
		const int tube = add_filled(w, path, bore, 12, slugs);
		for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
			REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.05) == Refusal::None);
		}
		REQUIRE(w.join_tube(tube, false, one.cell, 0.0) == Refusal::None);
		REQUIRE(w.join_tube(tube, true, setup.beaker ? beaker : two.cell, setup.beaker ? 1 * CM : 0.0) == Refusal::None);
		REQUIRE(w.set_piston(one.cell, plunger(one, 0.0)) == Refusal::None);
		if (!setup.beaker) {
			REQUIRE(w.set_piston(two.cell, plunger(two, 0.0)) == Refusal::None);
		}
		sim.set_checking(false);
		int until = 0;
		size_t most = 0;
		for (int i = 0; i < steps; ++i) {
			if (i >= until) {
				until = i + 5 + static_cast<int>(random() * 90.0);
				for (const Syringe *s : { static_cast<const Syringe *>(&one), static_cast<const Syringe *>(&two) }) {
					if (s->cell.index < 0) {
						continue;
					}
					Piston p = plunger(*s, random() < 0.3 ? 0.0 : 2.0 + random() * 90.0);
					p.hand_most = random() < 0.3 ? 600.0 : 79.8; // (a strong hand now and then)
					p.hand_speed = random() < 0.5 ? 0.3 : 0.0;
					if (w.piston_volume(s->cell) <= p.most) {
						REQUIRE(w.set_piston(s->cell, p) == Refusal::None);
					}
				}
			}
			const StepTrace trace = sim.step();
			const Violations v = check_all(w.species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
			most = std::max(most, lies(w, tube).size());
		}
		MESSAGE(name << ": up to " << most << " slugs; " << sim.closure_nested() << " solves by the nested one, " << sim.closure_halved() << " spans halved, " << sim.closure_misses() << " left short");
		CHECK(sim.closure_misses() == 0);
	}
}

TEST_CASE("tube: a saved world's tube made again of its own cells and edges; an end parted from a vessel frozen; a tube taken off for good, the step passing it by (Stage 97)") {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	const double area = 20.0 * CM2, bore = 4 * MM, length = 0.2, whole = 0.25 * 3.14159265358979323846 * bore * bore * length;
	const CellId vessel = add_cylinder(b, room, air, area, 10 * CM, 5 * CM, "vessel");
	// a row as a save holds it: rigid cells (a Builder's have a volume: their spans come with the tube), one of them
	// full of the room's air, and the edges between them
	std::vector<CellId> row;
	std::vector<EdgeId> runs;
	for (int i = 0; i < 4; ++i) {
		row.push_back(b.add_rigid_cell("saved." + std::to_string(i), whole));
		if (i == 1) {
			const double n = P_ATMOSPHERE * whole / (GAS_CONSTANT * T0);
			b.set_amount(row.back(), builtin::nitrogen, mol(0.79 * n)).set_amount(row.back(), builtin::oxygen, mol(0.21 * n)).set_temperature(row.back(), T0);
		}
		if (i > 0) {
			Edge e{ row[static_cast<size_t>(i) - 1], row[static_cast<size_t>(i)], PHASES_ALL, true, 0.0 };
			e.conduit.pieces[0] = Piece{ bore, bore };
			e.conduit.count = 1;
			runs.push_back(b.add_edge_as(e));
		}
	}
	Simulation sim = build(b);
	World &w = sim.world();
	const Path path = straight_path({ 0, 0, 2 * CM }, { length, 0, 2 * CM });
	const std::vector<double> spans = { 0.0, whole, 0.0, 0.0 };
	Refusal why = Refusal::None;
	// refused: a row out of order (its runs join other cells), spans that do not fill it, a run short
	const std::vector<CellId> swapped = { row[1], row[0], row[2], row[3] };
	CHECK(w.adopt_tube(path, bore, swapped, runs, spans, EdgeId{}, EdgeId{}, false, &why) == -1);
	CHECK(why == Refusal::UnknownEdge);
	const std::vector<double> lacking = { 0.0, 0.5 * whole, 0.0, 0.0 };
	CHECK(w.adopt_tube(path, bore, row, runs, lacking, EdgeId{}, EdgeId{}, false, &why) == -1);
	CHECK(w.adopt_tube(path, bore, row, std::span<const EdgeId>(runs).first(2), spans, EdgeId{}, EdgeId{}, false, &why) == -1);
	CHECK(w.adopt_tube(Path(), bore, row, runs, spans, EdgeId{}, EdgeId{}, false, &why) == -1);
	CHECK(w.tubes().empty());
	const int tube = w.adopt_tube(path, bore, row, runs, spans, EdgeId{}, EdgeId{}, false, &why);
	REQUIRE(tube == 0);
	for (size_t i = 0; i < row.size(); ++i) {
		CHECK(w.meta(row[i]).tube == tube);
		CHECK(w.meta(row[i]).volume == spans[i]);
	}
	for (const EdgeId run : runs) {
		CHECK(w.edges()[static_cast<size_t>(run.index)].tube == tube);
	}
	CHECK(w.adopt_tube(path, bore, row, runs, spans, EdgeId{}, EdgeId{}, false, &why) == -1); // a tube's cells already
	// it is a tube: joined to the vessel under its water and open to the room, the water runs along it
	REQUIRE(w.join_tube(tube, false, vessel, 2 * CM) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, air, PORT_TOP) == Refusal::None);
	run(sim, 90);
	REQUIRE(!lies(w, tube).empty());
	CHECK(lies(w, tube).front().liquid);
	// its vessel frozen (put away): the end's edge is closed, and parted all the same; joined to the room instead
	const EdgeId end = w.tubes()[0].end_a;
	REQUIRE(w.freeze(vessel, true) == Refusal::None);
	CHECK(w.disconnect(end) == Refusal::UnknownEdge);
	REQUIRE(w.part_tube(tube, false) == Refusal::None);
	CHECK(w.tubes()[0].end_a.index < 0);
	CHECK(w.part_tube(tube, false) == Refusal::None); // parted already
	CHECK(w.part_tube(3, false) == Refusal::BadValue);
	REQUIRE(w.join_tube(tube, false, air, PORT_TOP) == Refusal::None);
	run(sim, 60);
	// taken off: its ends parted, its cells out of the world with what they held, and the steps go on without it
	std::vector<CellState> left;
	REQUIRE(w.retire_tube(tube, &left) == Refusal::None);
	REQUIRE(left.size() == row.size());
	CHECK(w.tubes()[0].off);
	CHECK(w.tubes()[0].end_a.index < 0);
	CHECK(w.tubes()[0].end_b.index < 0);
	for (const CellId c : row) {
		CHECK(w.meta(c).retired);
	}
	CHECK(w.retire_tube(tube) == Refusal::BadValue);
	run(sim, 60);
	CHECK(sim.closure_misses() == 0);
}


TEST_CASE("tube: in a bore of 12 mm, air under a column of water in an upright tube closed at both ends rises through it at the speed its law gives, the water falling under it, until the air is at the top; gravity gives the water its fall (Z1, which fires on a row corrupted); in a bore of 4 mm it stands (Stage 98)") {
	const double tall = 0.5, air_long = 0.1;
	const auto column = [&](double bore, Simulation &sim) {
		World &w = sim.world();
		const double section = 0.25 * 3.14159265358979323846 * bore * bore;
		// from its lower end: 10 cm of air at the room's pressure, then 40 cm of water
		return add_filled(w, straight_path({ 0, 0, 0 }, { 0, 0, tall }), bore, 8,
				{ { filling(w.species(), section * air_long, T0, P_ATMOSPHERE), section * air_long }, { filling_of(w.species(), section * (tall - air_long), T0, builtin::water), section * (tall - air_long) } });
	};
	const auto air_at = [](const World &w, int tube, double &from, double &to) {
		int found = 0;
		for (const Lies &l : lies(w, tube)) {
			if (l.gas) {
				from = found == 0 ? l.from : std::min(from, l.from);
				to = found == 0 ? l.to : std::max(to, l.to);
				++found;
			}
		}
		return found;
	};
	const double density = 0.018015268 / water_m3();
	{
		World::Builder b(builtin_species());
		b.add_reservoir("room", T0);
		add_air(b);
		Simulation sim = build(b);
		World &w = sim.world();
		const double bore = 12 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore;
		const int tube = column(bore, sim);
		const double speed = bubble_rise(bore, 1.0, density, 0.0, solvent_viscosity(w.species(), T0), surface_tension(T0));
		REQUIRE(speed > 0.08); // about 9 cm/s
		REQUIRE(speed < 0.11);
		sim.set_checking(false);
		double from = 0.0, to = 0.0, weight = 0.0, fell_kg = 0.0;
		int steps = 0;
		StepTrace corrupt;
		const int at_2s = static_cast<int>(2.0 / sim.step_seconds());
		double from_2s = 0.0;
		for (; steps < 1200; ++steps) {
			const StepTrace trace = sim.step();
			const Violations v = check_all(w.species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), "step " << steps << ": " << v[0]);
			for (const Fell &f : trace.fell) {
				weight += static_cast<double>(f.weight) * JOULE_PER_QUANTUM;
				fell_kg += f.kg;
				CHECK(f.fall == doctest::Approx(air_long).epsilon(0.1)); // through the air's own length
			}
			if (!trace.fell.empty() && trace.fell[0].weight != 0) {
				corrupt = trace;
			}
			REQUIRE(air_at(w, tube, from, to) >= 1);
			if (steps + 1 == at_2s) {
				from_2s = from;
			}
			if (to >= tall - 1e-6 && trace.fell.empty() && steps > at_2s) {
				break;
			}
		}
		MESSAGE("the law: " << speed * 100 << " cm/s; after 2 s the air's foot at " << from_2s * 100 << " cm; at the top after " << (steps + 1) * sim.step_seconds() << " s; " << fell_kg * 1000 << " g fell, gravity gave " << weight << " J");
		// its foot rises at the law's speed (less the half bore's worth that rides in it as drops before it parts)
		CHECK(from_2s == doctest::Approx(speed * 2.0).epsilon(0.08));
		// at rest: the water under, the air over it, nothing falling
		CHECK(from == doctest::Approx(tall - air_long).epsilon(0.02));
		CHECK(to == doctest::Approx(tall).epsilon(1e-6));
		CHECK((steps + 1) * sim.step_seconds() == doctest::Approx((tall - air_long) / speed).epsilon(0.12));
		// all the water fell the air's length: gravity gave m g h, and no more
		const double water_kg = density * section * (tall - air_long);
		CHECK(fell_kg == doctest::Approx(water_kg).epsilon(0.03));
		CHECK(weight == doctest::Approx(water_kg * 9.80665 * air_long).epsilon(0.03));
		CHECK(sim.closure_misses() == 0);
		// Z1 fires: a fall's weight not its mass times g times its fall; a fall upward
		REQUIRE(!corrupt.fell.empty());
		StepTrace heavier = corrupt, upward = corrupt;
		heavier.fell[0].weight += 5;
		upward.fell[0].fall = -upward.fell[0].fall;
		for (const StepTrace *t : { &heavier, &upward }) {
			const Violations v = check_Z1(w.species(), *t);
			REQUIRE(!v.empty());
			CHECK(v[0].find("Z1") != std::string::npos);
		}
	}
	{
		// the game's tubing: surface tension holds the air under the water (an Eotvos number of 2.2, under 3.37)
		World::Builder b(builtin_species());
		b.add_reservoir("room", T0);
		add_air(b);
		Simulation sim = build(b);
		World &w = sim.world();
		const int tube = column(4 * MM, sim);
		sim.set_checking(false);
		for (int i = 0; i < 240; ++i) {
			const StepTrace trace = sim.step();
			const Violations v = check_all(w.species(), trace, sim.equilibria());
			REQUIRE_MESSAGE(v.empty(), "step " << i << ": " << v[0]);
			CHECK(trace.fell.empty());
		}
		double from = 1.0, to = 0.0;
		REQUIRE(air_at(w, tube, from, to) == 1);
		CHECK(from == doctest::Approx(0.0).epsilon(1e-9));
		CHECK(to == doctest::Approx(air_long).epsilon(0.01));
	}
}

TEST_CASE("tube: a tube's path changed for another of its length (flexible tubing hung again): what lies in it lies where it did along it, and from then on by the new path's heights; refused for a path of another length, one not good, a turn tighter than its bore, a tube taken off (Stage 98)") {
	World::Builder b(builtin_species());
	b.add_reservoir("room", T0);
	add_air(b);
	Simulation sim = build(b);
	World &w = sim.world();
	const double bore = 12 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, length = 0.3;
	// lying level, closed at both ends: 5 cm of water from its end a, then 25 cm of air
	const int tube = add_filled(w, straight_path({ 0, 0, 0.05 }, { length, 0, 0.05 }), bore, 8,
			{ { filling_of(w.species(), section * 0.05, T0, builtin::water), section * 0.05 }, { filling(w.species(), section * 0.25, T0, P_ATMOSPHERE), section * 0.25 } });
	run(sim, 60);
	const std::vector<Lies> level = lies(w, tube);
	REQUIRE(level.size() == 2);
	CHECK(level[0].liquid);
	CHECK(level[0].to == doctest::Approx(0.05).epsilon(1e-6)); // level, nothing moves it
	// hung by its end a: down 0.1 m and a little, round a turn of 3 cm, and level: the same 30 cm
	const double r = 0.03, down = length - 0.2 + r * (2.0 - 0.5 * 3.14159265358979323846);
	const Point3 hung[3] = { { 0, 0, 0.05 + down }, { 0, 0, 0.05 }, { 0.2, 0, 0.05 } };
	const Path hanging = bent_path(hung, r);
	REQUIRE(hanging.good());
	REQUIRE(hanging.length() == doctest::Approx(length).epsilon(1e-12));
	// refused
	const Point3 longer[3] = { { 0, 0, 0.05 + down + 0.01 }, { 0, 0, 0.05 }, { 0.2, 0, 0.05 } };
	CHECK(w.bend_tube(tube, bent_path(longer, r)) == Refusal::BadValue);
	CHECK(w.bend_tube(tube, Path()) == Refusal::BadValue);
	const Point3 tight[3] = { { 0, 0, 0.05 + length - 0.2 + 0.005 * (2.0 - 0.5 * 3.14159265358979323846) }, { 0, 0, 0.05 }, { 0.2, 0, 0.05 } };
	CHECK(w.bend_tube(tube, bent_path(tight, 0.005)) == Refusal::BadValue); // a turn of 5 mm for a bore of 12
	CHECK(w.bend_tube(7, hanging) == Refusal::BadValue);
	CHECK(w.tubes()[0].path.height(0.0) == doctest::Approx(0.05));
	REQUIRE(w.bend_tube(tube, hanging) == Refusal::None);
	CHECK(w.tubes()[0].path == hanging);
	// what lies in it lies where it did along it
	const std::vector<Lies> first = lies(w, tube);
	REQUIRE(first.size() == 2);
	CHECK(first[0].to == doctest::Approx(level[0].to).epsilon(1e-12));
	// and now its water hangs in the upright leg over its air, in a bore of 12 mm: it falls through the air, to lie at
	// the air's lower end, the far end of the level run
	run(sim, 240);
	const std::vector<Lies> after = lies(w, tube);
	REQUIRE(after.size() >= 2);
	CHECK(after.front().gas); // the air at the hung end, the highest
	CHECK_FALSE(after.back().gas); // water toward the far end of the level run
	double air_to = 0.0;
	for (const Lies &l : after) {
		air_to = l.gas ? l.to : air_to;
	}
	MESSAGE("hung by its end: the air now from its hung end to " << air_to * 100 << " cm along it");
	// the air's 25 cm from the hung end (with what water rides in it as a droplet, under half a bore), the rest of the
	// water's 5 beyond (Stage 128: 25.57 cm, 0.57 of it a droplet of 0.036 mol; the check had been 2 % of 25)
	CHECK(air_to >= 0.25 - 1e-6);
	CHECK(air_to < 0.25 + 0.5 * bore);
	CHECK(sim.closure_misses() == 0);
	// a tube taken off is bent no more
	REQUIRE(w.retire_tube(tube) == Refusal::None);
	CHECK(w.bend_tube(tube, hanging) == Refusal::BadValue);
}

// ---- a liquid's end pulls (GAME_SPEC §6, Tubes; Stage 100)

namespace {

// a dish of a liquid under air and a room, all at a temperature; a tube upright in it, its end a `port` over the
// dish's floor, its end b open to the air; of the room's air to begin with
struct Dipped {
	Simulation sim;
	CellId dish, air;
	int tube = -1;
	Path path;
	double area = 0.0, bore = 0.0;
};

Dipped dipped(SpeciesId liquid, double kelvin, double bore, double port, double level, double tall, bool top_open = true) {
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", kelvin);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, mol(79.0)).set_amount(air, builtin::oxygen, mol(21.0)).set_temperature(air, kelvin);
	const double area = 50.0 * CM2, volume = area * 10 * CM, holds = area * level;
	const CellId dish = b.add_rigid_cell("dish", volume);
	b.set_column(dish, area);
	const double n = 0.999 * P_ATMOSPHERE * (volume - holds) / (GAS_CONSTANT * kelvin);
	b.set_amount(dish, builtin::nitrogen, mol(0.79 * n)).set_amount(dish, builtin::oxygen, mol(0.21 * n));
	b.set_amount(dish, liquid, mol(holds / molar_volume_at(builtin_species(), builtin_species().species(liquid), kelvin)));
	b.set_temperature(dish, kelvin);
	b.add_edge(dish, room, PHASES_NONE, 2.0);
	b.add_edge(dish, air, PHASES_GAS, 0.0);
	Dipped d{ build(b), dish, air, -1, straight_path({ 0, 0, port }, { 0, 0, port + tall }), area, bore };
	World &w = d.sim.world();
	const double whole = 0.25 * 3.14159265358979323846 * bore * bore * tall;
	d.tube = add_filled(w, d.path, bore, 8, { { filling(w.species(), whole, kelvin, P_ATMOSPHERE), whole } });
	for (const CellId c : w.tubes()[static_cast<size_t>(d.tube)].cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.05) == Refusal::None);
	}
	REQUIRE(w.join_tube(d.tube, false, dish, port) == Refusal::None);
	if (top_open) {
		REQUIRE(w.join_tube(d.tube, true, air, PORT_TOP) == Refusal::None);
	}
	return d;
}

// the dish's liquid's level over its floor, and the liquid's front in the tube over that (under nought: under it)
double dish_level(const Dipped &d, SpeciesId liquid, double kelvin) {
	const World &w = d.sim.world();
	return static_cast<double>(w.snapshot_cell(d.dish).amount[static_cast<size_t>(liquid.index)]) * MOL_PER_QUANTUM * molar_volume_at(w.species(), w.species().species(liquid), kelvin) / d.area;
}
double rise(const Dipped &d, SpeciesId liquid, double kelvin) {
	const std::vector<Lies> now = lies(d.sim.world(), d.tube);
	const double front = !now.empty() && now.front().liquid && !now.front().gas ? now.front().to : 0.0;
	return d.path.height(front) - dish_level(d, liquid, kelvin);
}

} // namespace

TEST_CASE("capillary: a liquid's pull along glass is its surface tension times the cosine of its angle of contact: water's and the organics' wet it (0 degrees), mercury's 133.5 degrees on borosilicate glass (NASA CR-54708, Table XI) pushes it back (Stage 100)") {
	const SpeciesTable &table = builtin_species();
	const auto cell_of = [&](SpeciesId liquid) {
		CellState s{ std::vector<int64_t>(static_cast<size_t>(table.species_count()), 0), 0, std::vector<int64_t>(static_cast<size_t>(table.species_count()), 0) };
		s.amount[static_cast<size_t>(liquid.index)] = mol(1.0).quanta;
		return s;
	};
	const double water = cell_liquid_wetting(table, cell_of(builtin::water), T0), mercury = cell_liquid_wetting(table, cell_of(builtin::mercury), T0);
	CHECK(water == doctest::Approx(surface_tension(T0)).epsilon(1e-12));
	CHECK(water == doctest::Approx(0.07197).epsilon(1e-3)); // IAPWS, 25 C
	const double sigma = cell_liquid_tension(table, cell_of(builtin::mercury), T0);
	CHECK(sigma == doctest::Approx(0.4855).epsilon(2e-3)); // (Stage 99's row: Jasper's line)
	CHECK(mercury / sigma == doctest::Approx(std::cos(133.5 * 3.14159265358979323846 / 180.0)).epsilon(1e-12));
	CHECK(mercury / sigma == doctest::Approx(-0.6884).epsilon(1e-3));
	const SpeciesId ethanol = table.find("ethanol"), dodecane = table.find("dodecane");
	REQUIRE(ethanol.index >= 0);
	REQUIRE(dodecane.index >= 0);
	CHECK(cell_liquid_wetting(table, cell_of(ethanol), T0) == doctest::Approx(cell_liquid_tension(table, cell_of(ethanol), T0)).epsilon(1e-12));
	CHECK(cell_liquid_wetting(table, cell_of(dodecane), T0) == doctest::Approx(cell_liquid_tension(table, cell_of(dodecane), T0)).epsilon(1e-12));
	// a cell with no liquid pulls with nothing
	CHECK(cell_liquid_wetting(table, cell_of(builtin::nitrogen), T0) == 0.0);
}

TEST_CASE("capillary: water climbs a clean glass tube to Jurin's height, 4 sigma / (rho g D), in bores of 0.5, 1 and 2 mm; at 20 C its rise times the tube's radius is the capillary constant Richards and Carver measured, 14.877 mm2; the surface gave the pull over the volume, every invariant on every step (Stage 100)") {
	const double kelvin = 293.15;
	for (const double bore : { 0.5 * MM, 1 * MM, 2 * MM }) {
		CAPTURE(bore);
		Dipped d = dipped(builtin::water, kelvin, bore, 2 * CM, 3 * CM, 10 * CM);
		World &w = d.sim.world();
		const int64_t surface_began = w.snapshot_cell(w.surface_cell()).energy;
		run(d.sim, 1500);
		const double then = rise(d, builtin::water, kelvin);
		run(d.sim, 300);
		const std::vector<Lies> now = lies(w, d.tube);
		REQUIRE(now.size() == 2); // the water, then the air over it
		CHECK(now[0].liquid);
		CHECK(now[1].gas);
		const double h = rise(d, builtin::water, kelvin), density = 0.018015268 / water_m3(kelvin);
		const double jurin = 4.0 * surface_tension(kelvin) / (density * GRAVITY * bore);
		MESSAGE("a bore of " << bore / MM << " mm: the water " << h / MM << " mm over the dish's; Jurin's " << jurin / MM << " mm; rise times radius " << h * 0.5 * bore * 1e6 << " mm2");
		CHECK(h == doctest::Approx(then).epsilon(1e-5)); // it stands
		CHECK(h == doctest::Approx(jurin).epsilon(2e-4));
		// the measured capillary constant of water at 20 C (Richards and Carver 1921: 14.877 mm2, to 0.05 %; theirs is with
		// the air's weight, 0.12 %, and Cambridge's g)
		CHECK(h * 0.5 * bore * 1e6 == doctest::Approx(14.877).epsilon(2e-3));
		// what the surface gave: its pull over the volume the water came to fill (the air's end moved the same, with none)
		const double section = 0.25 * 3.14159265358979323846 * bore * bore, filled = now[0].to * section;
		const double gave = static_cast<double>(surface_began - w.snapshot_cell(w.surface_cell()).energy) * JOULE_PER_QUANTUM;
		CHECK(gave == doctest::Approx(4.0 * surface_tension(kelvin) / bore * filled).epsilon(2e-3));
		CHECK(d.sim.closure_misses() == 0);
	}
}

TEST_CASE("capillary: mercury stands lower in a glass tube than around it, by 4 sigma |cos| / (rho g D): 10 mm in a bore of 1 mm; into a bore of 0.2 mm 2.5 cm under its surface it does not go at all (Stage 100)") {
	const double density = 0.20059 / molar_volume_at(builtin_species(), builtin_species().species(builtin::mercury), T0);
	const auto pushed = [&](double bore) {
		CellState s{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0, std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
		s.amount[static_cast<size_t>(builtin::mercury.index)] = mol(1.0).quanta;
		return -4.0 * cell_liquid_wetting(builtin_species(), s, T0) / bore; // Pa
	};
	{
		Dipped d = dipped(builtin::mercury, T0, 1 * MM, 0.5 * CM, 3 * CM, 6 * CM);
		run(d.sim, 1500);
		const double then = rise(d, builtin::mercury, T0);
		run(d.sim, 300);
		const double h = rise(d, builtin::mercury, T0);
		MESSAGE("a bore of 1 mm: the mercury " << -h / MM << " mm under the dish's; 4 sigma |cos| / (rho g D) = " << pushed(1 * MM) / (density * GRAVITY) / MM << " mm");
		CHECK(h == doctest::Approx(then).epsilon(1e-5));
		CHECK(-h == doctest::Approx(pushed(1 * MM) / (density * GRAVITY)).epsilon(5e-4));
		CHECK(-h == doctest::Approx(10.07 * MM).epsilon(5e-3));
		CHECK(d.sim.closure_misses() == 0);
	}
	{
		// 2.5 cm of mercury over the mouth is 3.3 kPa; the bore of 0.2 mm asks 6.7
		Dipped d = dipped(builtin::mercury, T0, 0.2 * MM, 0.5 * CM, 3 * CM, 6 * CM);
		CHECK(pushed(0.2 * MM) > density * GRAVITY * 2.5 * CM);
		run(d.sim, 600);
		const std::vector<Lies> now = lies(d.sim.world(), d.tube);
		REQUIRE(now.size() == 1);
		CHECK(now[0].gas);
		CHECK_FALSE(now[0].liquid);
		CHECK(d.sim.closure_misses() == 0);
	}
}

TEST_CASE("capillary: a tube lifted from the water keeps what its upper end's pull holds: 2 cm of water in a bore of 1 mm stays, its mouth in the air; of 4 cm the water runs out until Jurin's height is left (Stage 100)") {
	const double bore = 1 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, tall = 6 * CM;
	const double density = 0.018015268 / water_m3(), jurin = 4.0 * surface_tension(T0) / (density * GRAVITY * bore);
	for (const double column : { 2 * CM, 4 * CM }) {
		CAPTURE(column);
		World::Builder b(builtin_species());
		b.add_reservoir("room", T0);
		const CellId air = add_air(b);
		Simulation sim = build(b);
		World &w = sim.world();
		const Path path = straight_path({ 0, 0, 0.10 }, { 0, 0, 0.10 + tall });
		const int tube = add_filled(w, path, bore, 8, { { filling(w.species(), section * column, T0, 0.0, section * column), section * column },
															  { filling(w.species(), section * (tall - column), T0, P_ATMOSPHERE), section * (tall - column) } });
		for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
			REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.05) == Refusal::None);
		}
		REQUIRE(w.join_tube(tube, false, air, PORT_TOP) == Refusal::None); // its mouth in the room's air
		REQUIRE(w.join_tube(tube, true, air, PORT_TOP) == Refusal::None);
		run(sim, 1200);
		const std::vector<Lies> now = lies(w, tube);
		REQUIRE(now.size() == 2);
		CHECK(now[0].liquid);
		const double left = now[0].to - now[0].from;
		MESSAGE("of " << column / CM << " cm of water in the lifted tube, " << left / CM << " cm left; Jurin's height " << jurin / CM << " cm");
		CHECK(now[0].from == doctest::Approx(0.0).epsilon(1e-9)); // at its mouth still: no air has come in under it
		if (column < jurin) {
			CHECK(left == doctest::Approx(column).epsilon(1e-3)); // all of it (less what the dry air took)
		} else {
			CHECK(left == doctest::Approx(jurin).epsilon(5e-3));
		}
		CHECK(sim.closure_misses() == 0);
	}
}

TEST_CASE("capillary: a tube of air lying under water, both its mouths in it: the water is drawn in at each until the air stands the pull over the water at its mouths, and there it rests: nothing crosses a mouth, no interface moves, the surface gives no more, and no step is left to the nested solve (Stage 100)") {
	// (Two syringes of water on a hose of air, in the lab: let out by the gas's pressure with nothing held back, the
	// water the pull drew in rode out again as a droplet at every step, and Newton, its slopes taken either side of the
	// mouth's turn, left every span to the nested solve: a second at rest took seven.)
	// (Stage 830) held under nitrogen alone. In air the count has a limit of its own (Stage 1886): the bubble's
	// oxygen dissolves, one quantum of it in these 300 steps, and water enters at both mouths for the 2.4e-5 uL it leaves,
	// 18 crossings against 6 (docs/TDD_830_DISSOLVED_OXYGEN.md)
	double oxygen = 0.0;
	SUBCASE("nitrogen") {}
	SUBCASE("air") { oxygen = 0.21; }
	const double bore = 4 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, length = 20 * CM, port = 1 * CM, level = 3 * CM;
	World::Builder b(builtin_species());
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b, oxygen);
	const CellId dish = add_dish(b, room, air, 50.0 * CM2, 10 * CM, level, builtin::water, "dish", oxygen);
	Simulation sim = build(b);
	World &w = sim.world();
	const double whole = section * length;
	const int tube = add_filled(w, straight_path({ 0, 0, port }, { length, 0, port }), bore, 8, { { filling(w.species(), whole, T0, P_ATMOSPHERE, 0.0, oxygen), whole } });
	for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.05) == Refusal::None);
	}
	REQUIRE(w.join_tube(tube, false, dish, port) == Refusal::None);
	REQUIRE(w.join_tube(tube, true, dish, port) == Refusal::None);
	run(sim, 1200);
	// at rest: the gas over the water at the mouths by the pull (the dish's own pressure, the water's weight over the
	// port); what was drawn in to press it so lies in it
	CellId gas;
	double water = 0.0, longest = 0.0;
	for (const Lies &l : lies(w, tube)) {
		if (l.gas && l.to - l.from > longest) { // (the air, with what of the water rides in it)
			gas = l.cell;
			longest = l.to - l.from;
		}
		water += static_cast<double>(w.snapshot_cell(l.cell).amount[static_cast<size_t>(builtin::water.index)]) * MOL_PER_QUANTUM * water_m3(T0);
	}
	REQUIRE(gas.index >= 0);
	const double density = 0.018015268 / water_m3(T0), pull = 4.0 * surface_tension(T0) / bore;
	const double at_mouth = pressure_of(w, dish) + density * GRAVITY * (level_of(sim, dish, 50.0 * CM2) - port);
	MESSAGE("the tube's air " << pressure_of(w, gas) - at_mouth << " Pa over the water at its mouths (the pull: " << pull << "); " << water * 1e9 << " uL of water in the tube");
	CHECK(pressure_of(w, gas) - at_mouth == doctest::Approx(pull).epsilon(0.02));
	CHECK(pull == doctest::Approx(72.0).epsilon(0.01));
	CHECK(water > 0.0);
	const int64_t surface = w.snapshot_cell(w.surface_cell()).energy;
	const uint64_t nested = sim.closure_nested();
	// (Stage 132, the user's choice: what the closure cannot tell from nothing, a crossing under its tolerance's volume
	// of water, 0.5e-10 of the tube's, is counted apart: a ghost's pressure found where its last slope puts it lets a
	// quantum by at a mouth now and then, at a hundred-millionth of a pascal)
	const double unseen = 0.5e-10 * whole * density;
	size_t crossed = 0, small = 0;
	double small_kg = 0.0, slid = 0.0;
	for (int i = 0; i < 300; ++i) {
		const StepTrace trace = run(sim, 1);
		for (const Crossed &x : trace.crossed) {
			if (x.liquid && x.kg <= unseen) {
				++small;
				small_kg += x.kg;
			} else {
				++crossed;
			}
		}
		for (const Slid &row : trace.slid) {
			slid += std::fabs(row.volume);
		}
	}
	const double gave = static_cast<double>(surface - w.snapshot_cell(w.surface_cell()).energy) * JOULE_PER_QUANTUM;
	MESSAGE("in " << std::string(oxygen > 0.0 ? "air" : "nitrogen") << ", 300 steps at rest: " << crossed << " crossings, " << small << " under the closure's tolerance (" << small_kg << " kg), " << slid * 1e9 << " uL moved at interfaces, the surface gave " << gave << " J, " << sim.closure_nested() - nested << " nested solves");
	// (the dish dries into the room's air, a quantum now and then let by; running in and out, three crossings a step)
	if (oxygen == 0.0) {
		CHECK(crossed <= 6);
	}
	if (oxygen > 0.0) {
		CHECK(crossed <= 18); // (Stage 1886: a few at each mouth as the bubble's oxygen dissolves: 18 at Stage 830, 14 now; no more than it was first)
	}
	// (Stage 427: 2e-6, not 1e-6; with volumes that mix the dish's water, its dissolved air's trace ions 9e-18 m^3 of
	// volume of mixing, lets a few more ghosts by: a parcel carries its own rounded amounts' volume of mixing, not its
	// giver's partials' share, docs/TDD_427_VOLUMES_THAT_MIX.md, Open)
	CHECK(small_kg < 2e-6 * water * density);
	CHECK(slid < 1e-3 * water);
	CHECK(std::fabs(gave) < 1e-3 * pull * water);
	CHECK(sim.closure_nested() == nested);
	CHECK(sim.closure_misses() == 0);
}

TEST_CASE("invariant Y1 and F1: an interface's move is given its pull times the volume moved by the surface; they fire on a row's surface work changed, on a pull that no liquid's end has in its bore, on the surface's entry left out, and (F1) on the pull left out of a move it alone drove (Stage 100)") {
	Dipped d = dipped(builtin::water, T0, 1 * MM, 2 * CM, 3 * CM, 10 * CM);
	World &w = d.sim.world();
	// a step in the rise: the water's end moving by its pull, against its weight
	StepTrace trace;
	size_t row = 0;
	bool found = false;
	for (int i = 0; i < 200 && !found; ++i) {
		trace = run(d.sim, 1);
		for (size_t r = 0; r < trace.slid.size() && !found; ++r) {
			found = trace.slid[r].surface != 0 && trace.slid[r].pull != 0.0;
			row = r;
		}
	}
	REQUIRE(found);
	const SpeciesTable &table = w.species();
	REQUIRE(check_Y1(table, trace).empty());
	REQUIRE(check_F1(table, trace).empty());
	const Slid &moved = trace.slid[row];
	CHECK(std::fabs(moved.pull) == doctest::Approx(4.0 * surface_tension(T0) / (1 * MM)).epsilon(1e-3));
	CHECK(std::fabs(static_cast<double>(moved.surface) - moved.pull * moved.volume / JOULE_PER_QUANTUM) <= 0.5 + 1e-9 * std::fabs(moved.pull * moved.volume / JOULE_PER_QUANTUM));
	{
		StepTrace bad = trace;
		bad.slid[row].surface += 3;
		CHECK_FALSE(check_Y1(table, bad).empty());
	}
	{
		StepTrace bad = trace; // more than any liquid's end has in a bore of 1 mm (mercury's 0.49 N/m: 2 kPa)
		bad.slid[row].pull = 4000.0;
		bad.slid[row].surface = std::llround(4000.0 * bad.slid[row].volume / JOULE_PER_QUANTUM);
		const Violations v = check_Y1(table, bad);
		REQUIRE_FALSE(v.empty());
		CHECK(v[0].find("Y1") != std::string::npos);
	}
	{
		StepTrace bad = trace; // the surface's entry gone from the ledger
		bool cut = false;
		for (size_t i = 0; i < bad.ledger.size() && !cut; ++i) {
			const LedgerEntry &e = bad.ledger[i];
			if (e.kind == LedgerEntry::Kind::Transfer && (e.from == w.surface_cell() || e.to == w.surface_cell())) {
				bad.ledger.erase(bad.ledger.begin() + static_cast<long>(i));
				cut = true;
			}
		}
		REQUIRE(cut);
		CHECK_FALSE(check_Y1(table, bad).empty());
	}
	{
		StepTrace bad = trace; // the pull left out: the water rose against its own weight, with nothing to drive it
		bad.slid[row].pull = 0.0;
		const Violations v = check_F1(table, bad);
		REQUIRE_FALSE(v.empty());
		CHECK(v[0].find("F1") != std::string::npos);
	}
}

TEST_CASE("tube: in a room at 70 kPa, a tube of mercury closed at its top over a dish of it falls to 525 mm under its void, the room's pressure over its weight, less its capillary depression (Stage 101)") {
	World::Builder b(builtin_species());
	b.set_room_pressure(70000.0);
	const CellId room = b.add_reservoir("room", T0);
	const CellId air = add_air(b);
	const double area = 30.0 * CM2;
	const CellId dish = add_dish(b, room, air, area, 10 * CM, 3 * CM, builtin::mercury, "dish");
	Simulation sim = build(b);
	World &w = sim.world();
	const double bore = 5 * MM, section = 0.25 * 3.14159265358979323846 * bore * bore, tall = 0.70;
	const Path path = straight_path({ 0, 0, 1 * CM }, { 0, 0, 1 * CM + tall });
	const double whole = section * tall;
	const int tube = add_filled(w, path, bore, 8, { { filling_of(w.species(), whole, T0, builtin::mercury), whole } });
	for (const CellId c : w.tubes()[static_cast<size_t>(tube)].cells) {
		REQUIRE(w.connect(c, air, PHASES_NONE, nullptr, 0.2) == Refusal::None);
	}
	REQUIRE(w.join_tube(tube, false, dish, 1 * CM) == Refusal::None);
	run(sim, 2400);
	const double then = lies(w, tube).front().to;
	run(sim, 600);
	const std::vector<Lies> now = lies(w, tube);
	REQUIRE(now.size() == 2);
	const double density = 0.20059 / molar_volume_at(w.species(), w.species().species(builtin::mercury), T0);
	const double surface = static_cast<double>(w.snapshot_cell(dish).amount[static_cast<size_t>(builtin::mercury.index)]) * MOL_PER_QUANTUM *
						   molar_volume_at(w.species(), w.species().species(builtin::mercury), T0) / area;
	const double stands = path.height(now[0].to) - surface;
	const double pushed = -4.0 * cell_liquid_wetting(w.species(), w.snapshot_cell(dish), T0) / bore;
	MESSAGE("the mercury " << stands * 1e3 << " mm over the dish; (P_room - its depression) / (rho g) = " << (70000.0 - pushed) / (density * GRAVITY) * 1e3 << " mm");
	CHECK(now[0].to == doctest::Approx(then).epsilon(1e-5));
	CHECK(stands == doctest::Approx((70000.0 - pushed) / (density * GRAVITY)).epsilon(2e-5));
	CHECK(sim.closure_misses() == 0);
}
