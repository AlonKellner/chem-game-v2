// Gas exchanged by diffusion at an open mouth (GAME_SPEC §6, Stage 50): each gas down its mole fraction's difference
// at its own diffusion in air (docs/DATA_SOURCES.md, "Gases' diffusion in air (Stage 50)"), held to the closed forms of
// a two-cell relaxation and of Stefan's evaporation; E1.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "tables.hpp"

#include <doctest/doctest.h>

#include <array>
#include <cmath>
#include <vector>

using namespace chem;

namespace {

constexpr double FLASK = 250e-6; // m^3
constexpr double MOUTH = 1.0e-2; // m: the exchange's area over length (a mouth of 3 cm^2 over 3 cm)

Amount mol(double n) {
	bool ok = false;
	const Amount a = amount_from_mol(n, ok);
	REQUIRE(ok);
	return a;
}

double fills(double volume, double kelvin) {
	return P_ATMOSPHERE * volume / (GAS_CONSTANT * kelvin);
}

double mol_of(const World &w, CellId c, SpeciesId s) {
	return w.amount(c, s).mol();
}

double gas_mol(const World &world, CellId cell) {
	double total = 0.0;
	for (int s = 0; s < world.species().species_count(); ++s) {
		if (world.species().species(SpeciesId{ s }).phase == Phase::Gas) {
			total += world.amount(cell, SpeciesId{ s }).mol();
		}
	}
	return total;
}

// A flask open to the room's air through a mouth that exchanges gas, both held at 20 C; `co2` mol of carbon dioxide
// in the flask's air, `water` mol of liquid water at its floor
struct Open {
	CellId flask, air;
	EdgeId mouth;
	Simulation sim;
};
Open open_flask(double co2, double water) {
	World::Builder b(builtin_species());
	const CellId flask = b.add_rigid_cell("flask", FLASK);
	const CellId air = b.add_cell("air");
	const CellId room = b.add_reservoir("room", 293.15);
	const EdgeId mouth = b.add_edge(flask, air, PHASES_GAS);
	b.add_edge(flask, room, PHASES_NONE, 1000.0); // held at the room's temperature
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	const double condensed = water * 18.015 / 0.997048 * 1e-6, gas = fills(FLASK - condensed, 293.15) - co2;
	b.set_amount(flask, builtin::nitrogen, mol(0.79 * gas)).set_amount(flask, builtin::oxygen, mol(0.21 * gas));
	if (co2 > 0.0) {
		b.set_amount(flask, builtin::carbon_dioxide, mol(co2));
	}
	if (water > 0.0) {
		b.set_amount(flask, builtin::water, mol(water));
	}
	b.set_amount(flask, builtin::glass, mol(1.0)).set_temperature(flask, 293.15);
	b.set_amount(air, builtin::nitrogen, mol(79.0)).set_amount(air, builtin::oxygen, mol(21.0)).set_temperature(air, 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	REQUIRE(world->set_exchange(mouth, MOUTH) == Refusal::None);
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	return Open{ flask, air, mouth, std::move(sim) };
}

} // namespace

TEST_CASE("measured: gases diffuse in air at NIST's and Incropera's coefficients (Stage 50)") {
	const SpeciesTable &t = builtin_species();
	// at 298.15 K and 1 atm: water in nitrogen 0.254 cm^2/s (NIST TN 2279), carbon dioxide and oxygen in air 0.160 and
	// 0.21 (Incropera's Table A.8), nitrogen as oxygen's partner in air 0.21
	CHECK(gas_diffusion(t, builtin::steam, 298.15) == doctest::Approx(0.254e-4).epsilon(1e-12));
	CHECK(gas_diffusion(t, builtin::carbon_dioxide, 298.15) == doctest::Approx(0.160e-4).epsilon(1e-12));
	CHECK(gas_diffusion(t, builtin::oxygen, 298.15) == doctest::Approx(0.21e-4).epsilon(1e-12));
	CHECK(gas_diffusion(t, builtin::nitrogen, 298.15) == doctest::Approx(0.21e-4).epsilon(1e-12));
	// (Stage 64) ammonia in air, Tang, Cox and Kalberer 2014's 176 Torr cm^2/s at 296 K, by Weissman's power 1.78
	CHECK(gas_diffusion(t, builtin::ammonia, 296.0) == doctest::Approx(176.0 / 760.0 * 1e-4).epsilon(1e-4));
	// (Stage 800) sulfur dioxide in air, their 94 Torr cm^2/s at 296 K (Andrew's and Fish and Durham's mean), by Fuller's
	// power 1.75
	CHECK(gas_diffusion(t, builtin::sulfur_dioxide, 296.0) == doctest::Approx(94.0 / 760.0 * 1e-4).epsilon(1e-4));
	CHECK(gas_diffusion(t, builtin::water, 298.15) == 0.0); // a liquid
	CHECK(gas_diffusion(t, builtin::glass, 298.15) == 0.0);
	// water's in NIST's own form, ln D = -10.324 - 84.181 / T + 1.620 ln T (Stage 129: a power of the temperature
	// alone, 1.87, was 1.35 % off at 450 K): its shape to 1e-9 over its range, the table's 0.254 at 298 K being 0.58 %
	// over the fit's own 0.2525 there (both within NIST's 2-3 %)
	const auto nist = [](double kelvin) { return std::exp(-10.324 - 84.181 / kelvin + 1.620 * std::log(kelvin)) * 1e-4; };
	for (double kelvin = 160.0; kelvin <= 2000.0; kelvin += 40.0) {
		CAPTURE(kelvin);
		CHECK(gas_diffusion(t, builtin::steam, kelvin) / gas_diffusion(t, builtin::steam, 298.15) == doctest::Approx(nist(kelvin) / nist(298.15)).epsilon(1e-9));
		CHECK(gas_diffusion(t, builtin::steam, kelvin) == doctest::Approx(nist(kelvin)).epsilon(0.006));
	}
}

TEST_CASE("exchange: a flask's carbon dioxide leaves through its mouth at the two cells' relaxation (Stage 50)") {
	Open o = open_flask(0.004, 0.0);
	const World &w = o.sim.world();
	const Totals genesis = totals(builtin_species(), w.snapshot());
	const double x0 = mol_of(w, o.flask, builtin::carbon_dioxide) / gas_mol(w, o.flask);
	// the fraction's difference decays as exp(-D c G (1/Na + 1/Nb) t)
	const double d = gas_diffusion(builtin_species(), builtin::carbon_dioxide, 293.15), c = P_ATMOSPHERE / (GAS_CONSTANT * 293.15);
	const double rate = d * c * MOUTH * (1.0 / gas_mol(w, o.flask) + 1.0 / gas_mol(w, o.air));
	const double seconds = 120.0;
	for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
		o.sim.step();
	}
	const double xf = mol_of(w, o.flask, builtin::carbon_dioxide) / gas_mol(w, o.flask), xa = mol_of(w, o.air, builtin::carbon_dioxide) / gas_mol(w, o.air);
	MESSAGE("CO2 in the flask: " << x0 << " -> " << xf << ", time constant " << 1.0 / rate << " s");
	CHECK((xf - xa) / x0 == doctest::Approx(std::exp(-rate * seconds)).epsilon(0.02));
	CHECK(xf < x0 * 0.95); // it went
	CHECK(totals(builtin_species(), w.snapshot()) == genesis);
}

TEST_CASE("exchange: an open flask of water evaporates into dry air at Stefan's rate (Stage 50)") {
	Open o = open_flask(0.0, 2.0);
	const World &w = o.sim.world();
	for (int k = 0; k < 60; ++k) {
		o.sim.step(); // its gas saturates
	}
	const double start = mol_of(w, o.flask, builtin::water) + mol_of(w, o.flask, builtin::steam);
	const double x_sat = mol_of(w, o.flask, builtin::steam) / gas_mol(w, o.flask);
	const double seconds = 600.0;
	double room = 0.0; // the room's own steam, as it gathers, averaged
	for (int k = 0; k < static_cast<int>(seconds * 60.0); ++k) {
		o.sim.step();
		room += mol_of(w, o.air, builtin::steam) / gas_mol(w, o.air) / (seconds * 60.0);
	}
	const double lost = start - (mol_of(w, o.flask, builtin::water) + mol_of(w, o.flask, builtin::steam));
	// Stefan's tube, the gas dilute: D c G (x_sat - x_room) mol/s
	const double expected = gas_diffusion(builtin_species(), builtin::steam, 293.15) * P_ATMOSPHERE / (GAS_CONSTANT * 293.15) * MOUTH * (x_sat - room) * seconds;
	MESSAGE("saturated at " << x_sat * P_ATMOSPHERE / 1000.0 << " kPa; lost " << lost * 18.015 * 1000.0 << " mg in " << seconds << " s");
	CHECK(x_sat * P_ATMOSPHERE == doctest::Approx(2339.0).epsilon(0.04)); // water's vapour pressure at 20 C, 2.339 kPa (the tables' within their 2.5 %)
	CHECK(lost == doctest::Approx(expected).epsilon(0.02));
}

TEST_CASE("invariants: E1 fires on a gas moved against its fraction, past equal, or along an edge that does not exchange (Stage 50)") {
	Open o = open_flask(0.004, 0.0);
	const StepTrace good = o.sim.step();
	REQUIRE(!good.exchanged.empty());
	CHECK(check_E1(builtin_species(), good).empty());
	StepTrace against = good;
	std::swap(against.exchanged[0].x_from, against.exchanged[0].x_to);
	CHECK(!check_E1(builtin_species(), against).empty());
	CHECK(check_E1(builtin_species(), against)[0].rfind("E1", 0) == 0);
	StepTrace past = good;
	past.exchanged[0].moved = static_cast<int64_t>(1e15);
	CHECK(!check_E1(builtin_species(), past).empty());
	StepTrace elsewhere = good;
	elsewhere.edges[static_cast<size_t>(elsewhere.exchanged[0].edge.index)].exchange = 0.0;
	CHECK(!check_E1(builtin_species(), elsewhere).empty());
	// refused: a negative or a non-finite exchange; mid-step
	World::Builder b(builtin_species());
	const CellId a = b.add_cell("a"), c = b.add_cell("c");
	const EdgeId e = b.add_edge(a, c, PHASES_GAS);
	auto world = b.build();
	REQUIRE(world.has_value());
	CHECK(world->set_exchange(e, -1.0) == Refusal::BadValue);
	CHECK(world->set_exchange(e, std::nan("")) == Refusal::BadValue);
	CHECK(world->set_exchange(EdgeId{ 9 }, 1.0) == Refusal::UnknownEdge);
}

// (Stage 302, GAME_SPEC §6, the knob H10 off) A hot zone's gas leaving through a mouth with an exhaust gives the heat it
// carries over a colder cell's temperature to that cell first, along the exhaust's edge (which conducts nothing of its
// own): what the cold cell gains is, gas by gas, the enthalpy each carried at the zone's temperature less at its own
struct Zone {
	CellId zone, air, floor;
	EdgeId mouth, under;
	Simulation sim;
};
Zone hot_zone(double zone_k, double floor_k, bool exhausted) {
	World::Builder b(builtin_species());
	const CellId zone = b.add_rigid_cell("zone", FLASK);
	const CellId air = b.add_cell("air");
	const CellId floor = b.add_rigid_cell("floor", 1e-4);
	const EdgeId mouth = b.add_edge(zone, air, PHASES_GAS);
	const EdgeId under = b.add_edge(zone, floor, PHASES_NONE, 0.0); // conducts nothing of its own
	const double gas = fills(FLASK, zone_k);
	b.set_amount(zone, builtin::nitrogen, mol(0.70 * gas)).set_amount(zone, builtin::carbon_dioxide, mol(0.12 * gas)).set_amount(zone, builtin::steam, mol(0.18 * gas)).set_temperature(zone, zone_k);
	b.set_amount(air, builtin::nitrogen, mol(79.0)).set_amount(air, builtin::oxygen, mol(21.0)).set_temperature(air, 293.15);
	b.set_amount(floor, builtin::water, mol(5.0)).set_amount(floor, builtin::glass, mol(1.0)).set_temperature(floor, floor_k);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	REQUIRE(world->set_exchange(mouth, MOUTH) == Refusal::None);
	if (exhausted) {
		REQUIRE(world->set_exhaust(mouth, under) == Refusal::None);
	}
	Simulation sim(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	sim.set_checking(true);
	return Zone{ zone, air, floor, mouth, under, std::move(sim) };
}

TEST_CASE("exchange: a mouth's exhaust gives the gas's heat over a colder cell's temperature to that cell, along its edge, before the gas leaves; none from a colder zone (Stage 302)") {
	Zone z = hot_zone(700.0, 300.0, true);
	Zone plain = hot_zone(700.0, 300.0, false);
	const World &w = z.sim.world();
	const int64_t floor0 = w.snapshot_cell(z.floor).energy, air0 = w.snapshot_cell(z.air).energy;
	const StepTrace t = z.sim.step();
	const StepTrace p = plain.sim.step();
	CHECK(check_all(builtin_species(), t, z.sim.equilibria()).empty());
	REQUIRE(!t.exchanged.empty());
	// what crossed the exhaust's edge, all of it the exchange's, all of it into the floor
	int64_t along = 0;
	for (const LedgerEntry &e : t.ledger) {
		if (e.edge == z.under) {
			CHECK(e.process == Process::Exchange);
			CHECK(e.delta.empty());
			along += e.from == z.zone ? e.energy.quanta : -e.energy.quanta;
		}
	}
	const int64_t gained = w.snapshot_cell(z.floor).energy - floor0;
	CHECK(gained == along);
	// the closed form: each gas that left the zone, its enthalpy at the zone's temperature less at the floor's
	double expected = 0.0;
	for (const Exchanged &x : t.exchanged) {
		if (x.from == z.zone) {
			const SpeciesAmount moved[] = { SpeciesAmount{ x.species, Amount{ x.moved } } };
			expected += static_cast<double>(enthalpy_carried(builtin_species(), moved, 700.0).quanta - enthalpy_carried(builtin_species(), moved, 300.0).quanta);
		}
	}
	MESSAGE("the exhaust gave the floor " << gained * JOULE_PER_QUANTUM << " J in a step (the closed form " << expected * JOULE_PER_QUANTUM << " J)");
	CHECK(gained > 0);
	CHECK(static_cast<double>(gained) == doctest::Approx(expected).epsilon(2e-3)); // (the floor warms as each gas gives)
	// the zone gives what it gave without an exhaust; the air takes the rest of it
	CHECK(w.snapshot_cell(z.zone).energy == plain.sim.world().snapshot_cell(plain.zone).energy);
	CHECK(w.snapshot_cell(z.air).energy - air0 + gained == plain.sim.world().snapshot_cell(plain.air).energy - air0);
	CHECK(plain.sim.world().snapshot_cell(plain.floor).energy == floor0);
	(void)p;
	// a zone colder than the floor: its gas leaves at its own temperature, nothing along the edge
	Zone cold = hot_zone(300.0, 350.0, true);
	const int64_t warm0 = cold.sim.world().snapshot_cell(cold.floor).energy;
	cold.sim.step();
	CHECK(cold.sim.world().snapshot_cell(cold.floor).energy == warm0);
	// refused: an exhaust along an edge that does not meet the mouth's a, along the mouth itself, mid-step
	World::Builder b(builtin_species());
	const CellId a = b.add_cell("a"), c = b.add_cell("c"), d = b.add_cell("d");
	const EdgeId mouth = b.add_edge(a, c, PHASES_GAS), apart = b.add_edge(c, d, PHASES_NONE, 1.0), meets = b.add_edge(d, a, PHASES_NONE, 1.0);
	auto world = b.build();
	REQUIRE(world.has_value());
	CHECK(world->set_exhaust(mouth, apart) == Refusal::UnknownEdge);
	CHECK(world->set_exhaust(mouth, mouth) == Refusal::BadValue);
	CHECK(world->set_exhaust(mouth, meets) == Refusal::None);
	CHECK(world->edges()[static_cast<size_t>(mouth.index)].exhaust == meets.index);
	CHECK(world->set_exhaust(mouth, EdgeId{}) == Refusal::None);
	CHECK(world->edges()[static_cast<size_t>(mouth.index)].exhaust == -1);
}

TEST_CASE("exchange: magnesium hot under an open mouth burns the oxygen the mouth brings, at any step, and no gas crosses against its fraction or past equal (Stage 507)") {
	// 30 mL held at 1600 K under a mouth that brings some eleven of its gas a second: the oxygen burns as it comes, so it
	// crosses at the mouth's whole rate, c Q x_O2 mol/s, however much of the cell a step's worth is
	constexpr double Q = 2e-4; // m^3/s
	const auto crossing = [&](double step, double seconds) { // the oxygen's crossing at the end, a share of c Q x_O2
		World::Builder b(builtin_species());
		const CellId flask = b.add_rigid_cell("crucible", 30e-6), air = b.add_cell("air"), fire = b.add_reservoir("fire", 1600.0), room = b.add_reservoir("room", 293.15);
		const EdgeId mouth = b.add_edge(flask, air, PHASES_GAS);
		b.add_edge(flask, fire, PHASES_NONE, 1000.0);
		b.add_edge(air, room, PHASES_NONE, 1000.0);
		const double gas = fills(30e-6, 1600.0);
		b.set_amount(flask, builtin::nitrogen, mol(0.79 * gas)).set_amount(flask, builtin::oxygen, mol(0.21 * gas));
		b.set_amount(flask, builtin::magnesium, mol(0.1)).set_particles(flask, builtin::magnesium, 1000000).set_temperature(flask, 1600.0);
		b.set_amount(air, builtin::nitrogen, mol(790.0)).set_amount(air, builtin::oxygen, mol(210.0)).set_temperature(air, 293.15);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		REQUIRE(world->set_convection(mouth, Q) == Refusal::None);
		std::vector<Reaction> reactions; // (but those that take nitrogen: the metal burns it too, and the cell's gas whole)
		for (const Reaction &reaction : builtin_reactions()) {
			bool takes = false;
			for (const Term &term : reaction.terms()) {
				takes = takes || term.species == builtin::nitrogen;
			}
			if (!takes) {
				reactions.push_back(reaction);
			}
		}
		Simulation sim(std::move(*world), reactions);
		sim.set_checking(false);
		sim.set_step_seconds(step);
		double share = 0.0;
		for (int k = 0; k < static_cast<int>(std::lround(seconds / step)); ++k) {
			const StepTrace trace = sim.step();
			const Violations broken = check_E1(builtin_species(), trace);
			REQUIRE_MESSAGE(broken.empty(), (broken.empty() ? std::string() : broken[0]));
			for (const Exchanged &x : trace.exchanged) {
				if (x.species == builtin::oxygen) {
					share = static_cast<double>(x.moved) * MOL_PER_QUANTUM / step / (P_ATMOSPHERE / (GAS_CONSTANT * 0.5 * (1600.0 + 293.15)) * Q * 0.21);
				}
			}
		}
		return share;
	};
	for (const double step : { 1.0 / 960.0, 1.0 / 240.0, 1.0 / 60.0, 1.0 / 20.0 }) {
		const double share = crossing(step, 1.0);
		MESSAGE("a step of 1/" << std::lround(1.0 / step) << " s: " << share << " of the mouth's oxygen");
		CHECK(std::fabs(share - 1.0) < 0.015);
	}
	crossing(2.0, 60.0); // (steps that bring many times what it holds: E1 alone)
}

TEST_CASE("measured: steam's second virial coefficient is Harvey and Lemmon's, their Table 5 to its two decimals (Stage 1042)") {
	const SpeciesTable &t = builtin_species();
	const SpeciesDef &steam = t.species(builtin::steam);
	// Harvey and Lemmon 2004, Table 5: B at T, cm^3/mol, from their Eq. 6 (the limit set before: their two decimals)
	const std::pair<double, double> table5[] = { { 325.0, -795.94 }, { 375.0, -443.32 }, { 400.0, -351.11 }, { 500.0, -171.97 }, { 1000.0, -22.22 } };
	for (const auto &[kelvin, b_cm3] : table5) {
		CAPTURE(kelvin);
		CHECK(std::fabs(second_virial(steam, kelvin) * 1e6 - b_cm3) <= 0.005);
	}
	// an ideal gas has none
	CHECK(second_virial(t.species(builtin::nitrogen), 373.15) == 0.0);
}

TEST_CASE("measured: water's latent heat at 100 C is the steam tables' within 0.05 kJ/mol, steam a real gas (Stage 1042)") {
	const SpeciesTable &t = builtin_species();
	// the limit set before the run: 40.65 kJ/mol (2256.4 kJ/kg, IAPWS-95, times 18.015 g/mol), within 0.05; a mole of steam
	// alone carries its own residual
	const double kelvin = 373.15;
	const std::vector<SpeciesAmount> steam{ { builtin::steam, Amount{ 1000000000000 } } }, water{ { builtin::water, Amount{ 1000000000000 } } };
	const double latent = enthalpy_carried(t, steam, kelvin).joule() - enthalpy_carried(t, water, kelvin).joule();
	MESSAGE("latent heat at 100 C: " << latent / 1000.0 << " kJ/mol");
	CHECK(std::fabs(latent / 1000.0 - 40.65) <= 0.05);
}

TEST_CASE("exchange: a real gas's residual is one free energy: G, H and S of the same B(T), d(G/T)/dT = -H/T^2 (Stage 1042)") {
	const SpeciesDef &steam = builtin_species().species(builtin::steam);
	REQUIRE(steam.real_cp != 0.0);
	for (const double kelvin : { 280.0, 330.0, 373.15, 420.0, 600.0 }) {
		CAPTURE(kelvin);
		const double dt = 1e-3;
		const double slope = (real_gibbs_of(steam, kelvin + dt) / (kelvin + dt) - real_gibbs_of(steam, kelvin - dt) / (kelvin - dt)) / (2.0 * dt);
		const double h = steam.real_h0 + steam.real_cp * (kelvin - T0);
		CHECK(slope == doctest::Approx(-h / (kelvin * kelvin)).epsilon(1e-6));
	}
	// at its at_k it is B(T)'s own: G = P B, at the standard pressure
	CHECK(real_gibbs_of(steam, 373.15) == doctest::Approx(P_STANDARD * second_virial(steam, 373.15)).epsilon(1e-12));
}

TEST_CASE("exchange: steam dilute in air is nearly ideal by the mixture rule, pure steam is B p / R T (Stage 1042)") {
	const SpeciesTable &t = builtin_species();
	CellState cell;
	cell.amount = SparseCounts(static_cast<size_t>(t.species_count()));
	const auto at = [&](int64_t steam_q, int64_t nitrogen_q) {
		cell.amount[static_cast<size_t>(builtin::steam.index)] = steam_q;
		cell.amount[static_cast<size_t>(builtin::nitrogen.index)] = nitrogen_q;
		const double y = static_cast<double>(steam_q) / static_cast<double>(steam_q + nitrogen_q);
		return activity(t, cell, builtin::steam) / (y * P_ATMOSPHERE / P_STANDARD); // phi, at 25 C
	};
	const double pure = at(1000000000000, 0), dilute = at(31000000000, 969000000000); // (3.1 %: saturated at 25 C)
	MESSAGE("phi at 25 C: pure " << pure << ", 3.1 % in nitrogen " << dilute << ": steam over water in air raised by " << (1.0 / dilute - 1.0) * 100.0 << " %");
	CHECK(std::log(pure) == doctest::Approx(real_gibbs_of(t.species(builtin::steam), T0) / (GAS_CONSTANT * T0)).epsilon(1e-9));
	CHECK(std::log(dilute) == doctest::Approx((2.0 * 0.031 - 0.031 * 0.031) * real_gibbs_of(t.species(builtin::steam), T0) / (GAS_CONSTANT * T0)).epsilon(1e-6));
}

TEST_CASE("exchange: an edge's buoyant gases cross at all of its buoyant exchange, every other gas at its share alone, and a bad damping is refused (Stage 721)") {
	// a flask of carbon dioxide and steam open to a room of air by buoyancy alone, the carbon dioxide named buoyant (a
	// wet vessel's own gas, the room's air without it): steam damped to a tenth crosses about a tenth as fast as
	// undamped, the carbon dioxide no slower
	constexpr double Q = 2e-5; // m^3/s
	const auto crossed = [&](double share) { // moles of steam and of carbon dioxide out of the flask in a second
		World::Builder b(builtin_species());
		const CellId flask = b.add_rigid_cell("flask", 250e-6), air = b.add_cell("air"), room = b.add_reservoir("room", 293.15);
		const EdgeId mouth = b.add_edge(flask, air, PHASES_GAS);
		b.add_edge(flask, room, PHASES_NONE, 1000.0);
		b.add_edge(air, room, PHASES_NONE, 1000.0);
		const double gas = fills(250e-6, 293.15);
		b.set_amount(flask, builtin::carbon_dioxide, mol(0.98 * gas)).set_amount(flask, builtin::steam, mol(0.02 * gas)).set_temperature(flask, 293.15);
		b.set_amount(air, builtin::nitrogen, mol(790.0)).set_amount(air, builtin::oxygen, mol(210.0)).set_temperature(air, 293.15);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world.has_value(), why);
		REQUIRE(world->set_convection(mouth, Q) == Refusal::None);
		REQUIRE(world->set_damped(mouth, { builtin::carbon_dioxide.index, -1, -1, -1 }, share) == Refusal::None); // (at all of it)
		CHECK(world->edges()[static_cast<size_t>(mouth.index)].convection_of(builtin::steam) == doctest::Approx(Q * share));
		CHECK(world->edges()[static_cast<size_t>(mouth.index)].convection_of(builtin::carbon_dioxide) == doctest::Approx(Q));
		CHECK(world->edges()[static_cast<size_t>(mouth.index)].convection_of(builtin::nitrogen) == doctest::Approx(Q * share));
		const int64_t steam0 = world->snapshot_cell(flask).amount[static_cast<size_t>(builtin::steam.index)];
		const int64_t n0 = world->snapshot_cell(flask).amount[static_cast<size_t>(builtin::carbon_dioxide.index)];
		Simulation sim(std::move(*world), {});
		sim.set_step_seconds(1.0 / 60.0);
		for (int k = 0; k < 60; ++k) {
			sim.step();
		}
		return std::array<double, 2>{ static_cast<double>(steam0 - sim.world().snapshot_cell(flask).amount[static_cast<size_t>(builtin::steam.index)]),
			static_cast<double>(n0 - sim.world().snapshot_cell(flask).amount[static_cast<size_t>(builtin::carbon_dioxide.index)]) };
	};
	const std::array<double, 2> all = crossed(1.0), tenth = crossed(0.1);
	MESSAGE("steam out: " << all[0] << " undamped, " << tenth[0] << " at a tenth; carbon dioxide out " << all[1] << ", " << tenth[1]);
	REQUIRE(all[0] > 0.0);
	// (a tenth of the rate, as the cell's gas relaxes: within a few per cent of a tenth of what crossed; the carbon
	// dioxide none the slower)
	CHECK(tenth[0] / all[0] > 0.08);
	CHECK(tenth[0] / all[0] < 0.15);
	CHECK(tenth[1] >= 0.98 * all[1]);
	// refused: a share outside 0 to 1, a species not in the table, mid-step's own refusal aside
	World::Builder b(builtin_species());
	const CellId a = b.add_cell("a"), c = b.add_cell("c");
	const EdgeId mouth = b.add_edge(a, c, PHASES_GAS);
	auto world = b.build();
	REQUIRE(world.has_value());
	CHECK(world->set_damped(mouth, { builtin::steam.index, -1, -1, -1 }, 1.5) == Refusal::BadValue);
	CHECK(world->set_damped(mouth, { builtin::steam.index, -1, -1, -1 }, -0.1) == Refusal::BadValue);
	CHECK(world->set_damped(mouth, { 1 << 30, -1, -1, -1 }, 0.5) == Refusal::BadValue);
	CHECK(world->set_damped(mouth, { -2, -1, -1, -1 }, 0.5) == Refusal::BadValue);
	CHECK(world->set_damped(EdgeId{}, { -1, -1, -1, -1 }, 0.5) == Refusal::UnknownEdge);
	CHECK(world->set_damped(mouth, { -1, -1, -1, -1 }, 1.0) == Refusal::None);
}

TEST_CASE("exchange: a gas's dissolved form is its own atoms in solution, held as its liquid's vapour at a wet vessel's mouth (Stage 721)") {
	const SpeciesTable &t = builtin_species();
	CHECK(t.dissolved_of(builtin::ammonia).index == builtin::ammonia_aq.index);
	CHECK(t.dissolved_of(builtin::carbon_dioxide).index == builtin::carbon_dioxide_aq.index);
	CHECK(t.dissolved_of(builtin::hydrogen).index < 0);
	CHECK(t.dissolved_of(builtin::water).index < 0); // (a liquid: none)
}

TEST_CASE("exchange: a gas's layer lies at the end its weight takes it to, its profile holds what the cell holds, it mixes at its rate, and its mouth reads it (Stage 753)") {
	World::Builder b(builtin_species());
	const CellId flask = b.add_rigid_cell("flask", 250e-6), air = b.add_cell("air"), room = b.add_reservoir("room", 293.15);
	const EdgeId mouth = b.add_edge(flask, air, PHASES_GAS);
	b.add_edge(flask, room, PHASES_NONE, 1000.0);
	b.add_edge(air, room, PHASES_NONE, 1000.0);
	const double gas = fills(250e-6, 293.15);
	b.set_amount(flask, builtin::nitrogen, mol(0.7 * gas)).set_amount(flask, builtin::carbon_dioxide, mol(0.3 * gas)).set_temperature(flask, 293.15);
	b.set_amount(air, builtin::nitrogen, mol(790.0)).set_amount(air, builtin::oxygen, mol(210.0)).set_temperature(air, 293.15);
	const std::array<int32_t, 4> co2{ builtin::carbon_dioxide.index, -1, -1, -1 };
	// (none of its carbon dioxide seen yet: all of it to come. Named anew between steps, a cell's gas is mixed as it holds
	// it; a world built, or saved, holds its layer as it is)
	b.set_gas_layer(flask, co2, 0.1, 0.1, 0.0, 0.0, 0.0, 0.0);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world.has_value(), why);
	REQUIRE(world->set_gas_layer(flask, co2, 0.1, 0.1, 0.0) == Refusal::None);
	// refused: a mouth over its gas, a negative height, a species not a gas
	CHECK(world->set_gas_layer(flask, co2, 0.1, 0.2, 0.0) == Refusal::BadValue);
	CHECK(world->set_gas_layer(flask, co2, -0.1, 0.0, 0.0) == Refusal::BadValue);
	CHECK(world->set_gas_layer(flask, { builtin::water.index, -1, -1, -1 }, 0.1, 0.1, 0.0) == Refusal::BadValue);
	const CellState state = world->snapshot_cell(flask);
	world->settle_layer(flask, state, 1.0 / 60.0); // (all of its carbon dioxide came: it lies as the layer)
	CHECK(world->meta(flask).layered == doctest::Approx(0.3 * gas).epsilon(1e-6));
	std::vector<double> x;
	double mean = 0.0;
	const int n = 400;
	double low = 0.0, high = 0.0;
	for (int i = 0; i < n; ++i) {
		REQUIRE(world->gas_at(flask, state, 0.1 * (i + 0.5) / n, x));
		mean += x[static_cast<size_t>(builtin::carbon_dioxide.index)] / n;
		(i == 0 ? low : high) = x[static_cast<size_t>(builtin::carbon_dioxide.index)];
	}
	MESSAGE("carbon dioxide's share: " << low << " at the floor, " << high << " at the mouth, " << mean << " by height (the cell's 0.3)");
	CHECK(low > 0.9);
	CHECK(high < 0.05);
	CHECK(mean == doctest::Approx(0.3).epsilon(0.03));
	// a thin layer (a hundredth of its gas, far thinner than its edge) holds its own by height too: its end is no half of
	// the pure gas
	{
		World::Builder bt(builtin_species());
		const CellId ft = bt.add_rigid_cell("flask", 250e-6), at = bt.add_cell("air"), rt = bt.add_reservoir("room", 293.15);
		bt.add_edge(ft, at, PHASES_GAS);
		bt.add_edge(ft, rt, PHASES_NONE, 1000.0);
		bt.set_amount(ft, builtin::nitrogen, mol(0.99 * gas)).set_amount(ft, builtin::hydrogen, mol(0.01 * gas)).set_temperature(ft, 293.15);
		bt.set_amount(at, builtin::nitrogen, mol(1.0)).set_temperature(at, 293.15);
		bt.set_gas_layer(ft, { builtin::hydrogen.index, -1, -1, -1 }, 0.1, 0.1, 0.0, 0.0, 0.0, 0.0);
		auto wt = bt.build(&why);
		REQUIRE_MESSAGE(wt.has_value(), why);
		REQUIRE(wt->set_gas_layer(ft, { builtin::hydrogen.index, -1, -1, -1 }, 0.1, 0.1, 0.0) == Refusal::None);
		const CellState st = wt->snapshot_cell(ft);
		wt->settle_layer(ft, st, 1.0 / 60.0);
		double thin = 0.0, top = 0.0;
		for (int i = 0; i < n; ++i) {
			REQUIRE(wt->gas_at(ft, st, 0.1 * (i + 0.5) / n, x));
			thin += x[static_cast<size_t>(builtin::hydrogen.index)] / n;
			top = x[static_cast<size_t>(builtin::hydrogen.index)];
		}
		MESSAGE("a hundredth of hydrogen: " << top << " at its top, " << thin << " by height (the cell's 0.01)");
		CHECK(thin == doctest::Approx(0.01).epsilon(0.05));
		CHECK(top < 0.25); // (its edge a tenth of its height: some sixteen times its share; read as one, 0.53)
		CHECK(top > 0.01);
	}
	// it mixes at its rate: a second at 1/s, e^-1 of it left
	REQUIRE(world->set_gas_layer(flask, co2, 0.1, 0.1, 1.0) == Refusal::None);
	world->settle_layer(flask, state, 1.0);
	CHECK(world->meta(flask).layered == doctest::Approx(0.3 * gas * 0.36787944).epsilon(1e-6));
	// its mouth reads it: the layer laid again, a minute open, less carbon dioxide out than the same mixed
	const auto out_in_a_minute = [&](double height) {
		World::Builder b2(builtin_species());
		const CellId f2 = b2.add_rigid_cell("flask", 250e-6), a2 = b2.add_cell("air"), r2 = b2.add_reservoir("room", 293.15);
		const EdgeId m2 = b2.add_edge(f2, a2, PHASES_GAS);
		b2.add_edge(f2, r2, PHASES_NONE, 1000.0);
		b2.add_edge(a2, r2, PHASES_NONE, 1000.0);
		// (its air the room's: what is over the layer is the room's air, and crosses none)
		b2.set_amount(f2, builtin::nitrogen, mol(0.7 * 0.79 * gas)).set_amount(f2, builtin::oxygen, mol(0.7 * 0.21 * gas)).set_amount(f2, builtin::carbon_dioxide, mol(0.3 * gas)).set_temperature(f2, 293.15);
		b2.set_amount(a2, builtin::nitrogen, mol(790.0)).set_amount(a2, builtin::oxygen, mol(210.0)).set_temperature(a2, 293.15);
		b2.set_gas_layer(f2, co2, height, height, 0.0, height > 0.0 ? 0.3 * gas : 0.0, 0.0, 0.3 * gas); // (laid as it begins)
		auto w2 = b2.build(&why);
		REQUIRE_MESSAGE(w2.has_value(), why);
		REQUIRE(w2->set_exchange(m2, 1e-3) == Refusal::None);
		REQUIRE(w2->set_gas_layer(f2, co2, height, height, 0.0) == Refusal::None);
		const int64_t at0 = w2->snapshot_cell(f2).amount[static_cast<size_t>(builtin::carbon_dioxide.index)];
		Simulation sim(std::move(*w2), {});
		sim.set_step_seconds(1.0 / 60.0);
		for (int k = 0; k < 3600; ++k) {
			sim.step();
		}
		return static_cast<double>(at0 - sim.world().snapshot_cell(f2).amount[static_cast<size_t>(builtin::carbon_dioxide.index)]);
	};
	const double layered_out = out_in_a_minute(0.1), mixed_out = out_in_a_minute(0.0);
	MESSAGE("carbon dioxide out in a minute by diffusion: " << layered_out << " quanta from its layer, " << mixed_out << " mixed");
	CHECK(mixed_out > 0.0);
	CHECK(layered_out < 0.2 * mixed_out);
	(void)mouth;
}
