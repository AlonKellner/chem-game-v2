// (GAME_SPEC §13.18) what is let go of comes down while the lab is paused too, whatever it let go of still hangs in the air.
#include "pupil.hpp"

#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>

namespace {

namespace L = lab::optics_layout;

// where its glass is drawn, its rectangle's top
float top_of(lab::Ui &ui, const std::string &id) {
	const lab::OpticsScene &scene = ui.optics();
	const int b = lab::optics_body(scene, id);
	REQUIRE(b >= 0);
	return scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4 + 1];
}

} // namespace

TEST_CASE("set down: a beaker put down while the clock is paused in the middle of its pour comes down at a person's pace, its last still hanging in the air (Stage 1958)") {
	// a beaker carried over another and poured by the button held; paused there, moved aside and put down
	std::string why;
	const std::unique_ptr<lab::Pupil> opened = lab::Pupil::open(R"({"format": "chem-bench/2", "room": {"celsius": 20}, "items": [
		{"id": "full", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [14, 22], "contents": {"water": {"g": 150}}},
		{"id": "under", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [34, 22]}]})",
			R"({"format": "chem-tutorial/1", "title": "t", "steps": [{"title": "Pour", "text": "Pour it.",
				"checks": [{"text": "poured", "when": {"item": "under", "liquid_above_ml": 200}}]}]})",
			false, why);
	REQUIRE_MESSAGE(opened != nullptr, why);
	lab::Pupil &p = *opened;
	const auto item = [&] { return *p.item("full"); };
	const auto go = [&](float &x, float &y, float to_x, float to_y, bool down) {
		for (int k = 1; k <= 20; ++k) {
			p.ui->pointer(x + (to_x - x) * static_cast<float>(k) / 20.0f, y + (to_y - y) * static_cast<float>(k) / 20.0f, down);
			p.ui->frame(1.0 / 60.0);
		}
		x = to_x;
		y = to_y;
	};
	p.ui->frame(1.0 / 60.0);
	float x = 0, y = 0, over_x = 0, over_y = 0;
	REQUIRE_MESSAGE(p.at("item:under", over_x, over_y, why), why);
	REQUIRE_MESSAGE(p.at("item:full", x, y, why), why);
	p.ui->pointer(x, y, true); // (picked up)
	p.ui->pointer(x, y, false);
	go(x, y, over_x, over_y, false);
	for (int k = 0; k < 600 && item().aloft.empty(); ++k) { // (the button held: it pours)
		p.ui->pointer(x, y, true);
		p.ui->frame(1.0 / 60.0);
	}
	REQUIRE(!item().aloft.empty());
	REQUIRE(p.ui->press("pause"));
	for (int k = 0; k < 90; ++k) { // (let go: it comes upright, what it poured hanging where it was)
		p.ui->pointer(x, y, false);
		p.ui->frame(1.0 / 60.0);
	}
	REQUIRE(item().pours_into < 0);
	REQUIRE(!item().aloft.empty());
	// carried back and put down, the pointer a little over its square's middle
	float to_x = 0, to_y = 0;
	REQUIRE_MESSAGE(p.at("square:14,22", to_x, to_y, why), why);
	go(x, y, to_x, to_y - 12.0f, false);
	p.ui->pointer(x, y, true);
	p.ui->frame(1.0 / 60.0);
	p.ui->pointer(x, y, false);
	float paused = 0.0f, after = 0.0f;
	for (int k = 0; k < 60; ++k) { // (a second: a glide and the last of it down take a quarter of one)
		p.ui->frame(1.0 / 60.0);
		paused = top_of(*p.ui, "full");
	}
	CHECK(p.ui->paused());
	CHECK(!item().aloft.empty());
	CHECK_FALSE(p.ui->hand_busy());
	CHECK(item().place == "bench");
	REQUIRE(p.ui->press("pause"));
	for (int k = 0; k < 120; ++k) {
		p.ui->frame(1.0 / 60.0);
		after = top_of(*p.ui, "full");
	}
	CHECK(item().aloft.empty());
	MESSAGE("its top put down while paused " << paused << ", played on " << after);
	CHECK(std::fabs(paused - after) < 0.5f);
}
