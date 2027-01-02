// (not for a land) what darkens a thin layer of chalk on a beaker's floor
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"
#include <doctest/doctest.h>
#include "lab/lab.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
namespace {
namespace L = lab::optics_layout;
void look(const std::string &name, const std::string &contents, bool boil = false) {
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [{"id": "burner", "kind": "burner", "celsius": 1927, "conductance": 0.25, "at": [30, 26]}, {"id": "sink", "kind": "vessel", "glassware": "beaker", "volume_ml": 600, "wall": "glass", "wall_g": 200, "at": [38, 20], "contents": {}},
		{"id": "b", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [20, 22], "contents": )" + contents + "}]}", why);
	if (ui == nullptr) { MESSAGE("CHALK " << name << " refused: " << why); return; }
	const auto must = [&](const char *c) { REQUIRE_MESSAGE(ui->lab().command(c, why), why); };
	if (boil) {
		must(R"({"do": "heat", "burner": "burner", "vessel": "b"})"); must(R"({"do": "valve", "burner": "burner", "to": 0.5})"); must(R"({"do": "wait", "seconds": 240})");
		must(R"({"do": "valve", "burner": "burner", "to": 0})"); must(R"({"do": "unheat", "burner": "burner"})"); must(R"({"do": "wait", "seconds": 600})"); must(R"({"do": "pour", "from": "b", "to": "sink", "all": true})"); must(R"({"do": "wait", "seconds": 60})");
	}
	for (int k = 0; k < 60; ++k) { ui->frame(1.0 / 60.0); }
	const lab::OpticsScene &s = ui->optics();
	const int b = lab::optics_body(s, "b"); REQUIRE(b >= 0);
	const float *r = &s.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
	std::string line;
	const int foot = static_cast<int>(r[1] + r[3]);
	for (int up = 2; up <= 26; up += 2) {
		double of[3] = {}; lab::optics_area_truth(s, static_cast<int>(r[0] + 0.35f * r[2]), foot - up, 1, of);
		line += " " + std::to_string(of[1]).substr(0, 5);
	}
	std::string holds;
	for (const lab::ItemView &v : ui->lab().view().items) {
		if (v.id == "b") { for (const auto &l : v.layers) { holds += " [solid " + std::to_string(l.solid_ml) + " liquid " + std::to_string(l.liquid_ml) + " mL]"; } }
	}
	MESSAGE("CHALK " << name << holds << " foot up:" << line);
	if (const char *to = std::getenv("SINK_SHOTS")) {
		const int x0 = static_cast<int>(r[0]) - 6, y0 = foot - 60, w = static_cast<int>(r[2]) + 12, h = 66;
		std::ofstream out(std::string(to) + "/" + name + ".ppm", std::ios::binary); out << "P6\n" << w << " " << h << "\n255\n";
		for (int y = 0; y < h; ++y) { for (int x = 0; x < w; ++x) { double of[3] = {}; lab::optics_area_truth(s, x0 + x, y0 + y, 0, of); for (double c : of) { const double v = c <= 0.0031308 ? 12.92 * c : 1.055 * std::pow(c, 1.0 / 2.4) - 0.055; out.put(static_cast<char>(static_cast<unsigned char>(std::min(255.0, std::max(0.0, 255.0 * v))))); } } }
	}
}
} // namespace
TEST_CASE("zz chalk") {
	look("empty", "{}");
	look("water_1g", R"({"water": {"g": 1}})");
	look("dry_30mg", R"({"calcium_carbonate": {"g": 0.03, "particles": 3000000}})");
	look("dry_30mg_coarse", R"({"calcium_carbonate": {"g": 0.03, "particles": 30000}})");
	look("dry_300mg", R"({"calcium_carbonate": {"g": 0.3, "particles": 3000000}})");
	look("dry_3g", R"({"calcium_carbonate": {"g": 3, "particles": 30000000}})");
	look("wet_30mg", R"({"calcium_carbonate": {"g": 0.03, "particles": 3000000}, "water": {"g": 1}})");
	look("wet_3g", R"({"calcium_carbonate": {"g": 3, "particles": 30000000}, "water": {"g": 1}})");
	look("salt_30mg", R"({"sodium_chloride": {"g": 0.03, "particles": 3000000}})");
	look("boiled", R"({"water": {"g": 100}, "calcium_ion": {"mol": 0.0003}, "bicarbonate_ion": {"mol": 0.0006}, "carbon_dioxide_aq": {"mol": 0.002}})", true);
}
