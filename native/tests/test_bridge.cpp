// A salt bridge (GAME_SPEC §6 Tubes "A gel", §9 "Cells and circuits", Stage 110): two beakers, a zinc rod in zinc
// sulfate and a copper rod in copper sulfate, joined by an inverted U of tubing filled with potassium nitrate in a gel.
// Nothing flows along it, though one beaker stands higher than the other; what is dissolved crosses its ends, and the
// circuit's current runs through it carried by its ions, potassium into the copper's beaker and nitrate into the zinc's.
#include "chem/builtin_ids.hpp"
#include "chem/circuit.hpp"
#include "chem/invariants.hpp"
#include "chem/path.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.033; // m: a 250 mL beaker's inside
constexpr double KELVIN = 298.15;
constexpr double BORE = 0.006; // m: the bridge's (§13)

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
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

struct Bench {
	CellId room, zinc_top, copper_top, zinc, copper;
	CellId zinc_layer, copper_layer;
	int tube = -1;
	std::unique_ptr<Simulation> sim;
};

// a 250 mL beaker with `grams` of water and `molal` of a salt's ion pair in one layer
CellId beaker(World::Builder &b, CellId air, const std::string &name, SpeciesId cation, SpeciesId anion, double molal, double grams, CellId &layer) {
	const CellId top = b.add_rigid_cell(name, 250e-6);
	b.add_edge(top, air, PHASES_GAS);
	b.set_amount(top, builtin::glass, amount_of(80.0 / 60.08));
	const double n = P_ATMOSPHERE * 250e-6 / (GAS_CONSTANT * KELVIN);
	b.set_amount(top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(top, KELVIN);
	layer = b.add_layer_cell(name + " liquid");
	b.add_column_edge(layer, top);
	b.set_column(top, PI * RADIUS * RADIUS);
	b.set_amount(layer, builtin::water, amount_of(grams / 18.015)).set_amount(layer, cation, amount_of(grams / 1000.0 * molal));
	b.set_amount(layer, anion, amount_of(grams / 1000.0 * molal)).set_temperature(layer, KELVIN);
	return top;
}

// the two beakers (the copper's with `copper_grams` of water), the two rods, and the bridge: an inverted U, 10 cm legs
// 8 cm apart, its ends 1 cm over each floor, of 1 mol/kg potassium nitrate, a gel (`gel`) or a liquid
Bench bench(double copper_grams, bool gel) {
	World::Builder b(builtin_species());
	Bench out;
	out.room = b.add_reservoir("room", KELVIN);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(10.0)).set_amount(air, builtin::oxygen, amount_of(2.6)).set_temperature(air, KELVIN);
	out.zinc_top = beaker(b, air, "zinc beaker", builtin::zinc_ion, builtin::sulfate_ion, 1.0, 100.0, out.zinc_layer);
	out.copper_top = beaker(b, air, "copper beaker", builtin::copper_ion, builtin::sulfate_ion, 1.0, copper_grams, out.copper_layer);
	out.zinc = b.add_cell("zinc rod");
	b.set_amount(out.zinc, builtin::zinc, amount_of(0.35)).set_temperature(out.zinc, KELVIN);
	out.copper = b.add_cell("copper rod");
	b.set_amount(out.copper, builtin::copper, amount_of(0.4)).set_temperature(out.copper, KELVIN);
	b.add_edge(out.zinc, out.room, PHASES_NONE, 0.01);
	b.add_edge(out.copper, out.room, PHASES_NONE, 0.01);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false);
	World &w = out.sim->world();
	const Point3 points[4] = { { 0, 0, 0 }, { 0, 0, 0.10 }, { 0.08, 0, 0.10 }, { 0.08, 0, 0.0 } };
	Refusal refused = Refusal::None;
	out.tube = w.add_tube("bridge", bent_path(points, 0.02), BORE, 4, &refused);
	REQUIRE_MESSAGE(out.tube >= 0, refusal_text(refused));
	const Tube &t = w.tubes()[static_cast<size_t>(out.tube)];
	const double volume = t.volume();
	// its potassium nitrate solution, at the room's temperature and pressure
	const auto species = static_cast<size_t>(w.species().species_count());
	CellState fill{ std::vector<int64_t>(species, 0), 0, std::vector<int64_t>(species, 0) };
	// (scaled until it fills the bore: a gel bridge is full)
	double kg = volume * 1000.0 / 1.07, held = 0.0;
	for (int round = 0; round < 4; ++round) {
		fill.amount[static_cast<size_t>(builtin::water.index)] = amount_of(kg / 0.018015).quanta;
		fill.amount[static_cast<size_t>(builtin::potassium_ion.index)] = amount_of(kg * 1.0).quanta;
		fill.amount[static_cast<size_t>(builtin::nitrate_ion.index)] = amount_of(kg * 1.0).quanta;
		const Fill f = fill_of(w.species(), fill, KELVIN);
		REQUIRE(f.defined);
		held = f.condensed;
		kg *= volume / held;
	}
	CellMeta m;
	m.rigid = true;
	m.sealed = true;
	m.volume = volume;
	double joule = 0.0;
	REQUIRE(energy_at(w.species(), fill, &m, KELVIN, joule));
	fill.energy = std::llround(joule / JOULE_PER_QUANTUM);
	REQUIRE(w.supply(t.cells[1], fill) == Refusal::None);
	std::vector<double> spans(t.cells.size(), 0.0);
	spans[1] = volume;
	REQUIRE(w.span_tube(out.tube, spans) == Refusal::None);
	REQUIRE(w.join_tube(out.tube, false, out.zinc_top, 0.01) == Refusal::None);
	REQUIRE(w.join_tube(out.tube, true, out.copper_top, 0.01) == Refusal::None);
	if (gel) {
		REQUIRE(w.set_tube_gel(out.tube, true) == Refusal::None);
	}
	return out;
}

Circuit wired(const Bench &c, double load) {
	Circuit circuit;
	circuit.electrodes.push_back(Circuit::Electrode{ c.zinc, c.zinc_top, 0, material_of("zinc"), 0.003, 0.005, 0.12 });
	circuit.electrodes.push_back(Circuit::Electrode{ c.copper, c.copper_top, 0, material_of("copper"), 0.003, 0.005, 0.12 });
	circuit.terminals = 4;
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, 0, 2, 0.017 });
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, 1, 3, 0.017 });
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Meter, 3, 2, 1.0e7 });
	if (load > 0.0) {
		circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Resistor, 0, 1, load });
	}
	circuit.room = c.room;
	return circuit;
}

void run(Bench &c, int steps) {
	const std::vector<Reaction> eq = equilibria();
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = c.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), "step " << s << ": " << (v.empty() ? std::string() : v.front()));
	}
}

double held_mol(const Bench &c, CellId cell, SpeciesId s) {
	return static_cast<double>(c.sim->world().snapshot_cell(cell).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

// what a beaker holds of a species, its top and its layer (a vessel of one liquid holds it in its top cell itself)
double beaker_mol(const Bench &c, bool copper, SpeciesId s) {
	return held_mol(c, copper ? c.copper_top : c.zinc_top, s) + held_mol(c, copper ? c.copper_layer : c.zinc_layer, s);
}

// what the bridge's slugs hold of a species
double bridge_mol(const Bench &c, SpeciesId s) {
	double sum = 0.0;
	for (const CellId cell : c.sim->world().tubes()[static_cast<size_t>(c.tube)].cells) {
		sum += held_mol(c, cell, s);
	}
	return sum;
}

} // namespace

TEST_CASE("bridge: a Daniell cell of two beakers and a gel bridge reads its halves' difference, 1.10 V; under a load the bridge carries the current, potassium into the copper's beaker and nitrate into the zinc's (Stage 110)") {
	Bench c = bench(100.0, true);
	REQUIRE(c.sim->set_circuit(wired(c, 0.0)) == Refusal::None);
	run(c, 3);
	REQUIRE(c.sim->conducted().size() == 1);
	const std::vector<double> &v = c.sim->conducted()[0].volts;
	REQUIRE(v.size() == 4);
	MESSAGE("the voltmeter reads ", v[3] - v[2], " V across the bridge; ", c.sim->conducted()[0].segments.size(), " segments");
	CHECK(v[3] - v[2] == doctest::Approx(1.10).epsilon(0.01));

	Bench d = bench(100.0, true);
	REQUIRE(d.sim->set_circuit(wired(d, 10.0)) == Refusal::None);
	const double k_copper = beaker_mol(d, true, builtin::potassium_ion), n_zinc = beaker_mol(d, false, builtin::nitrate_ion);
	run(d, 240);
	const Conducted &k = d.sim->conducted()[0];
	double amps = 0.0, bridge_ohms = 0.0;
	for (const Conducted::Interface &i : k.interfaces) {
		amps = std::max(amps, i.amps);
	}
	for (const Conducted::Segment &s : k.segments) {
		bridge_ohms += s.ohms;
	}
	MESSAGE("under 10 ohm: ", amps, " A, the bridge's segments ", bridge_ohms, " ohm");
	const double zinc_lost = 0.35 - held_mol(d, d.zinc, builtin::zinc), copper_gained = held_mol(d, d.copper, builtin::copper) - 0.4;
	CHECK(zinc_lost > 0.0);
	CHECK(copper_gained == doctest::Approx(zinc_lost).epsilon(1e-6));
	CHECK(beaker_mol(d, true, builtin::potassium_ion) > k_copper);
	CHECK(beaker_mol(d, false, builtin::nitrate_ion) > n_zinc);
}

TEST_CASE("bridge: a gel holds its slug though its two beakers stand at different levels; what is dissolved crosses its ends, the liquid does not (Stage 110)") {
	Bench c = bench(180.0, true); // (the copper's beaker some 2.3 cm the fuller)
	const Tube before = c.sim->world().tubes()[static_cast<size_t>(c.tube)];
	double water = 0.0;
	for (const CellId cell : before.cells) {
		water += held_mol(c, cell, builtin::water);
	}
	const double k_bridge = bridge_mol(c, builtin::potassium_ion);
	run(c, 600);
	const Tube after = c.sim->world().tubes()[static_cast<size_t>(c.tube)];
	double water_after = 0.0;
	for (const CellId cell : after.cells) {
		water_after += held_mol(c, cell, builtin::water);
	}
	MESSAGE("the bridge's water ", water, " -> ", water_after, " mol; its potassium ", k_bridge, " -> ", bridge_mol(c, builtin::potassium_ion), " mol; the zinc's beaker's ",
			beaker_mol(c, false, builtin::potassium_ion), " mol");
	CHECK(water_after == doctest::Approx(water).epsilon(1e-6)); // (no flow: water moves only as a solute's companion, none)
	CHECK(beaker_mol(c, false, builtin::potassium_ion) > 0.0);
	CHECK(beaker_mol(c, true, builtin::potassium_ion) > 0.0);
	CHECK(bridge_mol(c, builtin::zinc_ion) > 0.0);
	CHECK(bridge_mol(c, builtin::potassium_ion) < k_bridge);
}

TEST_CASE("invariants: F1 fires on a crossing along a gel's tube (Stage 110)") {
	// a liquid bridge between two beakers at different levels flows (a siphon); the same crossing, its tube a gel's, is
	// refused by F1
	Bench c = bench(180.0, false);
	StepTrace flowed;
	for (int s = 0; s < 240 && flowed.crossed.empty(); ++s) {
		flowed = c.sim->step();
		bool tubed = false;
		for (const Crossed &x : flowed.crossed) {
			tubed = tubed || x.tube;
		}
		if (!tubed) {
			flowed.crossed.clear();
		}
	}
	REQUIRE(!flowed.crossed.empty());
	CHECK(check_F1(builtin_species(), flowed).empty());
	StepTrace corrupt = flowed;
	REQUIRE(corrupt.tubes.size() == 1);
	corrupt.tubes[0].gel = true;
	bool fired = false;
	for (const std::string &m : check_F1(builtin_species(), corrupt)) {
		fired = fired || m.find("gel") != std::string::npos;
	}
	CHECK(fired);
}

TEST_CASE("bridge: an end in a split vessel's right side passes its ions into that side's layers, not the left's (Stage 139)") {
	// the copper's beaker split at its middle and held, its rod on the right; the bridge's copper end on the right, or on
	// the left: under a load the bridge's potassium goes into the side its end stands in
	for (const uint8_t end_side : { uint8_t{ 1 }, uint8_t{ 0 } }) {
		Bench c = bench(100.0, true);
		REQUIRE(c.sim->world().set_tube_sides(c.tube, 0, end_side) == Refusal::None);
		Circuit circuit = wired(c, 10.0);
		circuit.electrodes[1].side = 1;
		REQUIRE(c.sim->set_circuit(circuit) == Refusal::None);
		REQUIRE(c.sim->split_vessel(c.copper_top, 0.5, true) == Refusal::None); // (its layers divided: the step begun)
		run(c, 120);
		double side_k[2] = {};
		const World &w = c.sim->world();
		for (int32_t k = 0; k < static_cast<int32_t>(w.cell_count()); ++k) {
			const CellMeta &m = w.meta(CellId{ k });
			if (m.share > 0.0) {
				side_k[m.side] += held_mol(c, CellId{ k }, builtin::potassium_ion);
			}
		}
		MESSAGE("the end on side ", int(end_side), ": potassium ", side_k[0], " mol on the left, ", side_k[1], " on the right");
		CHECK(side_k[end_side] > 0.0);
		CHECK(side_k[end_side] > 10.0 * side_k[1 - end_side]);
	}
}
