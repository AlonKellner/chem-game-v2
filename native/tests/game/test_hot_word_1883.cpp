// (Stage 1883, GAME_SPEC §13.24; Playtest, 2027-01-02) a hot thing in a bare hand is told at the lift, on a bench that puts
// out no gear too: before, the hands burned and no word came. Rules set before the code was run.
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <memory>
#include <string>

namespace {

std::string bench(double celsius, const std::string &gear) {
	return R"({"format": "chem-bench/2", "grid": [28, 15], )" + gear + R"("room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "label": "the dish", "at": [4, 6], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "celsius": )" +
			std::to_string(celsius) + R"(, "contents": {"water": {"g": 100}}}]})";
}
const char *const SAID = "\"the dish\" is hot and burns your bare hands.";

// the thing taken as a person takes it: the pointer walked to it in 0.4 s, pressed, and carried some way up and held there
void carried_off(lab::Ui &ui, const std::string &name) {
	float x = 0, y = 0;
	REQUIRE_MESSAGE(ui.locate(name, x, y), name);
	for (int f = 1; f <= 24; ++f) {
		ui.pointer(960.0f + (x - 960.0f) * static_cast<float>(f) / 24.0f, 540.0f + (y - 540.0f) * static_cast<float>(f) / 24.0f, false, 0);
		ui.frame(1.0 / 60.0);
	}
	ui.pointer(x, y, true, 0);
	ui.frame(1.0 / 60.0);
	for (int f = 1; f <= 30; ++f) {
		ui.pointer(x + 3.0f * static_cast<float>(f), y - 4.0f * static_cast<float>(f), true, 0);
		ui.frame(1.0 / 60.0);
	}
}

} // namespace

TEST_CASE("hot word: lifted bare from a bench with no gear, a hot beaker says it burns, once, and its bar falls; a cool one says nothing (Stage 1883)") {
	std::string why;
	auto hot = lab::Lab::open(bench(90, ""), why);
	REQUIRE_MESSAGE(hot != nullptr, why);
	REQUIRE(hot->advance(60, why));
	REQUIRE_MESSAGE(hot->command(R"({"do": "lift", "item": "cup"})", why), why);
	CHECK(hot->view().person_said == SAID);
	CHECK(hot->view().person_said_n == 1);
	REQUIRE(hot->advance(120, why));
	CHECK(hot->view().hands < 1.0);
	CHECK(hot->view().person_said_n == 1); // (told at the lift, not at every step)
	auto cool = lab::Lab::open(bench(30, ""), why);
	REQUIRE(cool != nullptr);
	REQUIRE(cool->command(R"({"do": "lift", "item": "cup"})", why));
	CHECK(cool->view().person_said_n == 0);
}

TEST_CASE("hot word: where the bench puts out gloves the lift names them as it did, and nothing more (Stage 1883)") {
	std::string why;
	auto l = lab::Lab::open(bench(90, R"("gear": ["gloves"], )"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->advance(60, why));
	REQUIRE(l->command(R"({"do": "lift", "item": "cup"})", why));
	CHECK(l->view().person_said == "You lifted \"the dish\" without: gloves. Holding it asks these worn.");
	CHECK(l->view().person_said_n == 1);
}

TEST_CASE("hot word: on screen the words stand in the message line as the hand takes it (Stage 1883)") {
	std::string why;
	auto ui = lab::Ui::open(bench(90, ""), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
	}
	carried_off(*ui, "item:cup");
	CHECK(ui->message() == SAID);
}

TEST_CASE("hot word: while a lesson leads, its own lift is not told off, strict or free, and the hands burn all the same; the same lift in free play is told (Stage 1883)") {
	const std::string lesson = R"({"format": "chem-tutorial/1", "steps": [{"title": "Lift it", "text": "Take the dish away.",
		"play": [{"drag": ["item:cup", "square:12,6"]}], "checks": [{"text": "cold", "when": {"item": "cup", "below_c": 5}}]}]})";
	for (const int mode : { 0, 1, 2 }) { // free play, the lesson free, the lesson strict
		INFO(mode);
		std::string why;
		auto ui = lab::Ui::open(bench(90, ""), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		if (mode > 0) {
			REQUIRE_MESSAGE(ui->tutor(lesson, why), why);
			ui->set_strict(mode == 2);
		}
		for (int f = 0; f < 30; ++f) {
			ui->frame(1.0 / 60.0);
		}
		carried_off(*ui, "item:cup");
		REQUIRE(ui->lab().view().items.front().in_hand);
		CHECK((ui->message() == SAID) == (mode == 0));
		CHECK(ui->lab().view().person_said_n == (mode == 0 ? 1u : 0u));
		REQUIRE(ui->lab().advance(120, why));
		CHECK(ui->lab().view().hands < 1.0);
	}
}

TEST_CASE("hot word: While it is warm (filter_hot), its cup heated as its solution heats it and lifted to be poured, is told the fact and no advice (Stage 1883)") {
	std::string why;
	auto l = lab::Lab::open(pupil::read("data/puzzles/filter_hot.json"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (const char *c : { R"({"do": "tip", "from": "mix", "to": "cup", "species": "potassium_nitrate", "all": true})",
			 R"({"do": "heat", "burner": "burner", "vessel": "cup"})",
			 R"({"do": "valve", "burner": "burner", "to": 0.2})",
			 R"({"do": "wait_until", "item": "cup", "above_c": 70, "timeout": 3000})",
			 R"({"do": "valve", "burner": "burner", "to": 0})",
			 R"({"do": "unheat", "burner": "burner"})",
			 R"({"do": "lift", "item": "cup"})" }) {
		REQUIRE_MESSAGE(l->command(c, why), c << ": " << why);
	}
	CHECK(l->view().person_said_n == 1);
	CHECK(l->view().person_said == "\"water\" is hot and burns your bare hands.");
}
