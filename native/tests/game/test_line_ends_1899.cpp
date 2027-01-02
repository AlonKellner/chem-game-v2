// (Stage 1899, GAME_SPEC §13.3, SM1) a sensing line ends on a thing where it is seen: carried, let go and on its way to its
// place. It ended where the thing would stand, there at once as the hand let go; and on its one side or its other, at once as
// the thing's middle passed under the port.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <string>

namespace L = lab::optics_layout;

TEST_CASE("line ends: a flask that is sensed is carried under the port, let go and put down: its line's end goes with it, never at once (Stage 1899)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
	"items": [{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [6, 6],
			"contents": {"water": {"g": 80}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	for (const char *c : { R"({"do": "part", "kind": "monitor", "at": [13, 1]})", R"({"do": "sense", "part": "monitor1", "item": "flask"})" }) {
		REQUIRE_MESSAGE(ui->lab().command(c, why), why);
	}
	ui->whole_view();
	constexpr double FRAME_S = 1.0 / 960.0;
	float ex = 0, ey = 0, most = 0.0f;
	bool had = false;
	int judged = 0;
	const auto frame = [&] {
		ui->frame(FRAME_S);
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_part(scene, "monitor1>sense/sense");
		REQUIRE(b >= 0);
		const float *more = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::MORE) * 4];
		if (had) {
			most = std::max(most, std::hypot(more[2] - ex, more[3] - ey));
			++judged;
		}
		ex = more[2];
		ey = more[3];
		had = true;
	};
	for (int k = 0; k < 10; ++k) {
		frame();
	}
	const float ex0 = ex;
	float x = 0, y = 0, x1 = 0, y1 = 0;
	REQUIRE(reach::locate(*ui, "item:flask", x, y));
	REQUIRE(reach::locate(*ui, "square:20,6", x1, y1));
	ui->pointer(x, y, false);
	ui->pointer(x, y, true);
	frame();
	// carried across, under the monitor, two pixels a frame, a little over its place
	x1 += 13.0f; // (let go between two places: it has a way to go to its own)
	const int steps = static_cast<int>(std::fabs(x1 - x) / 2.0f);
	for (int k = 1; k <= steps; ++k) {
		const float s = static_cast<float>(k) / static_cast<float>(steps);
		ui->pointer(x + (x1 - x) * s, y - 55.0f * std::min(1.0f, 4.0f * s), true);
		frame();
	}
	const float carried = most;
	most = 0.0f;
	const float let_x = ex, let_y = ey;
	ui->pointer(x1, y - 55.0f, false);
	for (int k = 0; k < 480; ++k) {
		frame();
	}
	MESSAGE("its end moved by at most " << carried << " px a frame carried, " << most << " let go, " << std::hypot(ex - let_x, ey - let_y) << " in all; " << judged << " frames");
	CHECK(std::fabs(ex - ex0) > 100.0f); // (it was carried)
	CHECK(carried <= 8.0f);
	const auto flask = [&] {
		const lab::LabView v = ui->lab().view();
		return std::find_if(v.items.begin(), v.items.end(), [](const lab::ItemView &i) { return i.id == "flask"; })->col;
	};
	CHECK(flask() > 12); // (and put down)
	CHECK(std::hypot(ex - let_x, ey - let_y) > 10.0f);
	CHECK(most <= 4.0f);
}
