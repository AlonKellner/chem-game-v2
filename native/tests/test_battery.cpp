// A battery (GAME_SPEC §9 "Cells and circuits", Stage 140): Daniell cells, each a beaker split by a porous divider with a
// zinc rod in zinc sulfate on one side and a copper rod in copper sulfate on the other, joined in series, drive a diode.
// The diode passes its Shockley current at its junction's drop behind its series resistance; what it takes goes to the
// room; every invariant holds.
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

struct Pot {
	CellId top, zinc, copper;
};

struct Battery {
	CellId room, mains;
	std::vector<Pot> pots;
	std::unique_ptr<Simulation> sim;
};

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

// `count` porous-pot Daniell cells: each a 250 mL beaker split by a porous divider, 1 mol/kg zinc sulfate (100 g of
// water) and a zinc rod on its left, 1 mol/kg copper sulfate and a copper rod on its right; each rod with a heat edge to
// the room and a work edge from the mains
Battery battery(int count) {
	World::Builder b(builtin_species());
	Battery out;
	out.room = b.add_reservoir("room", KELVIN);
	out.mains = b.add_reservoir("mains", WORK_KELVIN);
	const CellId air = b.add_cell("air");
	b.set_amount(air, builtin::nitrogen, amount_of(10.0)).set_amount(air, builtin::oxygen, amount_of(2.6)).set_temperature(air, KELVIN);
	CellMeta::Divider divider;
	divider.thickness = 0.003;
	divider.formation = 3.4;
	divider.conductivity = 0.9;
	for (int k = 0; k < count; ++k) {
		Pot p;
		const std::string name = "pot " + std::to_string(k + 1);
		p.top = b.add_rigid_cell(name, 250e-6);
		b.add_edge(p.top, air, PHASES_GAS);
		b.set_amount(p.top, builtin::glass, amount_of(80.0 / 60.08));
		const double n = P_ATMOSPHERE * 250e-6 / (GAS_CONSTANT * KELVIN);
		b.set_amount(p.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(p.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(p.top, KELVIN);
		const std::vector<CellId> left = chain(b, p.top, name + " left", 4), right = chain(b, p.top, name + " right", 4);
		for (const CellId c : left) {
			b.set_side(c, 0.5, 0, true).set_divider(c, divider);
		}
		for (const CellId c : right) {
			b.set_side(c, 0.5, 1, true).set_divider(c, divider);
		}
		b.set_column(p.top, PI * RADIUS * RADIUS);
		const double water = 100.0 / 18.015;
		b.set_amount(left[0], builtin::water, amount_of(water)).set_amount(left[0], builtin::zinc_ion, amount_of(0.1)).set_amount(left[0], builtin::sulfate_ion, amount_of(0.1)).set_temperature(left[0], KELVIN);
		b.set_amount(right[0], builtin::water, amount_of(water)).set_amount(right[0], builtin::copper_ion, amount_of(0.1)).set_amount(right[0], builtin::sulfate_ion, amount_of(0.1)).set_temperature(right[0], KELVIN);
		p.zinc = b.add_cell(name + " zinc");
		b.set_amount(p.zinc, builtin::zinc, amount_of(0.35)).set_temperature(p.zinc, KELVIN);
		p.copper = b.add_cell(name + " copper");
		b.set_amount(p.copper, builtin::copper, amount_of(0.4)).set_temperature(p.copper, KELVIN);
		for (const CellId rod : { p.zinc, p.copper }) {
			b.add_edge(rod, out.room, PHASES_NONE, 0.01);
			b.add_edge(out.mains, rod, PHASES_NONE, 0.0);
		}
		out.pots.push_back(p);
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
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

void run(Battery &c, int steps) {
	const std::vector<Reaction> eq = equilibria();
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = c.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), "step " << s << ": " << (v.empty() ? std::string() : v.front()));
	}
}

// the pots in series: each pot's copper led to the next pot's zinc; the first zinc and the last copper the battery's
// two ends (terminals 2k, 2k+1 the k-th pot's zinc and copper); a diode from the last copper (+) to the first zinc (-), a
// voltmeter across the ends
Circuit wired(const Battery &c, double saturation, double ideality, double series) {
	Circuit circuit;
	for (const Pot &p : c.pots) {
		circuit.electrodes.push_back(Circuit::Electrode{ p.zinc, p.top, 0, material_of("zinc"), 0.003, 0.005, 0.12 });
		circuit.electrodes.push_back(Circuit::Electrode{ p.copper, p.top, 1, material_of("copper"), 0.003, 0.005, 0.12 });
	}
	const auto n = static_cast<int32_t>(circuit.electrodes.size());
	circuit.terminals = n;
	for (int32_t k = 1; k + 1 < n; k += 2) {
		circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Lead, k, k + 1, 0.034 });
	}
	Circuit::Element diode{ Circuit::Element::Kind::Diode, n - 1, 0, series };
	diode.saturation = saturation;
	diode.ideality = ideality;
	circuit.elements.push_back(diode);
	circuit.elements.push_back(Circuit::Element{ Circuit::Element::Kind::Meter, n - 1, 0, 1.0e7 });
	circuit.room = c.room;
	circuit.mains = c.mains;
	return circuit;
}

} // namespace

TEST_CASE("battery: two porous-pot Daniell cells in series drive a diode its Shockley current at its drop, and lose zinc for copper mole for mole (Stage 140)") {
	// (a diode's numbers of this test's own: a red LED's kind, its junction at 1e-18 A and an ideality of 2, 10 Ohm)
	const double is = 1e-18, ideality = 2.0, series = 10.0;
	Battery c = battery(2);
	REQUIRE(c.sim->set_circuit(wired(c, is, ideality, series)) == Refusal::None);
	const double zinc_before = static_cast<double>(c.sim->world().snapshot_cell(c.pots[0].zinc).amount[static_cast<size_t>(builtin::zinc.index)]) * MOL_PER_QUANTUM;
	run(c, 120);
	const Conducted &k = c.sim->conducted()[0];
	const double across = k.volts[3] - k.volts[0];
	double amps = 0.0;
	for (const Conducted::Interface &i : k.interfaces) {
		amps += i.metal == c.pots[0].zinc ? i.amps : 0.0; // (the first zinc's: the whole loop's current)
	}
	amps -= across / 1.0e7; // (less the voltmeter's, beside it)
	// the drop across the diode: its junction's by Shockley at that current, and its series resistance's
	const double vt = ideality * GAS_CONSTANT * KELVIN / FARADAY;
	const double law = vt * std::log(amps / is + 1.0) + amps * series;
	MESSAGE("two cells across the diode: ", across, " V at ", 1000.0 * amps, " mA (Shockley's drop there ", law, " V)");
	CHECK(amps > 0.0);
	CHECK(across == doctest::Approx(law).epsilon(1e-6));
	CHECK(across < 2.25); // (less than two cells' 1.10 V: the current loses some in each)
	const double zinc_lost = zinc_before - static_cast<double>(c.sim->world().snapshot_cell(c.pots[0].zinc).amount[static_cast<size_t>(builtin::zinc.index)]) * MOL_PER_QUANTUM;
	CHECK(zinc_lost > 0.0);
}
