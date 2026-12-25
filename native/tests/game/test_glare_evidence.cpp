// Evidence only (not committed): Stage 1332's look. Each flame of 1222's layout (the flames bench, the burner wide open,
// a drop of a salt, the view at twice its first), lit and at 1 % of the room's lights: the picture as the passes show it
// (before) and with the eye's glare (after: optics_glare_drawn and optics_glare_shown, the GPU's own steps compiled as
// C++), written as PPMs where GLARE_SHOTS says.
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

#include "pupil.hpp"
#include "reach.hpp"

namespace {
constexpr int W = 200, H = 380;

void ppm(const std::string &path, const std::vector<uint8_t> &rgba) {
	std::ofstream file(path, std::ios::binary);
	file << "P6 " << W << " " << H << " 255\n";
	for (size_t n = 0; n < static_cast<size_t>(W * H); ++n) {
		file.write(reinterpret_cast<const char *>(rgba.data() + 4 * n), 3);
	}
}
} // namespace

TEST_CASE("evidence: each flame before and after the eye's glare, lit and at 1 %, written where asked (Stage 1332)") {
	const char *dir = std::getenv("GLARE_SHOTS");
	if (dir == nullptr) {
		return;
	}
	for (const char *from : { "none", "sodium", "lithium", "potassium", "calcium", "strontium", "barium", "copper" }) {
		std::string why;
		auto ui = lab::Ui::open(pupil::read("data/benches/flames.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
		for (int i = 0; i < 120; ++i) {
			ui->frame(1.0 / 60.0);
		}
		if (std::string(from) != "none") {
			REQUIRE_MESSAGE(ui->lab().command(std::string(R"({"do": "flame_test", "burner": "burner", "from": ")") + from + "\"}", why), why);
		}
		for (int i = 0; i < 30; ++i) {
			ui->frame(1.0 / 60.0);
		}
		float bx = 0.0f, by = 0.0f;
		REQUIRE(ui->locate("item:burner", bx, by));
		ui->zoom(bx, by - 40.0f, 2.0f);
		for (int i = 0; i < 30 || (ui->view_moving() && i < 900); ++i) {
			ui->frame(1.0 / 60.0);
		}
		for (const bool dim : { false, true }) {
			if (dim) {
				for (int c = 0; c < 4; ++c) {
					float x = 0, y = 0;
					REQUIRE(reach::locate(*ui, "lights", x, y));
					ui->pointer(x, y, false);
					ui->pointer(x, y, true);
					ui->pointer(x, y, false);
					for (int f = 0; f < 45; ++f) {
						ui->frame(1.0 / 60.0);
					}
				}
			}
			REQUIRE(ui->locate("item:burner", bx, by));
			const int x0 = static_cast<int>(bx) - W / 2, y0 = static_cast<int>(by) - 340;
			const double level = ui->optics().lights_level, gain = lab::optics_exposure_target(level);
			std::vector<double> rgb(static_cast<size_t>(3 * W * H));
			for (int j = 0; j < H; ++j) {
				for (int i = 0; i < W; ++i) {
					double c[3];
					lab::optics_truth(ui->optics(), x0 + i, y0 + j, c);
					for (int k = 0; k < 3; ++k) {
						rgb[static_cast<size_t>(3 * (j * W + i) + k)] = c[k] * gain;
					}
				}
			}
			const std::vector<uint8_t> before = lab::optics_picture(ui->optics(), x0, y0, W, H);
			const lab::OpticsGlare g = lab::optics_glare_fit(ui->eye_deg_per_px(), W, H);
			const std::vector<double> veil = lab::optics_glare_drawn(rgb, W, H, g);
			std::vector<uint8_t> after = before;
			for (size_t n = 0; n < static_cast<size_t>(W * H); ++n) {
				lab::optics_glare_shown(&after[4 * n], &rgb[3 * n], &veil[3 * n], level, gain);
			}
			const std::string name = std::string(dir) + "/" + from + (dim ? "-dim" : "-lit");
			ppm(name + "-before.ppm", before);
			ppm(name + "-after.ppm", after);
			std::vector<float> f(rgb.begin(), rgb.end());
			std::ofstream(name + ".light", std::ios::binary).write(reinterpret_cast<const char *>(f.data()), static_cast<std::streamsize>(f.size() * sizeof(float)));
		}
		MESSAGE(from << ": written; a pixel at the eye " << ui->eye_deg_per_px() << " deg");
	}
}
