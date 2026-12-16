// Soot on what a flame touches (GAME_SPEC §11 "Soot"; Stage 538): a yellow flame's soot drawn to the glass over it by the
// fall in temperature that heats it, laid on its rings as carbon of the gas it burned; none from a blue flame.
#include "lab/flame.hpp"
#include "lab/flame_field.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto made = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [
			{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [40, 20]},
			{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 10], "contents": {"water": {"g": 150}}}
		]})", why);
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

// the pot over the burner, its gas and its collar set
std::unique_ptr<lab::Lab> lit(double gas, double air) {
	auto l = bench();
	must(*l, R"({"do": "heat", "burner": "burner", "vessel": "pot"})");
	must(*l, R"({"do": "collar", "burner": "burner", "to": )" + std::to_string(air) + "}");
	must(*l, R"({"do": "valve", "burner": "burner", "to": )" + std::to_string(gas) + "}");
	return l;
}

// the soot on the pot's glass, mg
double soot_mg(const lab::Lab &l) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == "pot") {
			double all = 0.0;
			for (const double mg : i.soot_mg) {
				all += mg;
			}
			return all;
		}
	}
	FAIL("no pot");
	return 0.0;
}

} // namespace

TEST_CASE("measured: soot drifts to a cold wall as NIST weighed it (Stage 538)") {
	// Technical Note 1985-upd1, Table 4 (3 SLM, upright) and Fig. 27: the weighed clustered around 0.6 and 0.3 mm/s, +-13 %
	CHECK(lab::flame::soot_drift_m_s(273.15 + 69.0, 197.4e2) * 1e3 == doctest::Approx(0.6).epsilon(0.13));
	CHECK(lab::flame::soot_drift_m_s(273.15 + 46.0, 103.9e2) * 1e3 == doctest::Approx(0.3).epsilon(0.13));
}

TEST_CASE("soot: a flame under a glass carries soot to it with its collar shut, less as it opens, none wide open (Stage 538)") {
	for (const double gas : { 0.3, 1.0 }) {
		double before = 1.0;
		for (const double air : { 0.05, 0.3, 0.6, 1.0 }) {
			double most = 0.0;
			for (int k = 0; k < 20; ++k) {
				most = std::max(most, lab::flame_field::soot_under({ gas, air }, lab::flame::bunsen().gap, 0.005 * k));
			}
			MESSAGE("gas " << gas << ", air " << air << ": the most soot just under it " << most * 1e6 << " ppm by mass");
			CHECK(most <= before);
			before = most;
		}
		CHECK(before == 0.0);
	}
}

TEST_CASE("soot: what is laid is no more than the heat's share of it, most on the base and fading up the side (Stage 538)") {
	const lab::flame::Flame f = lab::flame::burnt(lab::flame::gas_at(1.0, 0.05, lab::flame::bunsen().gas_ml_min), 802.3e3, 0.15, 293.15, lab::flame::bunsen().bore, lab::flame::bunsen().gap);
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250.0);
	REQUIRE(g != nullptr);
	const std::vector<double> heights{ 0.01, 0.02, 0.03, 0.04, 0.05, 0.06, 0.07, 0.08, 0.09, 0.10 };
	const std::vector<double> even = lab::flame::soot_laid(f, *g, heights, 373.0, [](double) { return 1e-4; });
	REQUIRE(even.size() == heights.size() + 1);
	double all = 0.0;
	for (size_t k = 0; k < even.size(); ++k) {
		all += even[k];
		CHECK((k < 2 || even[k] <= even[k - 1] + 1e-18));
	}
	// by the law itself: 0.55 Pr Q Y / (c_p T), Q what the glass takes, thinned by what was laid (under a tenth)
	const double q = lab::flame::taken_share(f, lab::flame::reached_m2(f, *g), 373.0) * f.carries_w_k * (f.kelvin - 373.0), film = 0.5 * (f.kelvin + 373.0);
	const double plain = 0.55 * 0.71 * q * 1e-4 / (1180.0 * film);
	MESSAGE(q << " W into the beaker: " << all * 6e7 << " mg of soot a minute where a ten-thousandth of its gas is soot, " << plain * 6e7 << " unthinned");
	CHECK(all < plain * 1.05);
	CHECK(all > plain * 0.75);
	CHECK(lab::flame::soot_laid(f, *g, heights, f.kelvin + 1.0, [](double) { return 1e-4; })[0] == 0.0); // (a wall hotter than its gas)
}

TEST_CASE("soot: a yellow flame blackens a beaker of water over a minute or two, a blue one leaves it clean; the gas's carbon is counted (Stage 538)") {
	auto yellow = lit(1.0, 0.05), blue = lit(1.0, 1.0);
	run(*yellow, 60.0);
	run(*blue, 60.0);
	const auto said = [](const lab::Lab &l) {
		const std::vector<lab::Notice> &all = l.view().notices;
		return std::count_if(all.begin(), all.end(), [](const lab::Notice &n) { return n.item == "pot" && n.says.find("soot") != std::string::npos; });
	};
	CHECK(said(*yellow) == 1);
	CHECK(said(*blue) == 0);
	const double laid = soot_mg(*yellow);
	MESSAGE("a minute of a yellow flame: " << laid << " mg of soot on the beaker");
	CHECK(laid > 0.1); // (some 50 cm^2 of it met: 0.1 mg is 0.02 g/m^2, an eighth of its light stopped)
	CHECK(laid < 10.0); // (a hundredth of the carbon burnt: 860 mg)
	CHECK(soot_mg(*blue) == 0.0);
	// off the flame it stays, and gathers no more
	must(*yellow, R"({"do": "unheat", "burner": "burner"})");
	run(*yellow, 5.0);
	const double after = soot_mg(*yellow);
	run(*yellow, 30.0);
	CHECK(soot_mg(*yellow) == after);
	CHECK(after == doctest::Approx(laid).epsilon(0.05));
}

TEST_CASE("soot: the knob H13 off, the glass stays clean; a lab saved over a yellow flame goes on laying it the same (Stage 538)") {
	auto off = lit(1.0, 0.05);
	must(*off, R"({"do": "knob", "id": "burner.soot", "on": false})");
	run(*off, 20.0);
	CHECK(soot_mg(*off) == 0.0);
	auto on = lit(0.5, 0.05);
	run(*on, 10.0);
	std::string why;
	auto again = lab::Lab::load(on->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	run(*on, 10.0);
	run(*again, 10.0);
	CHECK(soot_mg(*on) > 0.0);
	CHECK(soot_mg(*again) == soot_mg(*on));
	CHECK(again->digest() == on->digest());
}

TEST_CASE("soot: laying it takes no more of the lab's steps: a wall that takes soot and heat is measured as one that takes heat (Stage 538)") {
	// (the step's guide held a wall whose matter changed to its own few tenths of a kelvin: the manometer's flask over a
	// yellow flame took 834 steps a minute where it takes 195, and every bench's readings moved with them)
	const auto steps = [](bool soot) {
		auto l = lit(0.3, 0.3);
		must(*l, std::string(R"({"do": "knob", "id": "burner.soot", "on": )") + (soot ? "true}" : "false}"));
		must(*l, R"({"do": "wait", "seconds": 60})");
		CHECK((soot_mg(*l) > 0.0) == soot);
		return l->step();
	};
	const int64_t with = steps(true), without = steps(false);
	MESSAGE("a minute over a yellow flame: " << with << " steps with its soot, " << without << " without");
	CHECK(with <= without + without / 10);
}
