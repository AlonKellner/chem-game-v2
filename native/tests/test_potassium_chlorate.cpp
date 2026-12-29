// (Stage 911, GAME_SPEC §7) Potassium chlorate heated with manganese dioxide, held to Goldblatt's thermogravimetry (thesis, Brunel
// University, 1998): 80 : 20 by weight, ground together, in nitrogen, its Table 4C's stretches at one temperature
#include "chem/builtin_ids.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"
#include "chem/world.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <utility>
#include <vector>

using namespace chem;

namespace {

constexpr double CHLORATE = 1e-3; // mol, all of it as it was weighed out

Amount mol(double n) {
	return Amount{ static_cast<int64_t>(std::llround(n / MOL_PER_QUANTUM)) };
}

struct Pan {
	std::unique_ptr<Simulation> sim;
	CellId cell;
	double gone() const { // the share of the chlorate that has come apart
		return 1.0 - static_cast<double>(sim->world().amount(cell, builtin::potassium_chlorate).quanta) / static_cast<double>(mol(CHLORATE).quanta);
	}
	void run(int steps) {
		for (int i = 0; i < steps; ++i) {
			const Violations v = check_all(builtin_species(), sim->step(), sim->equilibria());
			REQUIRE_MESSAGE(v.empty(), v.front());
		}
	}
};

// `gone` of the chlorate already chloride, the dioxide `share` of the moles as they were weighed out, held at `celsius` in nitrogen
Pan pan(double celsius, double gone, double share, double seconds) {
	World::Builder b(builtin_species());
	Pan out;
	out.cell = b.add_cell("pan");
	b.set_amount(out.cell, builtin::potassium_chlorate, mol(CHLORATE * (1.0 - gone))).set_temperature(out.cell, celsius + 273.15);
	b.set_amount(out.cell, builtin::nitrogen, mol(1.0));
	if (gone > 0.0) {
		b.set_amount(out.cell, builtin::potassium_chloride, mol(CHLORATE * gone));
	}
	if (share > 0.0) {
		b.set_amount(out.cell, builtin::manganese_dioxide, mol(CHLORATE * share / (1.0 - share)));
	}
	const CellId bath = b.add_reservoir("bath", celsius + 273.15);
	b.add_edge(out.cell, bath, PHASES_NONE, 1000.0);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_step_seconds(seconds);
	return out;
}

struct Isotherm {
	int run;
	double celsius, before, after, minutes, share;
};

// the game's rate over a stretch over the measured one, both first order between the same two shares
double ratio(const Isotherm &s) {
	Pan p = pan(s.celsius, s.before, s.share, s.minutes * 60.0 / 200.0);
	p.run(200);
	const double made = std::log((1.0 - s.before) / (1.0 - p.gone())), measured = std::log((1.0 - s.before) / (1.0 - s.after));
	MESSAGE("run " << s.run << ", " << s.celsius << " C, " << s.minutes << " min from " << s.before << ": " << p.gone() << " gone against " << s.after << ", its rate " << made / measured
				   << " of the measured");
	return made / measured;
}

} // namespace

TEST_CASE("measured: potassium chlorate with manganese dioxide loses its oxygen at Goldblatt's rates, 260 to 339 C (Stage 911)") {
	// the limit is Stage 914's for a solid's measured rate (copper oxide's, 25 %), written and signed before this law was fitted
	constexpr double WITHIN = 0.25;
	for (const Isotherm &s : { Isotherm{ 208, 265.0, 0.09, 0.26, 24.0, 0.2592 }, { 208, 331.0, 0.37, 0.79, 24.0, 0.2592 }, { 5672, 262.0, 0.24, 0.50, 43.0, 0.2592 },
				 { 5753, 261.0, 0.09, 0.42, 40.0, 0.2601 }, { 5753, 327.0, 0.44, 0.86, 26.0, 0.2601 }, { 5766, 260.0, 0.07, 0.27, 28.0, 0.2601 } }) {
		CHECK(ratio(s) == doctest::Approx(1.0).epsilon(WITHIN));
	}
	// KNOWN WRONG, past the 25 %, said and not held (potassium_chlorate_decomposition_rate): two of the eight fitted, 0.48 and 1.96 of the
	// measured rate, and the run left out of the fit, 1.56 (its number was seen before the law was written: no blind check)
	for (const Isotherm &s : { Isotherm{ 5672, 329.0, 0.61, 0.96, 23.0, 0.2592 }, { 5766, 339.0, 0.38, 0.68, 22.0, 0.2601 }, { 5693, 316.0, 0.28, 0.88, 77.0, 0.2592 } }) {
		ratio(s);
	}
}

TEST_CASE("potassium chlorate all but stands without manganese dioxide at 330 C; a little of it does less than a full share, more than a full share no more, and none is used up (Stage 911)") {
	Pan bare = pan(330.0, 0.0, 0.0, 60.0);
	bare.run(60);
	CHECK(bare.gone() < 1e-3); // (Stage 1037: its own coming apart, some 1e-4 in the hour)
	const auto rate = [](double share) {
		Pan p = pan(300.0, 0.0, share, 10.0);
		const int64_t there = p.sim->world().amount(p.cell, builtin::manganese_dioxide).quanta;
		p.run(60);
		CHECK(p.sim->world().amount(p.cell, builtin::manganese_dioxide).quanta == there);
		return -std::log(1.0 - p.gone());
	};
	const double full = rate(0.096), more = rate(0.26), little = rate(0.0096);
	MESSAGE("ten minutes at 300 C: " << full << " at a full share, " << more << " at 0.26, " << little << " at a tenth of a full share");
	CHECK(more == doctest::Approx(full).epsilon(1e-3));
	CHECK(little / full == doctest::Approx(std::pow(0.1, 0.56)).epsilon(0.01));
}

TEST_CASE("potassium chlorate gives three moles of oxygen for two of itself, the same in long steps as in short ones (Stage 911)") {
	Pan fine = pan(330.0, 0.0, 0.26, 5.0), coarse = pan(330.0, 0.0, 0.26, 300.0);
	fine.run(240);
	coarse.run(4);
	MESSAGE("twenty minutes at 330 C: " << fine.gone() << " gone in 5 s steps, " << coarse.gone() << " in 300 s steps");
	CHECK(coarse.gone() == doctest::Approx(fine.gone()).epsilon(0.02));
	const auto held = [&](SpeciesId s) { return static_cast<double>(fine.sim->world().amount(fine.cell, s).quanta); };
	// (Stage 1037) what comes apart without the dioxide, some millionths here, makes a perchlorate, a chloride and an oxygen
	const double alone = held(builtin::potassium_perchlorate), beside = held(builtin::potassium_chloride) - alone;
	CHECK(alone / beside < 1e-4);
	CHECK((held(builtin::oxygen) - alone) / beside == doctest::Approx(1.5).epsilon(1e-9));
}

// (Stage 1037) Potassium chlorate alone: Freeman and Rudloff, AD0814879 (1967), Fig. 22 (p. 69) and Table 4 (p. 71); the law itself is
// from their AD0832051 (1968), Fig. 10, at 480 C, and 51 kcal/mol: nothing here is fitted to what it is checked against
TEST_CASE("measured: potassium chlorate alone gives a third of its oxygen at Freeman and Rudloff's rate, 535 and 560 C (Stage 1037)") {
	constexpr double WITHIN = 0.25; // Stage 914's limit for a solid's measured rate, taken before Fig. 22 was read (docs/TDD_1037)
	constexpr double FIRST_STAGE = 82.0 / 3.0; // mg: a third of all Fig. 22's samples lose
	const auto compared = [&](double celsius, double lost_mg) {
		Pan p = pan(celsius, 0.0, 0.0, 6.0);
		p.run(100); // ten minutes
		const double gone = p.gone(), measured = lost_mg / FIRST_STAGE;
		const double over = gone / (1.0 - gone) / (measured / (1.0 - measured)); // second-order rates
		MESSAGE(celsius << " C, ten minutes: " << gone * FIRST_STAGE << " mg against " << lost_mg << ", its rate " << over << " of the measured");
		return over;
	};
	CHECK(compared(535.0, 8.37) == doctest::Approx(1.0).epsilon(WITHIN));
	CHECK(compared(560.0, 14.98) == doctest::Approx(1.0).epsilon(WITHIN));
	// KNOWN WRONG, said and not held (potassium_chlorate_alone_rate): the figure's 550 C run loses less in ten minutes than its 535 C run, so
	// no law that rises with temperature meets all four
	compared(550.0, 6.70);
	compared(555.0, 11.40);
}

TEST_CASE("potassium chlorate alone, the known wrong: past three quarters of its first stage the oxygen comes too slowly, the perchlorate standing (Stage 1037)") {
	// Table 4's nine runs of the pure salt, the rate at a quarter of all the oxygen, mg/min: printed, and held to no limit
	// (potassium_chlorate_alone_rate)
	for (const auto &[celsius, measured] : { std::pair{ 631.0, 13.3 }, { 637.0, 16.0 }, { 573.0, 3.55 }, { 591.0, 5.25 }, { 553.0, 0.98 }, { 535.0, 0.52 }, { 581.0, 3.8 }, { 550.0, 0.93 }, { 557.0, 0.94 } }) {
		Pan p = pan(celsius, 0.0, 0.0, 1.0);
		double before = 0.0;
		int steps = 0;
		while (p.gone() < 0.75 && steps < 20000) {
			before = p.gone();
			p.run(1);
			++steps;
		}
		const double rate = (p.gone() - before) * 60.0 * 82.0 / 3.0;
		MESSAGE(celsius << " C: " << rate << " mg/min at a quarter of all the oxygen, " << rate / measured << " of the measured " << measured);
		CHECK(p.gone() >= 0.75);
		CHECK(rate > 0.0);
	}
}

TEST_CASE("potassium chlorate alone makes as much perchlorate as chloride and a mole of oxygen for two of itself, the same in long steps as in short ones (Stage 1037)") {
	Pan fine = pan(560.0, 0.0, 0.0, 2.0), coarse = pan(560.0, 0.0, 0.0, 300.0);
	fine.run(600);
	coarse.run(4);
	MESSAGE("twenty minutes at 560 C: " << fine.gone() << " gone in 2 s steps, " << coarse.gone() << " in 300 s steps");
	CHECK(fine.gone() > 0.5);
	CHECK(coarse.gone() == doctest::Approx(fine.gone()).epsilon(0.02));
	const auto held = [&](SpeciesId s) { return static_cast<double>(fine.sim->world().amount(fine.cell, s).quanta); };
	CHECK(held(builtin::potassium_perchlorate) == held(builtin::potassium_chloride));
	CHECK(held(builtin::oxygen) == held(builtin::potassium_chloride));
}
