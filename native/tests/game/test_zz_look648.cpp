// (Stage 648, temporary: the look's sweeps as pictures; not committed) LOOK648_DIR=dir lab_tests -tc="look648*"
#include <doctest/doctest.h>

#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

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

void sweep(const char *tag, const std::string &glass, const std::vector<std::pair<double, double>> &settings) {
	const char *dir = std::getenv("LOOK648_DIR");
	if (dir == nullptr) {
		return;
	}
	std::string why;
	const std::string vessel = glass == "crucible" ? R"({"id": "pot", "kind": "vessel", "glassware": "crucible", "volume_ml": 30, "wall": "porcelain", "wall_g": 22, "at": [10, 10]})"
												   : R"({"id": "pot", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [10, 10]})";
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [28, 20]}, )" + vessel + "]}", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE(ui->lab().command(R"({"do": "heat", "burner": "burner", "vessel": "pot"})", why));
	REQUIRE(ui->lab().command(R"({"do": "valve", "burner": "burner", "to": 1})", why));
	for (int i = 0; i < 240; ++i) {
		ui->frame(1.0 / 60.0);
	}
	ui->reset_view();
	for (int i = 0; i < 30; ++i) {
		ui->frame(1.0 / 60.0);
	}
	for (const auto &[gas, air] : settings) {
		char c[160];
		std::snprintf(c, sizeof c, R"({"do": "valve", "burner": "burner", "to": %.4f})", gas);
		REQUIRE(ui->lab().command(c, why));
		std::snprintf(c, sizeof c, R"({"do": "collar", "burner": "burner", "to": %.4f})", air);
		REQUIRE(ui->lab().command(c, why));
		for (int i = 0; i < 90; ++i) {
			ui->frame(1.0 / 60.0);
		}
		float x = 0, y = 0;
		REQUIRE(ui->locate("item:pot", x, y));
		const lab::OpticsScene &scene = ui->optics();
		const int w = 420, h = 560, x0 = std::max(0, static_cast<int>(x) - w / 2), y0 = std::max(0, static_cast<int>(y) - h / 3);
		std::snprintf(c, sizeof c, "%s/%s_gas%03d_air%03d.ppm", dir, tag, static_cast<int>(gas * 100 + 0.5), static_cast<int>(air * 100 + 0.5));
		ppm(c, w, h, lab::optics_picture(scene, x0, y0, w, h));
		double gap = 0.0;
		int over = -1;
		ui->flame_floor("burner", gap, over);
		MESSAGE(tag << " gas " << gas << " air " << air << ": gap " << gap << " over " << over << " at " << x << "," << y);
	}
}

} // namespace

namespace {
std::vector<std::pair<double, double>> collar() {
	std::vector<std::pair<double, double>> out;
	for (const double a : { 1.0, 0.95, 0.9, 0.88, 0.86, 0.8, 0.7, 0.64, 0.6, 0.5, 0.38, 0.25, 0.1, 0.0 }) {
		out.emplace_back(1.0, a);
	}
	return out;
}
std::vector<std::pair<double, double>> valve() {
	std::vector<std::pair<double, double>> out;
	for (const double g : { 1.0, 0.8, 0.6, 0.45, 0.3, 0.15, 0.05 }) {
		out.emplace_back(g, 0.5);
	}
	return out;
}
} // namespace
TEST_CASE("look648 crucible_collar") { sweep("crucible_collar", "crucible", collar()); }
TEST_CASE("look648 crucible_valve") { sweep("crucible_valve", "crucible", valve()); }
TEST_CASE("look648 beaker_collar") { sweep("beaker_collar", "beaker", collar()); }
TEST_CASE("look648 beaker_valve") { sweep("beaker_valve", "beaker", valve()); }

#include "lab/flame_field.hpp"

TEST_CASE("look648 tops: which bench rungs' boxes reach their domain's top") {
	namespace ff = lab::flame_field;
	if (std::getenv("LOOK648_DIR") == nullptr) {
		return;
	}
	int at_top = 0, all = 0;
	for (const char *name : { "bunsen", "cartridge" }) {
		const ff::Kind *k = ff::kind(name);
		std::vector<const ff::Kind *> ladders{ k };
		for (const ff::Kind &s : k->sides) {
			ladders.push_back(&s);
		}
		for (const ff::Kind *l : ladders) {
			for (int over = 0; over < 2; ++over) {
				for (size_t r = 0; r < l->floors[static_cast<size_t>(over)].size(); ++r) {
					const auto &g = l->floors[static_cast<size_t>(over)][r];
					if (!(g.floor > 0.0)) {
						continue;
					}
					++all;
					const double top = std::min(l->rungs[r].height_m, g.floor + 0.06);
					const bool hits = g.height_m >= top - 0.002;
					at_top += hits ? 1 : 0;
					MESSAGE(name << " " << l->name << " toward " << l->toward << " " << l->rungs[r].param << " over " << over << ": box " << 1e3 * g.half_width_m << " x " << 1e3 * g.height_m << " mm, its top "
								  << 1e3 * top << (hits ? "  AT TOP" : ""));
				}
			}
		}
	}
	MESSAGE(at_top << " of " << all << " bench rungs' boxes reach their domain's top");
}
