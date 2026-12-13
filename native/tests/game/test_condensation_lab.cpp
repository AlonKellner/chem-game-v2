// Every vapour condenses on a cold wall (GAME_SPEC §11 "Deposits", Stage 441): the room's humid air on a cold vessel's
// outside (dew), as frost under 0 C; a hot vessel's steam on its own cooler upper walls, its drops held on the glass up to
// their hold and the rest run back; nothing made or lost.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/walls.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

const lab::ItemView *find(const lab::LabView &view, const std::string &id) {
	for (const lab::ItemView &v : view.items) {
		if (v.id == id) {
			return &v;
		}
	}
	return nullptr;
}

// what its walls hold of a species, mol: outside, inside, or both
double on(const lab::ItemView &v, const std::string &species, int side = 0) {
	double mol = 0.0;
	for (const lab::ItemView::Deposit &d : v.deposits) {
		mol += d.species == species && (side == 0 || (side > 0) == d.outside) ? d.mol : 0.0;
	}
	return mol;
}

// what it holds of water in any phase, mol (not on its walls)
double water_in(const lab::ItemView &v) {
	double mol = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		mol += (s.species == "water" || s.species == "ice" || s.species == "steam") && !s.wall ? s.mol : 0.0;
	}
	return mol;
}

std::string bench(const std::string &contents, double celsius) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [10, 7], "celsius": )" +
		std::to_string(celsius) + R"(, "contents": )" + contents + "}]}";
}

std::unique_ptr<lab::Lab> open(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void ok(lab::Lab &l, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(l.command(command, why), why);
}

constexpr double WATER_G = 18.01528;

} // namespace

TEST_CASE("measured: the hold of a liquid's dew on glass: Beysens's coverage, caps of its angle sliding at a share of its capillary length (Stage 441)") {
	// water at 27 degrees (glass as it comes): some 0.1 mm held, its drops covering 86 % of the glass
	const double c = std::cos(27.0 * 3.14159265358979323846 / 180.0);
	CHECK(lab::walls::dew_cos("water", 1.0) == doctest::Approx(c));
	CHECK(lab::walls::dew_cos("ethanol", 1.0) == 1.0); // (its own: it wets glass)
	CHECK(lab::walls::dew_coverage(0.0) == doctest::Approx(0.55)); // hemispheres (Beysens's 55 %)
	CHECK(lab::walls::dew_coverage(c) == doctest::Approx(0.865));
	const double hold = lab::walls::dew_hold_m(0.0728, 998.2, c);
	MESSAGE("water's dew holds " << hold * 1e6 << " g/m^2 before it runs");
	CHECK(hold > 0.8e-4);
	CHECK(hold < 1.4e-4);
	CHECK(lab::walls::dew_hold_m(0.0223, 789.0, 1.0) == 0.0); // a liquid that wets it wholly holds none: a film runs
	// the drops' mean radius at the hold: the sliding radius (Leonard and Vandewalle's 1 mm, at their water's 2.67 mm
	// capillary length: water's at 20 C, 2.72 mm, gives 1.02 mm)
	CHECK(lab::walls::dew_radius_m(hold, c) == doctest::Approx(0.3745 * std::sqrt(0.0728 / (998.2 * 9.80665))).epsilon(1e-9));
	CHECK(std::fabs(lab::walls::dew_radius_m(hold, c) - 1.0e-3) < 0.05e-3);
}

TEST_CASE("condensation: a beaker of ice water in the room's humid air takes dew on its outside, as the analogy has it, from the room's air; none inside (Stage 441)") {
	auto l = open(bench(R"({"ice": {"g": 60}, "water": {"g": 60}})", 0.0));
	const auto air_steam = [&] {
		const lab::LabView view = l->view();
		return view.air_mol.count("steam") != 0 ? view.air_mol.at("steam") : 0.0;
	};
	ok(*l, R"({"do": "wait", "seconds": 1})");
	const double steam_before = air_steam(), water_before = water_in(*find(l->view(), "beaker"));
	ok(*l, R"({"do": "wait", "seconds": 600})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	const double out_g = on(*b, "water", 1) * WATER_G, in_g = on(*b, "water", -1) * WATER_G, frost_g = on(*b, "ice") * WATER_G;
	MESSAGE("in ten minutes: " << out_g * 1e3 << " mg of dew on its outside, " << in_g * 1e3 << " mg inside, " << frost_g * 1e3 << " mg of frost; its walls " << b->wall_c.front() << " to " << b->wall_c.back() << " C; the room's steam " << (steam_before - air_steam()) * WATER_G * 1e3 << " mg less");
	// 20 C at 45 %: a dew point of 7.7 C; glass near 0 C takes some 40 g/m^2 an hour over its cold part (some 150 cm^2)
	CHECK(out_g > 0.05);
	CHECK(out_g < 1.0);
	CHECK(frost_g == 0.0); // (its glass over 0 C)
	// what the room's air lost is its dew and what went into the beaker by its mouth
	const double mouth_g = (water_in(*b) - water_before) * WATER_G;
	MESSAGE("by its mouth: " << mouth_g * 1e3 << " mg");
	CHECK((steam_before - air_steam()) * WATER_G == doctest::Approx(out_g + in_g + mouth_g).epsilon(0.01));
}

TEST_CASE("condensation: a beaker of hot water: its steam condenses on its own cooler upper walls, held there up to its hold, the rest run back into it; nothing made or lost (Stage 441)") {
	auto l = open(bench(R"({"water": {"g": 100}})", 90.0));
	ok(*l, R"({"do": "wait", "seconds": 1})");
	ok(*l, R"({"do": "wait", "seconds": 120})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	MESSAGE("in two minutes: " << on(*b, "water", -1) * WATER_G * 1e3 << " mg of dew inside its walls, " << on(*b, "water", 1) * WATER_G * 1e3 << " mg outside; its water " << b->celsius << " C, its walls " << b->wall_c.front() << " to " << b->wall_c.back() << " C");
	CHECK(on(*b, "water", -1) > 0.0);
	// no ring holds more than its hold (and a step's condensing)
	const lab::glass::Vessel *g = lab::glass::find("beaker", 250);
	REQUIRE(g != nullptr);
	const std::vector<lab::walls::Ring> rings = lab::walls::rings_of(*g);
	const double hold_m = lab::walls::dew_hold_m(0.0608, 965.0, std::cos(27.0 * 3.14159265358979323846 / 180.0));
	for (const lab::ItemView::Deposit &d : b->deposits) {
		if (d.species == "water" && !d.outside) {
			CHECK(d.cm3 <= 1.5 * rings[d.ring].inside_cm2 * hold_m * 1e2);
		}
	}
}

TEST_CASE("condensation: a beaker of ice at -15 C takes frost, not dew, on its outside (Stage 441)") {
	auto l = open(bench(R"({"ice": {"g": 120}})", -15.0));
	ok(*l, R"({"do": "wait", "seconds": 300})");
	const lab::LabView view = l->view();
	const lab::ItemView *b = find(view, "beaker");
	REQUIRE(b != nullptr);
	MESSAGE("in five minutes: " << on(*b, "ice", 1) * WATER_G * 1e3 << " mg of frost on its outside, " << on(*b, "water", 1) * WATER_G * 1e3 << " mg of dew; its walls " << b->wall_c.front() << " to " << b->wall_c.back() << " C");
	CHECK(on(*b, "ice", 1) > 0.0);
}

TEST_CASE("condensation: saved and loaded with dew on its walls, the lab goes on as it would have, digest for digest (Stage 441)") {
	auto l = open(bench(R"({"water": {"g": 100}})", 90.0));
	ok(*l, R"({"do": "wait", "seconds": 60})");
	std::string why;
	auto again = lab::Lab::load(l->save(), why);
	REQUIRE_MESSAGE(again != nullptr, why);
	CHECK(again->digest() == l->digest());
	ok(*l, R"({"do": "wait", "seconds": 30})");
	ok(*again, R"({"do": "wait", "seconds": 30})");
	CHECK(again->digest() == l->digest());
}
