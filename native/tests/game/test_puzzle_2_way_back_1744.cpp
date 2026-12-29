// Puzzle 2 (pour_apart): the way back after too much is poured into C (Stage 1744, GAME_SPEC §13.5; the Playtest report of
// 2026-12-29): C poured back into the cup it came from and the aim made again wins, even after all 79 mL went in; the
// hint, the card's step and the explain say so. A hand's own pace, the goals read off the lab (the hand's part to the oil's goal; the acid and the water by command).
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "pupil.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace {

const auto reader = [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); };

std::vector<float> bounds(lab::Ui &ui, float col, float below) {
	std::vector<float> lv, ys;
	for (const lab::DrawCommand &c : ui.draw().commands)
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 28.0f) < 0.01f && std::fabs(c.h - 3.0f) < 0.01f && std::fabs(c.x + 1.0f - col) < 0.6f && c.y < below) lv.push_back(c.y + 1.5f);
	for (const lab::DrawCommand &c : ui.draw().commands)
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && std::fabs(c.h - 1.0f) < 0.01f && std::fabs(c.x - col) < 0.6f && c.y < below && std::none_of(lv.begin(), lv.end(), [&](float l) { return std::fabs(l - (c.y + 0.5f)) < 0.01f; })) ys.push_back(c.y + 0.5f);
	std::sort(ys.begin(), ys.end());
	return ys;
}
float left_col(lab::Ui &ui) {
	float x0 = 1e9f;
	for (const lab::DrawCommand &c : ui.draw().commands)
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && (std::fabs(c.h - 1.0f) < 0.01f || c.h > 1.5f)) x0 = std::min(x0, c.x);
	return x0 > 1e8f ? -1.0f : x0;
}

void run_play(lab::Ui &ui, const std::string &steps) {
	lab::Play play;
	std::string why;
	REQUIRE_MESSAGE(lab::Play::read(steps, play, why), why);
	while (play.next(ui)) {
		ui.frame(1.0 / 60.0);
		ui.draw();
		REQUIRE_MESSAGE(play.missed().empty(), play.missed());
	}
}

void hold(lab::Ui &ui, float at_x, float at_y, int frames, bool down) {
	for (int k = 0; k < frames; ++k) {
		ui.pointer(at_x, at_y, down);
		ui.frame(1.0 / 60.0);
		ui.draw();
	}
}

bool met(lab::Ui &ui, const std::string &goal) {
	for (const lab::Goal &g : ui.lab().view().goals) {
		if (g.id == goal) {
			return g.met;
		}
	}
	return false;
}

double held(lab::Ui &ui, const std::string &id) {
	const lab::LabView view = ui.lab().view(); // (by value: the item points into it)
	const lab::ItemView *it = lab::item_of(view, id);
	return it ? it->held_ml() : -1.0;
}

} // namespace

TEST_CASE("puzzle 2: the way back by hand: after all 79 mL went into C, C poured back into its cup and the aim made again meet the oil's goal, and the hint, the card's step and the explain say so (Stage 1744)") {
	std::string why;
	auto ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, reader), why);
	REQUIRE_MESSAGE(ui->puzzles(pupil::read("data/puzzles.json"), why, reader), why);
	run_play(*ui, R"({"format":"chem-play/1","steps":[{"to":"menu:experiments","button":"click"},{"to":"menu:puzzles","button":"click"},{"to":"experiment:pour_apart","button":"click"},{"frames":60},{"to":"item:layers","frames":20,"button":"click"},{"to":"item:cup_c","frames":60},{"frames":30}]})");
	float cx = 0.0f, cy = 0.0f, lx = 0.0f, ly = 0.0f;
	REQUIRE(ui->locate("item:cup_c", cx, cy));
	const float bench_x = cx - 120.0f; // an empty place between the cups, to set a cup down on
	// the pointer still: the pour waits, then pours all (79 mL into C)
	hold(*ui, cx, cy, 60 * 12, true);
	hold(*ui, cx, cy, 30, false);
	REQUIRE_MESSAGE(held(*ui, "cup_c") > 79.0, "all of it in C: ", held(*ui, "cup_c"));
	CHECK_FALSE(met(*ui, "oil_in_c"));
	// set the cup down, pick C up, pour it back over the first cup, put C down
	run_play(*ui, std::string(R"({"format":"chem-play/1","steps":[{"to":[)") + std::to_string(bench_x) + "," + std::to_string(cy) + R"(],"frames":30,"button":"click"},{"frames":30}]})");
	run_play(*ui, R"({"format":"chem-play/1","steps":[{"to":"item:cup_c","frames":30,"button":"click"},{"to":"item:layers","frames":60},{"frames":30}]})");
	REQUIRE(ui->locate("item:layers", lx, ly));
	hold(*ui, lx, ly, 60 * 12, true);
	hold(*ui, lx, ly, 30, false);
	REQUIRE_MESSAGE(held(*ui, "cup_c") < 0.5, "C poured back: ", held(*ui, "cup_c"));
	// then as before: the first cup picked up, held over C, the pointer put on the layers' line 0.6 s after the press, held to the stop
	run_play(*ui, R"({"format":"chem-play/1","steps":[{"to":"item:cup_c","frames":30,"button":"click"},{"frames":30},{"to":"item:layers","frames":20,"button":"click"},{"to":"item:cup_c","frames":60},{"frames":30}]})");
	REQUIRE(ui->locate("item:cup_c", cx, cy));
	float px = cx, py = cy;
	bool aimed = false;
	for (int k = 0; k < 60 * 25; ++k) {
		ui->pointer(px, py, true);
		ui->frame(1.0 / 60.0);
		ui->draw();
		if (!aimed && k >= 36) {
			const float col = left_col(*ui);
			if (col > 0.0f) {
				const std::vector<float> line = bounds(*ui, col + 36.0f, cy);
				if (line.size() >= 2) {
					px = col + 36.0f + 13.0f;
					py = line.back() + 4.0f;
					aimed = true;
				}
			}
		}
	}
	hold(*ui, px, py, 30, false);
	REQUIRE_MESSAGE(aimed, "the pour bars stood, with the layers' line to aim at");
	CHECK_MESSAGE(met(*ui, "oil_in_c"), "the oil in C after the way back: C holds ", held(*ui, "cup_c"), " mL");
	CHECK_MESSAGE(held(*ui, "cup_c") > 25.0, held(*ui, "cup_c"));
	CHECK_MESSAGE(held(*ui, "cup_c") < 35.0, "no water went with it: ", held(*ui, "cup_c"));
	// the rest as the walk-through has it: the acid into A, the water kept back into B: all three goals met
	for (const char *c : { R"({"do":"wait","seconds":1})", R"({"do":"pour","from":"acid","to":"cup_a","all":true})", R"({"do":"pour","from":"layers","to":"cup_b","all":true})", R"({"do":"wait","seconds":5})" }) {
		std::string said;
		REQUIRE_MESSAGE(ui->lab().command(c, said), said);
		ui->frame(1.0 / 60.0);
	}
	CHECK(met(*ui, "acid_in_a"));
	CHECK(met(*ui, "water_in_b"));
	CHECK(met(*ui, "oil_in_c"));
	// and it is told
	const auto has = [](const std::string &file, const std::string &what) {
		const std::optional<std::string> text = pupil::read(file);
		REQUIRE_MESSAGE(text.has_value(), file);
		return text->find(what) != std::string::npos;
	};
	CHECK(has("data/puzzles.json", "If too much goes into C, pour cup C back into the cup it came from and try again."));
	CHECK(has("data/puzzles.json", "pour C back into the cup it came from and aim again."));
	CHECK(has("data/tutorials/pour_apart.json", "If too much goes into C, pour C back into the cup of oil and water and try again."));
}
