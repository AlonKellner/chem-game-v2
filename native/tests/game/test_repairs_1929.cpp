// (Stage 1929, GAME_SPEC §13.5; the review after landing, F75 to F77 and F81) a goal that an empty cup or the room's air met, and cards
// that said "spoilt" over a bench still to be won: each played on its bench to its end.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;

std::unique_ptr<lab::Lab> bench(const std::string &puzzle) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + puzzle + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, puzzle << ": " << why);
	return l;
}
void must(lab::Lab &l, const std::vector<json> &moves) {
	for (const json &m : moves) {
		std::string why;
		REQUIRE_MESSAGE(l.command(m.dump(), why), m.dump() << ": " << why);
	}
}
json pour(const char *from, const char *to) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } }; }
json pour_ml(const char *from, const char *to, double ml) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } }; }
json stir(const char *v, bool on) { return { { "do", "stir" }, { "vessel", v }, { "on", on } }; }
json chalk(const char *from, const char *to) { return { { "do", "tip" }, { "from", from }, { "to", to }, { "species", "calcium_carbonate" }, { "all", true } }; }
json wait(double s) { return { { "do", "wait" }, { "seconds", s } }; }
json valve(double to) { return { { "do", "valve" }, { "burner", "burner" }, { "to", to } }; }
const json BALLOON_ON = { { "do", "attach" }, { "item", "balloon" }, { "to", "flask" } };
const json BALLOON_OFF = { { "do", "detach" }, { "item", "balloon" } };
const json FLASK_HEATED = { { "do", "heat" }, { "burner", "burner" }, { "vessel", "flask" } };

// the goals in order: 'x' met, '.' open
std::string met(const lab::Lab &l) {
	std::string out;
	for (const lab::Goal &g : l.view().goals) {
		out += g.met ? 'x' : '.';
	}
	return out;
}
bool spoilt(const lab::Lab &l) {
	const lab::LabView v = l.view();
	return std::any_of(v.spoils.begin(), v.spoils.end(), [](const lab::Goal &s) { return s.spoilt; });
}
double balloon_ml(const lab::Lab &l) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == "balloon") {
			return v.gas_ml;
		}
	}
	FAIL("no balloon");
	return 0.0;
}

} // namespace

TEST_CASE("repairs: blue, yellow, blue: the blue cup emptied is not yellow, and poured back it has won nothing; acid then makes it yellow (Stage 1929, F75)") {
	auto l = bench("blue_yellow_blue");
	must(*l, { pour_ml("soda", "cup", 2), wait(30) });
	CHECK(met(*l) == "x..");
	must(*l, { pour("cup", "soda"), wait(30) });
	CHECK(met(*l) == "x..");
	must(*l, { pour("soda", "cup"), wait(30) });
	CHECK(met(*l) == "x..");
	// (the cup holds all 20 mL of soda now, and the acid is 20 mL of the same strength: no more than blue can be undone from here)
	auto fresh = bench("blue_yellow_blue");
	must(*fresh, { pour_ml("soda", "cup", 2), wait(30), pour_ml("acid", "cup", 4), wait(30) });
	CHECK(met(*fresh) == "xx.");
	must(*fresh, { pour_ml("soda", "cup", 4), wait(30) });
	CHECK(met(*fresh) == "xxx");
}

TEST_CASE("repairs: two piles, one acid: all the acid on the pile to keep, its liquid on the other, both poured off: nothing says spoilt, and the other pile's damp chalk tipped over wins (Stage 1929, F76)") {
	auto l = bench("spend_the_acid");
	must(*l, { pour("acid", "pile_2"), stir("pile_2", true), wait(300), stir("pile_2", false), wait(300) });
	must(*l, { pour("pile_2", "pile_1"), stir("pile_1", true), wait(120), stir("pile_1", false), wait(600) });
	CHECK_FALSE(spoilt(*l));
	CHECK(met(*l) == ".");
	must(*l, { pour("pile_1", "cup_1"), pour("pile_2", "cup_1"), chalk("pile_1", "pile_2"), wait(60) });
	CHECK_FALSE(spoilt(*l));
	CHECK(met(*l) == "x");
}

TEST_CASE("repairs: fill the balloon: hot air fills it past 100 mL and it stays full off the flask, and that is not the goal; the chalk after it, with a balloon on, is (Stage 1929, F77)") {
	auto l = bench("balloon_full");
	must(*l, { BALLOON_ON, FLASK_HEATED, valve(0.3), wait(480), BALLOON_OFF, valve(0), wait(3600) });
	CHECK(balloon_ml(*l) > 110.0);
	CHECK(met(*l) == ".x"); // full, and cool, and of air alone
	CHECK_FALSE(spoilt(*l));
	must(*l, { pour("acid", "flask"), BALLOON_ON, chalk("chalk", "flask"), stir("flask", true), wait(1800) });
	CHECK(met(*l) == "xx"); // (the air in it does no harm)
}

TEST_CASE("repairs: fill the balloon: the chalk in before the balloon is no lost bench: the liquid poured off, the gas left in the flask is warmed over into the balloon, and wins (Stage 1929, F77)") {
	auto l = bench("balloon_full");
	must(*l, { pour("acid", "flask"), chalk("chalk", "flask"), stir("flask", true), wait(120) });
	CHECK_FALSE(spoilt(*l));
	CHECK(met(*l) == ".x");
	must(*l, { pour("flask", "acid"), BALLOON_ON, FLASK_HEATED, valve(0.3), wait(480), BALLOON_OFF, valve(0), wait(3600) });
	CHECK_FALSE(spoilt(*l));
	CHECK(met(*l) == "xx"); // 80 mg of the chalk's gas in 125 mL
}

TEST_CASE("repairs: a drop of acid in the water to keep, as much as can still be won from, is not called spoilt; more is (Stage 1929, F81)") {
	struct Spill {
		const char *puzzle, *water;
		double harmless_ml, lost_ml;
	};
	for (const Spill &s : { Spill{ "pour_apart", "layers", 1.15, 1.7 }, Spill{ "no_room", "cup_a", 0.55, 0.9 } }) {
		CAPTURE(s.puzzle);
		auto little = bench(s.puzzle);
		must(*little, { pour_ml("acid", s.water, s.harmless_ml), wait(60) });
		CHECK_FALSE(spoilt(*little));
		auto more = bench(s.puzzle);
		must(*more, { pour_ml("acid", s.water, s.lost_ml), wait(60) });
		CHECK(spoilt(*more));
	}
	// (won from there: 65 of the 70.5 mL, the chalk settled, hold under half a millimole)
	auto l = bench("no_room");
	must(*l, { pour_ml("acid", "cup_a", 0.5), wait(1800), pour_ml("cup_a", "cup_b", 65), wait(5), pour("acid", "cup_a"), stir("cup_a", true), wait(900) });
	CHECK_FALSE(spoilt(*l));
	CHECK(met(*l) == "xx");
}
