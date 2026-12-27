// (Stage 1308) Puzzles 51 and 52 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): strong
// acids and weak ones. Each puzzle stage's tests in a file of their own.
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

nlohmann::json stir(const char *vessel, bool on) {
	return nlohmann::json{ { "do", "stir" }, { "vessel", vessel }, { "on", on } };
}
// poured by hand, what is stirred up going with it: held over, tipped for a while, set upright
void by_hand(lab::Lab &l, const char *from, const char *over, double s) {
	must(l, nlohmann::json{ { "do", "hold" }, { "item", from }, { "over", over } });
	must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 1 } });
	must(l, wait_s(s));
	must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "rate", 0 } });
	must(l, nlohmann::json{ { "do", "unpour" }, { "item", from } });
	must(l, wait_s(2));
}

} // namespace

TEST_CASE("puzzles: 51, rust, whole and clean: the strong acid takes the rust too, water leaves the chalk; the vinegar takes the chalk alone and the rust filters off clean (Stage 1308)") {
	const auto play = [](const char *liquid) {
		auto l = bench_of("data/puzzles/rust_clean.json");
		must(*l, pour(liquid, "powder"));
		must(*l, stir("powder", true));
		must(*l, wait_s(900));
		must(*l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
		by_hand(*l, "powder", "funnel", 4); // stirred, so the rust goes over with the liquid
		must(*l, wait_s(300));
		MESSAGE(std::string(liquid) << ": on the paper " << grams_in(*l, "funnel", "iron_iii_hydroxide") << " g of rust, " << grams_in(*l, "funnel", "calcium_carbonate") << " g of chalk");
		return l;
	};
	auto acid = play("acid");
	CHECK(grams_in(*acid, "funnel", "iron_iii_hydroxide") < 0.01);
	CHECK_FALSE(all_met(*acid));
	auto water = play("water");
	CHECK(grams_in(*water, "funnel", "calcium_carbonate") > 0.9);
	CHECK_FALSE(all_met(*water));
	auto vinegar = play("vinegar");
	CHECK(all_met(*vinegar));
}
