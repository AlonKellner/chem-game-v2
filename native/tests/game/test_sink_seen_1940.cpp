// (Stage 1940, GAME_SPEC §13 water tap; docs/TDD_1940_SINK_BASIN.md) a tap's sink is a laboratory sink's basin at its
// maker's size, behind what stands in it, and what lies in it is seen.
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

namespace L = lab::optics_layout;

const float *rect_of(const lab::OpticsScene &scene, int b) { return &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4]; }

// its inside as its parts are drawn: its lower half's sides, its rim, its floor (x, y, w, h)
struct Inside {
	float v[4];
	float operator[](int k) const { return v[k]; }
};
Inside inside_of(const lab::OpticsScene &scene) {
	const int top = lab::optics_part(scene, "tap/sink back"), low = lab::optics_part(scene, "tap/sink back low"), outlet = lab::optics_part(scene, "tap/sink outlet");
	REQUIRE(top >= 0);
	REQUIRE(low >= 0);
	REQUIRE(outlet >= 0);
	const float *t = rect_of(scene, top), *l = rect_of(scene, low), *o = rect_of(scene, outlet);
	return Inside{ { l[0], t[1], l[2], o[1] + o[3] - t[1] } };
}

// (a look: SINK_SHOTS=dir writes the sink and what is round it as the truth draws them, a PPM)
void shot(const lab::OpticsScene &scene, const std::string &name) {
	const char *dir = std::getenv("SINK_SHOTS");
	if (dir == nullptr) {
		return;
	}
	const Inside r = inside_of(scene);
	const int x0 = static_cast<int>(r[0] - 0.35f * r[2]), x1 = static_cast<int>(r[0] + 1.35f * r[2]), y0 = static_cast<int>(r[1] - 1.7f * r[3]), y1 = static_cast<int>(r[1] + 1.3f * r[3]);
	std::ofstream out(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
	out << "P6\n" << x1 - x0 << " " << y1 - y0 << "\n255\n";
	for (int y = y0; y < y1; ++y) {
		for (int x = x0; x < x1; ++x) {
			double c[3] = {};
			lab::optics_area_truth(scene, x, y, 1, c);
			for (const double v : c) {
				const double s = v <= 0.0031308 ? 12.92 * v : 1.055 * std::pow(v, 1.0 / 2.4) - 0.055;
				out.put(static_cast<char>(std::clamp(static_cast<int>(s * 255.0 + 0.5), 0, 255)));
			}
		}
	}
}

std::unique_ptr<lab::Ui> bench(const std::string &contents) {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [{"id": "tap", "kind": "water_tap", "at": [20, 12], "hangs": true},
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [30, 16], "contents": )" +
					contents + "}]}",
			why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

void frames(lab::Ui &ui, int n) {
	for (int k = 0; k < n; ++k) {
		ui.frame(1.0 / 60.0);
	}
}

void must(lab::Ui &ui, const std::string &command) {
	std::string why;
	REQUIRE_MESSAGE(ui.lab().command(command, why), why);
}

double solid_in_sink_ml(lab::Ui &ui) {
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.id == "tap") {
			return v.sink_holds.solid_ml;
		}
	}
	return 0.0;
}

} // namespace

TEST_CASE("sink seen: its basin is 203 mm wide and 147 mm deep at the glass's scale, its floor on the bench, behind the cup that stands in it (Stage 1940)") {
	auto ui = bench(R"({"water": {"g": 100}})");
	must(*ui, R"({"do": "place", "item": "beaker", "at": [21, 20]})");
	frames(*ui, 30);
	const lab::OpticsScene &scene = ui->optics();
	const int back = lab::optics_part(scene, "tap/sink back"), outlet = lab::optics_part(scene, "tap/sink outlet"), cup = lab::optics_body(scene, "beaker");
	REQUIRE(back >= 0);
	REQUIRE(outlet >= 0);
	REQUIRE(cup >= 0);
	const float *out = rect_of(scene, outlet), *rim = rect_of(scene, back), *glass = rect_of(scene, cup);
	const float foot = out[1] + out[3];
	CHECK(rim[2] / (foot - rim[1]) == doctest::Approx(203.0 / 147.0).epsilon(0.02)); // (the maker's table: D03C, its 203 mm along the bench, at its rim)
	CHECK(rect_of(scene, lab::optics_part(scene, "tap/sink back low"))[2] < rim[2]); // (its walls lean)
	CHECK(out[2] / rim[2] == doctest::Approx(38.0 / 203.0).epsilon(0.03));
	CHECK(foot == doctest::Approx(glass[1] + glass[3]).epsilon(0.005)); // (what stands in it stands on its floor)
	CHECK(rim[0] < glass[0]);
	CHECK(rim[0] + rim[2] > glass[0] + glass[2]);
	for (const char *part : { "pillar", "sink", "sink back", "sink back low", "sink floor left", "sink floor right", "sink left foot 4", "sink right foot 4", "sink left", "sink right", "sink outlet", "sink left lip", "sink right lip" }) {
		CHECK_MESSAGE(lab::optics_part(scene, std::string("tap/") + part) < cup, part);
	}
	shot(scene, "sink_cup");
}

TEST_CASE("sink seen: salt poured into it lies there as a heap, and the water in it is seen; empty, neither is drawn (Stage 1940)") {
	auto ui = bench(R"({"sodium_chloride": {"g": 40, "particles": 4000000}})");
	frames(*ui, 10);
	CHECK(lab::optics_body(ui->optics(), "tap~heap") < 0);
	CHECK(lab::optics_body(ui->optics(), "tap~sink") < 0);
	shot(ui->optics(), "sink_empty");
	must(*ui, R"({"do": "tip", "from": "beaker", "to": "tap", "species": "sodium_chloride", "all": true})");
	frames(*ui, 30);
	const double ml = solid_in_sink_ml(*ui);
	REQUIRE(ml > 15.0); // (40 g of salt)
	{
		const lab::OpticsScene &scene = ui->optics();
		const int heap = lab::optics_body(scene, "tap~heap"), back = lab::optics_part(scene, "tap/sink outlet");
		REQUIRE(heap >= 0);
		const float *h = rect_of(scene, heap);
		const Inside in = inside_of(scene);
		const double cm = in[3] / 14.7, high = h[3] / cm;
		MESSAGE(ml << " mL of salt: a heap " << high << " cm high and " << h[2] / cm << " cm across");
		CHECK(high == doctest::Approx(std::cbrt(3.0 * 0.49 * 2.0 * ml / 3.14159265)).epsilon(0.1)); // (a cone at 35 degrees, half of it salt)
		CHECK(heap > back);
		CHECK(h[1] + h[3] == doctest::Approx(in[1] + in[3]).epsilon(0.005)); // (on the sink's floor, which this tap has over the bench's)
		// it is seen: lighter than the sink's inside beside it
		double on[3] = {}, beside[3] = {}, middle[3] = {};
		const int y = static_cast<int>(h[1] + 0.7f * h[3]);
		lab::optics_area_truth(scene, static_cast<int>(h[0] + 0.35f * h[2]), y, 4, on);
		lab::optics_area_truth(scene, static_cast<int>(in[0] + 0.06f * in[2]), y, 4, beside);
		lab::optics_area_truth(scene, static_cast<int>(h[0] + 0.5f * h[2]), static_cast<int>(h[1] + 0.9f * h[3]), 2, middle); // (before the outlet: no more bodies are there than a pixel looks through)
		MESSAGE("the heap " << on[1] << ", before the outlet " << middle[1] << ", the sink beside it " << beside[1]);
		CHECK(on[1] > 1.15 * beside[1]);
		CHECK(middle[1] > 1.15 * beside[1]);
		shot(scene, "sink_salt");
	}
	must(*ui, R"({"do": "cap", "item": "tap", "to": 1.0})");
	frames(*ui, 120);
	const int water = lab::optics_body(ui->optics(), "tap~sink");
	REQUIRE(water >= 0);
	const float *w = rect_of(ui->optics(), water);
	const Inside in = inside_of(ui->optics());
	CHECK(w[1] + w[3] == doctest::Approx(in[1] + in[3]).epsilon(0.005));
	CHECK(w[2] < in[2]); // (between its walls: narrower where it is shallow, the sink being round at its foot, by no more than that round at each side)
	CHECK(w[2] > in[2] * (1.0f - (0.64f + 2.0f * 1.8f) / 19.66f) - 1.0f);
	CHECK(w[0] + 0.5f * w[2] == doctest::Approx(in[0] + 0.5f * in[2]).epsilon(0.005));
	shot(ui->optics(), "sink_water");
}
