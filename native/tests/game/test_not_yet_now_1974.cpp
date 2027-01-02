// (Stage 1974, docs/TDD_1974_NOT_YET_NOW.md) puzzle 47a: two clear liquids make a blue at once; a third eats it as it is made, so how much of the
// third there is says how long the cup stays clear. Too little: blue before ten minutes. Too much: never blue.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <utility>

namespace {

using json = nlohmann::json;

std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/not_yet_now.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
void pour(lab::Lab &l, const char *from, const char *to, double ml = 0.0) {
	json c = { { "do", "pour" }, { "from", from }, { "to", to } };
	if (ml > 0.0) {
		c["ml"] = ml;
	} else {
		c["all"] = true;
	}
	must(l, c);
}
void wait(lab::Lab &l, double s) { must(l, { { "do", "wait" }, { "seconds", s } }); }
bool met(const lab::Lab &l, const std::string &id) {
	const lab::LabView seen = l.view();
	for (const lab::Goal &g : seen.goals) {
		if (g.id == id) {
			return g.met;
		}
	}
	FAIL("no goal " << id);
	return false;
}
bool both(const lab::Lab &l) { return met(l, "clear") && met(l, "blue"); }
// whether both goals come to be met in the next SECONDS, looked at every STEP
bool won(lab::Lab &l, double seconds, double step = 20.0) {
	for (double t = 0.0; t < seconds && !both(l); t += step) {
		wait(l, step);
	}
	return both(l);
}

} // namespace

TEST_CASE("not yet, now: 1 mL of the third liquid is blue before two minutes, 2 mL before four, and all of it never: none of these wins (Stage 1974)") {
	for (const double ml : { 1.0, 2.0, 5.0, 9.0, 0.0 }) { // (0: all of it)
		CAPTURE(ml);
		auto l = bench();
		pour(*l, "eater", "a1", ml);
		pour(*l, "b1", "a1");
		CHECK_FALSE(won(*l, 4000));
		CHECK(met(*l, "clear") == (ml == 9.0 || ml == 0.0));
	}
}

TEST_CASE("not yet, now: 6 to 7.5 mL win, at a slow look and at one of a minute a frame (Stage 1974)") {
	for (const double ml : { 6.0, 6.8, 7.5 }) {
		for (const double step : { 20.0, 60.0 }) {
			CAPTURE(ml);
			CAPTURE(step);
			auto l = bench();
			pour(*l, "eater", "a1", ml);
			pour(*l, "b1", "a1");
			wait(*l, 590);
			CHECK_FALSE(met(*l, "clear"));
			CHECK(won(*l, 2400, step));
		}
	}
}

TEST_CASE("not yet, now: too much of the third, a wait, and then a push to the blue wins nothing: more of the second liquid, a blue cup poured in, or the second liquid in two halves (Stage 1974)") {
	auto more = bench();
	pour(*more, "eater", "a1", 12);
	pour(*more, "b1", "a1");
	wait(*more, 620);
	CHECK(met(*more, "clear"));
	pour(*more, "b2", "a1", 8);
	CHECK_FALSE(won(*more, 4000));

	auto blue = bench();
	pour(*blue, "eater", "a1", 12);
	pour(*blue, "b1", "a1");
	pour(*blue, "b2", "a2");
	wait(*blue, 620);
	pour(*blue, "a2", "a1", 10);
	CHECK_FALSE(won(*blue, 4000));

	auto halves = bench();
	pour(*halves, "eater", "a1", 3);
	pour(*halves, "b1", "a1", 7.5);
	wait(*halves, 300);
	pour(*halves, "b1", "a1");
	CHECK_FALSE(won(*halves, 2000));
}

TEST_CASE("not yet, now: the spare pairs are for trying: nothing done in them is counted (Stage 1974)") {
	auto l = bench();
	pour(*l, "eater", "a2", 6.8);
	pour(*l, "b2", "a2");
	CHECK_FALSE(won(*l, 2000));
	CHECK_FALSE(met(*l, "clear"));
}
