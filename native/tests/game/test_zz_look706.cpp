// (Stage 706, temporary: the sketch's pictures; not committed) LOOK706_DIR=dir lab_tests -tc="look706*"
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

void look(const char *tag, const std::string &contents, float zoom, bool aid) {
	const char *dir = std::getenv("LOOK706_DIR");
	if (dir == nullptr) {
		return;
	}
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [28, 22], "contents": {)" + contents + "}}]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->set_settings(aid ? R"({"format": "chem-settings/1", "gas_aid": true})" : R"({"format": "chem-settings/1"})", why), why);
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	float x = 0, y = 0;
	REQUIRE(ui->locate("item:pot", x, y));
	if (zoom != 1.0f) {
		ui->zoom(x, y, zoom);
		ui->frame(1.0 / 60.0);
		REQUIRE(ui->locate("item:pot", x, y));
	}
	int frames = 0;
	for (const int at : { 1, 4 }) {
		for (; frames < at * 24; ++frames) {
			ui->frame(1.0 / 60.0);
		}
		const lab::OpticsScene &scene = ui->optics();
		namespace L = lab::optics_layout;
		float cx = x, top = y;
		if (scene.table[static_cast<size_t>(L::SHIMMER_VEC) * 4] >= 1.0f) {
			const float *r = &scene.table[static_cast<size_t>(L::SOURCE_BASE) * 4];
			cx = r[0] + 0.5f * r[2];
			top = r[1];
		}
		const int w = 240, h = 300, x0 = std::max(0, static_cast<int>(cx) - w / 2), y0 = std::max(0, static_cast<int>(top) - (h * 3) / 4);
		char c[200];
		std::snprintf(c, sizeof c, "%s/%s_%s_z%02d_t%02d.ppm", dir, tag, aid ? "B" : "A", static_cast<int>(zoom), at);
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
		ppm(c, w, h, rgba);
		MESSAGE(tag << " t " << at << " shimmer slots " << scene.table[static_cast<size_t>(lab::optics_layout::SHIMMER_VEC) * 4]);
	}
}

} // namespace

TEST_CASE("look706 gases") {
	const char *g = std::getenv("LOOK706_ONLY");
	const char *zs = std::getenv("LOOK706_Z");
	const char *as = std::getenv("LOOK706_AID");
	if (g == nullptr || zs == nullptr || as == nullptr) {
		return;
	}
	const std::string gas = g;
	const std::string c = gas == "co2" ? R"("carbon_dioxide": {"mol": 0.008})" : gas == "h2" ? R"("hydrogen": {"mol": 0.008})" : R"("ammonia": {"mol": 0.008})";
	look(g, c, static_cast<float>(std::atof(zs)), std::string(as) == "1");
}

TEST_CASE("look706 diag") {
	for (const char *c : { R"("carbon_dioxide": {"mol": 0.008})", R"("hydrogen": {"mol": 0.008})" }) {
		std::string why;
		auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [28, 22], "contents": {)" + std::string(c) + "}}]}", why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		for (int f = 0; f < 120; ++f) {
			ui->frame(1.0 / 60.0);
			if (f % 30 != 29) {
				continue;
			}
			const lab::LabView view = ui->lab().view();
			for (const lab::ItemView &v : view.items) {
				if (v.id != "pot") {
					continue;
				}
				const lab::shimmer::Mouth m = lab::shimmer::mouth_of(v.cloud);
				const lab::glass::Vessel *g = lab::glass::find(v.glassware, v.nominal_ml);
				const double rise = std::min(0.05, 0.25 * g->height);
				const lab::shimmer::Wall wall{ g->height * 1e-2, g->widest() * 1e-2, g->radius_outside(rise) * 1e-2, g->radius_outside(g->height - rise) * 1e-2, v.outside_k, v.outside_air_w + v.floor_air_w };
				const lab::shimmer::Shape sh = lab::shimmer::of_wall(wall, view.room_celsius + 273.15, m);
				MESSAGE(c << " f " << f << " any " << v.cloud.any() << " gases " << v.cloud.gases.size() << " light " << v.cloud.light_kg_s << " idx " << m.index_m3_s << " heavy " << m.heavy_kg_s << " own " << m.index << " out " << m.out_m3_s << " | refr " << sh.refractivity << " excess " << sh.excess << " reach " << sh.reach << " side " << sh.side_delta << " hw " << sh.half_width_m);
				for (const auto &gg : v.cloud.gases) {
					MESSAGE("   gas " << gg.species << " mol_s " << gg.mol_s << " x_mouth " << gg.x_mouth << " x_room " << gg.x_room);
				}
			}
		}
	}
}
