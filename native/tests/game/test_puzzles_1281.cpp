// (Stage 1281) Puzzle 4, no room for water (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration
// 3, as Puzzle reworked it): the chalk gone and the water kept clean. Each puzzle stage's tests in a file of their own (the inbox, 2026-12-24 22:24).
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

std::unique_ptr<lab::Lab> bench_of(const std::string &path) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(path), why);
	REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
	return l;
}
void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
nlohmann::json pour(const char *from, const char *to) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } };
}
nlohmann::json wait_s(double s) {
	return nlohmann::json{ { "do", "wait" }, { "seconds", s } };
}
lab::ItemView item(const lab::Lab &l, const std::string &id) { // (a copy: view() is made anew each call)
	const lab::LabView v = l.view();
	const auto &items = v.items;
	const auto it = std::find_if(items.begin(), items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}

} // namespace

TEST_CASE("puzzles: 4, no room for water: acid into the full cup pushes the water over; acid into B first spoils the water; the water poured off the chalk into B, then the acid onto the chalk: both goals (Stage 1281)") {
	const auto said = [](const lab::Lab &l, const char *how) {
		MESSAGE(std::string(how) << ": A " << grams_in(l, "cup_a", "calcium_carbonate") << " g of chalk, " << grams_in(l, "cup_a", "water") << " g of water; B " << grams_in(l, "cup_b", "water") << " g of water, " << lab::grams(item(l, "cup_b"), "chloride_ion") << " g of chloride");
	};
	auto over = bench_of("data/puzzles/no_room.json");
	must(*over, pour("acid", "cup_a"));
	must(*over, wait_s(600));
	said(*over, "acid into the full cup");
	CHECK_FALSE(item(*over, "cup_a").id.empty());
	CHECK_FALSE(all_met(*over));
	auto spoilt = bench_of("data/puzzles/no_room.json");
	must(*spoilt, pour("acid", "cup_b"));
	must(*spoilt, pour("cup_a", "cup_b"));
	must(*spoilt, wait_s(600));
	said(*spoilt, "acid into B, then A's water");
	CHECK_FALSE(all_met(*spoilt));
	auto good = bench_of("data/puzzles/no_room.json");
	must(*good, pour("cup_a", "cup_b"));
	must(*good, pour("acid", "cup_a"));
	must(*good, wait_s(600));
	said(*good, "A's water poured off into B, the acid onto the chalk");
	CHECK(all_met(*good));
}
