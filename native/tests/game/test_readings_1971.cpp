// (Stage 1971, F97-F100 of the review of Stage 1838; GAME_SPEC §13.1, §13.24) The readings that open on a vessel pointed at: a narrow vessel with a
// long title opens them whole (its own hover bar does not put them out, nor the width of the vessel cut them), a reaction's sign stands only while its
// vessel is pointed at or poured, and the open readings of a pour's two vessels are both there.
#include "lab/ui.hpp"
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include <doctest/doctest.h>

namespace {
// a test tube (narrow) holding several species, so its title is the longest of the bench; a beaker beside it
const char *TUBE_BENCH = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
	{"id": "tube", "at": [10, 7], "kind": "vessel", "glassware": "test_tube", "volume_ml": 18, "wall": "glass", "wall_g": 8,
		"contents": {"water": {"g": 8}, "hydrochloric_acid_aq": {"mol": 0.004}, "copper_sulfate_aq": {"g": 1.5}}},
	{"id": "flask", "at": [20, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		"contents": {"water": {"g": 100}}}]})";
const char *POUR_BENCH = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
	{"id": "a", "at": [10, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		"contents": {"water": {"g": 150}}},
	{"id": "b", "at": [22, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		"contents": {"water": {"g": 50}}}]})";
const char *CHALK_BENCH = R"({"format": "chem-bench/2", "grid": [30, 16], "room": {"celsius": 20}, "items": [
	{"id": "flask", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100,
		"contents": {"water": {"g": 100}, "hydrochloric_acid_aq": {"mol": 0.1}}},
	{"id": "jar", "at": [22, 7], "kind": "vessel", "volume_ml": 100, "wall": "glass", "wall_g": 60, "loss": 0.9,
		"contents": {"calcium_carbonate": {"g": 20, "particles": 20000}}}],
	"setup": [{"do": "tip", "from": "jar", "to": "flask", "species": "calcium_carbonate", "g": 6}]})";

std::unique_ptr<lab::Ui> open(const char *bench) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(bench, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}
void frames(lab::Ui &ui, float x, float y, int n) {
	for (int k = 0; k < n; ++k) {
		ui.pointer(x, y, false);
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}
// the pointer goes from (x0, y0) to (x1, y1) in `n` frames, a step a frame, as a hand does
void walk(lab::Ui &ui, float x0, float y0, float x1, float y1, int n) {
	for (int k = 1; k <= n; ++k) {
		const float t = static_cast<float>(k) / static_cast<float>(n);
		ui.pointer(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, false);
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}
// how many text commands of the last drawn list say exactly `what`
int count(lab::Ui &ui, const std::string &what) {
	const lab::DrawList &d = ui.draw();
	return static_cast<int>(std::count_if(d.commands.begin(), d.commands.end(), [&](const lab::DrawCommand &c) { return c.type == lab::DrawCommand::Text && what == std::string(d.text.c_str() + c.first); }));
}
float strongest_sign(lab::Ui &ui) {
	float s = 0.0f;
	for (const lab::Ui::SignView &v : ui.signs()) {
		s = std::max(s, v.share);
	}
	return s;
}
} // namespace

TEST_CASE("readings, person-paced: a narrow tube with a long title, pointed at, opens every reading, its own hover bar not putting them out (Stage 1971, F97 F99)") {
	auto ui = open(TUBE_BENCH);
	frames(*ui, 5.0f, 5.0f, 60);
	CHECK_MESSAGE(count(*ui, "\xC2\xB0""C") == 0, "at rest a reading stands");
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:tube", x, y));
	walk(*ui, 5.0f, 5.0f, x, y, 45);
	frames(*ui, x, y, 75);
	const int units = count(*ui, "mL") + count(*ui, "\xC2\xB0""C");
	CHECK_MESSAGE(count(*ui, "mL") >= 1, "the volume did not open on the tube");
	CHECK_MESSAGE(count(*ui, "\xC2\xB0""C") >= 1, "the temperature did not open on the tube (cut to its width, or put out by its own bar)");
	CHECK(units >= 2);
	walk(*ui, x, y, 5.0f, 5.0f, 45);
	frames(*ui, 5.0f, 5.0f, 75);
	CHECK_MESSAGE(count(*ui, "\xC2\xB0""C") == 0, "the pointer away: the readings stayed");
}

TEST_CASE("readings: a reaction's sign is hidden at rest, open on the vessel pointed at, and closed again when the pointer goes (Stage 1971, F100)") {
	auto ui = open(CHALK_BENCH);
	frames(*ui, 5.0f, 5.0f, 240);
	CHECK_MESSAGE(strongest_sign(*ui) < 0.01f, "at rest a sign stands");
	float x = 0.0f, y = 0.0f;
	REQUIRE(ui->locate("item:flask", x, y));
	frames(*ui, x, y, 240);
	CHECK_MESSAGE(strongest_sign(*ui) > 0.99f, "pointed at: the sign did not open");
	frames(*ui, 5.0f, 5.0f, 240);
	CHECK_MESSAGE(strongest_sign(*ui) < 0.01f, "the pointer away: the sign stayed");
}

TEST_CASE("readings: held over another, both vessels wear their readings with the pointer away, and none after (Stage 1971, F100)") {
	auto ui = open(POUR_BENCH);
	frames(*ui, 5.0f, 5.0f, 60);
	CHECK(count(*ui, "mL") == 0);
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "hold", "item": "a", "over": "b"})", why), why);
	int most = 0;
	for (int k = 0; k < 90; ++k) {
		frames(*ui, 5.0f, 5.0f, 1);
		most = std::max(most, count(*ui, "mL"));
	}
	CHECK_MESSAGE(most >= 2, "in the pour the source and the target did not both open: " << most);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "unpour", "item": "a"})", why), why);
	frames(*ui, 5.0f, 5.0f, 600);
	CHECK_MESSAGE(count(*ui, "mL") == 0, "the pour done: the readings stayed");
}
