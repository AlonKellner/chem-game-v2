// (Stage 1843, GAME_SPEC §13.5 "A spoilt bench") six more puzzles say when a mistake has lost them; that no solution brings a card, and what Storage
// and a save do, test_mistakehints_1840.cpp holds of every puzzle that declares a mistake.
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
using Ids = std::vector<std::string>;

json pour(const char *from, const char *to) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } }; }
json pour_ml(const char *from, const char *to, double ml) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } }; }
json tip(const char *from, const char *to, const char *what) { return { { "do", "tip" }, { "from", from }, { "to", to }, { "species", what }, { "all", true } }; }
json stir(const char *v) { return { { "do", "stir" }, { "vessel", v }, { "on", true } }; }
json wait(double s) { return { { "do", "wait" }, { "seconds", s } }; }

Ids after(const std::string &puzzle, const std::vector<json> &moves) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + puzzle + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, puzzle << ": " << why);
	for (const json &m : moves) {
		REQUIRE_MESSAGE(l->command(m.dump(), why), puzzle << ": " << m.dump() << ": " << why);
	}
	Ids out;
	for (const lab::Goal &s : l->view().spoils) {
		if (s.spoilt) {
			out.push_back(s.id);
		}
	}
	return out;
}

} // namespace

TEST_CASE("mistake hints: the red burnt black, the iron spent alone, the soda in all of the blue water, the flakes gone black, both portions in acid, two bases in one cup: each is said (Stage 1843)") {
	CHECK(after("only_red", { { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dust" } }, { { "do", "valve" }, { "burner", "burner" }, { "to", 0.6 } }, wait(600) }) == Ids{ "red_burnt" });
	CHECK(after("who_goes_first", { tip("dish", "cup_3", "iron"), tip("grey", "cup_1", "iron"), stir("cup_3"), stir("cup_1"), wait(1800) }) == Ids{ "iron_spent" });
	CHECK(after("own_helper", { pour("soda", "water"), wait(2) }) == Ids{ "soda_in_all" });
	CHECK(after("ammonia_keeps_copper", { pour("soda", "water"), stir("water"), wait(1800) }) == Ids{ "flakes_black" });
	CHECK(after("not_that_one", { pour_ml("acid", "mix_1", 25), pour("acid", "mix_2"), stir("mix_1"), stir("mix_2"), wait(900) }) == Ids{ "magnesium_gone" });
	CHECK(after("four_salts", { pour_ml("naoh", "cup_nacl", 20), pour_ml("koh", "cup_nacl", 20), wait(2) }) == Ids{ "sodium_lost", "potassium_lost" });
	CHECK(after("four_salts", { pour_ml("hno3", "cup_kcl", 20), pour_ml("hcl", "cup_kcl", 20), wait(2) }) == Ids{ "chloride_lost", "nitrate_lost" });
}

TEST_CASE("mistake hints: a first try, and a mistake with a way back, say nothing: each powder alone in its own small acid; a sample with the soda; the blue flakes before they blacken; one portion in acid; a drop of the wrong base (Stage 1843)") {
	CHECK(after("only_red", { pour_ml("acid", "dust", 30), stir("dust"), wait(900) }).empty());
	CHECK(after("who_goes_first", { tip("black", "cup_1", "copper_oxide"), tip("grey", "cup_2", "iron"), stir("cup_1"), stir("cup_2"), wait(1200) }).empty());
	CHECK(after("own_helper", { pour_ml("water", "cup", 10), pour_ml("soda", "cup", 12), wait(60) }).empty());
	CHECK(after("ammonia_keeps_copper", { pour_ml("soda", "water", 20), wait(60), pour("ammonia", "water"), wait(600) }).empty());
	CHECK(after("not_that_one", { pour("acid", "mix_1"), stir("mix_1"), wait(900) }).empty());
	CHECK(after("four_salts", { pour_ml("naoh", "cup_nacl", 20), pour_ml("koh", "cup_nacl", 0.1), pour_ml("hcl", "cup_nacl", 20), wait(5) }).empty());
	// the iron tipped into the sandy mix, which the first table took for lost: the copper is tipped off the paper without the sand
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/copper_from_blue.json"), why);
	REQUIRE(l != nullptr);
	CHECK(l->view().spoils.empty());
}
