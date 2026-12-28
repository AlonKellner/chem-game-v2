// A carried vessel jumps when the pointer leaves the room, zoomed (found in Stage 1669; run on main).
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include "pupil.hpp"

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

TEST_CASE("hand jump: a vessel in hand moves with the hand across the top bar's edge when zoomed (Stage 1669)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/tap.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	double clock_ms = 0.0;
	float x = 960, y = 600;
	bool down = false;
	ui->set_clock([&] { return clock_ms; });
	const auto frame = [&] {
		clock_ms += 1000.0 / 60.0;
		ui->pointer(x, y, down, 0);
		ui->frame(1.0 / 60.0);
		ui->draw();
	};
	for (int f = 0; f < 30; ++f) {
		frame();
	}
	REQUIRE_MESSAGE(ui->lab().command(R"({"do":"place","item":"beaker_250ml","at":[20,15]})", why), why);
	for (int f = 0; f < 30; ++f) {
		frame();
	}
	float ix = 0, iy = 0;
	REQUIRE(ui->locate("item:beaker_250ml", ix, iy));
	ui->zoom(ix, iy, 3.6f);
	for (int f = 0; f < 60; ++f) {
		frame();
	}
	REQUIRE(ui->locate("item:beaker_250ml", ix, iy));
	x = ix;
	y = iy;
	for (int f = 0; f < 10; ++f) {
		frame();
	}
	down = true;
	frame();
	down = false;
	for (int f = 0; f < 10; ++f) {
		frame();
	}
	float hx = 0, hy = 0;
	REQUIRE(ui->locate("held:beaker_250ml", hx, hy));
	// the hand goes straight up, 6 px a frame, from the room across the bar's edge (y = 64)
	float worst = 0, at_y = 0;
	while (y > 20) {
		float ax = 0, ay = 0;
		REQUIRE(ui->locate("held:beaker_250ml", ax, ay));
		y -= 6;
		frame();
		float bx = 0, by = 0;
		REQUIRE(ui->locate("held:beaker_250ml", bx, by));
		const float step = std::hypot(bx - ax, by - ay);
		if (step > worst) {
			worst = step;
			at_y = y;
		}
	}
	MESSAGE("largest step of the held vessel in one frame: " << worst << " px, the hand at y = " << at_y << " (moved 6 px a frame)");
	CHECK_MESSAGE(worst < 40.0f, "the held vessel jumped " << worst << " px in one frame, the hand at y = " << at_y);
}
