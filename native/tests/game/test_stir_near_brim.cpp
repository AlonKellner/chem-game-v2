// (Stage 1464, GAME_SPEC §6 A stir near the brim) the user's, of puzzle 4: "can we stir with a full cup? I think the stir
// should happen, but be constrained to some margin from the brim, so a cup almost full could not get the full power of a
// stir. If the liquid is close to the brim, we should fallback into a gentle stir, which doesn't change the liquid surface
// geometry". A cup's vortex keeps its rim a capillary length under the lip, and its bar turns no faster than makes it.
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

TEST_CASE("stir near the brim: puzzle 4's cup A, full to its brim and stirred a minute, keeps all of its water and a flat surface, and is stirred (Stage 1464)") {
	auto l = bench(pupil::read("data/puzzles/no_room.json"));
	const double before = water_g(*l, "cup_a");
	must(*l, stir("cup_a"));
	double deepest = 0.0, most_j = 0.0;
	for (int s = 0; s < 60; ++s) {
		must(*l, wait_s(1.0));
		const lab::ItemView a = item(*l, "cup_a");
		deepest = std::max(deepest, a.vortex);
		most_j = std::max(most_j, a.swirl_j);
	}
	const double after = water_g(*l, "cup_a");
	MESSAGE("cup A: " << before << " g of water, " << after << " g after a minute stirred; its vortex's share at most " << deepest << ", its turning " << most_j << " J");
	CHECK(after > before - 0.05); // (what a minute's evaporation takes is some milligrams; over the lip, grams)
	CHECK(deepest < 1e-3);
	CHECK(most_j > 0.0);
}

TEST_CASE("stir near the brim: a 50 mL cup filled slowly while stirred: its vortex as before while it has room, less as it fills, none at the brim, and never a step; nothing goes over its lip (Stage 1464)") {
	auto l = bench(FILLING);
	must(*l, stir("cup"));
	must(*l, wait_s(10.0));
	const double roomy = item(*l, "cup").vortex;
	double last = roomy, step = 0.0, lost = 0.0;
	int pours = 0;
	for (; pours < 200 && water_g(*l, "cup") < 74.0; ++pours) {
		const double was = water_g(*l, "cup");
		must(*l, nlohmann::json{ { "do", "pour" }, { "from", "jug" }, { "to", "cup" }, { "ml", 0.2 } });
		const double poured = water_g(*l, "cup") - was;
		for (int f = 0; f < 15; ++f) {
			must(*l, wait_s(1.0 / 60.0));
			const double now = item(*l, "cup").vortex;
			step = std::max(step, std::fabs(now - last));
			last = now;
		}
		lost = std::max(lost, was + poured - water_g(*l, "cup"));
	}
	MESSAGE("with room, its vortex's share " << roomy << "; at " << water_g(*l, "cup") << " g after " << pours << " pours, " << last << "; its largest step in a sixtieth of a second " << step << "; the most a pour's quarter second lost " << lost << " g");
	CHECK(roomy > 0.5);
	CHECK(water_g(*l, "cup") >= 74.0);
	CHECK(last < 1e-3);
	CHECK(step < 0.05);
	CHECK(lost < 0.01);
}
