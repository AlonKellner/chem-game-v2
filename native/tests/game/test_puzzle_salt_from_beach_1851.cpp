// (Stage 1851) Puzzle 31, salt from the beach (GAME_SPEC §13.7 Puzzles; docs/roadmap/PUZZLE_WALKTHROUGHS.md, iteration 3): beach water sorted
// into its oil, its sand and its salt by what puzzles 1, 6, 7 and 26 taught. Its solution, the room in it, and its short ways.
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

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/salt_from_beach.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(it != v.items.end());
	return *it;
}
double grams_in(const lab::Lab &l, const std::string &id, const std::string &species) {
	return lab::grams(item(l, id), species);
}
bool met(const lab::Lab &l, const std::string &goal) {
	const lab::LabView v = l.view();
	const auto it = std::find_if(v.goals.begin(), v.goals.end(), [&](const lab::Goal &g) { return g.id == goal; });
	REQUIRE(it != v.goals.end());
	return it->met;
}
// the mistakes met, by id
std::string lost(const lab::Lab &l) {
	std::string out;
	for (const lab::Goal &s : l.view().spoils) {
		out += s.spoilt ? s.id : "";
	}
	return out;
}
void pour(lab::Lab &l, const char *from, const char *to, double ml) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } });
}
void pour_all(lab::Lab &l, const char *from, const char *to) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } });
}
void wait_s(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
// the beach water through the paper, its sand after it, and what came through into the dish
void filtered(lab::Lab &l) {
	must(l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	pour_all(l, "pool", "funnel");
	must(l, { { "do", "tip" }, { "from", "pool" }, { "to", "funnel" }, { "species", "quartz" }, { "all", true } });
	wait_s(l, 300);
	must(l, { { "do", "detach" }, { "item", "funnel" } });
	pour_all(l, "flask", "dish");
}
// the dish boiled dry, and left on the flame for half a minute more, as a person does
void boiled_dry(lab::Lab &l, double valve) {
	must(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
	must(l, { { "do", "wait_until" }, { "item", "dish" }, { "species", "water" }, { "below_g", 0.02 }, { "timeout", 3000 } });
	wait_s(l, 30);
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, { { "do", "unheat" }, { "burner", "burner" } });
	wait_s(l, 60);
	CHECK_FALSE(item(l, "dish").cracked);
}

} // namespace

TEST_CASE("puzzles: 31, salt from the beach: the oil off, the sand on the paper, the salt boiled dry, each with room to spare (Stage 1851)") {
	struct Way {
		double oil_ml, valve;
	};
	for (const Way w : { Way{ 20.5, 1.0 }, Way{ 18.0, 1.0 }, Way{ 22.0, 0.3 } }) { // (the line, and 2.5 and 1.5 mL off it)
		CAPTURE(w.oil_ml);
		auto l = bench();
		for (const char *goal : { "salt", "oil", "sand" }) {
			CHECK_FALSE(met(*l, goal));
		}
		pour(*l, "pool", "waste", w.oil_ml);
		filtered(*l);
		CHECK_FALSE(met(*l, "salt"));
		boiled_dry(*l, w.valve);
		const double salt = grams_in(*l, "dish", "sodium_chloride"), oil = grams_in(*l, "waste", "cyclohexane"), sand = grams_in(*l, "funnel", "quartz");
		MESSAGE(w.oil_ml << " mL off the top: " << salt << " g of salt, " << oil << " g of oil with " << grams_in(*l, "waste", "water") << " g of water, " << sand << " g of sand");
		for (const char *goal : { "salt", "oil", "sand" }) {
			CHECK_MESSAGE(met(*l, goal), goal);
		}
		CHECK(salt > 1.08 * 3.0);
		CHECK(oil > 1.08 * 12.0);
		CHECK(sand > 1.08 * 9.0);
		CHECK(lost(*l).empty());
	}
}

TEST_CASE("puzzles: 31, salt from the beach: boiled as it is the salt is won and the oil is lost, and the bench says so; filtered with its oil on, too (Stage 1851)") {
	SUBCASE("all of it into the dish") {
		auto l = bench();
		pour_all(*l, "pool", "dish");
		boiled_dry(*l, 1.0);
		CHECK(met(*l, "salt"));
		CHECK_FALSE(met(*l, "oil"));
		CHECK_FALSE(met(*l, "sand"));
		CHECK(lost(*l) == "oil_gone");
	}
	SUBCASE("through the paper, oil and all") {
		auto l = bench();
		filtered(*l);
		boiled_dry(*l, 1.0);
		CHECK_FALSE(met(*l, "oil"));
		CHECK(lost(*l) == "oil_gone");
	}
}
