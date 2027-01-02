// (Stage 1960, docs/TDD_1960_SOME_FOR_EACH.md) puzzle 10a: iodine shares itself between water and oil, so no one shake takes all of it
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
	auto l = lab::Lab::open(pupil::read("data/puzzles/some_for_each.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
bool met(const lab::Lab &l, const std::string &id) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == id) {
			return g.met;
		}
	}
	FAIL("no goal " << id);
	return false;
}
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
void pour(lab::Lab &l, const std::string &from, const std::string &to, double ml = 0.0) {
	json c = { { "do", "pour" }, { "from", from }, { "to", to } };
	if (ml > 0.0) {
		c["ml"] = ml;
	} else {
		c["all"] = true;
	}
	must(l, c);
}
// the water and this much of the oil in `oil` shaken together, the water run out from under it into `to`, the oil poured into `spent`
void shaken(lab::Lab &l, const std::string &oil, double ml, const std::string &to, const std::string &spent) {
	pour(l, "water", "funnel");
	pour(l, oil, "funnel", ml);
	must(l, { { "do", "attach" }, { "item", "stopper" }, { "to", "funnel" } });
	must(l, { { "do", "shake" }, { "vessel", "funnel" } });
	wait(l, 5);
	must(l, { { "do", "shake" }, { "vessel", "funnel" }, { "on", false } });
	wait(l, 60);
	must(l, { { "do", "detach" }, { "item", "stopper" } });
	must(l, { { "do", "attach" }, { "item", "funnel" }, { "to", to } });
	must(l, { { "do", "cap" }, { "item", "funnel" }, { "to", 0.5 } });
	wait(l, 12);
	must(l, { { "do", "cap" }, { "item", "funnel" }, { "to", 0.0 } });
	wait(l, 5);
	must(l, { { "do", "detach" }, { "item", "funnel" } });
	pour(l, "funnel", spent);
}
double left_umol(const lab::Lab &l) {
	const lab::LabView v = l.view();
	const lab::ItemView *jug = lab::item_of(v, "jug");
	REQUIRE(jug != nullptr);
	return lab::grams(*jug, "iodine_aq") / 253.81 * 1e6;
}

} // namespace

TEST_CASE("some for each: two halves of the oil clean the water, and its iodine is in the oil jar (Stage 1960)") {
	auto l = bench();
	shaken(*l, "oil", 10, "water", "jar");
	shaken(*l, "oil", 0, "jug", "jar");
	MESSAGE("left in the water: " << left_umol(*l) << " umol");
	CHECK(left_umol(*l) < 0.5);
	CHECK(met(*l, "clean_water"));
	CHECK(met(*l, "iodine_kept"));
}

TEST_CASE("some for each: all the oil at once leaves twice the iodine allowed (Stage 1960)") {
	auto l = bench();
	shaken(*l, "oil", 0, "jug", "jar");
	MESSAGE("left in the water: " << left_umol(*l) << " umol");
	CHECK(left_umol(*l) > 1.8);
	CHECK_FALSE(met(*l, "clean_water"));
	CHECK(met(*l, "iodine_kept"));
}

// (what parts this puzzle from 9, "Rinse, and rinse again": not how often, but whether the oil has its share already)
TEST_CASE("some for each: the same oil shaken with the water again takes nothing more (Stage 1960)") {
	auto l = bench();
	shaken(*l, "oil", 0, "water", "oil");
	shaken(*l, "oil", 0, "jug", "jar");
	MESSAGE("left in the water: " << left_umol(*l) << " umol");
	CHECK(left_umol(*l) > 1.8);
	CHECK_FALSE(met(*l, "clean_water"));
}

TEST_CASE("some for each: left open for a day the water is clean, and the iodine is in the air, not in the jar (Stage 1960)") {
	auto l = bench();
	wait(*l, 86400);
	pour(*l, "water", "jug");
	pour(*l, "oil", "jar");
	CHECK(met(*l, "clean_water"));
	CHECK_FALSE(met(*l, "iodine_kept"));
}
