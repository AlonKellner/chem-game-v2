// (Stage 1848, GAME_SPEC §13.5 "A spoilt bench") six more puzzles say when a mistake has lost them, each mistake and a way back played; and a
// mistake declared more than one way is told once. That no solution brings a card: test_mistakehints_1840.cpp, of every puzzle that declares one.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <vector>

namespace {

using nlohmann::json;
using Ids = std::vector<std::string>;

json pour(const char *from, const char *to) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "all", true } }; }
json pour_ml(const char *from, const char *to, double ml) { return { { "do", "pour" }, { "from", from }, { "to", to }, { "ml", ml } }; }
json stir(const char *v) { return { { "do", "stir" }, { "vessel", v }, { "on", true } }; }
json under_tap(const char *v) { return { { "do", "place" }, { "item", v }, { "at", { 22, 23 } } }; }
json to_ml(double ml) { return { { "do", "fill" }, { "tap", "tap" }, { "to_ml", ml } }; }
json wait(double s) { return { { "do", "wait" }, { "seconds", s } }; }
json valve(double to) { return { { "do", "valve" }, { "burner", "burner" }, { "to", to } }; }

std::unique_ptr<lab::Lab> played(const std::string &puzzle, const std::vector<json> &moves) {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/" + puzzle + ".json"), why);
	REQUIRE_MESSAGE(l != nullptr, puzzle << ": " << why);
	for (const json &m : moves) {
		REQUIRE_MESSAGE(l->command(m.dump(), why), puzzle << ": " << m.dump() << ": " << why);
	}
	return l;
}

Ids after(const std::string &puzzle, const std::vector<json> &moves) {
	Ids out;
	for (const lab::Goal &s : played(puzzle, moves)->view().spoils) {
		if (s.spoilt) {
			out.push_back(s.id);
		}
	}
	return out;
}

const std::vector<json> BURNT = { { { "do", "heat" }, { "burner", "burner" }, { "vessel", "dust" } }, valve(1.0), wait(600), valve(0.0), wait(1200), pour("acid", "dust"), stir("dust") };

} // namespace

TEST_CASE("mistake hints: all the clean water at once, the baryta water into the soda's cup, the acid past the white, the soda into the acid, the copper burnt and its iron gone: each is said (Stage 1848)") {
	// (Stage 1854: a tap and its sink in place of the jug and the waste beaker: left running, it uses more than the puzzle allows)
	CHECK(after("small_jug", { under_tap("dish"), { { "do", "cap" }, { "item", "tap" }, { "to", 1 } }, wait(5) }) == Ids{ "water_gone" });
	CHECK(after("pure_water", { pour("soda", "acid_1"), pour("baryta", "acid_1"), stir("acid_1"), wait(300) }) == Ids{ "baryta_in_salt" });
	CHECK(after("white_vanishes", { pour("soda", "zinc"), stir("zinc"), wait(300), pour("acid", "zinc"), wait(600) }) == Ids{ "white_gone", "white_thinned" });
	CHECK(after("too_much", { pour("soda", "water"), stir("water"), wait(600), pour("acid", "water"), wait(600) }) == Ids{ "white_gone", "white_thinned" });
	CHECK(after("without_a_bubble", { pour("b", "a"), stir("a"), wait(300) }) == Ids{ "gas_gone" });
	std::vector<json> burnt = BURNT;
	burnt.push_back(valve(0.1));
	burnt.push_back(wait(900));
	CHECK(after("copper_from_dust", burnt) == Ids{ "copper_burnt" });
}

TEST_CASE("mistake hints: what can still be won says nothing: two rinses, the soda in one acid of two, the white taken by the soda, acid not yet past it, half the soda in the acid, burnt copper with its iron beside it (Stage 1848)") {
	CHECK(after("small_jug", { under_tap("dish"), to_ml(21), wait(60), pour("dish", "tap"), wait(20), to_ml(21), wait(60), pour("dish", "tap"), wait(20) }).empty());
	CHECK(after("pure_water", { pour("soda", "acid_1"), stir("acid_1"), wait(300) }).empty());
	CHECK(after("white_vanishes", { pour("soda", "zinc"), stir("zinc"), wait(600), pour_ml("acid", "zinc", 40), wait(300) }).empty());
	CHECK(after("too_much", { pour("soda", "water"), stir("water"), wait(600), pour_ml("acid", "water", 20), wait(300) }).empty());
	CHECK(after("without_a_bubble", { pour("a", "c"), pour("b", "a"), wait(120) }).empty());
	// (the iron plates the copper back in the acid: 0.18 g of copper after an hour, 0.29 g after six, and there is iron for all of it)
	std::vector<json> burnt = BURNT;
	burnt.push_back(wait(3600));
	CHECK(after("copper_from_dust", burnt).empty());
}

TEST_CASE("mistake hints at a person's pace: two bases in one cup are two mistakes declared and one card: \"go on\", and no second card comes (Stage 1848)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/puzzles/four_salts.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto frames = [&](int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			ui->draw();
		}
	};
	frames(30);
	for (const json &m : { pour_ml("naoh", "cup_nacl", 20), pour_ml("koh", "cup_nacl", 20), wait(2) }) {
		REQUIRE_MESSAGE(ui->lab().command(m.dump(), why), why);
	}
	frames(40);
	int met = 0;
	for (const lab::Goal &s : ui->lab().view().spoils) {
		met += s.spoilt ? 1 : 0;
	}
	CHECK(met == 2);
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("spoilt:on", x, y));
	for (int f = 1; f <= 30; ++f) {
		const float s = static_cast<float>(f) / 30.0f;
		ui->pointer(960.0f + (x - 960.0f) * s, 300.0f + (y - 300.0f) * s, false);
		frames(1);
	}
	ui->pointer(x, y, true);
	frames(3);
	ui->pointer(x, y, false);
	for (int f = 0; f < 60; ++f) {
		frames(1);
		CHECK_FALSE(ui->locate("spoilt:card", x, y));
	}
}
