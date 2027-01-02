// (Stage 1901, GAME_SPEC §13, SM1) a retort stand, its rod and its clamp, is behind the glass beside it and the glass it holds.
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace {

// (a look: STAND_SHOTS=dir writes the stand and what is round it as the truth draws them, a PPM)
void shot(const lab::OpticsScene &scene, const std::string &name, const std::vector<const char *> &ids) {
	const char *dir = std::getenv("STAND_SHOTS");
	if (dir == nullptr) {
		return;
	}
	namespace L = lab::optics_layout;
	float x0 = 1.0e9f, y0 = 1.0e9f, x1 = -1.0e9f, y1 = -1.0e9f;
	for (const char *id : ids) {
		const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + lab::optics_body(scene, id) * L::BODY_VECS + L::RECT) * 4];
		x0 = std::min(x0, r[0] - 30.0f);
		y0 = std::min(y0, r[1] - 20.0f);
		x1 = std::max(x1, r[0] + r[2] + 30.0f);
		y1 = std::max(y1, r[1] + r[3] + 20.0f);
	}
	std::ofstream out(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
	out << "P6\n" << static_cast<int>(x1) - static_cast<int>(x0) << " " << static_cast<int>(y1) - static_cast<int>(y0) << "\n255\n";
	for (int y = static_cast<int>(y0); y < static_cast<int>(y1); ++y) {
		for (int x = static_cast<int>(x0); x < static_cast<int>(x1); ++x) {
			double c[3] = {};
			lab::optics_area_truth(scene, x, y, 1, c);
			for (const double v : c) {
				const double s = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
				out.put(static_cast<char>(std::clamp(static_cast<int>(s * 255.0 + 0.5), 0, 255)));
			}
		}
	}
}

} // namespace

TEST_CASE("stand behind: a funnel's stand, its rod and its clamp, comes before every glass in the scene, so behind it (Stage 1901)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000},
	"items": [{"id": "beaker", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 100, "at": [8, 8],
			"contents": {"water": {"g": 150}, "copper_sulfate": {"g": 2}}},
		{"id": "flask", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "conical_flask", "wall_g": 100, "at": [12, 8]},
		{"id": "funnel", "kind": "vessel", "volume_ml": 100, "wall": "glass", "glassware": "filter_funnel", "wall_g": 40, "at": [18, 2],
			"contents": {"water": {"g": 15}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "attach", "item": "funnel", "to": "flask"})", why), why);
	ui->whole_view();
	for (int k = 0; k < 60; ++k) {
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &scene = ui->optics();
	shot(scene, "stand", { "beaker", "funnel", "flask" });
	for (const char *part : { "stand rod", "clamp" }) {
		const int metal = lab::optics_part(scene, std::string("funnel/flask/") + part);
		REQUIRE(metal >= 0);
		for (const char *glass : { "beaker", "flask", "funnel" }) {
			CHECK_MESSAGE(metal < lab::optics_body(scene, glass), part << " and " << glass);
		}
	}
}

TEST_CASE("stand behind: a tap's pillar is hidden by salt in the cup before it, and seen through water there (Stage 1901)") {
	for (const bool salt : { true, false }) {
		CAPTURE(salt);
		const std::string contents = salt ? R"({"sodium_chloride": {"g": 120, "particles": 1000000}})" : R"({"water": {"g": 150}})";
		std::string why;
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [21, 16], "contents": )" +
						contents + R"(}, {"id": "tap", "kind": "water_tap", "at": [16, 12]}]})",
				why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (int k = 0; k < 30; ++k) {
			ui->frame(1.0 / 60.0);
		}
		const lab::OpticsScene &scene = ui->optics();
		namespace L = lab::optics_layout;
		const int pillar = lab::optics_part(scene, "tap/pillar"), cup = lab::optics_body(scene, "beaker");
		REQUIRE(pillar >= 0);
		REQUIRE(cup >= 0);
		CHECK(pillar < cup);
		CHECK(lab::optics_part(scene, "tap/nozzle") > cup); // (what hangs over the cup stays before it)
		const auto rect_of = [&](int b) { return &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4]; };
		const float *p = rect_of(pillar), *c = rect_of(cup);
		const int y = static_cast<int>(c[1] + 0.85f * c[3]), on = static_cast<int>(p[0] + 0.5f * p[2]), beside = static_cast<int>(p[0] + p[2] + 0.15f * c[2]);
		REQUIRE(static_cast<float>(beside) < c[0] + 0.9f * c[2]);
		double a[3] = {}, b[3] = {};
		lab::optics_area_truth(scene, on, y, 4, a);
		lab::optics_area_truth(scene, beside, y, 4, b);
		const double apart = std::fabs(a[1] - b[1]) / std::max(a[1], b[1]);
		MESSAGE((salt ? "salt" : "water") << ": before the pillar " << a[1] << ", beside it " << b[1] << ": " << 100.0 * apart << " % apart");
		if (salt) {
			CHECK(apart < 0.05);
		} else {
			CHECK(apart > 0.15);
		}
		shot(scene, salt ? "tap_salt" : "tap_water", { "beaker" });
	}
}
