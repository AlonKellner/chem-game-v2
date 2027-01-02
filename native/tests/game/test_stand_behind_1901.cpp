// (Stage 1901, GAME_SPEC §13, SM1) a retort stand, its rod and its clamp, is behind the glass beside it and the glass it holds.
#include "sm1_walk.hpp"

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

namespace {

// (a look: STAND_SHOTS=dir writes the stand and what is round it as the truth draws them, a PPM)
void shot(const lab::OpticsScene &scene, const std::string &name) {
	const char *dir = std::getenv("STAND_SHOTS");
	if (dir == nullptr) {
		return;
	}
	namespace L = lab::optics_layout;
	float x0 = 1.0e9f, y0 = 1.0e9f, x1 = -1.0e9f, y1 = -1.0e9f;
	for (const char *id : { "beaker", "funnel", "flask" }) {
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
	shot(scene, "stand");
	for (const char *part : { "stand rod", "clamp" }) {
		const int metal = lab::optics_part(scene, std::string("funnel/flask/") + part);
		REQUIRE(metal >= 0);
		for (const char *glass : { "beaker", "flask", "funnel" }) {
			CHECK_MESSAGE(metal < lab::optics_body(scene, glass), part << " and " << glass);
		}
	}
}

TEST_CASE("gravimetric: the wash water put down beside the crucible's stand goes behind nothing at once (Stage 1901)") {
	// main's walk (run 53114484005): steps 17 and 19, and sulfate's, by 25.9 at 169.47 s
	const sm1::Walked w = sm1::walked("data/benches/gravimetric.json", "data/tutorials/gravimetric.json", 15, 0.0, 18, 170.0);
	CHECK(w.report.shown > 0);
	CHECK(w.report.unresolved == 0);
	CHECK(w.failure.empty());
	CHECK_MESSAGE(w.verdict.empty(), w.verdict);
}
