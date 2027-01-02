// (Stage 1762) Puzzles 9 and 59 (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): clean sand from a small jug,
// saltpetre from two salts that are not it. Each one's solution, its room, and its wrong ways.
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench(const char *id) {
	std::string why;
	auto l = lab::Lab::open(pupil::read(std::string("data/puzzles/") + id + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return lab::grams(*it, species);
}
bool all_met(const lab::Lab &l) {
	const auto &g = l.view().goals;
	return !g.empty() && std::all_of(g.begin(), g.end(), [](const lab::Goal &x) { return x.met; });
}
void wait_s(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void pour(lab::Lab &l, const char *from, const char *to, double ml) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } });
}
void pour_all(lab::Lab &l, const char *from, const char *to) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } });
}
void tip(lab::Lab &l, const char *from, const char *to) {
	must(l, { { "do", "tip" }, { "from", from }, { "to", to }, { "all", true } });
}
void stir(lab::Lab &l, bool on) {
	must(l, { { "do", "stir" }, { "vessel", "cup" }, { "on", on } });
}
// the cup stirred over a low flame to 92 C, OVER_S seconds more, and off it
void boil(lab::Lab &l, double over_s) {
	stir(l, true);
	must(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "cup" } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.15 } });
	must(l, { { "do", "wait_until" }, { "item", "cup" }, { "above_c", 92 }, { "timeout", 1500 } });
	if (over_s > 0) {
		wait_s(l, over_s);
	}
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, { { "do", "unheat" }, { "burner", "burner" } });
}
void cooled_to(lab::Lab &l, double c) {
	must(l, { { "do", "wait_until" }, { "item", "cup" }, { "below_c", c }, { "timeout", 9000 } });
}
// cooled, the pinch in, half an hour, and all of it onto the paper
void crystals_on_paper(lab::Lab &l) {
	cooled_to(l, 30);
	tip(l, "grain", "cup");
	wait_s(l, 1800);
	stir(l, false);
	must(l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	pour_all(l, "cup", "funnel");
	tip(l, "cup", "funnel");
	wait_s(l, 300);
}
void rinse(lab::Lab &l, double ml) {
	pour(l, "rinse", "funnel", ml);
	wait_s(l, 200);
}

} // namespace

TEST_CASE("puzzles: 9, clean sand from a small jug: five small rinses leave under half of what the goal lets stay; four win too, three or fewer do not (Stage 1762)") {
	const double salt = grams_in(*bench("small_jug"), "dish", "chloride_ion");
	CHECK(salt == doctest::Approx(1.347).epsilon(0.01));
	for (const int parts : { 5, 4, 3, 2, 1 }) {
		CAPTURE(parts);
		auto l = bench("small_jug");
		CHECK_FALSE(all_met(*l));
		for (int k = 0; k < parts; ++k) {
			if (k + 1 < parts) {
				pour(*l, "jug", "dish", 75.0 / parts);
			} else {
				pour_all(*l, "jug", "dish");
			}
			wait_s(*l, 60);
			pour_all(*l, "dish", "waste");
		}
		const double left = grams_in(*l, "dish", "chloride_ion") / salt;
		MESSAGE(parts << " parts: " << 100.0 * left << " % of the salt left, " << grams_in(*l, "dish", "quartz") << " g of sand");
		CHECK(grams_in(*l, "dish", "quartz") > 19.0);
		CHECK(all_met(*l) == (parts >= 4));
		if (parts == 5) {
			CHECK(left < 0.005);
		}
		if (parts <= 2) {
			CHECK(left > 0.015);
		}
	}
}

TEST_CASE("puzzles: 59, saltpetre from two salts: hot, cooled, on the paper; unrinsed it carries table salt, rinsed with its own full water it is twice what is asked (Stage 1762)") {
	auto l = bench("saltpetre_from_two");
	tip(*l, "chile", "cup");
	tip(*l, "potash", "cup");
	boil(*l, 0);
	crystals_on_paper(*l);
	const double before = grams_in(*l, "funnel", "potassium_nitrate");
	CHECK(before > 14.0);
	CHECK(grams_in(*l, "funnel", "chloride_ion") > 1.25); // (five times what the goal lets stay)
	CHECK_FALSE(all_met(*l));
	rinse(*l, 10);
	CHECK(all_met(*l)); // (with a rinse to spare)
	rinse(*l, 9.5);
	MESSAGE(before << " g, rinsed " << grams_in(*l, "funnel", "potassium_nitrate") << " g with " << grams_in(*l, "funnel", "chloride_ion") << " g of chloride");
	CHECK(all_met(*l));
	CHECK(grams_in(*l, "funnel", "potassium_nitrate") > 14.0);
	CHECK(grams_in(*l, "funnel", "sodium_chloride") < 0.01);
}

TEST_CASE("puzzles: 59, saltpetre from two salts: one salt alone gives no saltpetre but the pinch's own (Stage 1762)") {
	for (const char *one : { "chile", "potash" }) {
		CAPTURE(one);
		auto l = bench("saltpetre_from_two");
		tip(*l, one, "cup");
		boil(*l, 0);
		cooled_to(*l, 30);
		tip(*l, "grain", "cup");
		wait_s(*l, 1800);
		CHECK(grams_in(*l, "cup", "potassium_nitrate") < 0.11);
		CHECK_FALSE(all_met(*l));
	}
}

TEST_CASE("puzzles: 59, saltpetre from two salts: the rinsing water boiled down, with the pinch, holds less than is asked (Stage 1762)") {
	auto l = bench("saltpetre_from_two");
	pour_all(*l, "cup", "flask");
	pour_all(*l, "rinse", "cup");
	boil(*l, 250);
	cooled_to(*l, 25);
	tip(*l, "grain", "cup");
	wait_s(*l, 600);
	stir(*l, false);
	must(*l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	pour_all(*l, "cup", "funnel"); // (Stage 1839: it boils a little slower, and its grains lie in liquid yet: poured, then tipped)
	tip(*l, "cup", "funnel");
	wait_s(*l, 300);
	MESSAGE(grams_in(*l, "funnel", "potassium_nitrate") << " g on the paper");
	CHECK(grams_in(*l, "funnel", "potassium_nitrate") > 3.0); // (it comes back, as puzzle 26 taught)
	CHECK(grams_in(*l, "funnel", "potassium_nitrate") < 6.5);
	CHECK_FALSE(all_met(*l));
}

TEST_CASE("puzzles: 59, saltpetre from two salts: boiled four minutes too long, the spare water takes the table salt back, and it is still won (Stage 1762)") {
	auto l = bench("saltpetre_from_two");
	tip(*l, "chile", "cup");
	tip(*l, "potash", "cup");
	boil(*l, 240);
	CHECK(grams_in(*l, "cup", "water") < 45.0);
	cooled_to(*l, 70); // (cold water on a hotter cup can crack it)
	pour_all(*l, "water", "cup");
	crystals_on_paper(*l);
	rinse(*l, 10);
	rinse(*l, 9.5);
	MESSAGE(grams_in(*l, "funnel", "potassium_nitrate") << " g, " << grams_in(*l, "funnel", "sodium_chloride") << " g of table salt");
	CHECK(all_met(*l));
}
