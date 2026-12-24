// A spirit burner (GAME_SPEC §13, The spirit burner; §7, Burning in a flame; Stage 124): its bottle feeds its wick at
// Spalding's rate while it is lit, its zone burns the fuel's vapour by the gas law in air it draws by diffusion, its
// plume and its light carry heat away and a vessel over it takes its burnt gas's heat. Every lit step checked (every invariant).
#include "lab/flame.hpp"
#include "lab/lab.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>

namespace {

// a bench of a spirit burner, a balance, a 250 mL conical flask of 100 g of water; `burner` the burner's own fields
std::string bench(const std::string &burner = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30)" + burner + R"(, "at": [10, 12]},
			{"id": "scale", "kind": "balance", "model": "top_loading", "at": [1, 12]},
			{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 110, "at": [16, 7],
				"contents": {"water": {"g": 100}}}
		]})";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto made = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(made != nullptr, why);
	return made;
}

void must(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), command << ": " << why);
}

void run(lab::Lab &l, double seconds) {
	std::string why;
	REQUIRE_MESSAGE(l.advance(static_cast<int64_t>(std::llround(seconds * 60.0)), why), why);
	REQUIRE(!l.failed());
}

lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

// what its bottle and its wick hold of its fuel, liquid and vapour
double fuel_g(const lab::Lab &l) {
	double g = 0.0;
	for (const lab::SubstanceView &s : item(l, "lamp").contents) {
		g += s.species == "ethanol" || s.species == "ethanol_vapour" ? s.g : 0.0;
	}
	return g;
}

} // namespace

TEST_CASE("spirit burner: struck, it lights and burns at Spalding's rate, its flame held by what it loses; capped, it goes out (Stage 124)") {
	auto l = open(bench());
	CHECK(!item(*l, "lamp").lit);
	run(*l, 5.0);
	CHECK(!item(*l, "lamp").lit); // (unlit, it feeds nothing)
	CHECK(fuel_g(*l) == doctest::Approx(30.0).epsilon(1e-5)); // (its bottle's air holds its vapour)
	must(*l, R"({"do": "light", "burner": "lamp"})");
	run(*l, 10.0);
	REQUIRE(item(*l, "lamp").lit);
	const double before = fuel_g(*l);
	double hottest = 0.0, coolest = 1e9;
	for (int k = 0; k < 6; ++k) {
		run(*l, 10.0);
		hottest = std::max(hottest, item(*l, "lamp").celsius);
		coolest = std::min(coolest, item(*l, "lamp").celsius);
	}
	const double rate = (before - fuel_g(*l)) / 60.0, spalding = lab::flame::wick_kg_s(lab::flame::spirit()) * 1000.0;
	MESSAGE("its flame " << coolest << " to " << hottest << " C; it burns " << rate * 60.0 << " g a minute (Spalding's " << spalding * 60.0 << ")");
	CHECK(rate == doctest::Approx(spalding).epsilon(1e-3));
	CHECK(hottest - coolest < 5.0); // (steady)
	CHECK(coolest > 1200.0);
	must(*l, R"({"do": "snuff", "burner": "lamp"})");
	run(*l, 10.0);
	CHECK(!item(*l, "lamp").lit);
	const double capped = fuel_g(*l);
	run(*l, 10.0);
	CHECK(fuel_g(*l) == doctest::Approx(capped).epsilon(1e-9));
	CHECK(item(*l, "lamp").celsius < 100.0);
}

TEST_CASE("spirit burner: calibrated, its flame alone and radiating nothing stands at ethanol's adiabatic flame temperature, 2196 K (Stage 124)") {
	// (the air its plume entrains: data/flame.json's plume_mol_s, set so; docs/DATA_SOURCES.md, 'The spirit burner')
	auto l = open(bench(R"(, "radiant_fraction": 0)"));
	must(*l, R"({"do": "light", "burner": "lamp"})");
	run(*l, 30.0);
	double sum = 0.0;
	for (int k = 0; k < 60; ++k) {
		run(*l, 0.5);
		sum += item(*l, "lamp").celsius + 273.15;
	}
	MESSAGE("its zone at " << sum / 60.0 << " K");
	CHECK(sum / 60.0 == doctest::Approx(2196.0).epsilon(0.01));
}

TEST_CASE("spirit burner: weighed before and after, its loss is the fuel it burned (Stage 124)") {
	auto l = open(bench());
	must(*l, R"({"do": "weigh", "balance": "scale", "vessel": "lamp", "onto": true})");
	const double full = item(*l, "scale").display_g.value_or(0.0);
	MESSAGE("it weighs " << full << " g");
	CHECK(full == doctest::Approx(30.0 + lab::flame::spirit().glass_g).epsilon(0.01));
	must(*l, R"({"do": "unweigh", "balance": "scale"})");
	const double fuel = fuel_g(*l);
	must(*l, R"({"do": "light", "burner": "lamp"})");
	run(*l, 60.0);
	must(*l, R"({"do": "snuff", "burner": "lamp"})");
	run(*l, 5.0);
	must(*l, R"({"do": "weigh", "balance": "scale", "vessel": "lamp", "onto": true})");
	const double after = item(*l, "scale").display_g.value_or(0.0);
	MESSAGE("it lost " << full - after << " g; its bottle " << fuel - fuel_g(*l) << " g");
	CHECK(full - after == doctest::Approx(fuel - fuel_g(*l)).epsilon(0.02));
}

TEST_CASE("spirit burner: under a flask of water, it warms the water by its burnt gas's heat, and a save made mid-burn goes on exactly (Stage 124)") {
	auto l = open(bench());
	must(*l, R"({"do": "heat", "burner": "lamp", "vessel": "flask"})");
	const double fuel = fuel_g(*l), cold = item(*l, "flask").celsius;
	must(*l, R"({"do": "light", "burner": "lamp"})");
	for (int k = 0; k < 6; ++k) {
		run(*l, 10.0);
		const lab::ItemView f = item(*l, "flask");
		MESSAGE((k * 10 + 10) << " s: flame " << item(*l, "lamp").celsius << " C, floor " << (f.wall_c.empty() ? 0.0 : f.wall_c[0]) << " C, ring 1 " << (f.wall_c.size() > 1 ? f.wall_c[1] : 0.0) << " C, water " << f.celsius << " C");
	}
	const std::string saved = l->save();
	std::string why;
	auto again = lab::Lab::load(saved, why);
	REQUIRE_MESSAGE(again != nullptr, why);
	run(*l, 30.0);
	run(*again, 30.0);
	CHECK(again->digest() == l->digest());
	const double burned = fuel - fuel_g(*l), warmed = item(*l, "flask").celsius - cold;
	const double heat_j = burned / 46.068 * 1235.5e3, took_j = 100.0 * 4.18 * warmed;
	MESSAGE("burned " << burned << " g, the water " << warmed << " K warmer: " << 100.0 * took_j / heat_j << " % of its heat; its flame " << item(*l, "lamp").celsius << " C");
	CHECK(warmed > 1.0);
	CHECK(took_j < heat_j);
}

TEST_CASE("measured: a spirit burner's film is ethanol's: its burning constant, 8 (k/cp) ln(1 + B) / rho, with Kanury's B 3.25 is the measured 0.81 mm^2/s (Stage 124)") {
	// (K for ethanol's drop: 0.81 mm^2/s measured, NPTEL 101104014 lecture 32, after Godsave 1953; B Kanury's, in Arpaci and
	// Selamet 1991; liquid ethanol at 20 C, 789 kg/m^3)
	const lab::flame::Spirit &s = lab::flame::spirit();
	CHECK(s.b_number == doctest::Approx(3.25));
	const double k = 8.0 * s.film_k_over_cp * std::log(1.0 + s.b_number) / 789.0;
	MESSAGE("K " << k * 1e6 << " mm^2/s");
	CHECK(k * 1e6 == doctest::Approx(0.81).epsilon(0.005));
}

TEST_CASE("measured: a spirit burner is lit while its zone stands above ethanol's autoignition, 363 C, and radiates 0.22 of what it burns (Stage 124)") {
	// (363 C: Prudent Practices' laboratory chemical safety summary of ethanol; 0.22 +- 0.02, methanol's pool flame's
	// radiant fraction, NIST TN 2083, none read for ethanol's)
	CHECK(lab::flame::spirit().autoignition == doctest::Approx(363.0 + 273.15));
	CHECK(lab::flame::spirit().radiant_fraction == doctest::Approx(0.22));
	auto l = open(bench());
	must(*l, R"({"do": "light", "burner": "lamp"})");
	run(*l, 2.0); // (the match's second over)
	for (int k = 0; k < 20; ++k) {
		run(*l, 1.0);
		const lab::ItemView v = item(*l, "lamp");
		CHECK(v.lit == (v.celsius > 363.0));
	}
	const lab::ItemDebug d = l->debug("lamp");
	double radiated = 0.0, burned = 0.0;
	for (const lab::FlowDebug &f : d.flows) {
		radiated -= f.with == "room" && f.process == "heat" ? f.watts : 0.0;
	}
	for (const lab::ReactionDebug &r : d.reactions) {
		burned += r.id == "ethanol_combustion" ? r.rate_mol_s : 0.0;
	}
	// the vapour's heat of combustion to steam, the table's: 2 CO2 (-393.51), 3 H2O(g) (-241.826), the vapour -234.249 kJ/mol
	const double released = burned * (2.0 * 393.51 + 3.0 * 241.826 - 234.249) * 1e3;
	MESSAGE("it radiates " << radiated << " W of the " << released << " W it releases");
	// (Stage 128: within 3 %: the radiating edge's conductance is set from the step before's heat and the zone's
	// temperature at the step's start, and the step reacts first, so it carries a little more than 0.22 of it at 1/60 s)
	CHECK(radiated / released == doctest::Approx(0.22).epsilon(0.03));
	must(*l, R"({"do": "snuff", "burner": "lamp"})");
	for (int k = 0; k < 10; ++k) {
		run(*l, 1.0);
		CHECK(!item(*l, "lamp").lit);
	}
}

namespace {

// what its light carried to the room over the last step, W, and what its burning released over it (lab::Lab::debug)
std::pair<double, double> light_and_burning(const lab::Lab &l) {
	const lab::ItemDebug d = l.debug("lamp");
	double radiated = 0.0, burned = 0.0;
	for (const lab::FlowDebug &f : d.flows) {
		radiated -= f.with == "room" && f.process == "heat" ? f.watts : 0.0;
	}
	for (const lab::ReactionDebug &r : d.reactions) {
		burned += r.id == "ethanol_combustion" ? r.rate_mol_s : 0.0;
	}
	return { radiated, burned * (2.0 * 393.51 + 3.0 * 241.826 - 234.249) * 1e3 };
}

} // namespace

TEST_CASE("spirit burner: a step's light is its radiant fraction of the burning before it, over that step's own length, steps long and short in turn (Stage 260)") {
	// its light is set at a step's start from the step before's burning, which was read over the step being taken: a
	// short step after a long one radiated twice its share, a long one after a short half (TDD 233, Open; TDD 260)
	auto l = open(bench());
	must(*l, R"({"do": "light", "burner": "lamp"})");
	run(*l, 22.0);
	REQUIRE(item(*l, "lamp").lit);
	const int64_t was = l->step_ticks();
	double before = 0.0, least = 1e9, most = 0.0;
	std::string why;
	for (int k = 0; k < 40; ++k) {
		l->set_step_ticks(k % 2 == 0 ? lab::STEP_TICKS : lab::STEP_TICKS / 2);
		REQUIRE_MESSAGE(l->advance(1, why), why);
		REQUIRE(!l->failed());
		const auto [light, burning] = light_and_burning(*l);
		if (k >= 1) {
			const double share = light / (lab::flame::spirit().radiant_fraction * before);
			least = std::min(least, share);
			most = std::max(most, share);
		}
		before = burning;
	}
	l->set_step_ticks(was);
	MESSAGE("a step's light over its share of the burning before it, steps of 1/60 and 1/120 s in turn: " << least << " to " << most);
	// (within 10 %: the light's edge is set from the zone's temperature at the step's start; the zone moves in the step)
	CHECK(least > 0.9);
	CHECK(most < 1.1);
}

TEST_CASE("measured: Sibulkin's laminar stagnation point, h = 0.763 (beta rho mu)^0.5 Pr^-0.6 cp, beta = U / d, times a gas burner's factor over it, is a spirit flame's heat to what stands over it (Stage 1096)") {
	// (Remie, TU Eindhoven thesis 2007, section 1.3.1: Sibulkin 1952's form; air's properties at the film's temperature,
	// the game's own; U and d the burnt gas's speed and breadth, the factor the Bunsen's)
	const lab::flame::Spirit &s = lab::flame::spirit();
	CHECK(s.sibulkin == doctest::Approx(0.763));
	const double mol_s = lab::flame::wick_kg_s(s) / 0.046068, floor = 330.0;
	const lab::flame::Flame f = lab::flame::burnt(s, mol_s, 1235.5e3, s.radiant_fraction, 293.15);
	const double film = 0.5 * (f.kelvin + floor), rho = 101325.0 * 0.028964 / (8.314462618 * film);
	const lab::walls::Air a = lab::walls::air_at(film);
	const double h = 0.763 * std::sqrt(f.speed / f.across * rho * rho * a.nu) * std::pow(a.pr, -0.6) * a.k / (rho * a.alpha);
	MESSAGE("its burnt gas " << f.speed << " m/s, " << 1e3 * f.across << " mm across, " << f.kelvin << " K; h " << h << " W/m^2 K times " << lab::flame::bunsen().over_laminar);
	CHECK(lab::flame::stagnation_w_m2_k(f, floor) == doctest::Approx(lab::flame::bunsen().over_laminar * h).epsilon(1e-12));
	CHECK(s.gap == doctest::Approx(0.05105)); // (the bench's, as drawn: Stage 648)
}
