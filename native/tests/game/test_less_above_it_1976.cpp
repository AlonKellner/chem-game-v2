// (Stage 1976, docs/TDD_1976_LESS_ABOVE_IT.md) puzzle 15a: warm water made cold by boiling it under a bell jar, with no fire and no ice.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

const std::string BENCH = "data/puzzles/less_above_it.json";

void must(lab::Lab &l, const nlohmann::json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read(BENCH), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
lab::ItemView cup(const lab::Lab &l) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == "cup") {
			return v;
		}
	}
	FAIL("no cup");
	return {};
}
bool won(const lab::Lab &l) {
	const auto goals = l.view().goals;
	REQUIRE(goals.size() == 1);
	return goals[0].met;
}
void under(lab::Lab &l, bool shut) {
	must(l, { { "do", "stand" }, { "item", "cup" }, { "in", "jar" } });
	if (shut) {
		must(l, { { "do", "cap" }, { "item", "jar" }, { "to", 0 } });
	}
}
void pump(lab::Lab &l) { must(l, { { "do", "pump" }, { "item", "jar" }, { "on", true } }); }
void wait(lab::Lab &l, double s) { must(l, { { "do", "wait" }, { "seconds", s } }); }

} // namespace

TEST_CASE("less above it: waiting does not win, on the bench or under the jar: the water stops at the room's 20 C (Stage 1976)") {
	auto l = bench();
	wait(*l, 4 * 3600);
	MESSAGE("four hours on the bench: ", cup(*l).celsius, " C");
	CHECK(cup(*l).celsius > 15.0);
	CHECK(!won(*l));
	auto j = bench();
	under(*j, true);
	wait(*j, 3600);
	MESSAGE("an hour under the shut jar, no pump: ", cup(*j).celsius, " C");
	CHECK(cup(*j).celsius > 15.0);
	CHECK(!won(*j));
}

TEST_CASE("less above it: pumped with the stopcock open the water stays warm (Stage 1976)") {
	auto l = bench();
	under(*l, false);
	pump(*l);
	wait(*l, 300);
	MESSAGE("five minutes, the stopcock open: ", cup(*l).celsius, " C");
	CHECK(cup(*l).celsius > 35.0);
	CHECK(!won(*l));
}

TEST_CASE("less above it: under the shut jar, pumped, it boils itself cold: won within ten minutes with over 27 g left, and still won then (Stage 1976)") {
	auto l = bench();
	under(*l, true);
	pump(*l);
	wait(*l, 60);
	CHECK(cup(*l).celsius > 15.0); // (not at once: a person sees it boil)
	CHECK(!won(*l));
	double at = 0.0;
	for (double t = 60.0; t < 600.0; t += 20.0) {
		wait(*l, 20);
		if (at == 0.0 && won(*l)) {
			at = t + 20.0;
			MESSAGE("won at ", at, " s, ", cup(*l).celsius, " C, ", lab::grams(cup(*l), "water"), " g left");
		}
	}
	MESSAGE("at ten minutes ", cup(*l).celsius, " C, ", lab::grams(cup(*l), "water"), " g left");
	CHECK(at > 0.0);
	CHECK(at < 480.0);
	CHECK(won(*l));
	CHECK(lab::grams(cup(*l), "water") > 27.0);
	CHECK(!l->failed());
}
