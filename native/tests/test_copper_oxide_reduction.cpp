// (Stage 914, GAME_SPEC §7) Copper oxide reduced by hydrogen, held to Bond and Clark, ORNL-2815 (1960): 1 g of crushed reagent-grade
// oxide under 44 um in flowing hydrogen, 112 to 216 C, its rate k (0.3 + x)(1 - x) in the share x reduced
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <vector>

using namespace chem;

namespace {

constexpr double OXIDE = 1.0 / 79.545; // mol: their gram

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

struct Furnace {
	std::unique_ptr<Simulation> sim;
	CellId cell;
	double share() const {
		return static_cast<double>(sim->world().amount(cell, builtin::copper).quanta) / static_cast<double>(mol(OXIDE).quanta);
	}
};

// the oxide in `hydrogen` mol of hydrogen (their stream: far more than it takes), held at `celsius`
Furnace furnace(double celsius, double hydrogen, double nitrogen, double seconds, bool held = true) {
	World::Builder b(builtin_species());
	Furnace out;
	out.cell = b.add_cell("tube");
	b.set_amount(out.cell, builtin::copper_oxide, mol(OXIDE)).set_temperature(out.cell, celsius + 273.15);
	if (hydrogen > 0.0) {
		b.set_amount(out.cell, builtin::hydrogen, mol(hydrogen));
	}
	if (nitrogen > 0.0) {
		b.set_amount(out.cell, builtin::nitrogen, mol(nitrogen));
	}
	if (held) {
		const CellId bath = b.add_reservoir("bath", celsius + 273.15);
		b.add_edge(out.cell, bath, PHASES_NONE, 1000.0);
	}
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_step_seconds(seconds);
	return out;
}

// the minutes from a tenth reduced to nine tenths, and to a half from the start
void run(Furnace &t, double seconds, double &middle, double &half) {
	double at = 0.0, tenth = -1.0, was = 0.0;
	half = middle = -1.0;
	for (int i = 0; i < 20000 && middle < 0.0; ++i) {
		const Violations v = check_all(builtin_species(), t.sim->step(), t.sim->equilibria());
		REQUIRE_MESSAGE(v.empty(), v.front());
		const double now = t.share();
		const auto met = [&](double x) { return at + seconds * (x - was) / (now - was); };
		tenth = tenth < 0.0 && now >= 0.1 ? met(0.1) : tenth;
		half = half < 0.0 && now >= 0.5 ? met(0.5) / 60.0 : half;
		middle = now >= 0.9 ? (met(0.9) - tenth) / 60.0 : middle;
		at += seconds;
		was = now;
	}
}

} // namespace

TEST_CASE("measured: copper oxide is reduced by hydrogen at Bond and Clark's constants, 112 to 216 C (Stage 914)") {
	// their Table 4, the crushed wire's k0 a minute: log10((0.3 + x) / (1 - x)) rises by k0 a minute
	for (const auto &[celsius, k0] : { std::pair{ 112.0, 0.00498 }, { 148.0, 0.026 }, { 190.0, 0.0655 }, { 216.0, 0.154 } }) {
		const double measured = std::log10((1.2 / 0.1) / (0.4 / 0.9)) / k0; // minutes from a tenth to nine tenths
		const double seconds = measured * 60.0 / 200.0;
		Furnace t = furnace(celsius, 1.0, 0.0, seconds);
		double middle = 0.0, half = 0.0;
		run(t, seconds, middle, half);
		MESSAGE(celsius << " C: a tenth to nine tenths in " << middle << " min against " << measured << "; half from the start in " << half);
		CHECK(middle == doctest::Approx(measured).epsilon(0.25));
	}
}

TEST_CASE("copper oxide in hydrogen: the same in long steps as in short ones; it stands in nitrogen, and in hydrogen at a room's temperature (Stage 914)") {
	Furnace fine = furnace(190.0, 1.0, 0.0, 5.0), coarse = furnace(190.0, 1.0, 0.0, 300.0);
	for (int i = 0; i < 120; ++i) {
		fine.sim->step();
	}
	coarse.sim->step();
	coarse.sim->step();
	MESSAGE("ten minutes at 190 C: " << fine.share() << " in 5 s steps, " << coarse.share() << " in 300 s steps");
	CHECK(coarse.share() == doctest::Approx(fine.share()).epsilon(0.02));
	Furnace alone = furnace(216.0, 0.0, 1.0, 60.0), cold = furnace(20.0, 1.0, 0.0, 60.0);
	for (int i = 0; i < 60; ++i) {
		alone.sim->step();
		cold.sim->step();
	}
	MESSAGE("an hour in nitrogen at 216 C: " << alone.share() << "; in hydrogen at 20 C: " << cold.share());
	CHECK(alone.share() == 0.0);
	CHECK(cold.share() < 1e-2);
}

TEST_CASE("copper oxide in too little hydrogen stops where the hydrogen does, every element and the energy kept (Stage 914)") {
	Furnace t = furnace(300.0, 0.4 * OXIDE, 0.02, 1.0, false);
	for (int i = 0; i < 600; ++i) {
		const Violations v = check_all(builtin_species(), t.sim->step(), t.sim->equilibria());
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
	MESSAGE("reduced " << t.share() << " of it");
	CHECK(t.share() == doctest::Approx(0.4).epsilon(0.001));
}
