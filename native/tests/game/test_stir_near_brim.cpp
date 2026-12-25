// (Stage 1464, GAME_SPEC §6 A stir near the brim) the user's, of puzzle 4: "can we stir with a full cup? I think the stir
// should happen, but be constrained to some margin from the brim, so a cup almost full could not get the full power of a
// stir. If the liquid is close to the brim, we should fallback into a gentle stir, which doesn't change the liquid surface
// geometry". A cup's vortex keeps its rim a capillary length under the lip, and its bar turns no faster than makes it.
#include "lab/contents.hpp"
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench(const std::string &text) {
	std::string why;
	auto l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
double water_g(const lab::Lab &l, const std::string &id) {
	return lab::grams(item(l, id), "water");
}
nlohmann::json stir(const char *vessel) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}

// a 50 mL beaker of 40 g of water beside a 250 mL one of 100 g to fill it from
const char *FILLING = R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
	{"id": "cup", "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 40, "at": [10, 23],
	 "contents": {"water": {"g": 40}}},
	{"id": "jug", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [26, 22],
	 "contents": {"water": {"g": 100}}}]})";

} // namespace

// how far a 50 mL beaker's liquid's rim stands over its lip, cm (under it: less than nought), its vortex's share as drawn
double over_lip_cm(const lab::ItemView &v, double vortex) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	const double sediment = v.sediment_ml(), mixture = v.liquid_ml + v.solid_ml - sediment;
	const lab::contents::Lying l = lab::contents::lying(*g, 0.0, mixture, sediment, vortex, 1);
	return l.liquid_level - l.lip_level;
}

// (the limits, set before the numbers were read: the user's words, as Chem put them, 2026-12-25)
constexpr double MARGIN_CM = 0.25; // its rim no nearer the lip than water's capillary length (2.7 mm), less a twentieth
constexpr double WAITS_S = 60.0; // what a player would wait for its chalk to be up

TEST_CASE("stir near the brim: puzzle 4's cup A, as set (70 g of water over its chalk, 3 mm under the lip), stirred: none of its water goes over, its rim climbs no nearer the lip than water's capillary length, and its chalk is up in a minute (Stage 1464)") {
	auto l = bench(pupil::read("data/puzzles/no_room.json"));
	const double before = water_g(*l, "cup_a");
	const double still = over_lip_cm(item(*l, "cup_a"), 0.0);
	must(*l, stir("cup_a"));
	double deepest = 0.0, nearest = -1e9, up_s = -1.0, most_j = 0.0;
	for (int f = 0; f < 60 * 120; ++f) {
		must(*l, wait_s(1.0 / 60.0));
		const lab::ItemView a = item(*l, "cup_a");
		deepest = std::max(deepest, a.vortex);
		nearest = std::max(nearest, over_lip_cm(a, a.vortex));
		most_j = std::max(most_j, a.swirl_j);
		if (up_s < 0.0 && a.suspended >= 0.5) {
			up_s = (f + 1) / 60.0;
		}
	}
	const double after = water_g(*l, "cup_a");
	MESSAGE("cup A: " << before << " g of water, " << after << " g after two minutes stirred; still, its surface " << -10.0 * still << " mm under the lip; stirred, its rim at the nearest " << -10.0 * nearest << " mm under it (it climbed " << 10.0 * (nearest - still) << " mm); its vortex's share at most " << deepest << ", its turning at most " << most_j << " J; half its chalk up at " << up_s << " s");
	CHECK(after > before - 0.05); // (what two minutes' evaporation takes is milligrams; over the lip, grams)
	CHECK(nearest <= -MARGIN_CM);
	CHECK(up_s > 0.0);
	CHECK(up_s <= WAITS_S);
}

TEST_CASE("stir near the brim: a 50 mL cup filled to its brim, stirred a minute, keeps all of its water and a flat surface, and is stirred (Stage 1464)") {
	auto l = bench(FILLING);
	must(*l, nlohmann::json{ { "do", "pour" }, { "from", "jug" }, { "to", "cup" }, { "ml", 34.2 } });
	const double before = water_g(*l, "cup");
	REQUIRE(before >= 74.0);
	must(*l, stir("cup"));
	double deepest = 0.0, most_j = 0.0;
	for (int s = 0; s < 60; ++s) {
		must(*l, wait_s(1.0));
		const lab::ItemView c = item(*l, "cup");
		deepest = std::max(deepest, c.vortex);
		most_j = std::max(most_j, c.swirl_j);
	}
	const double after = water_g(*l, "cup");
	MESSAGE("the cup at its brim: " << before << " g of water, " << after << " g after a minute stirred; its vortex's share at most " << deepest << ", its turning " << most_j << " J");
	CHECK(after > before - 0.05);
	CHECK(deepest < 1e-3);
	CHECK(most_j > 0.0);
}

// its vortex's depth as drawn, cm
double vortex_cm(const lab::ItemView &v) {
	const lab::glass::Vessel *g = lab::glass::find("beaker", 50.0);
	REQUIRE(g != nullptr);
	const double sediment = v.sediment_ml(), mixture = v.liquid_ml + v.solid_ml - sediment;
	return lab::contents::lying(*g, 0.0, mixture, sediment, v.vortex, 1).vortex.height;
}

// (the step's limit, set before its numbers were read (a second time: the first was on the vortex's share, which is of
// its energy, and goes to nought as the root of the room left while what is drawn goes as the room): what is drawn moves
// in a frame by no more than half a millimetre past what the pour itself moved the surface by (a pixel of the bench
// is 0.8 mm)
constexpr double STEP_CM = 0.05;

TEST_CASE("stir near the brim: a 50 mL cup filled slowly while stirred: its vortex as before while it has room, less as it fills, none at the brim, and what is drawn never steps; nothing goes over its lip (Stage 1464)") {
	auto l = bench(FILLING);
	must(*l, stir("cup"));
	must(*l, wait_s(10.0));
	const lab::ItemView first = item(*l, "cup");
	const double roomy = first.vortex;
	double share = roomy, depth = vortex_cm(first), rim = over_lip_cm(first, first.vortex), still = over_lip_cm(first, 0.0);
	double share_step = 0.0, depth_step = 0.0, rim_step = 0.0, lost = 0.0, nearest = -1e9;
	int pours = 0;
	for (; pours < 200 && water_g(*l, "cup") < 74.0; ++pours) {
		const double was = water_g(*l, "cup");
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "jug" }, { "to", "cup" }, { "ml", 0.2 } });
		const double poured = water_g(*l, "cup") - was;
		for (int f = 0; f < 15; ++f) {
			must(*l, wait_s(1.0 / 60.0));
			const lab::ItemView c = item(*l, "cup");
			const double d = vortex_cm(c), r = over_lip_cm(c, c.vortex), s0 = over_lip_cm(c, 0.0);
			if (std::fabs(d - depth) > 0.5 * STEP_CM || std::fabs((r - rim) - (s0 - still)) > 0.5 * STEP_CM) {
				MESSAGE("at " << water_g(*l, "cup") << " g, pour " << pours << " frame " << f << ": its share " << share << " to " << c.vortex << ", its depth " << 10.0 * depth << " to " << 10.0 * d << " mm, its rim " << -10.0 * rim << " to " << -10.0 * r << " mm under the lip (still, " << -10.0 * still << " to " << -10.0 * s0 << ")");
			}
			share_step = std::max(share_step, std::fabs(c.vortex - share));
			depth_step = std::max(depth_step, std::fabs(d - depth));
			rim_step = std::max(rim_step, std::fabs((r - rim) - (s0 - still)));
			nearest = std::max(nearest, r);
			share = c.vortex;
			depth = d;
			rim = r;
			still = s0;
		}
		lost = std::max(lost, was + poured - water_g(*l, "cup"));
	}
	MESSAGE("with room, its vortex's share " << roomy << " (" << 10.0 * vortex_cm(first) << " mm deep); at " << water_g(*l, "cup") << " g after " << pours << " pours, " << share << "; its largest steps in a sixtieth of a second: the share " << share_step << ", the depth " << 10.0 * depth_step << " mm, the rim past the surface's own " << 10.0 * rim_step << " mm; its rim at the nearest " << -10.0 * nearest << " mm under the lip; the most a pour's quarter second lost " << lost << " g");
	CHECK(roomy > 0.5);
	CHECK(water_g(*l, "cup") >= 74.0);
	CHECK(share < 1e-3);
	CHECK(depth_step <= STEP_CM);
	CHECK(rim_step <= STEP_CM);
	CHECK(nearest <= -MARGIN_CM);
	CHECK(lost < 0.01);
}
