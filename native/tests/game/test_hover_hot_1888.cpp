// (Stage 1888, GAME_SPEC §13.24; the inbox, q2307) a hot thing says so before the lift: "hot: it burns bare hands", red, under its
// title while the pointer rests on it with bare hands, where the burn law would take a hundredth or more of the hands' bar in a carry
// of three seconds. It eases in and out with the hover. Rules set before the code was run.
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace {

const char *const WORDS = "hot: it burns bare hands";

std::string bench(double celsius, bool water, const std::string &more = "") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], )" + more + R"("room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "cup", "label": "the dish", "at": [12, 7], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "celsius": )" +
			std::to_string(celsius) + R"(, "contents": {)" + (water ? R"("water": {"g": 100})" : "") + "}}]}";
}

// how strongly the words are drawn now, 0 (not at all) to 255, and where
int shown(lab::Ui &ui, float *x = nullptr, float *y = nullptr) {
	const lab::DrawList &d = ui.draw();
	int most = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Text && std::string(d.text.c_str() + c.first) == WORDS) {
			most = std::max(most, static_cast<int>(c.color & 0xffu));
			if (x != nullptr) {
				*x = c.x;
				*y = c.y;
			}
		}
	}
	return most;
}

std::unique_ptr<lab::Ui> opened(const std::string &file) {
	std::string why;
	auto ui = lab::Ui::open(file, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	for (int f = 0; f < 30; ++f) {
		ui->frame(1.0 / 60.0);
		ui->draw();
	}
	return ui;
}

// the most the words' strength changes from one frame to the next over `n` frames
int frames(lab::Ui &ui, int n) {
	int jump = 0, was = shown(ui);
	for (int f = 0; f < n; ++f) {
		ui.frame(1.0 / 60.0);
		const int is = shown(ui);
		jump = std::max(jump, std::abs(is - was));
		was = is;
	}
	return jump;
}

void rest_on(lab::Ui &ui, const std::string &name) {
	float x = 0.0f, y = 0.0f;
	REQUIRE_MESSAGE(ui.locate(name, x, y), name);
	ui.pointer(x, y, false);
}

} // namespace

TEST_CASE("hover hot: over a hot beaker the words come under its title and go with the pointer, a little each frame; a cool one says nothing (Stage 1888)") {
	auto ui = opened(bench(90, true));
	CHECK(shown(*ui) == 0); // (at rest nothing is said)
	rest_on(*ui, "item:cup");
	const int in = frames(*ui, 90);
	CHECK(shown(*ui) > 240);
	CHECK(in < 40); // (255 over a quarter of a second at 60 frames: 17 a frame, and never the whole at once)
	float x = 0.0f, y = 0.0f, ix = 0.0f, iy = 0.0f;
	shown(*ui, &x, &y);
	REQUIRE(ui->locate("item:cup", ix, iy));
	CHECK(y < iy); // (over the beaker, not on it)
	ui->pointer(5.0f, 5.0f, false);
	const int out = frames(*ui, 150);
	CHECK(shown(*ui) == 0);
	CHECK(out < 40);
	auto cool = opened(bench(30, true));
	rest_on(*cool, "item:cup");
	frames(*cool, 90);
	CHECK(shown(*cool) == 0);
}

TEST_CASE("hover hot: an empty hot dish, which wears no title, says it too (Stage 1888)") {
	auto ui = opened(bench(200, false));
	rest_on(*ui, "item:cup");
	frames(*ui, 90);
	CHECK(shown(*ui) > 240);
}

TEST_CASE("hover hot: with the gloves worn nothing is said, and bare again it is (Stage 1888)") {
	auto ui = opened(bench(200, false, R"("gear": ["gloves"], )"));
	std::string why;
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wear", "gear": "gloves"})", why), why);
	rest_on(*ui, "item:cup");
	frames(*ui, 90);
	CHECK(shown(*ui) == 0);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "take_off", "gear": "gloves"})", why), why);
	frames(*ui, 90);
	CHECK(shown(*ui) > 240);
}

TEST_CASE("hover hot: the words stay while a lesson leads: they tell a fact before the lift and order nothing (Stage 1888; the inbox, q2359)") {
	auto ui = opened(bench(90, true));
	std::string why;
	REQUIRE_MESSAGE(ui->tutor(R"({"format": "chem-tutorial/1", "steps": [{"title": "Lift it", "text": "Take the cup away.",
		"play": [{"drag": ["item:cup", "square:12,6"]}], "checks": [{"text": "cold", "when": {"item": "cup", "below_c": 5}}]}]})", why), why);
	for (const bool strict : { true, false }) {
		INFO(strict);
		ui->set_strict(strict);
		ui->pointer(5.0f, 5.0f, false);
		frames(*ui, 90);
		CHECK(shown(*ui) == 0);
		rest_on(*ui, "item:cup");
		frames(*ui, 90);
		CHECK(shown(*ui) > 240);
	}
}
