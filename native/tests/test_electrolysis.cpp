// Electrolysis (GAME_SPEC §9 "Cells and circuits", Stage 139): a bench supply drives a current through a beaker. Two
// copper rods in copper sulfate, the supply's positive on one: at a constant current copper leaves the anode and comes
// out on the cathode mole for mole, Faraday's Q / 2F; what the supply gives is the mains' work, every invariant held.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/circuit.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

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

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Bath {
	CellId room, mains, air, top, anode, cathode;
	std::vector<CellId> layers;
	std::unique_ptr<Simulation> sim;
};

// a 250 mL beaker of 100 g of water with `copper_molal` copper sulfate and `acid_molal` sulfuric acid; two copper rods,
// each with a heat edge to the room and a work edge from the mains
Bath bath(double copper_molal, double acid_molal) {
	World::Builder b(builtin_species());
	Bath out;
	out.room = b.add_reservoir("room", KELVIN);
	out.mains = b.add_reservoir("mains", WORK_KELVIN);
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, KELVIN);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	const double n = P_ATMOSPHERE * 250e-6 / (GAS_CONSTANT * KELVIN);
	b.set_amount(out.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(out.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(out.top, KELVIN);
	CellId over = out.top;
	for (int i = 0; i < 4; ++i) {
		const CellId layer = b.add_layer_cell("layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.layers.push_back(layer);
		over = layer;
	}
	b.set_column(out.top, PI * RADIUS * RADIUS);
	const double water = 100.0 / 18.015;
	b.set_amount(out.layers[0], builtin::water, amount_of(water)).set_temperature(out.layers[0], KELVIN);
	if (copper_molal > 0.0) {
		b.set_amount(out.layers[0], builtin::copper_ion, amount_of(0.1 * copper_molal));
	}
	if (acid_molal > 0.0) {
		b.set_amount(out.layers[0], builtin::hydrogen_ion, amount_of(0.2 * acid_molal));
	}
	b.set_amount(out.layers[0], builtin::sulfate_ion, amount_of(0.1 * (copper_molal + acid_molal)));
	out.anode = b.add_cell("anode");
	b.set_amount(out.anode, builtin::copper, amount_of(0.4)).set_temperature(out.anode, KELVIN);
	out.cathode = b.add_cell("cathode");
	b.set_amount(out.cathode, builtin::copper, amount_of(0.4)).set_temperature(out.cathode, KELVIN);
	for (const CellId rod : { out.anode, out.cathode }) {
		b.add_edge(rod, out.room, PHASES_NONE, 0.01);
		b.add_edge(out.mains, rod, PHASES_NONE, 0.0);
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false); // (run() holds every step to every invariant)
	return out;
}

// the two rods 3 cm apart in the one beaker, a supply of `volts` with its current held under `amps` (terminal 2 its
// positive, on the anode by a lead; 3 its negative, on the cathode)
Circuit supplied(const Bath &c, double volts, double amps) {
	Circuit circuit;
	circuit.electrodes.push_back(Circuit::Electrode{ c.anode, c.top, 0, material_of("copper"), 0.003, 0.005, 0.12 });
	circuit.electrodes.push_back(Circuit::Electrode{ c.cathode, c.top, 0, material_of("copper"), 0.003, 0.005, 0.12 });
	circuit.terminals = 4;
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, 0, 2, 0.017 });
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, 1, 3, 0.017 });
	Circuit::Element supply{ Circuit::Element::Kind::Supply, 2, 3, 0.01 };
	supply.volts = volts;
	supply.amps = amps;
	circuit.elements.push_back(supply);
	circuit.room = c.room;
	circuit.mains = c.mains;
	return circuit;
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

double held_mol(const Bath &c, CellId cell, SpeciesId s) {
	return static_cast<double>(c.sim->world().snapshot_cell(cell).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

// `steps` steps, every invariant held on each; the charge the supply passed (C) and the work it gave (J)
void run(Bath &c, int steps, double &coulombs, double &joules) {
	const std::vector<Reaction> eq = equilibria();
	coulombs = joules = 0.0;
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = c.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
		REQUIRE(c.sim->conducted().size() == 1);
		const Conducted &k = c.sim->conducted()[0];
		for (const Conducted::Interface &i : k.interfaces) {
			if (i.metal == c.cathode) {
				coulombs += static_cast<double>(i.electrons) * MOL_PER_QUANTUM * FARADAY; // (taken in at the cathode: a reduction)
			}
		}
		joules += k.supplied;
	}
}

} // namespace

TEST_CASE("electrolysis: a supply held at 0.2 A between two copper rods in copper sulfate moves copper from the anode to the cathode, Q / 2F, and the mains gives its work (Stage 139)") {
	Bath c = bath(0.5, 0.5);
	REQUIRE(c.sim->set_circuit(supplied(c, 6.0, 0.2)) == Refusal::None);
	const double before_a = held_mol(c, c.anode, builtin::copper), before_c = held_mol(c, c.cathode, builtin::copper);
	double q = 0.0, w = 0.0;
	run(c, 600, q, w);
	const double seconds = 600.0 * c.sim->step_seconds();
	const std::vector<double> &v = c.sim->conducted()[0].volts;
	MESSAGE("over ", seconds, " s: ", q, " C (", q / seconds, " A) at ", v[2] - v[3], " V; the mains gave ", w, " J");
	CHECK(q / seconds == doctest::Approx(0.2).epsilon(0.002)); // (held at its limit: the cell asks far less than 6 V)
	const double gained = held_mol(c, c.cathode, builtin::copper) - before_c, lost = before_a - held_mol(c, c.anode, builtin::copper);
	CHECK(gained == doctest::Approx(q / (2.0 * FARADAY)).epsilon(0.002));
	CHECK(lost == doctest::Approx(gained).epsilon(0.002));
	CHECK(v[2] - v[3] > 0.0);
	CHECK(v[2] - v[3] < 6.0);
	CHECK(w == doctest::Approx(q * (v[2] - v[3])).epsilon(0.05)); // (V Q, the voltage nearly steady)
}

TEST_CASE("electrolysis: a supply set at 0.05 V holds its voltage, and the current is what the cell passes at it (Stage 139)") {
	Bath c = bath(0.5, 0.5);
	REQUIRE(c.sim->set_circuit(supplied(c, 0.05, 3.0)) == Refusal::None);
	double q = 0.0, w = 0.0;
	run(c, 60, q, w);
	const std::vector<double> &v = c.sim->conducted()[0].volts;
	const double amps = q / (60.0 * c.sim->step_seconds());
	MESSAGE("at ", v[2] - v[3], " V it passes ", amps, " A");
	CHECK(v[2] - v[3] == doctest::Approx(0.05).epsilon(0.01)); // (its current far under its limit)
	CHECK(amps > 0.0);
	CHECK(amps < 3.0 * 0.5);
}

TEST_CASE("electrolysis: J4 fires where the mains is booked more work than the supply gave (Stage 139)") {
	Bath c = bath(0.5, 0.5);
	REQUIRE(c.sim->set_circuit(supplied(c, 6.0, 0.2)) == Refusal::None);
	StepTrace trace = c.sim->step();
	REQUIRE(check_all(builtin_species(), trace, equilibria()).empty());
	bool corrupted = false;
	for (LedgerEntry &e : trace.ledger) {
		if (e.kind != LedgerEntry::Kind::Conduct) {
			continue;
		}
		for (Leg &leg : e.legs) {
			if (leg.kind == Leg::Kind::Energy && (leg.a == c.mains || leg.b == c.mains) && !corrupted) {
				leg.energy = Energy{ leg.energy.quanta * 2 };
				corrupted = true;
			}
		}
	}
	REQUIRE(corrupted);
	bool fired = false;
	for (const std::string &v : check_J4(builtin_species(), trace)) {
		fired = fired || v.find("J4") != std::string::npos;
	}
	CHECK(fired);
}
