// (Stage 721, temporary: the sketch's pictures; not committed) LOOK721_DIR=dir lab_tests -tc="look721*"
#include <doctest/doctest.h>

#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/cloud.hpp"
#include "lab/glassware.hpp"
#include "lab/shimmer.hpp"
#include "lab/ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <sstream>
#include <cstdlib>
#include <fstream>
#include <string>
#include <vector>

namespace {

void ppm(const std::string &path, int w, int h, const std::vector<uint8_t> &rgba) {
	std::ofstream out(path, std::ios::binary);
	out << "P6\n" << w << " " << h << "\n255\n";
	for (size_t i = 0; i < static_cast<size_t>(w) * static_cast<size_t>(h); ++i) {
		out.put(static_cast<char>(rgba[i * 4])).put(static_cast<char>(rgba[i * 4 + 1])).put(static_cast<char>(rgba[i * 4 + 2]));
	}
}


void pour(const char *tag, bool aid, int at_frames) {
	const char *dir = std::getenv("LOOK721_DIR");
	if (dir == nullptr) {
		return;
	}
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "jar", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 22], "contents": {"carbon_dioxide": {"mol": 0.008}}}, {"id": "catch", "kind": "vessel", "glassware": "beaker", "volume_ml": 1000, "wall": "glass", "wall_g": 350, "at": [30, 22]}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->set_settings(aid ? R"({"format": "chem-settings/1", "gas_aid": true})" : R"({"format": "chem-settings/1"})", why), why);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "hold", "item": "jar", "over": "catch"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "jar", "rate": 1.0})", why), why);
	for (int f = 0; f < at_frames; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &scene = ui->optics();
	namespace L = lab::optics_layout;
	float cx = 0, top = 0;
	REQUIRE(ui->locate("item:catch", cx, top));
	{
		float jx = 0, jy = 0;
		ui->locate("item:jar", jx, jy);
		MESSAGE("jar at " << jx << "," << jy << "; catch at " << cx << "," << top);
		if (std::getenv("LOOK721_AT_JAR") != nullptr) {
			cx = jx;
			top = jy - 100.0f;
		}
	}
	{
		const int count = static_cast<int>(scene.table[0]);
		for (int b = 0; b < count; ++b) {
			const float *r = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
			if (r[2] > 40.0f && r[3] > 40.0f && r[3] < 600.0f) {
				MESSAGE("body " << b << " rect " << r[0] << "," << r[1] << " " << r[2] << "x" << r[3]);
			}
		}
	}
	const int sources = static_cast<int>(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4]);
	for (int k = 0; k < sources; ++k) {
		const float *r = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS) * 4];
		const float *gr = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS + L::S_GROUND) * 4];
		const float *pl = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS + L::S_PLUME) * 4];
		const float *mo = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS + L::S_MORE) * 4];
		const float *ti = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS + L::S_TINT) * 4];
		MESSAGE("tint " << ti[0] << " " << ti[1] << " " << ti[2] << " " << ti[3]);
		MESSAGE(tag << " source " << k << " rect " << r[0] << "," << r[1] << " " << r[2] << "x" << r[3] << " plume " << pl[0] << " " << pl[1] << " " << pl[2] << " " << pl[3] << " more " << mo[0] << " " << mo[1] << " " << mo[2] << " " << mo[3] << " ground " << gr[0] << " " << gr[1] << " " << gr[2] << " " << gr[3]);
		if (k == 0 && std::getenv("LOOK721_AT_JAR") == nullptr) {
			cx = r[0] + 0.5f * r[2];
			top = r[1];
		}
	}
	const int w = 240, h = 200, x0 = std::max(0, static_cast<int>(cx) - w / 2), y0 = std::max(0, static_cast<int>(top) - h / 4);
	char c[200];
	std::snprintf(c, sizeof c, "%s/%s_%s_f%03d.ppm", dir, tag, aid ? "B" : "A", at_frames);
	if (std::getenv("LOOK721_PICTURE") != nullptr) {
		// (the display's frames: the shimmer and its aid are the display's, not the reference picture's)
		lab::OpticsFrames frames(x0, y0, w, h);
		for (int k = 0; k < 4; ++k) {
			frames.frame(scene);
		}
		std::vector<uint8_t> rgba(static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
		for (int yy = 0; yy < h; ++yy) {
			for (int xx = 0; xx < w; ++xx) {
				double px[4];
				frames.shown(scene, x0 + xx, y0 + yy, px);
				for (int q = 0; q < 4; ++q) {
					rgba[(static_cast<size_t>(yy) * static_cast<size_t>(w) + static_cast<size_t>(xx)) * 4 + static_cast<size_t>(q)] = static_cast<uint8_t>(std::lround(std::clamp(px[q], 0.0, 1.0) * 255.0));
				}
			}
		}
		ppm(c, w, h, rgba);
	}
}

} // namespace

TEST_CASE("look721 pour") {
	const char *as = std::getenv("LOOK721_AID");
	const char *fs = std::getenv("LOOK721_FRAMES");
	pour("co2_pour", as != nullptr && std::string(as) == "1", fs != nullptr ? std::atoi(fs) : 60);
}

TEST_CASE("look721 fizz") {
	const char *dir = std::getenv("LOOK721_DIR");
	const char *fs = std::getenv("LOOK721_FRAMES");
	if (dir == nullptr || fs == nullptr) {
		return;
	}
	const bool aid = std::getenv("LOOK721_AID") != nullptr && std::string(std::getenv("LOOK721_AID")) == "1";
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/fizz.json");
	std::stringstream text;
	text << in.rdbuf();
	std::string why;
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->set_settings(aid ? R"({"format": "chem-settings/1", "gas_aid": true})" : R"({"format": "chem-settings/1"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "hold", "item": "jar", "over": "flask"})", why), why);
	REQUIRE_MESSAGE(ui->lab().command(R"({"do": "pour", "from": "jar", "rate": 1.0})", why), why);
	const int frames = std::atoi(fs);
	for (int f = 0; f < frames; ++f) {
		ui->frame(1.0 / 60.0);
	}
	const lab::OpticsScene &scene = ui->optics();
	namespace L = lab::optics_layout;
	const int sources = static_cast<int>(scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4]);
	float cx = 600, top = 300, bottom = 500;
	for (int k = 0; k < sources; ++k) {
		const float *r = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS) * 4];
		const float *gr = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS + L::S_GROUND) * 4];
		const float *mo = &scene.table[static_cast<size_t>(L::SOURCE_BASE + k * L::SOURCE_VECS + L::S_MORE) * 4];
		MESSAGE("fizz source " << k << " rect " << r[0] << "," << r[1] << " " << r[2] << "x" << r[3] << " more " << mo[0] << " " << mo[1] << " " << mo[2] << " " << mo[3] << " ground " << gr[0] << " " << gr[1] << " " << gr[2] << " " << gr[3]);
		if (k == sources - 1) {
			cx = r[0] + 0.5f * r[2];
			top = r[1];
			bottom = r[1] + r[3];
		}
	}
	const int w = 400, h = 300, x0 = std::max(0, static_cast<int>(cx) - w / 2), y0 = std::max(0, static_cast<int>(bottom) - 2 * h / 3);
	(void)top;
	lab::OpticsFrames pass_frames(x0, y0, w, h);
	for (int k = 0; k < 4; ++k) {
		pass_frames.frame(scene);
	}
	std::vector<uint8_t> rgba(static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
	for (int yy = 0; yy < h; ++yy) {
		for (int xx = 0; xx < w; ++xx) {
			double px[4];
			pass_frames.shown(scene, x0 + xx, y0 + yy, px);
			for (int q = 0; q < 4; ++q) {
				rgba[(static_cast<size_t>(yy) * static_cast<size_t>(w) + static_cast<size_t>(xx)) * 4 + static_cast<size_t>(q)] = static_cast<uint8_t>(std::lround(std::clamp(px[q], 0.0, 1.0) * 255.0));
			}
		}
	}
	char c[200];
	std::snprintf(c, sizeof c, "%s/fizz_%s_f%04d.ppm", dir, aid ? "B" : "A", frames);
	ppm(c, w, h, rgba);
}
