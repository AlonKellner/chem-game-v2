// (Stage 1959, docs/TDD_1959_WHITE_FROM_BLUE.md) puzzle 64a: the water hidden in blue crystals is always the same share of them, so a
// small lot weighed before the fire and after it tells how much blue makes the white asked for.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;
const char *const BLUE = "copper_sulfate_pentahydrate", *const PALE = "copper_sulfate_trihydrate", *const NEARLY = "copper_sulfate_monohydrate", *const WHITE = "copper_sulfate";

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/white_from_blue.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}
double grams(const lab::Lab &l, const std::string &id, const std::string &species) {
	const lab::LabView seen = l.view();
	for (const lab::ItemView &v : seen.items) {
		if (v.id == id) {
			return lab::grams(v, species);
		}
	}
	FAIL("no " << id);
	return 0.0;
}
double celsius(const lab::Lab &l, const std::string &id) {
	const lab::LabView seen = l.view();
	for (const lab::ItemView &v : seen.items) {
		if (v.id == id) {
			return v.celsius;
		}
	}
	FAIL("no " << id);
	return 0.0;
}
// the goals and the mistakes reached, by name
std::string told(const lab::Lab &l) {
	const lab::LabView seen = l.view();
	std::string out;
	for (const lab::Goal &g : seen.goals) {
		out += g.met ? g.id + " " : "";
	}
	for (const lab::Goal &s : seen.spoils) {
		out += s.met || s.reached ? "!" + s.id + " " : "";
	}
	return out;
}
void blue(lab::Lab &l, double g) {
	must(l, { { "do", "tip" }, { "from", "jar" }, { "to", "crucible" }, { "species", BLUE }, { "g", g } });
}
void fire(lab::Lab &l, double valve, double seconds) {
	must(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "crucible" } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
	must(l, { { "do", "wait" }, { "seconds", seconds } });
}

} // namespace

TEST_CASE("white from blue: all of the jar, half of it, or as much blue as the white asked for does not win (Stage 1959)") {
	auto all = bench();
	blue(*all, 15);
	fire(*all, 1, 1500);
	CHECK(grams(*all, "crucible", WHITE) > 9.0);
	CHECK(told(*all) == "white !too_much_heated ");

	auto half = bench();
	blue(*half, 7.5);
	fire(*half, 1, 900);
	CHECK(told(*half) == "white !too_much_heated ");

	auto same = bench(); // 3.2 g of blue: a third of it was water
	blue(*same, 3.2);
	fire(*same, 1, 600);
	CHECK(grams(*same, "crucible", WHITE) == doctest::Approx(3.2 * 159.61 / 249.69).epsilon(0.02));
	CHECK(told(*same) == "blue ");
}

TEST_CASE("white from blue: the fire taken away while the powder is nearly white leaves water in it, and more fire ends it (Stage 1959)") {
	auto l = bench();
	blue(*l, 5.5);
	fire(*l, 1, 240);
	CHECK(grams(*l, "crucible", NEARLY) > 3.0);
	CHECK(grams(*l, "crucible", WHITE) < 0.1);
	CHECK(told(*l) == "blue ");
	must(*l, { { "do", "wait" }, { "seconds", 240 } });
	CHECK(grams(*l, "crucible", BLUE) + grams(*l, "crucible", PALE) + grams(*l, "crucible", NEARLY) < 0.03);
	CHECK(told(*l) == "white blue ");
}

TEST_CASE("white from blue: a small lot first, and the rest by its share, wins at a low flame and at a full one, the crucible whole and below 600 C (Stage 1959)") {
	for (const double valve : { 0.15, 1.0 }) {
		CAPTURE(valve);
		auto l = bench();
		blue(*l, 1.0);
		fire(*l, valve, 700);
		const double share = grams(*l, "crucible", WHITE) / 1.0;
		CHECK(share == doctest::Approx(0.639).epsilon(0.02));
		must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
		must(*l, { { "do", "unheat" }, { "burner", "burner" } });
		blue(*l, 3.35 / share - 1.0);
		fire(*l, valve, 1800);
		CHECK(told(*l) == "white blue ");
		CHECK(celsius(*l, "crucible") < 600.0);
		must(*l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
		must(*l, { { "do", "wait" }, { "seconds", 1800 } });
		CHECK(told(*l) == "white blue "); // cold, in the room's air, it stays white
	}
}
