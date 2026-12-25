// Dissolved oxygen (Stage 830, GAME_SPEC §8; docs/TDD_830_DISSOLVED_OXYGEN.md): O2(aq) at Henry's balance with the gas
// over it, held to Benson and Krause's dissolved oxygen in water under air. Nothing here set its rows.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>

using namespace chem;

namespace {

// Benson and Krause 1980 and 1984, as USGS Office of Water Quality Technical Memorandum 2011.03 gives them: fresh water under
// air saturated with water vapour at 1 atm, mg/L (its equation 7), and the vapour's pressure, atm (its equation 11)
double benson_krause(double t) {
	return std::exp(-139.34411 + 1.575701e5 / t - 6.642308e7 / (t * t) + 1.243800e10 / (t * t * t) - 8.621949e11 / (t * t * t * t));
}
double vapour(double t) {
	return std::exp(11.8571 - 3840.70 / t - 216961.0 / (t * t));
}

double henry(double t) { // mol/(kg bar)
	const SpeciesDef &gas = builtin_species().species(builtin::oxygen), &aq = builtin_species().species(builtin::oxygen_aq);
	const double cp = aq.cp - gas.cp, t25 = 298.15;
	const double h = aq.hf - gas.hf + cp * (t - t25), s = aq.s0 - gas.s0 + cp * std::log(t / t25);
	return std::exp(-(h - t * s) / (GAS_CONSTANT * t));
}

} // namespace

TEST_CASE("measured: oxygen's constant in water is Benson and Krause's dissolved oxygen from 0 to 40 C (Stage 830)") {
	for (const double celsius : { 0.0, 5.0, 10.0, 15.0, 20.0, 25.0, 30.0, 35.0, 40.0 }) {
		const double t = celsius + 273.15;
		// air's oxygen 0.20946 of the dry gas; a litre of the water 0.99984 to 0.9922 kg
		const double kg = 1.0 - 4.9e-6 * (celsius - 4.0) * (celsius - 4.0);
		const double ours = henry(t) * 0.20946 * 1.01325 * (1.0 - vapour(t)) * 31998.0 * kg;
		MESSAGE(celsius << " C: " << ours << " mg/L, Benson and Krause " << benson_krause(t));
		CHECK(std::abs(ours / benson_krause(t) - 1.0) < 0.015);
	}
}

TEST_CASE("measured: water shaken with air in a closed flask holds the oxygen its gas allows; with no oxygen over it, none (Stage 830)") {
	using namespace builtin;
	bool ok = false;
	for (const bool air : { true, false }) {
		World::Builder b(builtin_species());
		const CellId room = b.add_cell("room");
		const CellId flask = b.add_rigid_cell("flask", 1e-3);
		b.set_amount(room, nitrogen, amount_from_mol(40.0, ok));
		b.set_amount(flask, water, amount_from_mol(0.5 / 0.018015, ok));
		b.set_amount(flask, nitrogen, amount_from_mol(0.016, ok));
		if (air) {
			b.set_amount(flask, oxygen, amount_from_mol(0.0043, ok));
		}
		b.set_temperature(room, 298.15).set_temperature(flask, 298.15);
		std::string why;
		auto world = build_settled(b, builtin_reactions(), &why);
		REQUIRE_MESSAGE(world, why);
		const double aq = world->amount(flask, oxygen_aq).mol(), gas = world->amount(flask, oxygen).mol();
		if (!air) {
			CHECK(aq == 0.0);
			continue;
		}
		const double bar = gas * GAS_CONSTANT * 298.15 / 0.5e-3 * 1e-5; // (half a litre of gas over half a litre of water)
		MESSAGE("dissolved: " << aq / 0.5 * 31998.0 << " mg/kg under " << bar << " bar of oxygen");
		CHECK(std::abs(aq / 0.5 / (henry(298.15) * bar) - 1.0) < 0.01);
		CHECK(std::abs(aq + gas - 0.0043) < 1e-11); // the oxygen is all there
	}
}

TEST_CASE("steps: oxygen going into water never sets the step's length, its gas beside it; carbon dioxide's own still does (Stage 830)") {
	using namespace builtin;
	bool ok = false;
	for (const bool carbonic : { false, true }) {
		World::Builder b(builtin_species());
		const CellId room = b.add_cell("room");
		const CellId flask = b.add_rigid_cell("flask", 1e-3);
		b.set_amount(room, nitrogen, amount_from_mol(40.0, ok));
		b.set_amount(flask, water, amount_from_mol(0.5 / 0.018015, ok));
		b.set_amount(flask, nitrogen, amount_from_mol(0.016, ok));
		b.set_amount(flask, carbonic ? carbon_dioxide : oxygen, amount_from_mol(0.0043, ok)); // none dissolved yet
		b.set_temperature(room, 298.15).set_temperature(flask, 298.15);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world, why);
		Simulation sim(*world, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		sim.set_guiding(true);
		const SpeciesId dissolved = carbonic ? carbon_dioxide_aq : oxygen_aq;
		sim.step();
		REQUIRE(sim.world().amount(flask, dissolved).mol() > 1e-5); // it went in, in the step
		CAPTURE(sim.changed().share);
		CHECK((sim.changed().species == dissolved.index) == carbonic);
	}
}

TEST_CASE("steps: a dissolved gas is held as closely as the ions it makes count: carbon dioxide at 1 % a step in water, at 2 % in an acid (Stage 1476)") {
	using namespace builtin;
	bool ok = false;
	double share[2] = {}, moved[2] = {}, held[2] = {};
	for (const bool acid : { false, true }) {
		World::Builder b(builtin_species());
		const CellId room = b.add_cell("room");
		const CellId flask = b.add_rigid_cell("flask", 1e-3);
		b.set_amount(room, nitrogen, amount_from_mol(40.0, ok));
		b.set_amount(flask, water, amount_from_mol(0.5 / 0.018015, ok));
		b.set_amount(flask, nitrogen, amount_from_mol(0.016, ok));
		b.set_amount(flask, carbon_dioxide, amount_from_mol(0.0043, ok));
		b.set_amount(flask, steam, amount_from_mol(0.00064, ok)); // its own vapour, 3.17 kPa in the half litre over it: none need evaporate
		b.set_amount(flask, carbon_dioxide_aq, amount_from_mol(0.0017, ok)); // some of what the water will hold
		if (acid) { // 0.1 mol/kg
			b.set_amount(flask, hydrogen_ion, amount_from_mol(0.05, ok));
			b.set_amount(flask, chloride_ion, amount_from_mol(0.05, ok));
		} else { // the ions its 0.0034 mol/kg makes, sqrt(4.3e-7 x 0.0034): they are not made in the step
			b.set_amount(flask, hydrogen_ion, amount_from_mol(1.9e-5, ok));
			b.set_amount(flask, bicarbonate_ion, amount_from_mol(1.9e-5, ok));
		}
		b.set_temperature(room, 298.15).set_temperature(flask, 298.15);
		std::string why;
		auto world = b.build(&why);
		REQUIRE_MESSAGE(world, why);
		Simulation sim(*world, std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
		sim.set_guiding(true);
		sim.step();
		REQUIRE(sim.changed().species == carbon_dioxide_aq.index); // it, and no other, would hold the step
		const double is = sim.world().amount(flask, carbon_dioxide_aq).mol();
		moved[acid] = std::fabs(is - 0.0017) / std::max(is, 0.0017);
		share[acid] = sim.changed().share;
		// its 1 % by as much as its ions are of the water's own two, never past any solute's 2 %
		const double own = sim.world().amount(flask, hydrogen_ion).mol() + sim.world().amount(flask, hydroxide_ion).mol(), made = sim.world().amount(flask, bicarbonate_ion).mol();
		held[acid] = std::min(0.02, 0.01 * own / made);
	}
	REQUIRE(moved[0] > 0.0);
	CHECK(held[0] == doctest::Approx(0.01).epsilon(1e-3)); // in water its ions are all but all of them
	CHECK(held[1] == 0.02); // in the acid a millionth
	CHECK(share[0] == doctest::Approx(moved[0] / held[0]).epsilon(1e-6));
	CHECK(share[1] == doctest::Approx(moved[1] / held[1]).epsilon(1e-6));
}
