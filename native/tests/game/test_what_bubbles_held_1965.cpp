// (Stage 1965, docs/TDD_1965_WHAT_BUBBLES_HELD.md) puzzle 36a: clear hard water gives its chalk when it is boiled
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

using nlohmann::json;

namespace {

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/what_bubbles_held.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
double grams_of(const lab::Lab &l, const std::string &id, const std::string &species) {
	const lab::LabView v = l.view();
	const lab::ItemView *i = lab::item_of(v, id);
	REQUIRE_MESSAGE(i != nullptr, id);
	return lab::grams(*i, species);
}
void boiled(lab::Lab &l, double s) {
	must(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "cup" } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.5 } });
	wait(l, s);
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, { { "do", "unheat" }, { "burner", "burner" } });
}
bool filtered(lab::Lab &l) {
	must(l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	must(l, { { "do", "pour" }, { "from", "cup" }, { "to", "funnel" }, { "all", true } });
	wait(l, 180);
	const lab::LabView v = l.view();
	REQUIRE(v.goals.size() == 1);
	MESSAGE(grams_of(l, "flask", "water") << " g of water, " << grams_of(l, "flask", "calcium_ion") * 1e3 << " mg of calcium");
	return v.goals[0].met;
}

} // namespace

TEST_CASE("what the bubbles held: the water is clear at first, and boiled for four minutes it gives its chalk to the paper (Stage 1965)") {
	auto l = bench();
	wait(*l, 1);
	CHECK(grams_of(*l, "cup", "calcium_carbonate") < 1e-4);
	boiled(*l, 240);
	CHECK(grams_of(*l, "cup", "calcium_carbonate") > 0.025);
	CHECK(filtered(*l));
}

TEST_CASE("what the bubbles held: paper alone, a minute's warmth or a day's standing leave too much calcium (Stage 1965)") {
	for (const double warm : { 0.0, 60.0 }) {
		auto l = bench();
		if (warm > 0.0) {
			boiled(*l, warm);
		}
		CHECK_FALSE(filtered(*l));
	}
	auto l = bench();
	wait(*l, 86400);
	CHECK_FALSE(filtered(*l));
}

TEST_CASE("what the bubbles held: boiled for eight minutes, too little water is left (Stage 1965)") {
	auto l = bench();
	boiled(*l, 480);
	CHECK_FALSE(filtered(*l));
}
