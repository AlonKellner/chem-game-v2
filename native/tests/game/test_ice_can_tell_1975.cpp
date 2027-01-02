// (Stage 1975, docs/TDD_1975_WHAT_THE_ICE_CAN_TELL.md) puzzle 30a: sugar water and salt water of one weight and one volume, told
// apart by how cold each gets with ice left in it, each pair of cups put in its rectangle and judged once.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

namespace {

const std::string BENCH = "data/puzzles/ice_can_tell.json";
const std::vector<std::string> SALT = { "cup_1", "cup_3" }, SUGAR = { "cup_2", "cup_4" };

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
lab::ItemView item(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return v;
		}
	}
	FAIL("no " << id);
	return {};
}
lab::Goal goal(const lab::Lab &l, const std::string &id) {
	for (const lab::Goal &g : l.view().goals) {
		if (g.id == id) {
			return g;
		}
	}
	FAIL("no goal " << id);
	return {};
}
void ice(lab::Lab &l, const std::string &cup, double g, bool stirred = true) {
	must(l, { { "do", "tip" }, { "from", "ice" }, { "to", cup }, { "species", "ice" }, { "g", g } });
	if (stirred) {
		must(l, { { "do", "stir" }, { "vessel", cup }, { "on", true } });
	}
}
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
// a cup's middle `right` squares from the left edge of a rectangle, its foot on the rectangle's
void put(lab::Lab &l, const std::string &cup, const std::string &place, double right) {
	const lab::ItemView c = item(l, cup), r = item(l, place);
	must(l, { { "do", "move" }, { "items", { cup } }, { "by", { std::lround(r.col + right - c.w / 2.0 - c.col), r.row + r.h - c.h - c.row } } });
	wait(l, 0.5);
}
double dissolved_and_water(const lab::ItemView &v, bool volume) {
	double sum = volume ? v.solutes_mixing_ml + v.liquids_mixing_ml : 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		if (!s.wall && s.phase != 'g') {
			sum += volume ? s.ml : s.g;
		}
	}
	return sum;
}

} // namespace

TEST_CASE("ice can tell: the four cups weigh the same and are as full, to what a balance and a cup's marks tell (Stage 1975)") {
	auto l = bench();
	wait(*l, 1);
	const lab::ItemView first = item(*l, "cup_1");
	for (const char *c : { "cup_2", "cup_3", "cup_4" }) {
		CHECK(std::abs(dissolved_and_water(item(*l, c), false) - dissolved_and_water(first, false)) < 0.005); // (a balance reads 0.01 g)
		CHECK(std::abs(dissolved_and_water(item(*l, c), true) - dissolved_and_water(first, true)) < 0.05);
	}
}

TEST_CASE("ice can tell: ice left in them tells salt from sugar by over 2 C, stirred or given time; too little ice tells the wrong way (Stage 1975)") {
	for (const double g : { 15.0, 20.0 }) {
		auto l = bench();
		for (const char *c : { "cup_1", "cup_2", "cup_3", "cup_4" }) {
			ice(*l, c, g);
		}
		wait(*l, 120);
		for (size_t k = 0; k < 2; ++k) {
			const double salt = item(*l, SALT[k]).celsius, sugar = item(*l, SUGAR[k]).celsius;
			MESSAGE(g, " g of ice: salt ", salt, " C, sugar ", sugar, " C");
			CHECK(salt < sugar - 2.0);
			CHECK(sugar < -0.5);
			CHECK(lab::grams(item(*l, SALT[k]), "ice") > 0.1);
			CHECK(lab::grams(item(*l, SUGAR[k]), "ice") > 0.1);
		}
	}
	{
		auto l = bench();
		ice(*l, "cup_1", 15, false);
		ice(*l, "cup_2", 15, false);
		wait(*l, 120);
		MESSAGE("not stirred: salt ", item(*l, "cup_1").celsius, " C, sugar ", item(*l, "cup_2").celsius, " C");
		CHECK(item(*l, "cup_1").celsius < item(*l, "cup_2").celsius - 2.0);
	}
	{
		auto l = bench();
		ice(*l, "cup_1", 4);
		ice(*l, "cup_2", 4);
		wait(*l, 120);
		CHECK(item(*l, "cup_2").celsius < item(*l, "cup_1").celsius);
		CHECK(item(*l, "cup_1").celsius > 5.0); // (and far from cold: a sign that it is too little)
	}
}

TEST_CASE("ice can tell: each pair in its rectangle solves it, with its ice in it; one cup of a pair, or a mixed pair, does not (Stage 1975)") {
	{
		auto l = bench();
		for (const char *c : { "cup_1", "cup_2", "cup_3", "cup_4" }) {
			ice(*l, c, 15);
		}
		wait(*l, 120);
		put(*l, "cup_2", "place_sugar", 2);
		CHECK(!goal(*l, "sugar").met);
		put(*l, "cup_4", "place_sugar", 6);
		CHECK(goal(*l, "sugar").met);
		CHECK(!goal(*l, "salt").met);
		put(*l, "cup_1", "place_salt", 2);
		put(*l, "cup_3", "place_salt", 6);
		CHECK(goal(*l, "salt").met);
	}
	{
		auto l = bench();
		put(*l, "cup_1", "place_sugar", 2);
		put(*l, "cup_2", "place_sugar", 6);
		CHECK(!goal(*l, "sugar").met);
		CHECK(!goal(*l, "salt").met);
	}
}
