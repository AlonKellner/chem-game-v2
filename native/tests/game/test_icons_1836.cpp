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

namespace {
// a heated beaker of the boiling bench, pointed at, run frame by frame at a person's pace: every frame's draw list goes to `each`
template <class F> void heated(int seconds, F each) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/boiling.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "beaker"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:beaker", x, y));
	ui->pointer(x, y, false);
	for (int k = 0; k < seconds * 60; ++k) {
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "wait", "seconds": 0.016666667})", why), why);
		ui->frame(1.0 / 60.0);
		each(ui->draw(), k);
	}
}
struct Icon {
	float x, y; // the square's
	float section = 0.0f; // the trend section's visible height
	int triangles = 0;
};
std::vector<Icon> icons_in(const lab::DrawList &d) {
	std::vector<Icon> out;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - B::ICON_SQUARE) < 0.01f && std::fabs(c.h - B::ICON_SQUARE) < 0.01f) {
			out.push_back(Icon{ c.x, c.y });
		}
	}
	for (const lab::DrawCommand &c : d.commands) {
		for (Icon &i : out) {
			if (c.type == lab::DrawCommand::Rect && std::fabs(c.x - i.x) < 0.01f && std::fabs(c.w - B::ICON_SQUARE) < 0.01f && std::fabs(c.y - (i.y + B::ICON_SQUARE - 4.0f)) < 0.01f) {
				i.section = c.h - 4.0f; // the section's card lies 4 px under the square's own, its own height below
			}
			if (c.type == lab::DrawCommand::Polygon && c.count == 3) {
				const float *p = d.points.data() + 2 * c.first;
				if (p[0] >= i.x - 0.01f && p[0] <= i.x + B::ICON_SQUARE && p[1] >= i.y + B::ICON_SQUARE - 0.01f && p[1] <= i.y + B::ICON_SQUARE + B::TREND_SECTION_H + 0.01f) {
					++i.triangles;
					for (int q = 0; q < 3; ++q) { // whole inside its section
						CHECK(p[2 * q] >= i.x - 0.01f);
						CHECK(p[2 * q] <= i.x + B::ICON_SQUARE + 0.01f);
						CHECK(p[2 * q + 1] >= i.y + B::ICON_SQUARE - 0.01f);
						CHECK(p[2 * q + 1] <= i.y + B::ICON_SQUARE + B::TREND_SECTION_H + 0.01f);
					}
				}
			}
		}
	}
	return out;
}
} // namespace

TEST_CASE("icons: at a person's pace, a heated vessel's temperature icon opens its section in one eased movement, with its triangles whole inside, and no icon steps (SM1, Stage 1836)") {
	float last_h = -1.0f, last_y = -1.0f, most_h = 0.0f, most_step = 0.0f, worst_y = 0.0f;
	int with_triangles = 0;
	heated(12, [&](const lab::DrawList &d, int) {
		const std::vector<Icon> icons = icons_in(d);
		float h = 0.0f, y = -1.0f;
		for (const Icon &i : icons) {
			h = std::max(h, i.section);
			y = i.y;
			with_triangles += i.triangles > 0 ? 1 : 0;
			CHECK(i.section <= B::TREND_SECTION_H + 0.01f); // every section is one height at most
		}
		if (!icons.empty() && last_h >= 0.0f) {
			most_step = std::max(most_step, std::fabs(h - last_h));
			worst_y = std::max(worst_y, std::fabs(y - last_y));
		}
		if (!icons.empty()) {
			last_h = h;
			last_y = y;
			most_h = std::max(most_h, h);
		}
	});
	CHECK_MESSAGE(most_h > B::TREND_SECTION_H - 0.5f, "the heating opened no section: widest ", most_h);
	CHECK(with_triangles > 0);
	CHECK_MESSAGE(most_step < 1.5f, "a section's height jumped by ", most_step, " px in one frame");
	CHECK_MESSAGE(worst_y < 1.5f, "the row jumped by ", worst_y, " px in one frame");
}

TEST_CASE("icons: a trend that comes back within half a second keeps its level: the row does not close and open again (Stage 1836)") {
	lab::trend::State s;
	double t = 0.0, v = 0.0;
	for (int k = 0; k < 30; ++k, t += 0.1) { // a steady climb
		v += 1.0;
		lab::trend::update(s, t, v, 1.0, lab::trend::STEPS);
	}
	REQUIRE(lab::trend::signed_level(s) != 0);
	int changes = 0, last = lab::trend::signed_level(s);
	for (int pause : { 3, 4 }) { // a pause of 0.3 s, 0.4 s, and the climb again
		for (int k = 0; k < pause; ++k, t += 0.1) {
			lab::trend::update(s, t, v, 1.0, lab::trend::STEPS);
		}
		for (int k = 0; k < 10; ++k, t += 0.1) {
			v += 1.0;
			lab::trend::update(s, t, v, 1.0, lab::trend::STEPS);
			changes += lab::trend::signed_level(s) == 0 ? 1 : 0; // (its level may ease down; the section stays open while the trend is not none)
			last = lab::trend::signed_level(s);
		}
	}
	CHECK(last != 0);
	CHECK_MESSAGE(changes == 0, "the trend was none ", changes, " times over two short pauses");
}

TEST_CASE("icons: every reading of a narrow jar stands whole, on the screen, with a gap between (Stage 1836)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(pupil::read("data/benches/fizz.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->pointer(5.0f, 5.0f, false);
	frames(*ui, 30);
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:jar", x, y));
	ui->pointer(x, y, false);
	frames(*ui, 90);
	std::vector<Icon> icons = icons_in(ui->draw());
	REQUIRE(icons.size() >= 2);
	std::sort(icons.begin(), icons.end(), [](const Icon &a, const Icon &b) { return a.x < b.x; });
	for (size_t k = 0; k < icons.size(); ++k) {
		CHECK(icons[k].x >= 0.0f);
		CHECK(icons[k].x + B::ICON_SQUARE <= 1920.0f);
		if (k > 0) {
			CHECK(icons[k].x - (icons[k - 1].x + B::ICON_SQUARE) == doctest::Approx(B::ICON_GAP));
		}
	}
}

TEST_CASE("icons: the white shape of every icon lies inside the square's margin, the cup's corners in from the margin's corners (Stage 1836)") {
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
	const std::vector<Icon> icons = icons_in(d);
	REQUIRE(!icons.empty());
	int shapes = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Polygon || (c.color >> 8) != 0xffffffu) {
			continue;
		}
		const float *p = d.points.data() + 2 * c.first;
		for (const Icon &i : icons) {
			if (p[0] < i.x || p[0] > i.x + B::ICON_SQUARE || p[1] < i.y || p[1] > i.y + B::ICON_SQUARE) {
				continue;
			}
			++shapes;
			for (int q = 0; q < c.count; ++q) {
				CHECK(p[2 * q] >= i.x + B::ICON_MARGIN - 0.05f);
				CHECK(p[2 * q] <= i.x + B::ICON_SQUARE - B::ICON_MARGIN + 0.05f);
				CHECK(p[2 * q + 1] >= i.y + B::ICON_MARGIN - 0.05f);
				CHECK(p[2 * q + 1] <= i.y + B::ICON_SQUARE - B::ICON_MARGIN + 0.05f);
			}
		}
	}
	CHECK(shapes >= 1);
}

TEST_CASE("icons: the cup's bowl and the drop's round are smooth, no corner of their outline over 8 degrees, and the kettlebell's handle has curved corners (Stage 1836, the user: looked smooth, not like polygons)") {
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
	const std::vector<Icon> icons = icons_in(d);
	REQUIRE(!icons.empty());
	int round_shapes = 0;
	for (const lab::DrawCommand &c : d.commands) {
		if (c.type != lab::DrawCommand::Polygon || c.count < 8 || (c.color >> 8) != 0xffffffu) {
			continue;
		}
		const float *p = d.points.data() + 2 * c.first;
		for (const Icon &i : icons) {
			if (p[0] < i.x || p[0] > i.x + B::ICON_SQUARE || p[1] < i.y || p[1] > i.y + B::ICON_SQUARE) {
				continue;
			}
			++round_shapes;
			int sharp = 0; // the corners of the outline over 8 degrees: the shape's own few (tip, the tangents, the top corners)
			for (int q = 0; q < c.count; ++q) {
				const float *a = p + 2 * ((q + c.count - 1) % c.count), *b = p + 2 * q, *n = p + 2 * ((q + 1) % c.count);
				const double t1 = std::atan2(b[1] - a[1], b[0] - a[0]), t2 = std::atan2(n[1] - b[1], n[0] - b[0]);
				double turn = std::fabs(t2 - t1);
				turn = turn > 3.14159265358979 ? 2.0 * 3.14159265358979 - turn : turn;
				sharp += turn > 8.0 * 3.14159265358979 / 180.0 + 1e-6 ? 1 : 0;
			}
			CHECK_MESSAGE(sharp <= 6, "a round shape has ", sharp, " corners over 8 degrees");
		}
	}
	CHECK(round_shapes >= 1);
	int handle = 0; // the handle: its 2.8 px strokes, more than the cut corners' few
	for (const lab::DrawCommand &c : d.commands) {
		handle += c.type == lab::DrawCommand::Line && std::fabs(c.width - 2.8f) < 0.01f ? 1 : 0;
	}
	CHECK(handle >= 16);
}
