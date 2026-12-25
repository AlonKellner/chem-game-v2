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
// each with a heat edge to the room and a work edge from the mains; `cooled`, W/K, the beaker's own
// heat edge to the room
Bath bath(double copper_molal, double acid_molal, double cooled = 0.0, const std::vector<std::pair<const char *, double>> &more = {}) {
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
	for (const auto &[id, molal] : more) { // (Stage 1445) what else is dissolved, mol/kg
		b.set_amount(out.layers[0], builtin_species().find(id), amount_of(0.1 * molal));
	}
	out.anode = b.add_cell("anode");
	b.set_amount(out.anode, builtin::copper, amount_of(0.4)).set_temperature(out.anode, KELVIN);
	out.cathode = b.add_cell("cathode");
	b.set_amount(out.cathode, builtin::copper, amount_of(0.4)).set_temperature(out.cathode, KELVIN);
	for (const CellId rod : { out.anode, out.cathode }) {
		b.add_edge(rod, out.room, PHASES_NONE, 0.01);
		b.add_edge(out.mains, rod, PHASES_NONE, 0.0);
	}
	if (cooled > 0.0) {
		b.add_edge(out.top, out.room, PHASES_NONE, cooled);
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

namespace {

// the two rods read by a voltmeter alone (terminal 2 on the anode's rod, 3 on the cathode's)
Circuit metered(const Bath &c) {
	Circuit circuit = supplied(c, 0.0, 1.0);
	circuit.elements.back() = Circuit::Element{ Circuit::Element::Kind::Meter, 3, 2, 1.0e7 };
	return circuit;
}

// a couple's interface on a rod of `material` (its first) in `copper_molal` copper sulfate with `acid_molal` sulfuric
// acid, once the solution has come to its equilibria
Conducted::Interface couple(const std::string &material, const std::string &half, double copper_molal, double acid_molal) {
	Bath c = bath(copper_molal, acid_molal);
	Circuit circuit = metered(c);
	for (Circuit::Electrode &rod : circuit.electrodes) {
		rod.material = material_of(material);
	}
	REQUIRE(c.sim->set_circuit(circuit) == Refusal::None);
	double q = 0.0, w = 0.0;
	run(c, 3, q, w);
	for (const Conducted::Interface &i : c.sim->conducted()[0].interfaces) {
		if (builtin_half_reactions()[static_cast<size_t>(i.half)].id() == half) {
			return i;
		}
	}
	FAIL("no couple " << half << " on " << material);
	return Conducted::Interface{};
}

// an interface's Tafel slope (V a decade) on its cathodic way, from its law far from equilibrium
double tafel_mv(const Conducted::Interface &i) {
	const double a = interface_current(i.i0, i.alpha_c, i.alpha_a, NO_LIMIT, NO_LIMIT, i.kelvin, -0.30);
	const double b = interface_current(i.i0, i.alpha_c, i.alpha_a, NO_LIMIT, NO_LIMIT, i.kelvin, -0.40);
	return 1000.0 * 0.10 / std::log10(b / a);
}

} // namespace

TEST_CASE("measured: copper exchanges Mattsson and Bockris's 3.7 mA/cm2 in their acid copper sulfate, and Parsons' 0.2 A/m2 in neutral 1 M copper sulfate, its two paths together (Stage 139)") {
	// Mattsson and Bockris 1959 (Trans. Faraday Soc. 55, 1586): 0.15 N CuSO4 + 1 N H2SO4, 25 C; Parsons 1959 (Tanaka and
	// Tamamushi): 1 M CuSO4
	const Conducted::Interface acid = couple("copper", "copper", 0.075, 0.5);
	const Conducted::Interface neutral = couple("copper", "copper", 1.0, 0.0);
	MESSAGE("acid ", acid.i0, " A/m2, neutral ", neutral.i0, " A/m2");
	CHECK(acid.i0 == doctest::Approx(37.0).epsilon(0.02));
	CHECK(neutral.i0 == doctest::Approx(0.2).epsilon(0.02));
	CHECK(acid.alpha_c == doctest::Approx(0.5));
	CHECK(acid.alpha_a == doctest::Approx(1.5)); // (Cu2+ + e- -> Cu+ slow, then fast: 40 mV anodic, 120 mV cathodic)
}

TEST_CASE("measured: hydrogen comes out on copper at Nomura and Kita's exchange current, log i0 = -5.9 A/cm2, 131 mV a decade, in acid and in neutral sulfate alike (Stage 139)") {
	// Nomura and Kita 1967 (J. Res. Inst. Catalysis Hokkaido Univ. 15, 35): 0.11-4.9 N H2SO4 and 1 N Na2SO4, room temperature
	for (const char *half : { "hydrogen", "water_hydrogen" }) {
		const Conducted::Interface i = couple("copper", half, 0.01, 0.5);
		INFO(half);
		CHECK(std::log10(i.i0 / 1.0e4) == doctest::Approx(-5.9).epsilon(0.01));
		CHECK(tafel_mv(i) == doctest::Approx(131.0).epsilon(0.03));
	}
}

TEST_CASE("measured: hydrogen comes out on graphite at Despic's exchange current, about 1e-8 A/cm2 at pH 1.5, first order in H+, 120 mV a decade (Stage 139)") {
	// Despic, Drazic, Savic-Maglic and Atanasoski 1972 (Croat. Chem. Acta 44, 79): pyrolytic graphite, Na2SO4 + H2SO4,
	// pH 1.1-2: 0.2e-8 (basal) to 2.5e-8 A/cm2 (edge), the order in H+ one, 2RT/F a decade
	const Conducted::Interface strong = couple("graphite", "hydrogen", 0.01, 0.5);
	const Conducted::Interface weak = couple("graphite", "hydrogen", 0.01, 0.05);
	MESSAGE("in 0.5 M acid ", strong.i0, " A/m2, in 0.05 M ", weak.i0, " A/m2");
	CHECK(tafel_mv(strong) == doctest::Approx(118.3).epsilon(0.03));
	CHECK(strong.i0 / weak.i0 == doctest::Approx(10.0).epsilon(0.25)); // (first order in H+: the acid's own speciation aside)
	CHECK(strong.i0 > 0.2e-8 * 1.0e4);
}

// (Stage 1445) the limits of two couples on one rod, `over` to `under`, against the law's (n / |nu|) c D^(1 - p): the
// same rod, height, field and contrast, so Sh = a (Sc Gr)^p differs by D^(-p) alone
// (`layer`: the liquid as the circuit's step met it, read before that step: the step's own reactions move it after)
double limits_ratio_by_law(const CellState &layer, const Conducted::Interface &at, const char *over, int over_per_n, const char *under, int under_per_n) {
	const SpeciesTable &table = builtin_species();
	const double p = table.electrodes().convection().power;
	const auto term = [&](const char *id) {
		const SpeciesId s = table.find(id);
		return molality(table, layer, s) * std::pow(ion_diffusion(table, static_cast<size_t>(table.species(s).ions[0].ion), at.kelvin), 1.0 - p);
	};
	return term(over) / static_cast<double>(over_per_n) / (term(under) / static_cast<double>(under_per_n));
}

const Conducted::Interface &interface_of(const Bath &c, const std::string &half) {
	for (const Conducted::Interface &i : c.sim->conducted()[0].interfaces) {
		if (builtin_half_reactions()[static_cast<size_t>(i.half)].id() == half && i.metal == c.cathode) {
			return i;
		}
	}
	FAIL("no couple " << half);
	return c.sim->conducted()[0].interfaces.front();
}

TEST_CASE("circuit: an ion's limiting current is n F D c Sh / (|nu| h), its own coefficient under its electrons: two hydrogen ions a molecule, three iodides a triiodide (Stage 1445)") {
	// i_L is the ion's flux to the rod, D c Sh / h mol/(m2 s), times the charge an ion carries through the couple,
	// n F / |nu|: 2 H+ + 2 e- -> H2 takes F a hydrogen ion (not 2 F), 3 I- -> I3- + 2 e- gives 2 F / 3 an iodide (not
	// 2 F); Cu2+ + 2 e- and I3- + 2 e-, one ion a couple, carry 2 F (Faraday's law at the surface: an ion's flux is
	// its coefficient's share of the electrons', N_i / nu_i = i / (n F))
	{
		Bath c = bath(0.1, 0.5);
		REQUIRE(c.sim->set_circuit(metered(c)) == Refusal::None);
		double q = 0.0, w = 0.0;
		run(c, 2, q, w);
		const CellState met = c.sim->world().snapshot_cell(interface_of(c, "copper").liquid);
		run(c, 1, q, w);
		const Conducted::Interface &copper = interface_of(c, "copper"), &hydrogen = interface_of(c, "hydrogen");
		const double law = limits_ratio_by_law(met, copper, "hydrogen_ion", 2, "copper_ion", 1); // (each over n = 2)
		MESSAGE("hydrogen's limit ", hydrogen.limit, " A/m2, copper's ", copper.limit, ": ", hydrogen.limit / copper.limit, " against the law's ", law);
		CHECK(hydrogen.limit / copper.limit == doctest::Approx(law).epsilon(1e-9));
	}
	{
		Bath c = bath(0.0, 0.0, 0.0, { { "potassium_ion", 0.5 }, { "iodide_ion", 0.45 }, { "triiodide_ion", 0.05 } });
		Circuit circuit = metered(c);
		for (Circuit::Electrode &rod : circuit.electrodes) {
			rod.material = material_of("graphite");
		}
		REQUIRE(c.sim->set_circuit(circuit) == Refusal::None);
		double q = 0.0, w = 0.0;
		run(c, 2, q, w);
		const CellState met = c.sim->world().snapshot_cell(interface_of(c, "iodine").liquid);
		run(c, 1, q, w);
		const Conducted::Interface &iodine = interface_of(c, "iodine");
		const double law = limits_ratio_by_law(met, iodine, "iodide_ion", 3, "triiodide_ion", 1); // (the anodic way's over the cathodic's)
		MESSAGE("iodide's limit ", iodine.limit_a, " A/m2, triiodide's ", iodine.limit, ": ", iodine.limit_a / iodine.limit, " against the law's ", law);
		CHECK(iodine.limit_a / iodine.limit == doctest::Approx(law).epsilon(1e-9));
	}
}

TEST_CASE("measured: graphite has JANAF's heat capacity and entropy at 25 C, and is the reference state of carbon (Stage 139)") {
	// NIST-JANAF table C-002, C(ref): Cp 8.517, S 5.740 J/(mol K), dfH 0
	const SpeciesDef &g = builtin_species().species(builtin_species().find("graphite"));
	CHECK(g.cp == doctest::Approx(8.517));
	CHECK(g.s0 == doctest::Approx(5.740));
	CHECK(g.hf == 0.0);
}

TEST_CASE("measured: copper plated from an acid sulfate bath at under 0.01 A/cm2 comes out within Richards, Collins and Heimrod's coulometer, -0.21 % to +0.02 % of Faraday's (Stage 139)") {
	// Richards, Collins and Heimrod 1899 (Proc. Am. Acad. Arts Sci. 35, 123): 100 g/L CuSO4.5H2O, acidified; plates of 25
	// to 50 cm2 at 0.12 A, under 0.01 A/cm2. Here two copper rods of 1 cm radius, their 2.5 cm in the bath some 15 cm2
	Bath c = bath(0.4, 0.1);
	Circuit circuit = supplied(c, 6.0, 0.12);
	for (Circuit::Electrode &rod : circuit.electrodes) {
		rod.radius = 0.01;
	}
	REQUIRE(c.sim->set_circuit(circuit) == Refusal::None);
	const double before = held_mol(c, c.cathode, builtin::copper);
	double q = 0.0, w = 0.0;
	run(c, 600, q, w);
	const double plated = held_mol(c, c.cathode, builtin::copper) - before;
	double density = 0.0;
	for (const Conducted::Interface &i : c.sim->conducted()[0].interfaces) {
		if (i.metal == c.cathode) {
			density += std::abs(i.amps) / i.area;
		}
	}
	const double share = plated / (q / (2.0 * FARADAY));
	MESSAGE(q, " C at ", density, " A/m2 plated ", 100.0 * share, " % of Faraday's");
	CHECK(density < 100.0);
	CHECK(share > 1.0 - 0.0021);
	CHECK(share < 1.0 + 0.0002 + 1e-6);
}

TEST_CASE("electrolysis: the heat a current gives a liquid is conducted on in the same step, from the temperature it brought it to (Stage 1016)") {
	// a beaker with a heat edge to the room so good that a step leaves it at the room's temperature; settled first (its
	// ions pair: 1.4 K alone), then one step at 0.2 A: copper goes from rod to rod, so what the current gives the liquid is heat
	// alone (past copper's limit, at 5 A, hydrogen comes and holds some 7 % of it)
	Bath c = bath(0.5, 0.5, 1e7);
	for (int s = 0; s < 60; ++s) {
		c.sim->step();
	}
	double q = 0.0, w = 0.0, before = 0.0;
	REQUIRE(c.sim->temperature(c.top, before)); // (one uniform liquid: it stands in the beaker's own cell)
	REQUIRE(before == doctest::Approx(KELVIN).epsilon(1e-9));
	REQUIRE(c.sim->set_circuit(supplied(c, 6.0, 0.2)) == Refusal::None);
	run(c, 1, q, w);
	// (what the edge carried: the liquid's ions settle after the heat, so its temperature after the step is not of this alone)
	double carried = 0.0;
	const std::span<const Edge> edges = c.sim->world().edges();
	for (size_t e = 0; e < edges.size(); ++e) {
		if (edges[e].a == c.top && edges[e].b == c.room) {
			carried += static_cast<double>(c.sim->flows().energy[e * PROCESSES + static_cast<size_t>(Process::Heat)]) * JOULE_PER_QUANTUM;
		}
	}
	const double given = w - c.sim->conducted()[0].loads; // J: the leads' share is the room's
	MESSAGE("the current gave the liquid ", given, " J; the step's conduction took ", carried, " J of it to the room");
	REQUIRE(given > 1e-4);
	CHECK(carried == doctest::Approx(given).epsilon(0.01));
}
