// (Stage 1334) Puzzles 23, 26 and 27 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3):
// what heat dissolved stays only while it is hot; what boils away leaves what does not; a little
// of a cup tells about all of it. Each puzzle stage's tests in a file of their own.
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

void heat(lab::Lab &l, const char *vessel, double valve) {
	must(l, nlohmann::json{ { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}

void off(lab::Lab &l) {
	must(l, nlohmann::json{ { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, nlohmann::json{ { "do", "unheat" }, { "burner", "burner" } });
}
// heated until it is above c, then the burner off
void heat_to(lab::Lab &l, const char *vessel, double c, double valve) {
	heat(l, vessel, valve);
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "above_c", c }, { "timeout", 3000 } });
	off(l);
}
// the liquid poured off through the paper, then the solids scraped after it
void filter(lab::Lab &l, const char *from, std::initializer_list<const char *> solids) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(l, pour(from, "funnel"));
	for (const char *s : solids) {
		if (grams_in(l, from, s) > 0.0) {
			must(l, tip(from, "funnel", s));
		}
	}
	must(l, wait_s(300));
}

nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
// heated until less than `left` g of water is left, then the burner off
void boil_down(lab::Lab &l, const char *vessel, double left, double valve) {
	heat(l, vessel, valve);
	must(l, nlohmann::json{ { "do", "wait_until" }, { "item", vessel }, { "species", "water" }, { "below_g", left }, { "timeout", 3000 } });
	off(l);
}

} // namespace

TEST_CASE("puzzles: 23, filter it hot: filtered cold, saltpetre lies among the sand; heated till it is gone and filtered at once, the sand is clean (Stage 1334)") {
	const auto play = [](bool hot) {
		auto l = bench_of("data/puzzles/filter_hot.json");
		must(*l, tip("mix", "cup", "potassium_nitrate"));
		must(*l, tip("mix", "cup", "quartz"));
		must(*l, stir("cup", true));
		must(*l, wait_s(300));
		if (hot) {
			heat_to(*l, "cup", 70, 0.2);
			must(*l, wait_s(30));
		}
		MESSAGE(std::string(hot ? "hot: " : "cold: ") << grams_in(*l, "cup", "potassium_nitrate") << " g of saltpetre undissolved at " << item(*l, "cup").celsius << " C");
		filter(*l, "cup", { "quartz", "potassium_nitrate" });
		MESSAGE("  the paper " << grams_in(*l, "funnel", "quartz") << " g of sand, " << grams_in(*l, "funnel", "potassium_nitrate") << " g of saltpetre");
		return l;
	};
	auto cold = play(false);
	CHECK(grams_in(*cold, "funnel", "potassium_nitrate") > 1.0);
	CHECK_FALSE(all_met(*cold));
	CHECK(all_met(*play(true)));
}

TEST_CASE("puzzles: 26, salt back by the fire: the cold gives nothing back; the water boiled off leaves the salt (Stage 1334)") {
	auto cold = bench_of("data/puzzles/salt_fire.json");
	must(*cold, nlohmann::json{ { "do", "stand" }, { "item", "cup" }, { "in", "bath" } });
	must(*cold, wait_s(1800));
	MESSAGE("in the cold: " << grams_in(*cold, "cup", "sodium_chloride") << " g of salt solid at " << item(*cold, "cup").celsius << " C");
	CHECK_FALSE(all_met(*cold));
	auto l = bench_of("data/puzzles/salt_fire.json");
	boil_down(*l, "cup", 10, 0.2);
	MESSAGE("boiled to " << grams_in(*l, "cup", "water") << " g of water: " << grams_in(*l, "cup", "sodium_chloride") << " g of salt solid");
	CHECK(all_met(*l));
}

namespace {
// (Stage 1825) a cup of puzzle 27 stood in its rectangle, in the place the cup's own number gives it
nlohmann::json put_in(const std::string &cup, bool salt) {
	const int k = cup.back() - '1';
	return nlohmann::json{ { "do", "move" }, { "items", { cup } }, { "by", { (salt ? 7 : 29) + 4 * (k / 2) - 3 * (k + 1), -11 } } };
}
} // namespace

TEST_CASE("puzzles: 27, which ones hold salt: a cup boiled whole is lost to its rectangle; a few drops of each boiled dry tell it, and every cup goes to its rectangle (Stage 1334)") {
	auto whole = bench_of("data/puzzles/hold_salt.json");
	boil_down(*whole, "cup_1", 0.05, 0.2);
	MESSAGE("cup 1 boiled whole: " << grams_in(*whole, "cup_1", "sodium_chloride") << " g of crust");
	for (const char *c : { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" }) { // (Stage 1825: the cups themselves, the boiled one too)
		must(*whole, put_in(c, std::string(c) == "cup_1" || std::string(c) == "cup_3" || std::string(c) == "cup_5"));
	}
	must(*whole, wait_s(10));
	CHECK_FALSE(all_met(*whole));
	auto l = bench_of("data/puzzles/hold_salt.json");
	for (const char *c : { "cup_1", "cup_2", "cup_3", "cup_4", "cup_5", "cup_6" }) {
		const double crust = grams_in(*l, "dish", "sodium_chloride");
		must(*l, pour_ml(c, "dish", 2));
		boil_down(*l, "dish", 0.01, 0.1);
		must(*l, wait_s(60));
		// (Stage 890) the dish let cool to 60 C for the next drops: dried to its last quantum at 130 C, it cracks under 2 mL
		// from the room (Stage 714; a film of some quanta the solve had held at the edge read as its glass already wet)
		must(*l, nlohmann::json{ { "do", "wait_until" }, { "item", "dish" }, { "below_c", 60.0 }, { "timeout", 1800 } });
		CHECK_FALSE(item(*l, "dish").cracked);
		const bool salt = grams_in(*l, "dish", "sodium_chloride") > crust + 0.01;
		MESSAGE(std::string(c) << ": " << (grams_in(*l, "dish", "sodium_chloride") - crust) << " g of crust, " << std::string(salt ? "salt water" : "water"));
		must(*l, put_in(c, salt));
	}
	must(*l, wait_s(10));
	CHECK(all_met(*l));
}
