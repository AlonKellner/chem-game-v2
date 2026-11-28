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
CellState filling(const SpeciesTable &table, double volume, double kelvin, double air_pa, double water_m3 = 0.0) {
	const auto species = static_cast<size_t>(table.species_count());
	CellState s{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	if (air_pa > 0.0) {
		const double n = air_pa * (volume - water_m3) / (GAS_CONSTANT * kelvin);
		s.amount[static_cast<size_t>(builtin::nitrogen.index)] = mol(0.79 * n).quanta;
		s.amount[static_cast<size_t>(builtin::oxygen.index)] = mol(0.21 * n).quanta;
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
	double kelvin = 0.0;
	REQUIRE(w.temperature(t.cells[0], kelvin));
	CHECK(kelvin == doctest::Approx(T0).epsilon(1e-9));
	const Thermal state = thermal_state(w.species(), w.snapshot_cell(t.cells[0]), &w.meta(t.cells[0]));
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
	{
		StepTrace bad = trace;
		bad.meta[static_cast<size_t>(t.cells[0].index)].volume *= 0.99;
		CHECK_FALSE(check_V4(w.species(), bad).empty());
	}
	{
		StepTrace bad = trace;
		bad.meta[static_cast<size_t>(t.cells[3].index)].volume = -1e-7;
		bad.meta[static_cast<size_t>(t.cells[0].index)].volume += 1e-7;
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

CellId add_air(World::Builder &b) {
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, mol(79.0)).set_amount(air, builtin::oxygen, mol(21.0)).set_temperature(air, T0);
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
			CHECK(trace.slid[1].volume == doctest::Approx(trace.slid[0].volume).epsilon(1e-6)); // the water does not give
		}
	}
	const double p1 = pressure_of(w, t.cells[0]), p2 = pressure_of(w, t.cells[2]);
	const double boyle = (2.0 * P_ATMOSPHERE * v1 + P_ATMOSPHERE * v2) / (v1 + v2);
	MESSAGE("the water moved " << (last - began) / CM << " cm; the two airs at " << p1 << " and " << p2 << " Pa, Boyle's " << boyle);
	CHECK(p1 == doctest::Approx(p2).epsilon(1e-6));
	CHECK(p1 == doctest::Approx(boyle).epsilon(2e-4));
	CHECK(w.meta(t.cells[0]).volume == doctest::Approx(2.0 * P_ATMOSPHERE * v1 / boyle).epsilon(2e-4));
	CHECK(w.meta(t.cells[1]).volume == doctest::Approx(vw).epsilon(1e-4)); // the water as it was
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
			CHECK(t.crossed[0].kg == doctest::Approx(c.crossed[0].kg).epsilon(1e-6));
			CHECK(t.crossed[1].kg == doctest::Approx(c.crossed[0].kg).epsilon(1e-6));
		}
	}
	const double level = level_of(tubed, wide, area_a), other = level_of(tubed, narrow, area_b);
	MESSAGE("with a tube both at " << level / CM << " and " << other / CM << " cm; with a conduit " << level_of(conduit, wide_c, area_a) / CM);
	CHECK(level - other < 0.01 * CM);
	CHECK(level - other > -1e-7);
	CHECK(level == doctest::Approx(level_of(conduit, wide_c, area_a)).epsilon(1e-5));
	CHECK(w.meta(w.tubes()[0].cells[0]).volume == doctest::Approx(whole).epsilon(1e-12)); // the tube still full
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
	const double middle = pressure_of(w, w.tubes()[0].cells[0]);
	const double surface = P_ATMOSPHERE + density * GRAVITY * (0.14 - (path.height(0.5 * path.length())));
	CHECK(middle == doctest::Approx(surface).epsilon(1e-3));
	CHECK(sim.closure_misses() == 0);
}
