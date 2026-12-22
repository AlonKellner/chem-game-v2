// scratch (Stage 758): the sides beaker drawn over its first frames
#include "lab/conditions.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/optics_scene.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>

TEST_CASE("scratch sides: drawn over its first frames (Stage 758)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/sides.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->reset_view();
	for (int k = 0; k < 200; ++k) {
		if (k > 3) {
			ui->frame(1.0 / 60.0);
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		const int b = lab::optics_body(scene, "split");
		REQUIRE(b >= 0);
		float r[4] = {};
		std::copy_n(&scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4], 4, r);
		std::ostringstream o;
		const lab::LabView v = ui->lab().view();
		o << "frame " << k << " ticks " << v.ticks << " rect " << r[0] << "," << r[1] << " " << r[2] << "x" << r[3] << "\n";
		for (const lab::ItemView &it : v.items) {
			if (it.id != "split") {
				continue;
			}
			o << " split " << it.split << "\n";
			for (int s = 0; s < 2; ++s) {
				for (const lab::LayerView &x : s == 0 ? it.layers : it.layers_right) {
					o << (s == 0 ? "  L" : "  R") << " ml " << x.liquid_ml << " cu " << lab::mol_of(x.contents, "copper_sulfate_aq") << "\n";
				}
			}
		}
		{
			namespace L = lab::optics_layout;
			const size_t per = static_cast<size_t>(L::ROWS_PER_SET * L::ROW);
			for (size_t set = 0; (set + 1) * per <= scene.rows.size() && set < 60; ++set) {
				const float *bb = &scene.rows[set * per + static_cast<size_t>(L::BANDS_ROW * L::ROW)];
				if (!(bb[0] >= 1.0f && bb[0] < 42.0f)) {
					continue;
				}
				o << " set " << set << " bands " << bb[0] << " :";
				for (int q = 0; q < static_cast<int>(bb[0]) && q < 10; ++q) {
					o << " [" << bb[1 + 8 * q] << " " << bb[2 + 8 * q] << ".." << bb[3 + 8 * q] << " m" << bb[4 + 8 * q] << " a" << bb[5 + 8 * q] << " " << bb[6 + 8 * q] << " " << bb[7 + 8 * q] << " " << bb[8 + 8 * q] << "]";
				}
				o << "\n";
			}
		}
		for (int j = 0; j < 8; ++j) {
			o << "  ";
			for (int i = 0; i < 12; ++i) {
				double c[3] = {};
				lab::optics_area_truth(scene, static_cast<int>(r[0] + (0.04f + 0.92f * static_cast<float>(i) / 11.0f) * r[2]), static_cast<int>(r[1] + (0.3f + 0.68f * static_cast<float>(j) / 7.0f) * r[3]), 1, c);
				const int blue = static_cast<int>(std::round(9.0 * std::clamp(c[2] - c[0], 0.0, 1.0)));
				o << blue;
			}
			o << "\n";
		}
		MESSAGE(o.str());
		ui->frame(1.0 / 60.0);
	}
}

TEST_CASE("scratch sides: the lab's view alone, composed (Stage 758)") {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/sides.json");
	std::ostringstream text;
	text << in.rdbuf();
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(text.str(), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (int k = 0; k < 12; ++k) {
		lab::ItemView v;
		for (const lab::ItemView &it : l->view().items) {
			if (it.id == "split") {
				v = it;
			}
		}
		lab::OpticsRoom room;
		room.w = 1920.0f;
		room.h = 1080.0f;
		lab::OpticsScene scene;
		lab::optics_compose(scene, room, { lab::OpticsBody{ &v, 500.0f, 60.0f, 700.0f, 950.0f } });
		std::ostringstream o;
		for (int side = 0; side < 2; ++side) {
			for (const lab::LayerView &x : side == 0 ? v.layers : v.layers_right) {
				o << (side == 0 ? " L " : " R ") << x.liquid_ml;
			}
		}
		o << " split " << v.split << "\n";
		o << "tick " << k << " across_mm " << v.across_mm << " left " << v.across_left << " right " << v.across_right << "\n";
		{
			namespace L = lab::optics_layout;
			const size_t per = static_cast<size_t>(L::ROWS_PER_SET * L::ROW);
			for (size_t set = 0; (set + 1) * per <= scene.rows.size() && set < 40; ++set) {
				const float *b = &scene.rows[set * per + static_cast<size_t>(L::BANDS_ROW * L::ROW)];
				const float *liq = &scene.rows[set * per + static_cast<size_t>(L::LIQUID_ROW * L::ROW)];
				double a = 0.0;
				for (int i = 0; i < 200; ++i) {
					a += liq[i];
				}
				o << " set " << set << " liquid " << a << " bands " << b[0] << " last " << b[L::ROW - 1] << " :";
				for (int q = 0; q < static_cast<int>(b[0]) && q < 10; ++q) {
					o << " [" << b[1 + 8 * q] << " " << b[2 + 8 * q] << ".." << b[3 + 8 * q] << "]";
				}
				o << " cur " << b[329] << " " << b[330] << " " << b[331] << " " << b[332] << " " << b[333] << "\n";
			}
		}
		for (int j = 0; j < 8; ++j) {
			o << "  ";
			for (int i = 0; i < 12; ++i) {
				double c[3] = {};
				lab::optics_area_truth(scene, static_cast<int>(500.0f + (0.04f + 0.92f * static_cast<float>(i) / 11.0f) * 700.0f), static_cast<int>(60.0f + (0.3f + 0.68f * static_cast<float>(j) / 7.0f) * 950.0f), 1, c);
				o << static_cast<int>(std::round(9.0 * std::clamp(c[2] - c[0], 0.0, 1.0)));
			}
			o << "\n";
		}
		MESSAGE(o.str());
		REQUIRE(l->advance(1, why));
	}
}
