// (Stage 1369) Puzzle 58 as a hand at the pour bar plays it (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md,
// iteration 3): the pH band what any order of the bar's stops reaches.
#include "lab/lab.hpp"
#include "lab/conditions.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <utility>
#include <vector>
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
[[maybe_unused]] double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}






nlohmann::json pour_ml(const std::string &from, const std::string &to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}

} // namespace

TEST_CASE("puzzles: 58, four salts by hand: each bottle's first half to its 20 mL mark, its rest all, in any order, meets all four; a wrong pair still does not (Stage 1369)") {
	auto wrong = bench_of("data/puzzles/four_salts.json");
	must(*wrong, pour_ml("hno3", "cup_nacl", 20));
	must(*wrong, pour_ml("koh", "cup_nacl", 20));
	must(*wrong, wait_s(60));
	CHECK_FALSE(wrong->view().goals[0].met);
	// as the pour bar's stops give it: leave 20 mL in the bottle (its mark), then the rest; the order that mixes a first
	// half with a rest in two cups
	auto l = bench_of("data/puzzles/four_salts.json");
	const std::vector<std::array<const char *, 3>> pairs = { { "cup_nacl", "hcl", "naoh" }, { "cup_kcl", "hcl", "koh" }, { "cup_nano3", "hno3", "naoh" }, { "cup_kno3", "hno3", "koh" } };
	std::vector<std::string> used;
	for (const auto &p : pairs) {
		for (int k = 1; k <= 2; ++k) {
			if (std::find(used.begin(), used.end(), p[k]) == used.end()) {
				used.emplace_back(p[k]);
				must(*l, pour_ml(p[k], p[0], item(*l, p[k]).liquid_ml - 20.0));
			} else {
				must(*l, nlohmann::json{ { "do", "pour" }, { "from", p[k] }, { "to", p[0] }, { "all", true } });
			}
		}
	}
	must(*l, wait_s(60));
	for (const auto &p : pairs) {
		MESSAGE(std::string(p[0]) << ": pH " << item(*l, p[0]).ph.value_or(-1));
	}
	CHECK(all_met(*l));
}
