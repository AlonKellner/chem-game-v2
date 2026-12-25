// (Stage 1321) Puzzle 76, three metals in one water (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md,
// iteration 3): each solid handed in alone, by too much base, acid back, ammonia and base again; and 67's acid cup made
// large enough to pass the white's thickest. Each puzzle stage's tests in a file of their own.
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


// the liquid poured off through the paper, then the solids scraped after it
void filter(lab::Lab &l, const char *from, const char *funnel, const char *flask, std::initializer_list<const char *> solids) {
	must(l, nlohmann::json{ { "do", "attach" }, { "item", funnel }, { "to", flask } });
	for (int k = 0; k < 10 && grams_in(l, from, "water") > 0.5; ++k) { // 40 mL at a time, the paper let drain between
		if (grams_in(l, from, "water") > 40.0) {
			must(l, nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", funnel }, { "ml", 40 } });
		} else {
			must(l, pour(from, funnel));
		}
		must(l, wait_s(120));
	}
	for (const char *s : solids) {
		if (grams_in(l, from, s) > 0.0) {
			must(l, tip(from, funnel, s));
		}
	}
	must(l, wait_s(300));
}
nlohmann::json pour_ml(const char *from, const char *to, double ml) {
	return nlohmann::json{ { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } };
}
// acid a little at a time while the white grows; the step that thins it shows the thickest is past (it cannot be
// undone: the small step keeps the loss small)
void acid_till_thickest(lab::Lab &l, const char *acid, const char *cup, const char *white, double ml) {
	double best = grams_in(l, cup, white);
	for (int k = 0; k < 60 && grams_in(l, acid, "water") > ml + 1.0; ++k) { // while the acid lasts
		must(l, pour_ml(acid, cup, ml));
		must(l, wait_s(120));
		const double now = grams_in(l, cup, white);
		if (now < best - 0.005) {
			break;
		}
		best = std::max(best, now);
	}
}
void submit(lab::Lab &l, const char *item, int slot) {
	must(l, nlohmann::json{ { "do", "submit" }, { "item", item }, { "slot", slot } });
}
} // namespace

TEST_CASE("puzzles: 67 with a larger acid cup: all of the acid takes the white away again; stopping where it thins keeps it (Stage 1321)") {
	const auto start = []() {
		auto l = bench_of("data/puzzles/white_vanishes.json");
		must(*l, pour("soda", "zinc"));
		must(*l, stir("zinc", true));
		must(*l, wait_s(300));
		return l;
	};
	auto all = start();
	must(*all, pour("acid", "zinc"));
	must(*all, wait_s(300));
	filter(*all, "zinc", "funnel", "flask", { "zinc_hydroxide" });
	MESSAGE("all of the acid: " << grams_in(*all, "funnel", "zinc_hydroxide") << " g of the white on the paper");
	CHECK(grams_in(*all, "funnel", "zinc_hydroxide") < 0.1);
	CHECK_FALSE(all_met(*all));
	auto l = start();
	acid_till_thickest(*l, "acid", "zinc", "zinc_hydroxide", 2);
	filter(*l, "zinc", "funnel", "flask", { "zinc_hydroxide" });
	MESSAGE("stopped where it thins: " << grams_in(*l, "funnel", "zinc_hydroxide") << " g of the white on the paper, " << grams_in(*l, "acid", "water") << " g of the acid's water left");
	CHECK(all_met(*l));
}

TEST_CASE("puzzles: 76, three metals in one water: caustic soda with care brings the brown down with the white; too much, acid back, ammonia and strong caustic soda hand each in alone (Stage 1321)") {
	auto mud = bench_of("data/puzzles/three_metals.json");
	must(*mud, stir("water", true));
	must(*mud, pour_ml("soda", "water", 25)); // the brown falls first, then the white (the blue last, near the end)
	must(*mud, wait_s(900));
	filter(*mud, "water", "funnel", "flask", { "iron_iii_hydroxide", "copper_hydroxide", "copper_oxide", "aluminium_hydroxide" });
	MESSAGE("with care: the paper " << grams_in(*mud, "funnel", "iron_iii_hydroxide") << " g of brown, " << grams_in(*mud, "funnel", "copper_hydroxide") << " g of blue, " << grams_in(*mud, "funnel", "aluminium_hydroxide") << " g of white");
	CHECK(grams_in(*mud, "funnel", "aluminium_hydroxide") > 0.05); // the brown not alone
	must(*mud, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	submit(*mud, "funnel", 1);
	CHECK_FALSE(all_met(*mud));

	auto l = bench_of("data/puzzles/three_metals.json");
	// 1. too much caustic soda: the white goes in, brown and blue stay
	must(*l, stir("water", true));
	must(*l, pour("soda", "water"));
	must(*l, wait_s(900));
	filter(*l, "water", "funnel", "flask", { "iron_iii_hydroxide", "copper_hydroxide", "copper_oxide", "aluminium_hydroxide" });
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel" } });
	must(*l, wait_s(30)); // a pour just after a detach: see 1316's puzzle 68 (Stage 1319 mends it)
	// 2. acid into the clear water, a little at a time: the white comes back
	must(*l, stir("flask", true));
	must(*l, pour_ml("acid", "flask", 9));
	must(*l, wait_s(120));
	acid_till_thickest(*l, "acid", "flask", "aluminium_hydroxide", 1);
	MESSAGE("the white back: " << grams_in(*l, "flask", "aluminium_hydroxide") << " g, pH " << item(*l, "flask").ph.value_or(-1));
	// 3. brown and blue off the paper into acid; plenty of ammonia: the brown falls, the blue stays in the water
	must(*l, stir("acid_2", true));
	for (const char *s : { "iron_iii_hydroxide", "copper_hydroxide", "copper_oxide" }) {
		if (grams_in(*l, "funnel", s) > 0.0) {
			must(*l, tip("funnel", "acid_2", s));
		}
	}
	must(*l, wait_s(600));
	must(*l, pour("ammonia", "acid_2"));
	must(*l, wait_s(600));
	filter(*l, "acid_2", "funnel_2", "flask_2", { "iron_iii_hydroxide", "copper_hydroxide" });
	must(*l, nlohmann::json{ { "do", "detach" }, { "item", "funnel_2" } });
	must(*l, wait_s(30));
	MESSAGE("ammonia: the paper " << grams_in(*l, "funnel_2", "iron_iii_hydroxide") << " g of brown; the flask " << grams_in(*l, "flask_2", "copper_ammine_4") << " g of deep blue");
	// 4. strong caustic soda into the deep blue: the blue falls
	must(*l, stir("flask_2", true));
	must(*l, pour("strong", "flask_2"));
	must(*l, wait_s(60));
	MESSAGE("strong caustic soda: " << grams_in(*l, "flask_2", "copper_hydroxide") << " g of blue");
	submit(*l, "funnel_2", 1);
	submit(*l, "flask_2", 2);
	submit(*l, "flask", 3);
	CHECK(all_met(*l));
}
