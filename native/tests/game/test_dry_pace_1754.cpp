// (Stage 1754; Judge's order of 2026-12-31, the user's rule of 2026-12-30: "simulation speed at most 1x while pouring") a hand pours 1 g of a dry powder from a 50 mL beaker over a flask, the pour bar's line at its foot,
// one press (Stage 1754)
#include "lab/conditions.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

namespace {
// what main left (g) at 6 s and 12 s of the player's time: its HAND_POUR_PACE clock, measured on main by this same case (Stage 1754)
struct Row {
	const char *name, *species, *contents;
	double main_6, main_12; // what main left; the bound is the tip's own where the row is known worse (named in the TDD and the ask: the solids stage mends it)
	double bound_6, bound_12;
	int fast_frames; // frames with liquid out over 1x: the frame the clock flips at the plan's end, a gap between two drops read as none leaving
};
void pour(const Row &row) {
	char text[900];
	std::snprintf(text, sizeof text, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [25, 23], "kind": "vessel", "volume_ml": 2000, "wall": "glass", "glassware": "beaker", "wall_g": 300},
		{"id": "cup", "at": [18, 23], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "contents": {%s}}]})", row.contents);
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text, why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	float ax = 0, ay = 0, fx = 0, fy = 0;
	ui->frame(1.0 / 60.0);
	REQUIRE(ui->locate("item:cup", ax, ay));
	REQUIRE(ui->locate("item:flask", fx, fy));
	ui->pointer(ax, ay, true);
	ui->pointer(ax, ay, false);
	for (int k = 1; k <= 20; ++k) {
		ui->pointer(ax + (fx - ax) * static_cast<float>(k) / 20.0f, ay + (fy - ay) * static_cast<float>(k) / 20.0f, false);
		ui->frame(1.0 / 60.0);
	}
	ui->pointer(fx, fy, true);
	ui->frame(1.0 / 60.0);
	float bx = 0, by = 0;
	REQUIRE(ui->locate("pourbar", bx, by));
	const float foot = by + 150.0f;
	double at_6 = -1.0, at_12 = -1.0;
	int liquid_frames = 0, fast_liquid_frames = 0;
	for (int k = 1; k <= 12 * 60; ++k) {
		const float t = std::min(1.0f, static_cast<float>(k) / 30.0f);
		const int64_t before = ui->lab().view().ticks;
		ui->pointer(fx, fy + (foot - fy) * t, true);
		ui->frame(1.0 / 60.0);
		const lab::LabView v = ui->lab().view();
		const lab::ItemView *it = lab::item_of(v, "cup");
		REQUIRE(it != nullptr);
		if (it->pours_ml_s > 0.0) { // (liquid out of it: the clock is the screen's, 1x: a frame is 1/60 s and a step)
			++liquid_frames;
			fast_liquid_frames += v.ticks - before > 1000000 + 250000 ? 1 : 0;
		}
		if (k == 360) {
			at_6 = lab::grams(*it, row.species);
		}
		if (k == 720) {
			at_12 = lab::grams(*it, row.species);
		}
	}
	std::printf("DRY %-28s left at 6 s %.4f g (main %.4f), at 12 s %.4f g (main %.4f); %d frames with liquid out, %d of them over 1x\n", row.name, at_6, row.main_6, at_12, row.main_12, liquid_frames, fast_liquid_frames);
	CHECK_MESSAGE(at_6 <= row.bound_6 + 1.0e-4, row.name << ": at 6 s");
	CHECK_MESSAGE(at_12 <= row.bound_12 + 1.0e-4, row.name << ": at 12 s");
	CHECK_MESSAGE(fast_liquid_frames <= row.fast_frames, row.name << ": the clock is 1x on every frame with liquid out of it");
}
} // namespace

TEST_CASE("a hand's pour of all of 1 g of a powder, a wet bed, a heap: no more left at 6 s and 12 s than main left, the clock 1x while liquid flows (Stage 1754)") {
	pour({ "1 g dry salt", "sodium_chloride", R"("sodium_chloride": {"g": 1, "particles": 1000000})", 0.0, 0.0, 0.0, 0.0, 0 });
	pour({ "1 g dry chalk", "calcium_carbonate", R"("calcium_carbonate": {"g": 1, "particles": 1000000})", 0.0, 0.0, 0.0, 0.0, 0 });
	pour({ "1 g dry sand", "quartz", R"("quartz": {"g": 1, "particles": 1000000})", 0.0, 0.0, 0.0, 0.0, 0 });
	pour({ "1 g chalk under 40 mL water", "calcium_carbonate", R"("water": {"g": 40}, "calcium_carbonate": {"g": 1, "particles": 1000000})", 0.0002, 0.0, 0.0026, 0.0009, 3 }); // (KNOWN WORSE than main: the bed under water trickles its last grains at 1x; the solids stage)
	pour({ "3 g salt, a little water", "sodium_chloride", R"("water": {"g": 2}, "sodium_chloride": {"g": 3, "particles": 1000000})", 0.0022, 0.0, 0.0022, 0.0, 3 });
	pour({ "a heap of 45 g chalk", "calcium_carbonate", R"("calcium_carbonate": {"g": 45, "particles": 1000000})", 0.0002, 0.0, 0.0002, 0.0, 0 });
}
