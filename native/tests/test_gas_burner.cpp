// A gas burner's flame (GAME_SPEC §7, A gas burner's flame; Stage 514): its gas burned as it comes, whatever the step's
// length, in a zone that holds none of it: its oxygen from the air, its carbon dioxide and steam to the air, all its heat
// left in the zone for the heat solve, which takes it as released over the step.
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include "approx.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <vector>

using namespace chem;
using testing_support::within;

namespace {

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

const Reaction &combustion() {
	return builtin_reactions()[static_cast<size_t>(builtin::reaction::methane_combustion)];
}

double mol_of(const World &w, CellId c, SpeciesId s) {
	return static_cast<double>(w.snapshot_cell(c).amount[static_cast<size_t>(s.index)]) * MOL_PER_QUANTUM;
}

constexpr double FEED = 1.2e-3; // mol/s: a Bunsen's wide open
double heat_j_mol() {
	const SpeciesTable &t = builtin_species();
	return -(t.species(builtin::carbon_dioxide).hf + 2.0 * t.species(builtin::steam).hf - t.species(builtin::methane).hf - 2.0 * t.species(builtin::oxygen).hf);
}

// a main of methane, a flame's zone, an air of `air` mol, a pot of water the zone heats by `into` W/K, its plume to the air
struct Burner {
	std::unique_ptr<Simulation> sim;
	CellId main, zone, air, pot;
	EdgeId feed, across, plume, over;
};
Burner burner(double air_mol, double feed = FEED, double pot_mol = 20.0) {
	World::Builder b(builtin_species());
	Burner out;
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::oxygen, mol(0.21 * air_mol));
	b.set_amount(out.air, builtin::nitrogen, mol(0.79 * air_mol));
	b.set_temperature(out.air, 293.15);
	out.main = b.add_cell("main");
	b.set_amount(out.main, builtin::methane, mol(100.0));
	b.set_temperature(out.main, 293.15);
	out.zone = b.add_cell("zone");
	b.set_amount(out.zone, builtin::oxygen, mol(0.00021));
	b.set_amount(out.zone, builtin::nitrogen, mol(0.00079));
	b.set_temperature(out.zone, 293.15);
	b.set_passing(out.zone);
	out.pot = b.add_cell("pot");
	b.set_amount(out.pot, builtin::water, mol(pot_mol));
	b.set_temperature(out.pot, 293.15);
	out.across = b.add_edge(out.zone, out.air, PHASES_GAS);
	out.plume = b.add_edge(out.zone, out.air, PHASES_NONE, 0.25);
	out.over = b.add_edge(out.zone, out.pot, PHASES_NONE, 0.25);
	Edge e;
	e.a = out.main;
	e.b = out.zone;
	e.phases = PHASES_NONE;
	e.feeds = true;
	e.feed = feed;
	e.feed_air = out.across.index;
	out.feed = b.add_edge_as(e);
	std::string why;
	auto w = b.build(&why);
	REQUIRE_MESSAGE(w.has_value(), why);
	out.sim = std::make_unique<Simulation>(std::move(*w), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	return out;
}

} // namespace

TEST_CASE("measured: methane burns at Dryer and Glassman's overall rate, A 10^13.2, Ea 48.4 kcal/mol, orders 0.7 and 0.8, and its gas is NIST's (Stage 514)") {
	const Kinetics &k = combustion().kinetics();
	REQUIRE(k.law == Kinetics::Law::Gas);
	// -d[CH4]/dt = 10^13.2 exp(-48400 / RT) [CH4]^0.7 [O2]^0.8, mol cm^-3 s^-1
	CHECK(k.prefactor == doctest::Approx(std::pow(10.0, 13.2)).epsilon(1e-3));
	CHECK(k.activation == doctest::Approx(48400.0 * 4.184).epsilon(1e-4));
	World::Builder b(builtin_species());
	const CellId cell = b.add_cell("mixture");
	b.set_amount(cell, builtin::methane, mol(0.01));
	b.set_amount(cell, builtin::oxygen, mol(0.1));
	b.set_amount(cell, builtin::nitrogen, mol(0.9));
	b.set_temperature(cell, 1300.0); // (in the range their flow reactor ran at)
	auto w = b.build(nullptr);
	REQUIRE(w.has_value());
	const double v = 1.01 * GAS_CONSTANT * 1300.0 / P_ATMOSPHERE * 1e6;
	const double expected = std::pow(10.0, 13.2) * std::exp(-48400.0 * 4.184 / (GAS_CONSTANT * 1300.0)) * std::pow(0.01 / v, 0.7) * std::pow(0.1 / v, 0.8) * v;
	CHECK(gas_rate(builtin_species(), w->snapshot_cell(cell), k, 1300.0, P_ATMOSPHERE) == doctest::Approx(expected).epsilon(2e-3));
	// NIST: hf -74.87 kJ/mol, S 186.25 J/mol K (Chase 1998), its heat burnt to steam 802 kJ/mol; its diffusion in air
	// 0.221 cm^2/s at 298 K (NIST TN 2279), as T its fit of nitrogen's and methane's, ln D = -10.636 - 48.119 / T + 1.637 ln T
	const SpeciesDef &m = builtin_species().species(builtin::methane);
	CHECK(m.s0 == doctest::Approx(186.25));
	CHECK(heat_j_mol() == within(802.3e3, 1e-12, 300.0));
	CHECK(gas_diffusion(builtin_species(), builtin::methane, 298.15) == doctest::Approx(0.221e-4).epsilon(1e-3));
	const auto fit = [](double t) { return std::exp(-10.636 - 48.119 / t + 1.637 * std::log(t)); };
	CHECK(gas_diffusion(builtin_species(), builtin::methane, 1000.0) / gas_diffusion(builtin_species(), builtin::methane, 298.15) == doctest::Approx(fit(1000.0) / fit(298.15)).epsilon(5e-3));
}

TEST_CASE("gas burner: its gas is burned as it comes, whatever the step: as much carbon dioxide as gas, twice the steam, its heat into the pot and the air the same at steps of 1/60 s and of 10 s (Stage 514)") {
	double pot_fine = 0.0;
	for (const double step : { 1.0 / 60.0, 0.25, 1.0, 10.0 }) {
		Burner b = burner(1000.0);
		b.sim->set_step_seconds(step);
		const auto steps = static_cast<int>(std::lround(60.0 / step));
		const double pot = b.sim->world().energy(b.pot).joule(), air = b.sim->world().energy(b.air).joule();
		double kelvin = 0.0;
		for (int k = 0; k < steps; ++k) {
			const StepTrace trace = b.sim->step();
			const Violations wrong = check_all(builtin_species(), trace, b.sim->equilibria());
			REQUIRE_MESSAGE(wrong.empty(), wrong.front());
		}
		const World &w = b.sim->world();
		const double burned = 100.0 - mol_of(w, b.main, builtin::methane);
		CHECK(burned == within(FEED * 60.0, 1e-12, 2e-12));
		CHECK(mol_of(w, b.air, builtin::carbon_dioxide) == within(burned, 1e-12, 1e-13));
		CHECK(mol_of(w, b.air, builtin::steam) == within(2.0 * burned, 1e-12, 1e-13));
		CHECK(mol_of(w, b.zone, builtin::methane) == 0.0);
		const double into_pot = w.energy(b.pot).joule() - pot;
		// (the air's: its plume's heat, and what it gave as oxygen and methane's burnt gas's formation it took)
		const double released = burned * heat_j_mol();
		b.sim->temperature(b.zone, kelvin);
		MESSAGE("steps of " << step << " s: the pot took " << into_pot << " J of " << released << ", the zone at " << kelvin << " K");
		pot_fine = pot_fine == 0.0 ? into_pot : pot_fine;
		CHECK(into_pot == doctest::Approx(pot_fine).epsilon(0.004));
		// the zone stands where what it gives is what burns: (T - T_pot + T - T_air) 0.25 = Q
		CHECK(kelvin == doctest::Approx(293.15 + released / 60.0 / 0.5).epsilon(0.03));
		(void)air;
	}
}

TEST_CASE("gas burner: with no oxygen its gas leaves unburned; with a little, as much burns as there is; its reaction held off, none (Stage 514)") {
	Burner b = burner(0.02); // 4.2 mmol of oxygen: 2.1 of methane's, 1.75 s of it
	b.sim->set_checking(true);
	b.sim->set_step_seconds(0.5);
	for (int k = 0; k < 20; ++k) {
		b.sim->step();
	}
	const World &w = b.sim->world();
	CHECK(mol_of(w, b.air, builtin::oxygen) < 1e-11);
	CHECK(mol_of(w, b.air, builtin::carbon_dioxide) == within(0.0021, 1e-12, 1e-10));
	CHECK(mol_of(w, b.air, builtin::methane) == within(FEED * 10.0 - 0.0021, 1e-12, 1e-10));
	Burner off = burner(1000.0);
	REQUIRE(off.sim->world().set_off(off.zone, process_bit(Process::Reaction)) == Refusal::None);
	off.sim->set_step_seconds(1.0);
	for (int k = 0; k < 5; ++k) {
		CHECK(check_all(builtin_species(), off.sim->step(), off.sim->equilibria()).empty());
	}
	CHECK(mol_of(off.sim->world(), off.air, builtin::carbon_dioxide) == 0.0);
	CHECK(mol_of(off.sim->world(), off.air, builtin::methane) == within(FEED * 5.0, 1e-12, 2e-12));
}

TEST_CASE("gas burner: a feed is refused on an edge that is none, with no air beyond its flame, or past a mol a second (Stage 514)") {
	Burner b = burner(1000.0);
	World &w = b.sim->world();
	CHECK(w.set_feed(b.feed, 2e-3, b.across) == Refusal::None);
	CHECK(w.set_feed(b.feed, -1.0, b.across) == Refusal::BadValue);
	CHECK(w.set_feed(b.feed, 2.0, b.across) == Refusal::BadValue);
	CHECK(w.set_feed(b.feed, 2e-3, b.feed) == Refusal::BadValue);
	CHECK(w.set_feed(b.across, 2e-3, b.feed) == Refusal::BadValue); // (it lets gas through: no feed's)
	CHECK(w.set_feed(b.feed, 2e-3, b.plume) == Refusal::BadValue); // (no gas crosses to the air there)
	CHECK(w.set_feed(EdgeId{ 99 }, 2e-3, b.across) == Refusal::UnknownEdge);
}

TEST_CASE("BF1: what a burner's feed burns is its main's gas, no more than its tap, its atoms out as they came and its heat what they leave; it fires on a corrupted trace (Stage 514)") {
	Burner b = burner(1000.0);
	b.sim->set_step_seconds(0.5);
	const SpeciesTable &table = builtin_species();
	b.sim->step();
	const StepTrace trace = b.sim->step();
	REQUIRE(trace.burned.size() == 1);
	const Violations clean = check_BF1(table, trace);
	REQUIRE_MESSAGE(clean.empty(), clean.front());
	const auto fires = [&](const char *what, const auto &spoil) {
		StepTrace bad = trace;
		spoil(bad);
		CHECK_MESSAGE(!check_BF1(table, bad).empty(), what);
	};
	fires("more gas than its tap", [](StepTrace &t) { t.edges[static_cast<size_t>(t.burned[0].edge.index)].feed *= 0.5; });
	fires("other heat", [](StepTrace &t) { t.burned[0].heat += 1; });
	fires("other gas", [](StepTrace &t) { t.burned[0].came += 1; });
	fires("an edge no feed", [](StepTrace &t) { t.edges[static_cast<size_t>(t.burned[0].edge.index)].feeds = false; });
	fires("twice", [](StepTrace &t) { t.burned.push_back(t.burned[0]); });
	fires("unreported", [](StepTrace &t) { t.burned.clear(); });
	fires("gases at another temperature", [](StepTrace &t) { t.burned[0].air_kelvin += 50.0; });
	fires("some of it kept in the flame", [&](StepTrace &t) {
		for (LedgerEntry &e : t.ledger) {
			if (e.edge == b.across && e.from == b.zone && !e.delta.empty()) {
				e.delta[0].amount.quanta -= 1000;
				break;
			}
		}
	});
}

namespace {

// (Stage 538) a burner with a plate of carbon in its flame, which takes `laid` mol of soot a second
struct Sooted {
	Burner b;
	CellId plate;
	EdgeId wall;
};
Sooted sooted(double laid, double air_mol = 1000.0) {
	Sooted out{ burner(air_mol), {}, {} };
	World &w = out.b.sim->world();
	// (the pot's edge is the plate's too: the pot's cell holds water and, laid on it, the soot)
	out.plate = out.b.pot;
	REQUIRE(w.connect(out.plate, out.b.zone, PHASES_NONE, &out.wall, 0.0) == Refusal::None);
	REQUIRE(w.set_soot(out.wall, laid) == Refusal::None);
	return out;
}

} // namespace

TEST_CASE("soot: a wall in a flame takes carbon of the flame's gas at the rate it is given, whatever the step; the rest burns, every atom counted (Stage 538)") {
	for (const double step : { 1.0 / 60.0, 1.0, 10.0 }) {
		Sooted s = sooted(1e-7); // (some 1.2 ug/s)
		s.b.sim->set_step_seconds(step);
		const auto steps = static_cast<int>(std::lround(60.0 / step));
		for (int k = 0; k < steps; ++k) {
			const StepTrace trace = s.b.sim->step();
			const Violations wrong = check_all(builtin_species(), trace, s.b.sim->equilibria());
			REQUIRE_MESSAGE(wrong.empty(), wrong.front());
		}
		const World &w = s.b.sim->world();
		const double laid = mol_of(w, s.plate, builtin::graphite), fed = 100.0 - mol_of(w, s.b.main, builtin::methane);
		CHECK(laid == within(6e-6, 1e-12, 2e-12));
		CHECK(mol_of(w, s.b.air, builtin::carbon_dioxide) == within(fed - laid, 1e-12, 1e-13));
		CHECK(mol_of(w, s.b.air, builtin::steam) == within(2.0 * fed, 1e-12, 1e-13));
		CHECK(mol_of(w, s.b.zone, builtin::graphite) == 0.0);
	}
}

TEST_CASE("soot: never more than the gas's carbon; none with the flame out, or no oxygen (Stage 538)") {
	Sooted all = sooted(1.0); // (a mole a second asked of a feed of a millimole)
	all.b.sim->set_step_seconds(1.0);
	for (int k = 0; k < 5; ++k) {
		const Violations wrong = check_all(builtin_species(), all.b.sim->step(), all.b.sim->equilibria());
		REQUIRE_MESSAGE(wrong.empty(), wrong.front());
	}
	CHECK(mol_of(all.b.sim->world(), all.plate, builtin::graphite) == within(FEED * 5.0, 1e-12, 2e-12));
	CHECK(mol_of(all.b.sim->world(), all.b.air, builtin::carbon_dioxide) == 0.0);
	Sooted out = sooted(1e-6);
	REQUIRE(out.b.sim->world().set_off(out.b.zone, process_bit(Process::Reaction)) == Refusal::None);
	out.b.sim->set_step_seconds(1.0);
	CHECK(check_all(builtin_species(), out.b.sim->step(), out.b.sim->equilibria()).empty());
	CHECK(mol_of(out.b.sim->world(), out.plate, builtin::graphite) == 0.0);
}

TEST_CASE("soot: refused on an edge that lets a phase through, a feed's, or past a mol a second (Stage 538)") {
	Sooted s = sooted(1e-7);
	World &w = s.b.sim->world();
	CHECK(w.set_soot(s.wall, 0.0) == Refusal::None);
	CHECK(w.set_soot(s.wall, -1.0) == Refusal::BadValue);
	CHECK(w.set_soot(s.wall, 2.0) == Refusal::BadValue);
	CHECK(w.set_soot(s.b.across, 1e-7) == Refusal::BadValue);
	CHECK(w.set_soot(s.b.feed, 1e-7) == Refusal::BadValue);
	CHECK(w.set_soot(EdgeId{ 99 }, 1e-7) == Refusal::UnknownEdge);
}

TEST_CASE("soot: it burns off a wall by the share it is given, whatever the step, into carbon dioxide of the air's oxygen; none with no oxygen (Stage 538)") {
	double left[3] = {};
	const double lengths[3] = { 1.0 / 60.0, 1.0, 10.0 };
	for (int i = 0; i < 3; ++i) {
		Sooted s = sooted(1e-7);
		World &w = s.b.sim->world();
		EdgeId face;
		REQUIRE(w.connect(s.plate, s.b.air, PHASES_NONE, &face, 0.0) == Refusal::None);
		s.b.sim->set_step_seconds(lengths[i]);
		const auto run = [&](double seconds) {
			for (int k = 0; k < static_cast<int>(std::lround(seconds / lengths[i])); ++k) {
				const Violations wrong = check_all(builtin_species(), s.b.sim->step(), s.b.sim->equilibria());
				REQUIRE_MESSAGE(wrong.empty(), wrong.front());
			}
		};
		run(60.0);
		REQUIRE(w.set_soot(s.wall, 0.0) == Refusal::None);
		const double black = mol_of(w, s.plate, builtin::graphite), was = mol_of(w, s.b.air, builtin::carbon_dioxide), fed = mol_of(w, s.b.main, builtin::methane);
		REQUIRE(black > 0.0);
		REQUIRE(w.set_burnt(face, 0.05) == Refusal::None);
		run(60.0);
		left[i] = mol_of(w, s.plate, builtin::graphite);
		CHECK(left[i] == within(black * std::exp(-3.0), 1e-12, 1e-9));
		CHECK(mol_of(w, s.b.air, builtin::carbon_dioxide) - was == within(fed - mol_of(w, s.b.main, builtin::methane) + black - left[i], 1e-9, 1e-11));
	}
	CHECK(left[0] == within(left[2], 1e-12, 1e-9));
	// refused where it is no wall's face
	Sooted s = sooted(1e-7);
	CHECK(s.b.sim->world().set_burnt(s.wall, 0.1) == Refusal::BadValue);
	CHECK(s.b.sim->world().set_burnt(s.b.feed, 0.1) == Refusal::BadValue);
	CHECK(s.b.sim->world().set_burnt(EdgeId{ 99 }, 0.1) == Refusal::UnknownEdge);
}

TEST_CASE("BF1: the soot a feed lays is counted among what its gas became; it fires on a corrupted trace (Stage 538)") {
	Sooted s = sooted(1e-6);
	s.b.sim->set_step_seconds(0.5);
	const SpeciesTable &table = builtin_species();
	s.b.sim->step();
	const StepTrace trace = s.b.sim->step();
	const Violations clean = check_BF1(table, trace);
	REQUIRE_MESSAGE(clean.empty(), clean.front());
	const auto fires = [&](const char *what, const auto &spoil) {
		StepTrace bad = trace;
		spoil(bad);
		CHECK_MESSAGE(!check_BF1(table, bad).empty(), what);
	};
	const auto laid = [&](StepTrace &t) -> LedgerEntry & {
		for (LedgerEntry &e : t.ledger) {
			if (e.edge == s.wall && e.kind == LedgerEntry::Kind::Transfer && !e.delta.empty()) {
				return e;
			}
		}
		FAIL("no soot was laid");
		return t.ledger.front();
	};
	fires("more than its wall takes", [&](StepTrace &t) { t.edges[static_cast<size_t>(s.wall.index)].soot *= 0.5; });
	fires("an atom more than came", [&](StepTrace &t) { laid(t).delta[0].amount.quanta -= 1; });
	fires("a gas for soot", [&](StepTrace &t) { laid(t).delta[0].species = builtin::steam; });
	fires("with no flame", [&](StepTrace &t) { t.burned.clear(); t.ledger = { laid(t) }; });
}

TEST_CASE("BF2: what burns off a wall is the solid it held, no more than its face's share, every atom of it out as gas at the wall's temperature; it fires on a corrupted trace (Stage 538)") {
	Sooted s = sooted(1e-6);
	World &w = s.b.sim->world();
	EdgeId face;
	REQUIRE(w.connect(s.plate, s.b.air, PHASES_NONE, &face, 0.0) == Refusal::None);
	REQUIRE(w.set_burnt(face, 0.2) == Refusal::None);
	s.b.sim->set_step_seconds(0.5);
	const SpeciesTable &table = builtin_species();
	for (int k = 0; k < 5; ++k) {
		s.b.sim->step();
	}
	const StepTrace trace = s.b.sim->step();
	REQUIRE(trace.burnt_off.size() == 1);
	const Violations clean = check_BF2(table, trace);
	REQUIRE_MESSAGE(clean.empty(), clean.front());
	const auto fires = [&](const char *what, const auto &spoil) {
		StepTrace bad = trace;
		spoil(bad);
		CHECK_MESSAGE(!check_BF2(table, bad).empty(), what);
	};
	const auto along = [&](StepTrace &t, bool in) -> LedgerEntry & {
		for (LedgerEntry &e : t.ledger) {
			if (e.edge == face && e.kind == LedgerEntry::Kind::Transfer && !e.delta.empty() && (e.to == s.plate) == in) {
				return e;
			}
		}
		FAIL("nothing crossed the face");
		return t.ledger.front();
	};
	fires("more than its share", [&](StepTrace &t) { t.edges[static_cast<size_t>(face.index)].burnt *= 0.5; });
	fires("an edge that burns none", [&](StepTrace &t) { t.edges[static_cast<size_t>(face.index)].burnt = 0.0; });
	fires("twice", [](StepTrace &t) { t.burnt_off.push_back(t.burnt_off[0]); });
	fires("unreported", [](StepTrace &t) { t.burnt_off.clear(); });
	fires("an atom of oxygen too many", [&](StepTrace &t) { along(t, true).delta[0].amount.quanta += 1; });
	fires("less made than burned", [&](StepTrace &t) { along(t, false).delta[0].amount.quanta -= 1; });
	fires("a solid out", [&](StepTrace &t) { along(t, false).delta[0].species = builtin::graphite; });
	fires("at another temperature", [](StepTrace &t) { t.burnt_off[0].gas_kelvin += 5.0; });
}
