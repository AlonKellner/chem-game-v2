// (Stage 1900, docs/TDD_1900_WHITE_AND_WHITE.md) puzzle 23a: the sand out of a cloudy liquid whose white is two solids, one that heat
// makes room for and one that acid takes; each alone leaves the other, and the two win in either order.
#include "lab/lab.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using json = nlohmann::json;

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}
std::unique_ptr<lab::Lab> bench() {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/white_and_white.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	must(*l, { { "do", "stir" }, { "vessel", "cloudy" }, { "on", true } });
	must(*l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	return l;
}
double grams(const lab::Lab &l, const std::string &id, const std::string &species) {
	for (const lab::ItemView &v : l.view().items) {
		if (v.id == id) {
			return lab::grams(v, species);
		}
	}
	FAIL("no " << id);
	return 0.0;
}
std::vector<std::string> told(const lab::Lab &l) {
	std::vector<std::string> out;
	for (const lab::Goal &s : l.view().spoils) {
		if (s.met || s.reached) {
			out.push_back(s.id);
		}
	}
	return out;
}
void pour(lab::Lab &l, const std::string &from, const std::string &to) {
	must(l, { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } });
}
void fire(lab::Lab &l, const std::string &vessel, double valve) {
	must(l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", vessel } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", valve } });
}
void warm(lab::Lab &l, const std::string &vessel, double celsius) {
	fire(l, vessel, 0.3);
	must(l, { { "do", "wait_until" }, { "item", vessel }, { "above_c", celsius }, { "timeout", 600 } });
	must(l, { { "do", "valve" }, { "burner", "burner" }, { "to", 0 } });
	must(l, { { "do", "unheat" }, { "burner", "burner" } });
}
void wait(lab::Lab &l, double s) {
	must(l, { { "do", "wait" }, { "seconds", s } });
}
// what is in the cup, through the paper: the liquid, and each solid still lying in the cup
void filter(lab::Lab &l) {
	pour(l, "cloudy", "funnel");
	for (const char *s : { "quartz", "calcium_carbonate", "potassium_nitrate" }) {
		if (grams(l, "cloudy", s) > 1e-6) {
			must(l, { { "do", "tip" }, { "from", "cloudy" }, { "to", "funnel" }, { "species", s }, { "all", true } });
		}
	}
	wait(l, 120);
}

} // namespace

TEST_CASE("white and white: filtered as it is, warmed alone or with acid alone, white stays on the paper with the sand (Stage 1900)") {
	auto cold = bench();
	filter(*cold);
	CHECK_FALSE(cold->view().solved);
	CHECK(grams(*cold, "funnel", "potassium_nitrate") > 5.0);
	CHECK(grams(*cold, "funnel", "calcium_carbonate") > 0.9);

	auto heat = bench();
	warm(*heat, "cloudy", 75);
	filter(*heat);
	CHECK_FALSE(heat->view().solved);
	CHECK(grams(*heat, "funnel", "potassium_nitrate") < 0.05); // the one white gone
	CHECK(grams(*heat, "funnel", "calcium_carbonate") > 0.9); // the other not

	auto acid = bench();
	pour(*acid, "acid", "cloudy");
	wait(*acid, 300);
	filter(*acid);
	CHECK_FALSE(acid->view().solved);
	CHECK(grams(*acid, "funnel", "calcium_carbonate") < 0.03);
	CHECK(grams(*acid, "funnel", "potassium_nitrate") > 2.0);
}

TEST_CASE("white and white: the acid and the warmth together leave the sand alone, in either order, and nothing is told as a mistake (Stage 1900)") {
	auto first = bench();
	pour(*first, "acid", "cloudy");
	wait(*first, 60);
	warm(*first, "cloudy", 60);
	filter(*first);
	CHECK(first->view().solved);
	CHECK(grams(*first, "funnel", "quartz") > 1.9);
	CHECK(told(*first).empty());

	auto last = bench(); // warm first, and the acid over what lies on the paper
	warm(*last, "cloudy", 65);
	filter(*last);
	CHECK_FALSE(last->view().solved);
	pour(*last, "acid", "funnel");
	wait(*last, 120);
	CHECK(last->view().solved);
	CHECK(told(*last).empty());
}

TEST_CASE("white and white: the acid run through the cold paper is not lost: what came through, warmed and poured back, still wins (Stage 1900)") {
	auto l = bench();
	filter(*l);
	pour(*l, "acid", "funnel");
	wait(*l, 300);
	CHECK_FALSE(l->view().solved);
	must(*l, { { "do", "detach" }, { "item", "funnel" } });
	pour(*l, "flask", "cup");
	warm(*l, "cup", 70);
	must(*l, { { "do", "attach" }, { "item", "funnel" }, { "to", "flask" } });
	pour(*l, "cup", "funnel");
	wait(*l, 120);
	CHECK(l->view().solved);
	CHECK(told(*l).empty());
}

TEST_CASE("white and white: the water boiled away, or the acid boiled off before it met the chalk, is told as what it is (Stage 1900)") {
	auto dry = bench();
	pour(*dry, "acid", "cloudy");
	fire(*dry, "cloudy", 1);
	wait(*dry, 600);
	CHECK(told(*dry) == std::vector<std::string>{ "boiled_away" });
	CHECK_FALSE(dry->view().solved);

	auto off = bench();
	fire(*off, "acid", 1);
	wait(*off, 400);
	CHECK(told(*off) == std::vector<std::string>{ "acid_gone" });
	CHECK_FALSE(off->view().solved);
}
