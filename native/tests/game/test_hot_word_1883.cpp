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
const char *const SAID = "\"the dish\" is hot and burns your bare hands: put it down and let it cool.";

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
	REQUIRE(ui->lab().command(R"({"do": "lift", "item": "cup"})", why));
	for (int f = 0; f < 3; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->message() == SAID);
}
