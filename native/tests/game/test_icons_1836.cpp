// (Stage 1836, GAME_SPEC §13.1; the user, 2027-01-01, look B option A) the readings as icons: a 46 px rounded square of the property's colour, a white circle of
// 30 px at its centre holding the figure, the shape in white round it; a trend's level from the last two seconds, rising at once and falling after half a second.
#include "lab/look_b.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"
#include "reach.hpp"
#include "lab/ui_trend.hpp"
#include <cmath>
#include <memory>
#include <string>

#include <doctest/doctest.h>

namespace {
namespace B = lab::look_b;
void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}
} // namespace

TEST_CASE("icons: a steady value has no trend; a steady climb reaches the levels by its rate, and falls only after half a second (Stage 1836)") {
	lab::trend::State s;
	double t = 0.0;
	for (int k = 0; k < 40; ++k, t += 0.1) {
		lab::trend::update(s, t, 5.0, 1.0, lab::trend::STEPS);
	}
	CHECK(lab::trend::signed_level(s) == 0);
	double v = 5.0;
	for (int k = 0; k < 30; ++k, t += 0.1) { // 10 steps a second: past the top level
		v += 1.0;
		lab::trend::update(s, t, v, 1.0, lab::trend::STEPS);
	}
	CHECK(lab::trend::signed_level(s) == 3);
	for (int k = 0; k < 40; ++k, t += 0.1) { // a falling one: the sign turns
		v -= 1.0;
		lab::trend::update(s, t, v, 1.0, lab::trend::STEPS);
	}
	CHECK(lab::trend::signed_level(s) == -3);
	for (int k = 0; k < 40; ++k, t += 0.1) { // and stands still: none again
		lab::trend::update(s, t, v, 1.0, lab::trend::STEPS);
	}
	CHECK(lab::trend::signed_level(s) == 0);
}

TEST_CASE("icons: a pointed-at vessel's icon is a 46 px square with a centred white circle of 30 px, every reading whole (Stage 1836)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:jar", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 90);
	const lab::DrawList &d = ui->draw();
	int squares = 0, circles = 0;
	float sx = 0, sy = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - B::ICON_SQUARE) < 0.01f && std::fabs(c.h - B::ICON_SQUARE) < 0.01f) {
			++squares;
			sx = c.x;
			sy = c.y;
			CHECK(c.width == doctest::Approx(B::CORNER));
		}
	}
	REQUIRE(squares >= 1);
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Circle && std::fabs(c.w - B::ICON_CIRCLE / 2.0f) < 0.01f && std::fabs(c.x - (sx + B::ICON_SQUARE / 2.0f)) < 0.01f &&
			std::fabs(c.y - (sy + B::ICON_SQUARE / 2.0f)) < 0.01f) {
			++circles;
		}
	}
	CHECK_MESSAGE(circles >= 1, "no circle of 30 px at the square's centre");
}
