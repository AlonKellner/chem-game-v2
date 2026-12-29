// A lit spirit burner's flame over 2 s of still air as pictures, for a look (GAME_SPEC §12.5, Stage 1014): nothing
// is checked, and nothing is made but where asked: FLAME_STRIP=DIR (make check LSF=test_flame_strip.cpp), at its made
// wick and its highest, DIR/{made,highest}_{every7th,consecutive}.ppm, frames side by side
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

void sheet(const std::string &path, const std::vector<std::vector<uint8_t>> &frames, const std::vector<int> &picked, int w, int h, int across) {
	constexpr int GAP = 4;
	const int down = (static_cast<int>(picked.size()) + across - 1) / across;
	const int W = across * (w + GAP) - GAP, H = down * (h + GAP) - GAP;
	std::vector<uint8_t> out(static_cast<size_t>(W) * static_cast<size_t>(H) * 3, 255);
	for (size_t n = 0; n < picked.size(); ++n) {
		const std::vector<uint8_t> &f = frames[static_cast<size_t>(picked[n])];
		const int left = static_cast<int>(n) % across * (w + GAP), top = static_cast<int>(n) / across * (h + GAP);
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				for (int c = 0; c < 3; ++c) {
					out[static_cast<size_t>(((top + y) * W + left + x) * 3 + c)] = f[static_cast<size_t>((y * w + x) * 4 + c)];
				}
			}
		}
	}
	std::ofstream file(path, std::ios::binary);
	file << "P6 " << W << " " << H << " 255\n";
	file.write(reinterpret_cast<const char *>(out.data()), static_cast<std::streamsize>(out.size()));
}

} // namespace

TEST_CASE("flame strip: a lit spirit burner's flame over 2 s of still air, as pictures where asked (Stage 1014)") {
	const char *dir = std::getenv("FLAME_STRIP");
	if (dir == nullptr) {
		return;
	}
	for (const bool highest : { false, true }) {
		std::string why;
		auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "burner", "kind": "spirit_burner", "fuel_g": 30, "at": [28, 24]}]})", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->lab().command(R"({"do": "light", "burner": "burner"})", why), why);
		if (highest) {
			REQUIRE_MESSAGE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why), why);
		}
		for (int i = 0; i < 240; ++i) {
			ui->frame(1.0 / 60.0);
		}
		// the view brought to the flame, twice as near: the burner's point (locate) with the flame over it
		float bx = 0.0f, by = 0.0f;
		REQUIRE(ui->locate("item:burner", bx, by));
		ui->zoom(bx, by - 40.0f, 2.0f);
		for (int i = 0; i < 60; ++i) {
			ui->frame(1.0 / 60.0);
		}
		REQUIRE_MESSAGE(reach::flame_cut_off(*ui, "item:burner").empty(), reach::flame_cut_off(*ui, "item:burner")); // (Stage 1607)
		REQUIRE(ui->locate("item:burner", bx, by));
		// (the crop, from the burner's point: its half width, how far over it, how far under)
		const auto side = [](const char *name, int made) {
			const char *v = std::getenv(name);
			return v != nullptr ? std::atoi(v) : made;
		};
		const int half = side("FLAME_STRIP_HALF", 65), up = side("FLAME_STRIP_UP", 325), under = side("FLAME_STRIP_UNDER", 30);
		const int x = static_cast<int>(bx) - half, w = 2 * half;
		const int y = static_cast<int>(by) - up, h = up - under;
		const int count = side("FLAME_STRIP_FRAMES", 120);
		// (a frame's truth is seconds of a core: only those shown are made. The scene is made every frame: a frame's span
		// is the time since the one made before, and a flame's mean is drawn over a whole cycle. Every 7th, not every
		// 5th: at the spirit flame's old 12 Hz five frames were a whole cycle, each at the same phase)
		std::vector<std::vector<uint8_t>> frames(static_cast<size_t>(count));
		std::vector<int> seventh, ten;
		for (int i = 0; i < count; ++i) {
			ui->frame(1.0 / 60.0);
			const lab::OpticsScene &scene = ui->optics();
			if (i % 7 == 0) {
				seventh.push_back(i);
			}
			if (i < 10) {
				ten.push_back(i);
			}
			if (i % 7 == 0 || i < 10) {
				frames[static_cast<size_t>(i)] = lab::optics_picture(scene, x, y, w, h);
			}
		}
		const std::string name = std::string(dir) + (highest ? "/highest" : "/made");
		sheet(name + "_every7th.ppm", frames, seventh, w, h, 6);
		sheet(name + "_consecutive.ppm", frames, ten, w, h, 10);
		MESSAGE(name << ": " << w << " x " << h << " px a frame from (" << x << ", " << y << "), the burner at (" << bx << ", " << by << ")");
	}
}
