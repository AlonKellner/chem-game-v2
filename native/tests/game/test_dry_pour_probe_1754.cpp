// (Stage 1754, temporary probe, not for main) a hand pours 1 g of a dry powder from a 50 mL beaker over a flask, the pour bar's line at its foot,
// one press: grams left in the beaker at 1.5, 3, 6, 12 and 25 s of the player's time, and the last second anything left it
#include "lab/conditions.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>

namespace {
double grams_in(lab::Ui &ui, const char *id, const char *species) {
	const lab::LabView v = ui.lab().view();
	const lab::ItemView *it = lab::item_of(v, id);
	REQUIRE_MESSAGE(it != nullptr, id);
	return lab::grams(*it, species);
}
void probe(const char *name, const char *species, const char *contents) {
	char text[900];
	std::snprintf(text, sizeof text, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [25, 23], "kind": "vessel", "volume_ml": 2000, "wall": "glass", "glassware": "beaker", "wall_g": 300},
		{"id": "cup", "at": [18, 23], "kind": "vessel", "volume_ml": 50, "wall": "glass", "glassware": "beaker", "wall_g": 40, "contents": {%s}}]})", contents);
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
	const double start = grams_in(*ui, "cup", species);
	ui->pointer(fx, fy, true);
	ui->frame(1.0 / 60.0);
	float bx = 0, by = 0;
	REQUIRE(ui->locate("pourbar", bx, by));
	const float foot = by + 150.0f;
	double was = start, at[5] = { -1, -1, -1, -1, -1 };
	double last_out = 0.0;
	const int marks[5] = { 90, 180, 360, 720, 1500 };
	for (int k = 1; k <= 1500; ++k) {
		const float t = std::min(1.0f, static_cast<float>(k) / 30.0f);
		ui->pointer(fx, fy + (foot - fy) * t, true);
		ui->frame(1.0 / 60.0);
		const double g = grams_in(*ui, "cup", species);
		last_out = std::fabs(g - was) > 1e-7 ? static_cast<double>(k) / 60.0 : last_out;
		was = g;
		for (int m = 0; m < 5; ++m) {
			if (k == marks[m]) {
				at[m] = g;
			}
		}
	}
	std::printf("DRY %-28s started %.4f g; left at 1.5 s %.4f, 3 s %.4f, 6 s %.4f, 12 s %.4f, 25 s %.4f g; the last of it moved at %.2f s of the press\n", name, start, at[0], at[1], at[2], at[3], at[4], last_out);
}
} // namespace

TEST_CASE("probe: 1 g of a dry powder from a 50 mL beaker, the line at the foot, one press (Stage 1754, temporary)") {
	probe("1 g dry salt", "sodium_chloride", R"("sodium_chloride": {"g": 1, "particles": 1000000})");
	probe("1 g dry chalk", "calcium_carbonate", R"("calcium_carbonate": {"g": 1, "particles": 1000000})");
	probe("1 g dry sand", "quartz", R"("quartz": {"g": 1, "particles": 1000000})");
	probe("1 g chalk under 40 mL water", "calcium_carbonate", R"("water": {"g": 40}, "calcium_carbonate": {"g": 1, "particles": 1000000})");
	probe("3 g salt, a little water", "sodium_chloride", R"("water": {"g": 2}, "sodium_chloride": {"g": 3, "particles": 1000000})");
	probe("a heap of 45 g chalk", "calcium_carbonate", R"("calcium_carbonate": {"g": 45, "particles": 1000000})");
}
