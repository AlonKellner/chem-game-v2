// Stage 1847 (docs/TDD_1847_PUZZLE_WORDS.md): what two puzzles' words tell is what their benches do: how long the water of "Where a
// crystal starts" waits with its spoonful and without a seed, and how much "Salt from two that bite" can lose to its first hint.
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

json puzzle(const std::string &id) {
	const json all = json::parse(pupil::read("data/puzzles.json"));
	for (const json &p : all.at("experiments")) {
		if (p.at("id") == id) {
			return p;
		}
	}
	FAIL("no puzzle " << id);
	return {};
}

std::unique_ptr<lab::Lab> open(const std::string &id) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + id + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	return l;
}

void must(lab::Lab &l, const json &c) {
	std::string why;
	REQUIRE_MESSAGE(l.command(c.dump(), why), c.dump() << ": " << why);
}

double grams(const lab::Lab &l, const std::string &id, const std::string &species) {
	const lab::LabView v = l.view();
	const auto i = std::find_if(v.items.begin(), v.items.end(), [&](const lab::ItemView &x) { return x.id == id; });
	REQUIRE(i != v.items.end());
	return lab::grams(*i, species);
}

bool has(const std::string &text, const std::string &part) {
	return text.find(part) != std::string::npos;
}

} // namespace

TEST_CASE("puzzle words: \"Where a crystal starts\" tells the wait its water has: crystals at once on the spoonful, some three quarters of an hour where it dissolved (Stage 1847)") {
	const std::string told = puzzle("first_crystal").at("explain");
	CHECK(has(told, "starts at once on one of its own kind"));
	CHECK(has(told, "some three quarters of an hour of ice and stirring go by before the first crystal"));
	CHECK_FALSE(has(told, "With no seed the water stays clear"));
	const json spoonful = { { "do", "tip" }, { "from", "saltpetre_grain" }, { "to", "cup" }, { "species", "potassium_nitrate" }, { "all", true } };
	const json stand = { { "do", "stand" }, { "item", "cup" }, { "in", "bath" } }, stir = { { "do", "stir" }, { "vessel", "cup" }, { "on", true } };
	const auto wait = [](double s) { return json{ { "do", "wait" }, { "seconds", s } }; };
	{
		auto l = open("first_crystal");
		must(*l, stand);
		must(*l, stir);
		must(*l, wait(600));
		CHECK(grams(*l, "cup", "potassium_nitrate") == 0.0);
		must(*l, spoonful);
		must(*l, wait(60));
		CHECK(grams(*l, "cup", "potassium_nitrate") > 1.05); // (more than the gram tipped in)
		must(*l, wait(840));
		CHECK(grams(*l, "cup", "potassium_nitrate") > 2.0); // ("in a quarter of an hour over 2 g")
	}
	auto l = open("first_crystal");
	must(*l, spoonful);
	must(*l, stir);
	must(*l, wait(300));
	CHECK(grams(*l, "cup", "potassium_nitrate") == 0.0); // (dissolved)
	must(*l, stand);
	double first_min = -1.0;
	for (int k = 1; k <= 60 && first_min < 0.0; ++k) {
		must(*l, wait(60));
		first_min = grams(*l, "cup", "potassium_nitrate") > 0.01 ? k : -1.0;
	}
	MESSAGE("the first crystals after ", first_min, " min");
	CHECK(first_min >= 40.0);
	CHECK(first_min <= 50.0);
}

TEST_CASE("puzzle words: the first hint of \"Salt from two that bite\" names an amount that loses nothing (Stage 1847)") {
	CHECK(has(puzzle("salt_from_two").at("hints").at(0), "a few drops of the acid, no more than 2 mL"));
	auto l = open("salt_from_two");
	const auto valve = [](double to) { return json{ { "do", "valve" }, { "burner", "burner" }, { "to", to } }; };
	const auto wait = [](double seconds) { return json{ { "do", "wait" }, { "seconds", seconds } }; };
	must(*l, { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dish" } });
	for (const char *liquid : { "acid", "soda" }) { // the hint, each boiled away and the dish let cool
		must(*l, { { "do", "pour" }, { "from", liquid }, { "to", "dish" }, { "ml", 2 } });
		must(*l, valve(0.1));
		must(*l, wait(400));
		must(*l, valve(0.0));
		must(*l, wait(1200));
	}
	CHECK_FALSE(l->view().goals.at(0).met);
	for (const char *liquid : { "acid", "soda" }) { // then the third hint
		must(*l, { { "do", "pour" }, { "from", liquid }, { "to", "dish" }, { "all", true } });
	}
	must(*l, wait(30));
	must(*l, valve(0.3));
	must(*l, wait(1800));
	CHECK(grams(*l, "dish", "sodium_chloride") > 2.1);
	CHECK(l->view().goals.at(0).met);
}
