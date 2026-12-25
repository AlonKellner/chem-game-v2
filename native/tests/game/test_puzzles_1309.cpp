// (Stage 1309) Puzzles 54, 55 and 56, and 52's second portion (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md,
// iteration 3): a strong acid turns a weak one's salt back into the weak acid; two clear waters make a solid. Each puzzle
// stage's tests in a file of their own.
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




nlohmann::json tip(const char *from, const char *to, const char *species) {
	return nlohmann::json{ { "do", "tip" }, { "from", from }, { "to", to }, { "species", species }, { "all", true } };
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

void heat(lab::Lab &l, const char *vessel, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}
void attach(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
}

} // namespace

TEST_CASE("puzzles: 52's second portion: the strong acid tried first, a fresh portion into the vinegar meets it; or the vinegar into the strong acid's cup (Stage 1309)") {
	const auto first = [](lab::Lab &l) {
		must(l, tip("chalk", "cup_a", "calcium_carbonate"));
		must(l, stir("cup_a", true));
		must(l, wait_s(1800));
		CHECK(grams_in(l, "cup_a", "calcium_carbonate") > 1.0);
	};
	auto fresh = bench_of("data/puzzles/sharp_or_deep.json");
	first(*fresh);
	must(*fresh, tip("chalk_2", "cup_b", "calcium_carbonate"));
	must(*fresh, stir("cup_b", true));
	must(*fresh, wait_s(1800));
	must(*fresh, nlohmann::json{ { "do", "submit" }, { "item", "cup_b" }, { "slot", 1 } });
	CHECK(all_met(*fresh));
	auto joined = bench_of("data/puzzles/sharp_or_deep.json");
	first(*joined);
	must(*joined, pour("cup_b", "cup_a"));
	must(*joined, wait_s(1800));
	MESSAGE("the vinegar into A: " << grams_in(*joined, "cup_a", "calcium_carbonate") << " g of chalk left");
	must(*joined, nlohmann::json{ { "do", "submit" }, { "item", "cup_a" }, { "slot", 1 } });
	CHECK(all_met(*joined));
}

TEST_CASE("puzzles: 54, the chalk off the rust with only a strong acid: the acid alone or with table salt eats the rust; with vinegar's salt it turns to vinegar and leaves the rust (Stage 1309)") {
	const auto play = [](const char *salt, const char *species) {
		auto l = bench_of("data/puzzles/chalk_off_rust.json");
		if (salt != nullptr) {
			must(*l, tip(salt, "acid", species));
			must(*l, stir("acid", true));
			must(*l, wait_s(300));
		}
		MESSAGE(std::string(salt != nullptr ? salt : "nothing") << " in the acid: pH " << item(*l, "acid").ph.value_or(-1));
		must(*l, pour("acid", "powder"));
		must(*l, stir("powder", true));
		must(*l, wait_s(900));
		attach(*l);
		by_hand(*l, "powder", "funnel", 4);
		must(*l, wait_s(300));
		MESSAGE("  on the paper " << grams_in(*l, "funnel", "iron_iii_hydroxide") << " g of rust, " << grams_in(*l, "funnel", "calcium_carbonate") << " g of chalk");
		return l;
	};
	auto bare = play(nullptr, nullptr);
	CHECK(grams_in(*bare, "funnel", "iron_iii_hydroxide") < 0.01);
	CHECK_FALSE(all_met(*bare));
	auto salted = play("salt", "sodium_chloride");
	CHECK(grams_in(*salted, "funnel", "iron_iii_hydroxide") < 0.01);
	CHECK_FALSE(all_met(*salted));
	auto l = play("acetate", "sodium_acetate");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 55, clean chalk out of dirty chalk: the acid's water boiled down gives no chalk; the soda water into it brings the chalk back, and the paper keeps it with no sand (Stage 1309)") {
	const auto dissolve = [](lab::Lab &l) {
		must(l, pour("acid", "cup"));
		must(l, stir("cup", true));
		must(l, wait_s(900));
		must(l, stir("cup", false));
		must(l, wait_s(120));
		must(l, pour("cup", "clear")); // poured off: the sand stays behind
		MESSAGE("the chalk taken: " << grams_in(l, "cup", "calcium_carbonate") << " g left with " << grams_in(l, "cup", "quartz") << " g of sand; the clear water " << grams_in(l, "clear", "quartz") << " g of sand");
	};
	auto boiled = bench_of("data/puzzles/clean_chalk.json");
	dissolve(*boiled);
	heat(*boiled, "clear", 0.3);
	must(*boiled, wait_s(1500));
	MESSAGE("boiled down: " << grams_in(*boiled, "clear", "water") << " g of water, " << grams_in(*boiled, "clear", "calcium_carbonate") << " g of chalk");
	CHECK(grams_in(*boiled, "clear", "calcium_carbonate") < 0.01);
	CHECK_FALSE(all_met(*boiled));
	auto l = bench_of("data/puzzles/clean_chalk.json");
	dissolve(*l);
	must(*l, pour("soda", "clear"));
	must(*l, stir("clear", true));
	must(*l, wait_s(300));
	MESSAGE("the soda water in: " << grams_in(*l, "clear", "calcium_carbonate") << " g of chalk");
	attach(*l);
	by_hand(*l, "clear", "funnel", 4);
	must(*l, wait_s(300));
	MESSAGE("  on the paper " << grams_in(*l, "funnel", "calcium_carbonate") << " g of chalk, " << grams_in(*l, "funnel", "quartz") << " g of sand");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 56, pure water: caustic soda leaves its salt in the water; baryta water leaves barium sulfate, which the paper keeps (Stage 1309)") {
	const auto play = [](const char *acid, const char *base) {
		auto l = bench_of("data/puzzles/pure_water.json");
		must(*l, pour(base, acid));
		must(*l, stir(acid, true));
		must(*l, wait_s(300));
		attach(*l);
		by_hand(*l, acid, "funnel", 5);
		must(*l, wait_s(300));
		MESSAGE(std::string(base) << ": the flask " << grams_in(*l, "flask", "water") << " g of water, " << grams_in(*l, "flask", "sodium_ion") << " g of sodium, " << grams_in(*l, "flask", "sulfate_ion") << " g of sulfate, " << grams_in(*l, "flask", "barium_ion") << " g of barium; pH " << item(*l, "flask").ph.value_or(-1));
		return l;
	};
	auto soda = play("acid_1", "soda");
	CHECK_FALSE(all_met(*soda));
	auto baryta = play("acid_2", "baryta");
	CHECK(all_met(*baryta));
}
