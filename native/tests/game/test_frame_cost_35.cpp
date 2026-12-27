// (Stage 1651, the user played puzzle 35: "the frame rate was very low, especially moving, placing and joining things")
// what a frame costs by action: the lab's step, the screen's draw list and the optical scene, at a person's pace (the hand
// moves a few pixels a frame), as work (lab/work.hpp: instructions where the machine counts them, else CPU ns) and the clock.
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "lab/work.hpp"

#include <doctest/doctest.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

namespace {
struct Cost {
	double step = 0.0, draw = 0.0, optics = 0.0, wall_ms = 0.0, worst_ms = 0.0;
	int frames = 0;
};
double wall() {
	return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
} // namespace

TEST_CASE("frame cost: puzzle 35 by action at a person's pace, step, draw and scene each (Stage 1651)") {
	std::string why;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/balloon_full.json");
	std::stringstream text;
	text << in.rdbuf();
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	std::vector<std::pair<std::string, Cost>> rows;
	Cost *now = nullptr;
	const auto frame = [&] {
		const double w0 = wall();
		const double a = lab::work_done();
		ui->frame(1.0 / 60.0);
		const double b = lab::work_done();
		ui->draw();
		const double c = lab::work_done();
		ui->optics();
		const double d = lab::work_done();
		const double ms = wall() - w0;
		if (now != nullptr) {
			now->step += b - a;
			now->draw += c - b;
			now->optics += d - c;
			now->wall_ms += ms;
			now->worst_ms = std::max(now->worst_ms, ms);
			now->frames++;
		}
	};
	const auto phase = [&](const std::string &name, const auto &body) {
		rows.push_back({ name, Cost{} });
		now = &rows.back().second;
		body();
		now = nullptr;
	};
	for (int k = 0; k < 90; ++k) {
		frame();
	}
	// a hand carrying WHAT to (tx, ty): down on it, 4 px a frame, then let go (placing), a few frames after
	const auto carry = [&](const std::string &what, float tx, float ty, const std::string &moving, const std::string &placing) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(ui->locate(what, x, y));
		phase("rest before " + moving, [&] {
			ui->pointer(x, y, false);
			for (int k = 0; k < 20; ++k) {
				frame();
			}
		});
		phase(moving, [&] {
			ui->pointer(x, y, true);
			frame();
			const float dx = tx - x, dy = ty - y;
			const int n = std::max(20, static_cast<int>(std::max(std::abs(dx), std::abs(dy)) / 4.0f));
			for (int k = 1; k <= n; ++k) {
				ui->pointer(x + dx * static_cast<float>(k) / static_cast<float>(n), y + dy * static_cast<float>(k) / static_cast<float>(n), true);
				frame();
			}
		});
		phase(placing, [&] {
			ui->pointer(tx, ty, false);
			for (int k = 0; k < 30; ++k) {
				frame();
			}
		});
	};
	float fx = 0.0f, fy = 0.0f;
	REQUIRE(ui->locate("item:flask", fx, fy));
	carry("item:acid", fx, fy, "moving the acid to the flask", "pouring the acid (30 frames after the drop)");
	carry("item:balloon", fx, fy, "moving the balloon to the flask", "joining the balloon (30 frames after)");
	carry("item:chalk", fx, fy, "moving the chalk to the flask", "tipping the chalk (30 frames after)");
	phase("the fizz fills the balloon (2 s)", [&] {
		for (int k = 0; k < 120; ++k) {
			frame();
		}
	});
	float bx = 0.0f, by = 0.0f;
	REQUIRE(ui->locate("item:flask", bx, by));
	carry("item:flask", bx + 120.0f, by, "moving the joined flask and balloon", "setting the flask down (30 frames after)");
	std::ostringstream out;
	out << "[1651] work unit: " << (lab::work_is_instructions() ? "instructions" : "cpu ns") << "\n";
	for (const auto &[name, c] : rows) {
		const double f = std::max(1, c.frames);
		char line[400];
		std::snprintf(line, sizeof line, "[1651] %-55s frames %3d  step %12.0f  draw %12.0f  scene %12.0f  per frame; wall %.2f ms mean, %.2f worst", name.c_str(), c.frames, c.step / f, c.draw / f, c.optics / f,
			c.wall_ms / f, c.worst_ms);
		out << line << "\n";
	}
	std::fprintf(stderr, "%s", out.str().c_str());
	if (const char *dir = std::getenv("OUT")) {
		std::ofstream(std::string(dir) + "/frame_cost_35.txt") << out.str();
	}
	CHECK(!rows.empty());
}
