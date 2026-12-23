// Cells and circuits (GAME_SPEC §9, Stage 110): a Daniell cell in one beaker split by a porous divider, a zinc rod in
// zinc sulfate on one side and a copper rod in copper sulfate on the other. Read by a voltmeter it stands at its two
// halves' equilibrium potentials' difference; joined through a resistor the zinc dissolves and the copper comes out,
// the current carried across the divider by the solution's own ions, every cell neutral and every invariant held.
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

struct Cell {
	CellId room, air, top, zinc, copper;
	std::vector<CellId> left, right;
	bool swapped = false; // the zinc rod in the copper's side, the copper's in the zinc's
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

// a 250 mL beaker split by a porous divider: zinc sulfate on its left, copper sulfate on its right, `molal` each, 100 g
// of water a side; a zinc rod and a copper rod, each with a heat edge to the room
Cell daniell(double zinc_molal, double copper_molal, double kelvin = KELVIN, bool swapped = false) {
	World::Builder b(builtin_species());
	Cell out;
	out.room = b.add_reservoir("room", KELVIN);
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, KELVIN);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	const double n = P_ATMOSPHERE * 250e-6 / (GAS_CONSTANT * KELVIN);
	b.set_amount(out.top, builtin::nitrogen, amount_of(0.79 * n)).set_amount(out.top, builtin::oxygen, amount_of(0.21 * n)).set_temperature(out.top, KELVIN);
	out.left = chain(b, out.top, "left", 4);
	out.right = chain(b, out.top, "right", 4);
	CellMeta::Divider divider;
	divider.thickness = 0.003;
	divider.formation = 3.4;
	divider.conductivity = 0.9;
	for (const CellId c : out.left) {
		b.set_side(c, 0.5, 0, true).set_divider(c, divider);
	}
	for (const CellId c : out.right) {
		b.set_side(c, 0.5, 1, true).set_divider(c, divider);
	}
	b.set_column(out.top, PI * RADIUS * RADIUS);
	const double water = 100.0 / 18.015;
	b.set_amount(out.left[0], builtin::water, amount_of(water)).set_amount(out.left[0], builtin::zinc_ion, amount_of(0.1 * zinc_molal));
	b.set_amount(out.left[0], builtin::sulfate_ion, amount_of(0.1 * zinc_molal)).set_temperature(out.left[0], kelvin);
	b.set_amount(out.right[0], builtin::water, amount_of(water)).set_amount(out.right[0], builtin::copper_ion, amount_of(0.1 * copper_molal));
	b.set_amount(out.right[0], builtin::sulfate_ion, amount_of(0.1 * copper_molal)).set_temperature(out.right[0], kelvin);
	out.zinc = b.add_cell("zinc rod");
	b.set_amount(out.zinc, builtin::zinc, amount_of(0.35)).set_temperature(out.zinc, kelvin);
	out.copper = b.add_cell("copper rod");
	b.set_amount(out.copper, builtin::copper, amount_of(0.4)).set_temperature(out.copper, kelvin);
	b.add_edge(out.zinc, out.room, PHASES_NONE, 0.01);
	b.add_edge(out.copper, out.room, PHASES_NONE, 0.01);
	out.swapped = swapped;
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false); // (run() holds every step to every invariant)
	return out;
}

// the two rods in their sides, a voltmeter of 10 MOhm between them (terminal 2 its com on the zinc, 3 its v on the
// copper, by two leads), and `load` ohms across them (none: 0)
Circuit wired(const Cell &c, double load) {
	Circuit circuit;
	circuit.electrodes.push_back(Circuit::Electrode{ c.zinc, c.top, static_cast<uint8_t>(c.swapped ? 1 : 0), material_of("zinc"), 0.003, 0.005, 0.12 });
	circuit.electrodes.push_back(Circuit::Electrode{ c.copper, c.top, static_cast<uint8_t>(c.swapped ? 0 : 1), material_of("copper"), 0.003, 0.005, 0.12 });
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

std::vector<Reaction> equilibria() {
	std::vector<Reaction> out;
	for (const Reaction &r : builtin_reactions()) {
		if (r.kinetics().law == Kinetics::Law::Equilibrium) {
			out.push_back(r);
		}
	}
	return out;
}

void run(Cell &c, int steps) {
	const std::vector<Reaction> eq = equilibria();
	for (int s = 0; s < steps; ++s) {
		const StepTrace trace = c.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), (v.empty() ? std::string() : v.front()));
	}
}

double meter_volts(const Cell &c) {
	REQUIRE(c.sim->conducted().size() == 1);
	const std::vector<double> &v = c.sim->conducted()[0].volts;
	REQUIRE(v.size() == 4);
	return v[3] - v[2];
}

// (Stage 139) the interface of a metal's own couple (its rod carries others: hydrogen's)
// a couple at its rod's largest face: the layer its side's solution is (Stage 704: what levels the two sides lands as a
// thin layer of its own where its density belongs, and the rod meets it too)
const Conducted::Interface &metal_couple(const Conducted &k, const std::string &half) {
	const Conducted::Interface *most = nullptr;
	for (const Conducted::Interface &i : k.interfaces) {
		if (builtin_half_reactions()[static_cast<size_t>(i.half)].id() == half && (most == nullptr || i.area > most->area)) {
			most = &i;
		}
	}
	if (most == nullptr) {
		FAIL("no couple " << half);
		return k.interfaces.front();
	}
	return *most;
}

double held_mol(const Cell &c, CellId cell, SpeciesId s) {
	return static_cast<double>(c.sim->world().snapshot_cell(cell).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

} // namespace

TEST_CASE("circuit: a Daniell cell read by a voltmeter stands at its halves' potentials' difference, 1.1 V (Stage 110)") {
	Cell c = daniell(1.0, 1.0);
	REQUIRE(c.sim->set_circuit(wired(c, 0.0)) == Refusal::None);
	run(c, 5);
	const double volts = meter_volts(c);
	MESSAGE("the voltmeter reads ", volts, " V");
	CHECK(volts > 1.05);
	CHECK(volts < 1.15);
	// a voltmeter's current changes nothing a balance sees
	CHECK(held_mol(c, c.zinc, builtin::zinc) == doctest::Approx(0.35).epsilon(1e-9));
}

TEST_CASE("circuit: joined through a resistor, zinc dissolves and copper comes out mole for mole, the ions carrying it across the divider (Stage 110)") {
	Cell c = daniell(1.0, 1.0);
	REQUIRE(c.sim->set_circuit(wired(c, 10.0)) == Refusal::None);
	run(c, 240);
	const double zinc_lost = 0.35 - held_mol(c, c.zinc, builtin::zinc);
	const double copper_gained = held_mol(c, c.copper, builtin::copper) - 0.4;
	MESSAGE("zinc lost ", zinc_lost, " mol, copper gained ", copper_gained, " mol; ", c.sim->conducted()[0].segments.size(), " segments");
	CHECK(zinc_lost > 0.0);
	CHECK(copper_gained == doctest::Approx(zinc_lost).epsilon(1e-6));
	const Conducted &k = c.sim->conducted()[0];
	for (const Conducted::Interface &i : k.interfaces) {
		MESSAGE("interface ", i.electrode, ": ", i.amps, " A, eta ", i.eta, " V, e_eq ", i.e_eq, " V, i0 ", i.i0, ", limit ", i.limit, " A/m2, area ", i.area, " m2, access ", i.ohms, " ohm");
	}
	for (const Conducted::Segment &s : k.segments) {
		MESSAGE("segment: ", s.amps, " A, ", s.ohms, " ohm, emf ", s.emf, " V");
	}
	const double volts = meter_volts(c);
	MESSAGE("the voltmeter reads ", volts, " V under load");
	CHECK(volts < 1.1);
	CHECK(volts > 0.0);
}

// ---- the data, held to its sources at their own conditions (docs/DATA_SOURCES.md, "Cells and circuits (Stage 110)")

TEST_CASE("measured: zinc sulfate's mean activity coefficient is the CRC's, through Pitzer and Mayorga's parameters (Stage 110)") {
	// the CRC's 25 C values (as the Tsinghua table reproduces them): 0.150, 0.104, 0.063, 0.044 at 0.1, 0.2, 0.5, 1.0;
	// Pitzer and Mayorga 1974, Table I (LBL-2282): beta0 0.1949, beta1 2.883, beta2 -32.81, C-phi 0.0290; their own fit
	// (of the osmotic coefficient, sigma 0.004) runs 6 to 8 % above the CRC's in gamma, as nickel's 3 %. a = (m gamma)^2
	for (const auto [m, gamma] : { std::pair{ 0.1, 0.150 }, std::pair{ 0.2, 0.104 }, std::pair{ 0.5, 0.063 }, std::pair{ 1.0, 0.044 } }) {
		CellState c{ std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0), 0,
			std::vector<int64_t>(static_cast<size_t>(builtin_species().species_count()), 0) };
		c.amount[static_cast<size_t>(builtin::water.index)] = amount_of(1.0 / 0.018015).quanta;
		put_amount(builtin_species(), c, builtin::zinc_sulfate_aq, amount_of(m).quanta); // as its ions (Stage 63)
		const double model = std::sqrt(activity(builtin_species(), c, builtin::zinc_sulfate_aq)) / m;
		INFO(m << " mol/kg: " << model << " against " << gamma);
		CHECK(std::abs(model / gamma - 1.0) < 0.08);
	}
}

TEST_CASE("measured: a Daniell cell of 1 mol/kg sulfates reads Buckbee, Surdzial and Metz's 1.0913 V at 25 C, within its junction's 10 mV (Stage 110)") {
	// Proc. Indiana Acad. Sci. 79, 123 (1969): Zn | ZnSO4 (1 m) || CuSO4 (1 M) | Cu, a KCl bridge, a 10 MOhm voltmeter;
	// they put their ~9 mV under the thermodynamic 1.100 V on the junction. The model has none at a divider of alike
	// sulfates (its diffusion potential some microvolts)
	Cell c = daniell(1.0, 1.0);
	REQUIRE(c.sim->set_circuit(wired(c, 0.0)) == Refusal::None);
	run(c, 2);
	const double volts = meter_volts(c);
	MESSAGE("the model's Daniell cell reads ", volts, " V");
	CHECK(std::abs(volts - 1.0913) < 0.010);
	// each half on the hydrogen scale: E0 (Zn -0.762, Cu 0.340, from the tables' ions) and Nernst's term in the model's
	// own activity, 1 mol/kg at gamma about 0.044
	const Conducted &k = c.sim->conducted()[0];
	const double nernst = GAS_CONSTANT * KELVIN / (2.0 * FARADAY) * std::log(0.044);
	CHECK(std::abs(metal_couple(k, "zinc").e_eq - (-0.762 + nernst)) < 0.005);
	CHECK(std::abs(metal_couple(k, "copper").e_eq - (0.340 + nernst)) < 0.005);
}

TEST_CASE("measured: zinc and copper in their 1 M sulfates exchange Parsons' current, log i0 = -4.7 A/cm2, by Butler and Volmer's law with a transfer coefficient of one half (Stage 110)") {
	// Tanaka and Tamamushi 1964 (pp. 974, 983): Cu in 1 M CuSO4 and Zn in 1 M ZnSO4, room temperature, alpha 0.5, log i0
	// = -4.7 A/cm2 (0.2 A/m2); their eq. (12): i0 goes as the metal ion's concentration to 1 - alpha
	for (const double molal : { 1.0, 0.25 }) {
		Cell c = daniell(molal, molal);
		REQUIRE(c.sim->set_circuit(wired(c, 10.0)) == Refusal::None);
		run(c, 3);
		const Conducted &k = c.sim->conducted()[0];
		for (const char *metal : { "zinc", "copper" }) {
			const Conducted::Interface &i = metal_couple(k, metal);
			INFO(molal << " mol/kg, " << metal << ": i0 " << i.i0 << " A/m2, eta " << i.eta << " V, " << i.amps << " A");
			// (Stage 139: copper's the sum of Parsons' path and Mattsson and Bockris's in acid, met at Parsons' 1 M; at a
			// quarter of it its acid path, by the solution's own hydrogen ion, some percent)
			CHECK(i.i0 == doctest::Approx(0.2 * std::sqrt(molal)).epsilon(molal == 1.0 || std::string(metal) == "zinc" ? 0.02 : 0.15));
			// the current is Butler and Volmer's, its cathodic part capped by the ion's transport (the limit):
			// i0 (e^(aa f eta) - e^(-ac f eta)) / (1 + i0 / i_L e^(-ac f eta)) (Stage 139: copper's anodic 1.5)
			const double f = FARADAY / (GAS_CONSTANT * KELVIN);
			const double ea = std::exp(i.alpha_a * f * i.eta), ec = std::exp(-i.alpha_c * f * i.eta);
			CHECK(i.amps / i.area == doctest::Approx(i.i0 * (ea - ec) / (1.0 + i.i0 / i.limit * ec)).epsilon(0.01));
		}
	}
}

TEST_CASE("measured: the limiting current at a vertical rod is Wilke, Eisenberg and Tobias's free convection, about the 5/4 power of the concentration (Stage 110)") {
	// Nu = 0.66 (Sc Gr)^(1/4) (J. Electrochem. Soc. 100, 513, 1953, as Fenech and Tobias quote it): at a tenfold
	// concentration the limit some 10^(5/4) times; at 0.1 mol/kg within the 0.4 to 108 mA/cm2 they measured
	double limit[2] = {};
	int n = 0;
	for (const double molal : { 0.1, 1.0 }) {
		Cell c = daniell(molal, molal);
		REQUIRE(c.sim->set_circuit(wired(c, 0.0)) == Refusal::None);
		run(c, 1);
		limit[n++] = metal_couple(c.sim->conducted()[0], "copper").limit; // the copper's (a reduction's limit)
	}
	MESSAGE("copper's limit: ", limit[0], " A/m2 at 0.1 mol/kg, ", limit[1], " at 1");
	CHECK(limit[1] / limit[0] == doctest::Approx(std::pow(10.0, 1.25)).epsilon(0.15));
	CHECK(limit[0] > 4.0);
	CHECK(limit[0] < 1080.0);
}

// ---- J1 to J4 (GAME_SPEC §18) fire on a corrupted trace of a Daniell cell under load

namespace {

bool fires(const Violations &v, const char *id) {
	for (const std::string &m : v) {
		if (m.rfind(id, 0) == 0) {
			return true;
		}
	}
	return false;
}

LedgerEntry &conduct_of(StepTrace &t) {
	for (LedgerEntry &e : t.ledger) {
		if (e.kind == LedgerEntry::Kind::Conduct) {
			return e;
		}
	}
	FAIL("no circuit entry");
	return t.ledger.front();
}

} // namespace

TEST_CASE("invariants: J1 to J4 hold over a loaded Daniell cell and each fires on a corrupted trace (Stage 110)") {
	Cell c = daniell(1.0, 1.0);
	REQUIRE(c.sim->set_circuit(wired(c, 10.0)) == Refusal::None);
	run(c, 3);
	const StepTrace clean = c.sim->step();
	REQUIRE(check_all(builtin_species(), clean, equilibria()).empty());
	REQUIRE(clean.conducted.size() == 1);
	SUBCASE("J1: a leg doubled") {
		StepTrace t = clean;
		LedgerEntry &e = conduct_of(t);
		for (const Leg &leg : e.legs) {
			if (leg.kind == Leg::Kind::Migration) {
				e.legs.push_back(leg);
				break;
			}
		}
		CHECK(fires(check_J1(builtin_species(), t), "J1"));
	}
	SUBCASE("J1: a migration short by one quantum") {
		StepTrace t = clean;
		for (Leg &leg : conduct_of(t).legs) {
			if (leg.kind == Leg::Kind::Migration) {
				leg.liquid.front().amount.quanta -= 1;
				break;
			}
		}
		CHECK(fires(check_J1(builtin_species(), t), "J1"));
	}
	SUBCASE("J1: an atom from nowhere") {
		StepTrace t = clean;
		for (Leg &leg : conduct_of(t).legs) {
			if (leg.kind == Leg::Kind::Electrode) {
				leg.metal.front().amount.quanta += 1;
				break;
			}
		}
		CHECK(fires(check_J1(builtin_species(), t), "J1"));
	}
	SUBCASE("J1: a record that moved what the ledger does not have") {
		StepTrace t = clean;
		for (size_t i = 0; i < t.ledger.size(); ++i) {
			if (t.ledger[i].kind == LedgerEntry::Kind::Conduct) {
				t.ledger.erase(t.ledger.begin() + static_cast<std::ptrdiff_t>(i));
				break;
			}
		}
		CHECK(fires(check_J1(builtin_species(), t), "J1"));
	}
	SUBCASE("J2: an interface reversed") {
		StepTrace t = clean;
		t.conducted[0].interfaces[0].amps = -t.conducted[0].interfaces[0].amps;
		CHECK(fires(check_J2(builtin_species(), t), "J2"));
	}
	SUBCASE("J2: a load that gives energy") {
		StepTrace t = clean;
		t.conducted[0].loads = -1.0;
		CHECK(fires(check_J2(builtin_species(), t), "J2"));
	}
	SUBCASE("J3: an exchange current ten times its data's") {
		StepTrace t = clean;
		t.conducted[0].interfaces[1].i0 *= 10.0;
		CHECK(fires(check_J3(builtin_species(), t), "J3"));
	}
	SUBCASE("J3: a segment's current off Ohm's") {
		StepTrace t = clean;
		t.conducted[0].segments[0].ohms *= 2.0;
		CHECK(fires(check_J3(builtin_species(), t), "J3"));
	}
	SUBCASE("J3: an ion's share not its transport number's") {
		StepTrace t = clean;
		bool done = false;
		for (Leg &leg : conduct_of(t).legs) {
			// one cation's quanta given to another of its charge, or the leg's ions scaled up and down by a tenth
			if (leg.kind == Leg::Kind::Migration && leg.liquid.size() >= 2 && leg.liquid[0].amount.quanta > 10) {
				const int64_t move = leg.liquid[0].amount.quanta / 4;
				leg.liquid[0].amount.quanta -= move;
				leg.liquid[1].amount.quanta += move;
				done = true;
				break;
			}
		}
		if (!done) {
			for (Leg &leg : conduct_of(t).legs) {
				if (leg.kind == Leg::Kind::Migration && leg.liquid.front().amount.quanta > 10) {
					leg.liquid.front().amount.quanta = leg.liquid.front().amount.quanta * 3 / 2;
					break;
				}
			}
		}
		CHECK(fires(check_J3(builtin_species(), t), "J3"));
	}
	SUBCASE("J4: heat in the wrong cell") {
		StepTrace t = clean;
		// a joule more to one energy leg's cell, a joule less to another's: the world's total unchanged
		int moved = 0;
		for (Leg &leg : conduct_of(t).legs) {
			if (leg.kind == Leg::Kind::Energy && moved < 2) {
				leg.energy.quanta += moved == 0 ? 1000000 : -1000000;
				++moved;
			}
		}
		REQUIRE(moved == 2);
		CHECK(fires(check_J4(builtin_species(), t), "J4"));
	}
	SUBCASE("J4: the work doubled") {
		StepTrace t = clean;
		t.conducted[0].loads *= 2.0;
		CHECK(fires(check_J4(builtin_species(), t), "J4"));
	}
}

TEST_CASE("circuit: random Daniell cells, loaded and open, warm and cool, their rods in their own solutions or the other's, hold every invariant every step (Stage 110)") {
	uint64_t seed = 110;
	const auto next = [&] {
		seed = seed * 6364136223846793005ULL + 1442695040888963407ULL;
		return static_cast<double>(seed >> 11) / 9007199254740992.0;
	};
	for (int world = 0; world < 8; ++world) {
		const double zinc = 0.01 * std::pow(200.0, next()), copper = 0.01 * std::pow(200.0, next()); // 0.01 to 2 mol/kg
		const double kelvin = 283.15 + 40.0 * next();
		const bool swapped = next() < 0.25;
		const double loads[] = { 0.0, 1.0, 10.0, 1000.0 };
		const double load = loads[static_cast<size_t>(next() * 4.0) % 4];
		INFO("world " << world << ": zinc sulfate " << zinc << ", copper sulfate " << copper << " mol/kg, " << kelvin << " K, load " << load << (swapped ? ", rods swapped" : ""));
		Cell c = daniell(zinc, copper, kelvin, swapped);
		REQUIRE(c.sim->set_circuit(wired(c, load)) == Refusal::None);
		run(c, 90);
		const double volts = meter_volts(c);
		CHECK(std::isfinite(volts));
		CHECK(std::abs(volts) < 1.3);
	}
}
