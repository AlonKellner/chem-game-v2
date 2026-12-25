// Blending in a stirred vessel (GAME_SPEC §6 Blending, Stage 697): a stirred column's layers that mix go toward one in
// Grenville and Nienow's time, n theta Po^(1/3) (D/T)^2 = 5.2 to 95 %, every layer at once, no further than the work
// pays (Linden's 0.2 of it); unstirred, they stay; the knob M12 off (Ideal::Blended), as far as the work pays at once.
// BL1 holds each stirred column to it. Every invariant holds at every step.
#include "tables.hpp"
#include "chem/builtin_ids.hpp"
#include "chem/conduit.hpp"
#include "chem/invariants.hpp"
#include "chem/sim.hpp"
#include "chem/thermo.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <string>
#include <vector>

using namespace chem;

namespace {

constexpr double PI = 3.14159265358979323846;
constexpr double RADIUS = 0.033; // m: a 250 mL beaker's inside
constexpr double BAR = 0.025; // m: a 25 mm stir bar (data/glassware.json)

Amount amount_of(double mol) {
	bool ok = false;
	const Amount a = amount_from_mol(mol, ok);
	REQUIRE(ok);
	return a;
}

struct Bench {
	CellId air, top;
	std::vector<CellId> layers;
	std::unique_ptr<Simulation> sim;
};

// a 250 mL beaker open to the room, a column of seven layers: 80 g of water over 80 g, a little nickel sulfate in the
// upper and a little more copper sulfate in the lower (the lower a hair the denser: what holds them two is what is
// dissolved, not the work it takes to stir them)
Bench beaker(double nickel = 0.004, double copper = 0.006) {
	const SpeciesTable &table = builtin_species();
	World::Builder b(table);
	Bench out;
	out.air = b.add_cell("air");
	b.set_amount(out.air, builtin::nitrogen, amount_of(10.0)).set_amount(out.air, builtin::oxygen, amount_of(2.6)).set_temperature(out.air, 293.15);
	out.top = b.add_rigid_cell("beaker", 250e-6);
	b.add_edge(out.top, out.air, PHASES_GAS);
	b.set_amount(out.top, builtin::glass, amount_of(80.0 / 60.08));
	CellId over = out.top;
	for (int i = 0; i < 7; ++i) {
		const CellId layer = b.add_layer_cell("beaker layer " + std::to_string(i + 1));
		b.add_column_edge(layer, over);
		out.layers.push_back(layer);
		over = layer;
	}
	b.set_column(out.top, PI * RADIUS * RADIUS);
	b.set_amount(out.top, builtin::water, amount_of(80.0 / 18.015)).set_temperature(out.top, 293.15);
	b.set_amount(out.top, builtin::nickel_sulfate_aq, amount_of(nickel));
	b.set_amount(out.layers[0], builtin::water, amount_of(80.0 / 18.015)).set_amount(out.layers[0], builtin::copper_sulfate_aq, amount_of(copper)).set_temperature(out.layers[0], 293.15);
	std::string why;
	auto world = b.build(&why);
	REQUIRE_MESSAGE(world, why);
	out.sim = std::make_unique<Simulation>(std::move(*world), std::vector<Reaction>(builtin_reactions().begin(), builtin_reactions().end()));
	out.sim->set_checking(false); // (run() holds every step to every invariant)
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

// steps, each held to every invariant; the last step's trace
StepTrace run(Bench &b, int steps) {
	const std::vector<Reaction> eq = equilibria();
	StepTrace trace;
	for (int s = 0; s < steps; ++s) {
		trace = b.sim->step();
		const Violations v = check_all(builtin_species(), trace, eq);
		REQUIRE_MESSAGE(v.empty(), v.front());
	}
	return trace;
}

double dissolved(const Bench &b, CellId c, std::string_view element) {
	return testing::element_mol(builtin_species(), b.sim->world().snapshot_cell(c), element, Phase::Aqueous);
}

// the cells that hold liquid, from the top down (the top first; the column as it has grown)
std::vector<CellId> wet(const Bench &b) {
	std::vector<CellId> all{ b.top };
	for (CellId at = b.top;;) {
		CellId next{};
		for (const Edge &e : b.sim->world().edges()) {
			if (e.open && e.column && e.b == at) {
				next = e.a;
			}
		}
		if (next.index < 0) {
			break;
		}
		all.push_back(next);
		at = next;
	}
	std::vector<CellId> out;
	for (const CellId c : all) {
		if (b.sim->world().snapshot_cell(c).amount[static_cast<size_t>(builtin::water.index)] > 0) {
			out.push_back(c);
		}
	}
	return out;
}

// how far the nickel has gone into the lowest wet layer, of the way to one: its share there over the share of the
// liquid that layer holds (0: none there; 1: blended)
double progress(const Bench &b) {
	const std::vector<CellId> cells = wet(b);
	if (cells.size() < 2) {
		return 1.0;
	}
	double all = 0.0, water = 0.0;
	for (const CellId c : cells) {
		all += dissolved(b, c, "Ni");
		water += static_cast<double>(b.sim->world().snapshot_cell(c).amount[static_cast<size_t>(builtin::water.index)]);
	}
	const CellId low = cells.back();
	const double share = static_cast<double>(b.sim->world().snapshot_cell(low).amount[static_cast<size_t>(builtin::water.index)]) / water;
	return dissolved(b, low, "Ni") / all / share;
}

} // namespace

TEST_CASE("measured: a stirred vessel's blend time is Grenville and Nienow's (Stage 697)") {
	// Grenville and Nienow 2003, as Fort and Jirout 2011 quote it (eq. 1): n theta_95 Po^(1/3) (D/T)^2 = 5.20, H/T = 1. At
	// Fort and Jirout's own conditions (their Table 3: T 300 mm, a six-blade pitched-blade turbine of D/T 1/3, Po 1.65,
	// 133 rpm, water): the power Po rho n^3 D^5, and the law's time from it alone
	const double t = 0.3, d = t / 3.0, po = 1.65, n = 133.0 / 60.0, rho = 998.2;
	const double watts = po * rho * n * n * n * d * d * d * d * d;
	const double theta = blend_seconds(watts, d, t, rho);
	const double k = n * theta * std::cbrt(po) * (d / t) * (d / t);
	MESSAGE("P " << watts << " W, theta_95 " << theta << " s, n theta Po^(1/3) (D/T)^2 = " << k);
	CHECK(k == doctest::Approx(5.20).epsilon(1e-9));
	CHECK(builtin_flow().blend == 5.2);
	CHECK(builtin_flow().blend_homogeneity == 0.95);
	// Fort and Jirout measured the same vessel faster, n theta_95 28.6 +- 2.2 (their eq. 11: the 5.20 at 98 %, as they
	// injected into the impeller's stream): the law is Grenville's, theirs within the 40 % its spread and that account for
	const double measured = 28.6;
	MESSAGE("n theta_95: the law's " << n * theta << ", Fort and Jirout's measured " << measured);
	CHECK(n * theta / measured < 1.45);
	CHECK(n * theta / measured > 1.0);
	// nothing stirs it: no time to blend in
	CHECK(std::isinf(blend_seconds(0.0, d, t, rho)));
	CHECK(blend_share(1.0 / 60.0, blend_seconds(0.0, d, t, rho)) == 0.0);
	// a stir bar in a beaker: the game's stirrer, 0.01 W, a 25 mm bar, 66 mm across, water: seconds
	const double beaker = blend_seconds(0.01, BAR, 2.0 * RADIUS, 998.2);
	MESSAGE("a stirred 250 mL beaker blends to 95 % in " << beaker << " s");
	CHECK(beaker > 2.0);
	CHECK(beaker < 6.0);
}

TEST_CASE("measured: the time to blend to 98 % over that to 95 % is Fort and Jirout's (Stage 697)") {
	// what is left falls as a logarithmic law (their eq. 6 to 8): n theta_98 / n theta_95 = ln 50 / ln 20 = 1.305; measured
	// 1.30 +- 0.10 for a six-blade and 1.30 +- 0.08 for a TX 335 turbine (their Table 3). The law's share in a step, to
	// 98 %: the time that takes it there over theta_95
	const double theta = 3.0;
	double left = 1.0, t = 0.0;
	const double dt = 1.0 / 600.0;
	while (left > 0.02) {
		left *= 1.0 - blend_share(dt, theta);
		t += dt;
	}
	MESSAGE("theta_98 / theta_95 = " << t / theta);
	CHECK(t / theta == doctest::Approx(1.30).epsilon(0.10 / 1.30));
	CHECK(t / theta == doctest::Approx(std::log(50.0) / std::log(20.0)).epsilon(1e-3));
	// and 95 % in theta_95, to the step
	left = 1.0;
	t = 0.0;
	while (left > 0.05) {
		left *= 1.0 - blend_share(dt, theta);
		t += dt;
	}
	CHECK(t == doctest::Approx(theta).epsilon(1e-3));
}

TEST_CASE("blending: stirred, two layers of one density go 95 % of the way to one in Grenville's time, every step no further than it lets them; unstirred they stay (Stage 697)") {
	Bench stirred = beaker(), still = beaker();
	run(stirred, 2);
	run(still, 2);
	REQUIRE(stirred.sim->world().set_stirring(stirred.top, 0.01) == Refusal::None);
	REQUIRE(stirred.sim->world().set_stirrer(stirred.top, BAR) == Refusal::None);
	const StepTrace first = run(stirred, 1);
	REQUIRE(first.blended.size() == 1);
	const Blended &b = first.blended.front();
	CHECK(b.watts == 0.01);
	CHECK(b.stirrer == BAR);
	CHECK(b.width == doctest::Approx(2.0 * RADIUS).epsilon(1e-6)); // (a straight beaker: its width at every height)
	const double theta = b.seconds;
	MESSAGE("theta_95 " << theta << " s; the first step's share " << b.share << " of " << blend_share(STEP_SECONDS, theta));
	CHECK(b.share == doctest::Approx(blend_share(STEP_SECONDS, theta)).epsilon(1e-9)); // (one density: the work pays for all of it)
	CHECK(check_BL1(builtin_species(), first).empty());
	const int steps = static_cast<int>(std::lround(theta / STEP_SECONDS)) - 1;
	run(stirred, steps);
	run(still, steps + 1);
	const double went = progress(stirred), stayed = progress(still);
	MESSAGE("in theta_95: stirred " << went << " of the way to one, still " << stayed);
	CHECK(went == doctest::Approx(0.95).epsilon(0.02 / 0.95));
	CHECK(stayed < 0.01); // (diffusion's millimetres in three seconds)
	// in twice the time, as good as one
	run(stirred, steps + 1);
	CHECK(progress(stirred) > 0.99);
}

TEST_CASE("blending: the knob M12 off, stirred layers of one density are one as soon as the work pays, as before (Stage 697)") {
	Bench off = beaker();
	run(off, 2);
	REQUIRE(off.sim->world().set_ideal(off.top, ideal_bit(Ideal::Blended)) == Refusal::None);
	REQUIRE(off.sim->world().set_stirring(off.top, 0.01) == Refusal::None);
	const StepTrace trace = run(off, 2);
	CHECK(trace.blended.empty()); // (no time of their own: nothing BL1 reads)
	CHECK(wet(off).size() == 1);
}

TEST_CASE("blending: a stirred column's row of what gravity gave holds what was left unweighed, so Z1 reads the sum it was rounded from (Stage 1420)") {
	// green over blue with M9 off: what diffuses between them weighs nothing in the ledger while the stirrer raises the rest
	Bench b = beaker(0.064, 0.112);
	REQUIRE(b.sim->world().set_ideal(b.top, ideal_bit(Ideal::Sedimentation)) == Refusal::None);
	run(b, 2);
	REQUIRE(b.sim->world().set_stirring(b.top, 0.01) == Refusal::None);
	REQUIRE(b.sim->world().set_stirrer(b.top, BAR) == Refusal::None);
	int rows = 0;
	double most = 0.0;
	for (int s = 0; s < 40; ++s) {
		const StepTrace trace = run(b, 1); // (every invariant, Z1 among them)
		for (const Weighed &w : trace.weighed) {
			if (w.weight < 0 && w.cells.size() == 1 && w.cells.front() == b.sim->world().stirs_cell()) {
				++rows;
				most = std::max(most, std::fabs(w.unweighed) / JOULE_PER_QUANTUM);
			}
		}
	}
	MESSAGE(rows << " steps paid by the stirrer; left unweighed at most " << most << " quanta");
	CHECK(rows > 10);
	CHECK(most > 0.0); // (none in any row before: Z1 then fires where that part carries the sum over a half)
}

TEST_CASE("blending: a stirred column's potential energy rises by no more than Linden's 0.2 of the work, and by most of it where the work is what holds it back (Stage 697)") {
	// green over blue, the blue the denser: the work, not the time, holds the blending back
	Bench b = beaker(0.064, 0.112);
	run(b, 2);
	const auto potential = [&] {
		const SpeciesTable &table = builtin_species();
		double z = 0.0, out = 0.0;
		std::vector<CellId> cells{ b.top };
		cells.insert(cells.end(), b.layers.begin(), b.layers.end());
		for (size_t k = cells.size(); k-- > 0;) {
			const CellState &c = b.sim->world().snapshot_cell(cells[k]);
			double v = 0.0, kg = 0.0;
			for (size_t s = 0; s < c.amount.size(); ++s) {
				const SpeciesDef &d = table.species(SpeciesId{ static_cast<int32_t>(s) });
				if (c.amount[s] > 0 && !d.wall && (d.phase == Phase::Liquid || d.phase == Phase::Aqueous)) {
					v += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * d.molar_volume;
					kg += static_cast<double>(c.amount[s]) * MOL_PER_QUANTUM * static_cast<double>(table.molar_mass_ug(SpeciesId{ static_cast<int32_t>(s) })) * 1e-9;
				}
			}
			if (!(v > 0.0)) {
				continue;
			}
			v += volume_of_mixing(table, c, T0);
			const double h = v / (PI * RADIUS * RADIUS);
			out += kg * 9.80665 * (z + 0.5 * h);
			z += h;
		}
		return out;
	};
	Bench still = beaker(0.064, 0.112);
	run(still, 2);
	const double watts = 1e-3;
	REQUIRE(b.sim->world().set_stirring(b.top, watts) == Refusal::None);
	const double before = potential();
	const double before_still = [&] {
		std::swap(b, still);
		const double p = potential();
		std::swap(b, still);
		return p;
	}();
	const int steps = 6;
	StepTrace trace;
	for (int s = 0; s < steps; ++s) {
		trace = run(b, 1);
		CHECK(check_BL1(builtin_species(), trace).empty());
		REQUIRE(trace.blended.size() == 1);
		CHECK(trace.blended.front().share < blend_share(STEP_SECONDS, trace.blended.front().seconds)); // (the work holds it back)
	}
	run(still, steps);
	std::swap(b, still);
	const double after_still = potential();
	std::swap(b, still);
	const double gained = (potential() - before) - (after_still - before_still), paid = 0.2 * watts * steps * STEP_SECONDS;
	MESSAGE("gained " << gained * 1e6 << " uJ of " << paid * 1e6 << " uJ paid");
	CHECK(gained <= paid * 1.02);
	CHECK(gained >= paid * 0.8);
}

TEST_CASE("blending: BL1 holds a stirred column to its blend time, and fires on a trace that blended further, or timed it otherwise (Stage 697)") {
	Bench b = beaker();
	run(b, 2);
	REQUIRE(b.sim->world().set_stirring(b.top, 0.01) == Refusal::None);
	const StepTrace trace = run(b, 1);
	REQUIRE(trace.blended.size() == 1);
	REQUIRE(check_BL1(builtin_species(), trace).empty());
	StepTrace further = trace;
	further.blended.front().share = 2.0 * blend_share(trace.seconds, trace.blended.front().seconds); // twice as far as it lets
	const Violations fired = check_BL1(builtin_species(), further);
	REQUIRE_FALSE(fired.empty());
	CHECK(fired.front().rfind("BL1: ", 0) == 0);
	StepTrace sooner = trace;
	sooner.blended.front().seconds *= 0.5; // a time not the law's for what it recorded
	CHECK_FALSE(check_BL1(builtin_species(), sooner).empty());
	StepTrace unstirred = trace;
	unstirred.blended.front().watts = 0.0; // blended with nothing stirring it
	CHECK_FALSE(check_BL1(builtin_species(), unstirred).empty());
}

TEST_CASE("measured: a bubble column's liquid axial dispersion is Kato and Nishiwaki's (Stage 1380)") {
	// Kato and Nishiwaki 1971 (Kagaku Kogaku 35, 912-916), their own 12.2 cm column, air and water (their Fig. 6, E_L
	// against eps_G at u_G 2.0 to 7.0 cm/s, read from the figure: some 130, 150, 165, 190 and 215 cm^2/s). Their eq. 11 with
	// its holdup factor (eps_G / eps_G*)^alpha taken as one (the lab holds no gas holdup's correlation); the limit, set
	// before the run: within 25 % of each (their Fig. 7's scatter about eq. 11 is some 30 %; the factor dropped is under 20
	// % at these speeds, their eqs. 8 to 10)
	CHECK(builtin_flow().dispersion[0] == 13.0);
	CHECK(builtin_flow().dispersion[1] == 6.5);
	CHECK(builtin_flow().dispersion[2] == 0.8);
	const double column = 0.122;
	const double u_cm_s[] = { 2.0, 3.0, 4.0, 5.0, 7.0 }, read_cm2_s[] = { 130.0, 150.0, 165.0, 190.0, 215.0 };
	for (size_t i = 0; i < std::size(u_cm_s); ++i) {
		const double e = axial_dispersion(u_cm_s[i] * 1e-2, column) * 1e4;
		MESSAGE("u_G " << u_cm_s[i] << " cm/s: E_L " << e << " cm^2/s, their figure's some " << read_cm2_s[i]);
		CHECK(e == doctest::Approx(read_cm2_s[i]).epsilon(0.25));
	}
	// the law's own form: u_G D_T / E_L = 13 Fr / (1 + 6.5 Fr^0.8)
	const double u = 0.04, fr = u / std::sqrt(STANDARD_GRAVITY * column);
	CHECK(u * column / axial_dispersion(u, column) == doctest::Approx(13.0 * fr / (1.0 + 6.5 * std::pow(fr, 0.8))).epsilon(1e-12));
	// no gas, no dispersion
	CHECK(axial_dispersion(0.0, column) == 0.0);
}

// ---- (Stage 1505, GAME_SPEC §6 Blending) a weak stir: Grenville's transitional law (his 1992 thesis, as Yu 2023,
// Loughborough, §3.1.4.3 sets it out): Po^(1/3) Re = 183 / sqrt(Fo), Fo = mu theta / (rho T^2), +- 17.4 %, H = T. In the
// power that goes into the liquid, Po leaves it: theta = 183^2 T^2 nu (rho / (P D))^(2/3). Limits set before any number.
namespace {
constexpr double WATER_NU = 1.0034e-6; // m2/s: water at 20 C (mu 1.0016 mPa s over rho 998.2)
// Po^(1/3) Re by the power: (P D / rho)^(1/3) / nu
double group(double watts, double d, double rho, double nu) { return std::cbrt(watts * d / rho) / nu; }
} // namespace

TEST_CASE("measured: a weak stir's blend time is Grenville's transitional law, which meets the turbulent one at its own switch (Stage 1505)") {
	CHECK(builtin_flow().blend_transitional == 183.0);
	const double t = 0.3, d = t / 3.0, rho = 998.2;
	// the switch, where (P D / rho)^(1/3) / nu = 183^2 / 5.2: the two laws equal to rounding, the time continuous across it
	const double at = 183.0 * 183.0 / 5.2;
	const double watts = std::pow(at * WATER_NU, 3.0) * rho / d;
	CHECK(group(watts, d, rho, WATER_NU) == doctest::Approx(at).epsilon(1e-12));
	const double turbulent = 5.2 * t * t * std::cbrt(rho / (watts * d));
	CHECK(blend_seconds(watts, d, t, rho, WATER_NU) == doctest::Approx(turbulent).epsilon(1e-12));
	CHECK(blend_seconds(watts * (1.0 - 1e-9), d, t, rho, WATER_NU) == doctest::Approx(blend_seconds(watts * (1.0 + 1e-9), d, t, rho, WATER_NU)).epsilon(1e-8));
	// under it, at the source's constants: N theta Po^(2/3) Re (D/T)^2 = 183^2, whatever Po (1.65 and 0.3 alike)
	for (const double po : { 1.65, 0.3 }) {
		const double n = 0.5; // rev/s: Re = n D^2 / nu, some 5,000; Po^(1/3) Re under 6440 for both
		const double p = po * rho * n * n * n * std::pow(d, 5.0);
		REQUIRE(group(p, d, rho, WATER_NU) < at);
		const double theta = blend_seconds(p, d, t, rho, WATER_NU);
		const double re = n * d * d / WATER_NU;
		MESSAGE("Po " << po << ", Re " << re << ": theta_95 " << theta << " s");
		CHECK(n * theta * std::pow(po, 2.0 / 3.0) * re * (d / t) * (d / t) == doctest::Approx(183.0 * 183.0).epsilon(1e-9));
	}
	// above it, the turbulent law as Stage 697 has it, the viscosity not entering
	const double strong = watts * 100.0;
	CHECK(blend_seconds(strong, d, t, rho, WATER_NU) == doctest::Approx(blend_seconds(strong, d, t, rho, 0.5 * WATER_NU)).epsilon(1e-12));
	// nothing stirs it: no time to blend in, no division by nothing
	CHECK(std::isinf(blend_seconds(0.0, d, t, rho, WATER_NU)));
	CHECK(blend_share(1.0 / 60.0, blend_seconds(0.0, d, t, rho, WATER_NU)) == 0.0);
	CHECK_FALSE(std::isinf(blend_seconds(1e-300, d, t, rho, WATER_NU)));
	CHECK(blend_share(1.0 / 60.0, blend_seconds(1e-300, d, t, rho, WATER_NU)) >= 0.0);
}

TEST_CASE("measured: puzzle 4's brim-full cup at the stir's floor blends in the transitional law's half minute (Stage 1505)") {
	// a 50 mL beaker 40.4 mm inside, a 24 mm bar, its floor's power (Stage 1464: some 1.4 % of 10 mW), water at 20 C:
	// the group near 1,500, the law's some 24 s (H = T's; 33 s by the thesis's T^1.5 H^0.5 at its depth), not the turbulent law's 7
	const double watts = 1.4e-4, d = 0.024, t = 0.0404, rho = 998.2;
	const double g = group(watts, d, rho, WATER_NU);
	const double theta = blend_seconds(watts, d, t, rho, WATER_NU);
	MESSAGE("the group " << g << ", theta_95 " << theta << " s (turbulent " << 5.2 * t * t * std::cbrt(rho / (watts * d)) << " s)");
	CHECK(g < 183.0 * 183.0 / 5.2);
	CHECK(theta > 20.0);
	CHECK(theta < 50.0);
}
