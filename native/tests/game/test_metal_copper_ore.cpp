// copper_ore's tests (GAME_SPEC §13.7; the metal track's first stage, docs/TDD_1548_COPPER_FROM_GREEN_ROCK.md): played
// through the screen with its own gestures, strict, free and at a person's pace, and where its copper goes.
#include "first_year.hpp"

using namespace first_year;

TEST_CASE("experiment copper_ore: followed strict, acid and iron win the green rock's copper, clean of iron and sand, and its grade is the bench's (Stage 1548)") {
	Pupil p("data/benches/copper_ore.json", "data/tutorials/copper_ore.json");
	const double copper = 2.0 * value_of(p, "rock.malachite.g") / 221.116 * 63.546, sand = value_of(p, "rock.quartz.g");
	pupil::follow_through(p, 3600);
	completed(p);
	const double won = value_of(p, "dish.copper.g");
	MESSAGE("copper in the rock ", copper, " g, in the dish ", won, " g; iron with it ", value_of(p, "dish.iron.g"), " g, sand ", value_of(p, "dish.quartz.g"), " g");
	CHECK(won <= copper * (1.0 + 1e-9)); // (never more than the rock held)
	CHECK(value_of(p, "dish.iron.g") <= 0.001);
	CHECK(value_of(p, "dish.quartz.g") == 0.0);
	CHECK(value_of(p, "funnel.quartz.g") + value_of(p, "acid.quartz.g") == doctest::Approx(sand).epsilon(1e-9)); // (the acid took none)
	const std::vector<double> mine = worked_out(p);
	REQUIRE(mine.size() == 3);
	report(p, mine);
	CHECK(p.drawn("yours is within it"));
}

TEST_CASE("experiment copper_ore: played as a person plays it, strict, it completes (Stage 1548)") {
	Pupil p("data/benches/copper_ore.json", "data/tutorials/copper_ore.json");
	pupil::play_as_person(p, 3600);
	completed(p);
}

TEST_CASE("experiment copper_ore: followed with its own gestures, free, it completes (Stage 1548)") {
	Pupil p("data/benches/copper_ore.json", "data/tutorials/copper_ore.json", false);
	pupil::follow_through(p, 3600);
	completed(p);
}
