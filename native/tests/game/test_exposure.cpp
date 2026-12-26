// The display's exposure (GAME_SPEC §12.2, Stage 90): the eye adapting as a pupil does (Stage 1222: to the room's light
// alone, not to a flame in its view); 1 in the room at its full light, over 1 (to 8) in a dimmed room; closing fast and opening slowly; the picture and the truth shown at it.
#include "lab/flame.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <memory>
#include <string>
#include <vector>

TEST_CASE("exposure: the room asks for 1 at its full light, and as it is dimmed as much as the cones open; a light in its view nothing (Stage 90; Stage 1222)") {
	// the room as it is
	CHECK(lab::optics_exposure_target(1.0) == doctest::Approx(1.0));
	// (Stage 1222) dimmed, the room shown at level t(100) / t(100 level) of its full light, t Ferwerda et al.'s cone
	// threshold (1996, eq. 4; the room's white 100 cd/m2): by hand, 0.782 at 30 %, 0.519 at 10 %, 0.282 at 3 %, 0.142 at 1 %
	const auto t_log = [](double log_l) { return log_l <= -2.6 ? -0.72 : log_l >= 1.9 ? log_l - 1.255 : std::pow(0.249 * log_l + 0.65, 2.7) - 0.72; };
	for (const double level : { 0.3, 0.1, 0.03, 0.01 }) {
		const double by_hand = level * std::pow(10.0, t_log(2.0) - t_log(2.0 + std::log10(level)));
		CHECK(lab::optics_exposure_target(level) == doctest::Approx(by_hand).epsilon(1e-5));
	}
	CHECK(lab::optics_exposure_target(0.01) == doctest::Approx(0.142).epsilon(0.005));
	// the dimmer the room, never the brighter its picture: the same down to 10^-0.1 of its full light (79 %, where eq. 4's
	// threshold leaves Weber's law: the eye makes up all of it), dimmer below
	double last = 1.0;
	for (double level = 0.99; level >= 0.01; level *= 0.9) {
		const double now = lab::optics_exposure_target(level);
		CHECK(now <= last + 1e-12);
		if (level < 0.79) {
			CHECK(now < last);
		} else {
			CHECK(now == doctest::Approx(1.0));
		}
		last = now;
	}
	// a flame or a lamp in view, however bright, closes it no more: the eye adapts to the room's light alone
}

TEST_CASE("exposure: it closes on a flare in a few tenths of a second and opens again over seconds, in its logarithm (Stage 90)") {
	const double dt = 1.0 / 60.0;
	// closing: from 1 toward 0.1, most of the way (95 % of the logarithm) in 0.3 s
	double e = 1.0;
	for (int f = 0; f < 18; ++f) {
		e = lab::optics_exposure_step(e, 0.1, dt);
	}
	CHECK(std::log(e) / std::log(0.1) == doctest::Approx(1.0 - std::exp(-3.0)).epsilon(0.02));
	// opening: from 0.1 back to 1, after 0.3 s only a third of the way, most of it in 2 s
	double o = 0.1;
	for (int f = 0; f < 18; ++f) {
		o = lab::optics_exposure_step(o, 1.0, dt);
	}
	CHECK(std::log(o) / std::log(0.1) > 0.6);
	for (int f = 18; f < 120; ++f) {
		o = lab::optics_exposure_step(o, 1.0, dt);
	}
	CHECK(std::log(o) / std::log(0.1) < 0.06);
	// at its target it stays; a frame of no time moves nothing
	CHECK(lab::optics_exposure_step(0.5, 0.5, dt) == doctest::Approx(0.5));
	CHECK(lab::optics_exposure_step(0.5, 1.0, 0.0) == doctest::Approx(0.5));
}

TEST_CASE("exposure: the meter reads the brightest of 16 x 9 blocks' mean light: a glint is nothing, a flame a block's worth (Stage 90)") {
	const int w = 1920, h = 1080;
	std::vector<double> pic(static_cast<size_t>(w * h * 3), 0.73); // the bench, a grey of the room's white
	CHECK(lab::optics_meter(pic, w, h) == doctest::Approx(0.73));
	// a glint: one pixel at a hundred times the room's white moves its block's mean by under a hundredth
	for (int c = 0; c < 3; ++c) {
		pic[(static_cast<size_t>(500) * w + 700) * 3 + static_cast<size_t>(c)] = 100.0;
	}
	CHECK(lab::optics_meter(pic, w, h) < 0.74);
	// a flame: 24 x 40 pixels at twenty times the room's white, inside one block (120 x 120)
	for (int y = 250; y < 290; ++y) {
		for (int x = 250; x < 274; ++x) {
			for (int c = 0; c < 3; ++c) {
				pic[(static_cast<size_t>(y) * w + static_cast<size_t>(x)) * 3 + static_cast<size_t>(c)] = 20.0;
			}
		}
	}
	const double expected = 0.73 + (20.0 - 0.73) * (24.0 * 40.0) / (120.0 * 120.0);
	CHECK(lab::optics_meter(pic, w, h) == doctest::Approx(expected).epsilon(1e-9));
}

TEST_CASE("exposure: the picture and its truth at an exposure: the bench darker by it, a light brighter than the display its own colour still (Stage 90)") {
	// a sodium flame of the lab's burner over the bench
	const std::array<double, 401> sodium = lab::flame::glow({ { "Na", 2e-6 } }, 2200.15);
	lab::OpticsBody cone;
	cone.shape = lab::OpticsBody::Cone;
	cone.x = 300.0f;
	cone.y = 200.0f;
	cone.w = 24.0f;
	cone.h = 42.0f;
	cone.light = "flame_sooty";
	cone.light_to = "flame_blue";
	cone.toward = 1.0;
	cone.kelvin = 2200.15;
	cone.id = 5;
	cone.glow_add = &sodium;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	lab::OpticsScene scene;
	lab::optics_compose(scene, room, { cone });
	double bench1[4], flame1[4], bench_half[4], flame_half[4];
	lab::optics_pixel(scene, 600, 600, bench1);
	lab::optics_pixel(scene, 312, 230, flame1);
	scene.exposure = 0.25f;
	lab::optics_pixel(scene, 600, 600, bench_half);
	lab::optics_pixel(scene, 312, 230, flame_half);
	const auto linear = [](double v) { return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4); };
	MESSAGE("the bench " << linear(bench1[0]) << " at 1, " << linear(bench_half[0]) << " at 0.25; the flame " << flame1[0] << " " << flame1[1] << " " << flame1[2] << " at 1, " << flame_half[0] << " " << flame_half[1] << " "
						 << flame_half[2] << " at 0.25");
	// the bench: a quarter of its light
	CHECK(linear(bench_half[0]) == doctest::Approx(0.25 * linear(bench1[0])).epsilon(0.01));
	// the flame, brighter than the display at either: its red the display's brightest, its hue orange-yellow both ways,
	// and at 0.25 more of its own colour against the bench's (its green and blue relatively lower)
	// (Stage 1491, docs/TDD_1491_ROLLOFF_MARKS.md) at 1 held again: past 1000 room whites the display's shoulder and
	// whitening (Stage 1275) show it the display's white
	CHECK(flame1[0] == doctest::Approx(1.0).epsilon(0.01));
	// KNOWN WRONG (flame_salt_brightness; Stage 1222, docs/TDD_1222_FLAME_SHAPE.md), for good (the user, q1552, asked on
	// Stage 1275's 0.975: the shoulder, request 1193's C, shows a light under 1000 room whites below the display's white);
	// read 0.996 on main at f740eabc7 (Stage 1491), within its limit: warned until Torch's word on holding it
	WARN(flame_half[0] == doctest::Approx(1.0).epsilon(0.01));
	CHECK(flame_half[2] <= flame1[2] + 1e-9);
}

TEST_CASE("exposure: the room's lights dimmed: what is lit by them the same in the pass's terms, what emits light of its own the brighter against them (Stage 90)") {
	const std::array<double, 401> sodium = lab::flame::glow({ { "Na", 2e-7 } }, 2200.15);
	lab::OpticsBody cone;
	cone.shape = lab::OpticsBody::Cone;
	cone.x = 300.0f;
	cone.y = 200.0f;
	cone.w = 24.0f;
	cone.h = 42.0f;
	cone.light = "flame_sooty";
	cone.light_to = "flame_blue";
	cone.toward = 1.0;
	cone.kelvin = 2200.15;
	cone.id = 5;
	cone.glow_add = &sodium;
	lab::OpticsRoom room;
	room.w = room.h = 1000;
	room.bench = 0.7305;
	room.elsewhere = 0.02;
	double bench[2][3], flame[2][3];
	for (int k = 0; k < 2; ++k) {
		room.level = k == 0 ? 1.0 : 0.1;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room, { cone });
		CHECK(scene.lights_level == doctest::Approx(room.level));
		lab::optics_truth(scene, 600, 600, bench[k]);
		lab::optics_truth(scene, 312, 230, flame[k]);
	}
	MESSAGE("the bench " << bench[0][1] << " and " << bench[1][1] << "; the flame's light over it " << flame[0][1] - bench[0][1] << " and " << flame[1][1] - bench[1][1]);
	// the bench in the pass's terms (shares of the room's white): the same at a tenth of the lights
	CHECK(bench[1][1] == doctest::Approx(bench[0][1]).epsilon(1e-6));
	// the flame's own light over it: ten times against the dimmed room
	CHECK((flame[1][1] - bench[1][1]) / (flame[0][1] - bench[0][1]) == doctest::Approx(10.0).epsilon(0.02));
}

TEST_CASE("exposure: the top bar's lights dim the room a step a click, from the last back to full, and the scene is made at them (Stage 90; Stage 1222)") {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "at": [6, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80}]})",
			why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	const auto click = [&] {
		float x = 0, y = 0;
		REQUIRE(reach::locate(*ui, "lights", x, y));
		ui->pointer(x, y, false);
		ui->pointer(x, y, true);
		ui->pointer(x, y, false);
		for (int f = 0; f < 45; ++f) { // (Stage 1222: three quarters of a second, the room's lights following)
			ui->frame(1.0 / 60.0);
		}
	};
	ui->frame(1.0 / 60.0);
	CHECK(ui->room_level() == doctest::Approx(1.0));
	CHECK(ui->draw().text.find("lights 100%") != std::string::npos);
	for (const double level : { 0.3, 0.1, 0.03, 0.01, 1.0 }) {
		click();
		CHECK(ui->room_level() == doctest::Approx(level));
		CHECK(ui->optics().lights_level == doctest::Approx(level));
	}
	click();
	CHECK(ui->draw().text.find("lights 30%") != std::string::npos);
	CHECK(ui->optics().lights_level == doctest::Approx(0.3));
}

namespace {
std::unique_ptr<lab::Ui> dimmer_bench() {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "beaker", "at": [6, 7], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80}]})",
			why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->frame(1.0 / 60.0);
	return ui;
}
} // namespace

TEST_CASE("exposure: a click on the lights dims the room over a quarter of a second, frame by frame, never at once (Stage 1222)") {
	auto ui = dimmer_bench();
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "lights", x, y));
	ui->pointer(x, y, false);
	ui->pointer(x, y, true);
	ui->pointer(x, y, false);
	// the button says where it is set at once; the room follows it, each frame a step of under a third of the way in its
	// logarithm (SM1: nothing on the bench changes at once), most of the way (95 %) in 0.3 s, all of it in 0.6 s
	double last = 1.0;
	int most_by = -1, all_by = -1;
	for (int f = 1; f <= 60; ++f) {
		ui->frame(1.0 / 60.0);
		const double now = ui->optics().lights_level;
		CHECK(now <= last + 1e-12);
		CHECK(std::log(last / now) < std::log(1.0 / 0.3) / 3.0);
		most_by = most_by < 0 && std::log(now) <= 0.95 * std::log(0.3) ? f : most_by;
		all_by = all_by < 0 && now == doctest::Approx(0.3).epsilon(1e-9) ? f : all_by;
		last = now;
	}
	CHECK(ui->draw().text.find("lights 30%") != std::string::npos);
	MESSAGE("most of the way by frame " << most_by << ", all of it by " << all_by);
	CHECK(most_by > 1);
	CHECK(most_by <= 18);
	CHECK(all_by > 0);
	CHECK(all_by <= 36);
}

TEST_CASE("exposure: the lights dragged at a person's pace dim the room a decade a button's width, 1 % to 100 %, and let go stay (Stage 1222)") {
	auto ui = dimmer_bench();
	float x = 0, y = 0;
	REQUIRE(reach::locate(*ui, "lights", x, y));
	ui->pointer(x, y, false);
	ui->pointer(x, y, true);
	// a hand's tremor moves nothing
	ui->pointer(x - 3.0f, y, true);
	ui->frame(1.0 / 60.0);
	CHECK(ui->room_level() == doctest::Approx(1.0));
	// to the left, 2 pixels a frame (120 px/s, a person's drag): a button's width (110 px) a decade
	for (int f = 0; f < 55; ++f) {
		ui->pointer(x - 2.0f * static_cast<float>(f + 1), y, true);
		ui->frame(1.0 / 60.0);
	}
	MESSAGE("dragged 110 px left: set at " << ui->room_level() << ", the room at " << ui->optics().lights_level);
	CHECK(ui->room_level() == doctest::Approx(0.1));
	// on past the least: held at 1 %
	for (int f = 55; f < 200; ++f) {
		ui->pointer(x - 2.0f * static_cast<float>(f + 1), y, true);
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->room_level() == doctest::Approx(0.01));
	// let go far to the left: it stays where the drag set it
	const float far = x - 400.0f;
	ui->pointer(far, y, true);
	ui->pointer(far, y, false);
	for (int f = 0; f < 45; ++f) {
		ui->frame(1.0 / 60.0);
	}
	CHECK(ui->room_level() == doctest::Approx(0.01)); // (let go after a drag: no click's step)
	CHECK(ui->optics().lights_level == doctest::Approx(0.01));
	// pressed again and dragged right by about half a button's width (56 px): 1 % times 10^(56 / 110), to a whole per cent
	ui->pointer(x, y, false);
	ui->pointer(x, y, true);
	for (int f = 0; f < 28; ++f) {
		ui->pointer(x + 2.0f * static_cast<float>(f + 1), y, true);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(x + 55.0f, y, false);
	CHECK(ui->room_level() == doctest::Approx(0.03));
	CHECK(ui->draw().text.find("lights 3%") != std::string::npos);
	// the eye: the room shown dimmer as it is dimmed (Ferwerda's cones), the bench's light in the pass's terms the same
	CHECK(lab::optics_exposure_target(ui->room_level()) < 0.3);
}
