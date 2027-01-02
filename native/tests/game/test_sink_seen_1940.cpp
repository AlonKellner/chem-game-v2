// (Stage 1940, GAME_SPEC §13 water tap; docs/TDD_1940_SINK_BASIN.md) a tap's sink is a laboratory sink's basin at its
// maker's size, behind what stands in it, and what lies in it is seen.
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <utility>

namespace {

namespace L = lab::optics_layout;

const float *rect_of(const lab::OpticsScene &scene, int b) { return &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4]; }

// its inside as its parts are drawn: across its rim, from its rim down to its floor (x, y, w, h)
struct Inside {
	float v[4];
	float operator[](int k) const { return v[k]; }
};
Inside inside_of(const lab::OpticsScene &scene) {
	const int top = lab::optics_part(scene, "tap/sink back"), outlet = lab::optics_part(scene, "tap/sink outlet");
	REQUIRE(top >= 0);
	REQUIRE(outlet >= 0);
	const float *t = rect_of(scene, top), *o = rect_of(scene, outlet);
	return Inside{ { t[0], t[1], t[2], o[1] - t[1] } };
}

// (a look: SINK_SHOTS=dir writes the sink and what is round it as the truth draws them, every third pixel each way, a PPM)
void shot(const lab::OpticsScene &scene, const std::string &name) {
	const char *dir = std::getenv("SINK_SHOTS");
	if (dir == nullptr) {
		return;
	}
	const Inside r = inside_of(scene);
	const int x0 = static_cast<int>(r[0] - 0.35f * r[2]), x1 = static_cast<int>(r[0] + 1.35f * r[2]), y0 = static_cast<int>(r[1] - 1.7f * r[3]), y1 = static_cast<int>(r[1] + 1.3f * r[3]);
	constexpr int STEP = 3;
	std::ofstream out(std::string(dir) + "/" + name + ".ppm", std::ios::binary);
	out << "P6\n" << (x1 - x0 + STEP - 1) / STEP << " " << (y1 - y0 + STEP - 1) / STEP << "\n255\n";
	for (int y = y0; y < y1; y += STEP) {
		for (int x = x0; x < x1; x += STEP) {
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
		"items": [{"id": "tap", "kind": "water_tap", "at": [20, 18], "hangs": true},
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [34, 22], "contents": )" +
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
	must(*ui, R"({"do": "place", "item": "beaker", "at": [20, 22]})");
	frames(*ui, 30);
	const lab::OpticsScene &scene = ui->optics();
	const int back = lab::optics_part(scene, "tap/sink back"), outlet = lab::optics_part(scene, "tap/sink outlet"), cup = lab::optics_body(scene, "beaker");
	REQUIRE(back >= 0);
	REQUIRE(outlet >= 0);
	REQUIRE(cup >= 0);
	const float *out = rect_of(scene, outlet), *rim = rect_of(scene, back), *glass = rect_of(scene, cup);
	const float foot = out[1]; // (the outlet is a hole through its bottom, from its floor down)
	CHECK(rim[2] / (foot - rim[1]) == doctest::Approx(203.0 / 147.0).epsilon(0.02)); // (the maker's table: D03C, its 203 mm along the bench, at its rim)
	CHECK(rect_of(scene, lab::optics_part(scene, "tap/sink back low"))[2] < rim[2]); // (its walls lean)
	CHECK(out[2] / rim[2] == doctest::Approx(38.0 / 203.0).epsilon(0.03));
	CHECK(foot == doctest::Approx(glass[1] + glass[3]).epsilon(0.005)); // (what stands in it stands on its floor)
	CHECK(rim[0] < glass[0]);
	CHECK(rim[0] + rim[2] > glass[0] + glass[2]);
	for (const char *part : { "pillar", "sink back", "sink back low", "sink left foot", "sink right foot", "sink left round", "sink right round", "sink left", "sink right", "sink left lip", "sink right lip" }) {
		CHECK_MESSAGE(lab::optics_part(scene, std::string("tap/") + part) < cup, part);
	}
	// its bottom and its outlet are cut into the bench's top, so they are given after it
	for (const char *part : { "sink floor left", "sink floor right", "sink outlet" }) {
		CHECK_MESSAGE(lab::optics_part(scene, std::string("tap/") + part) > lab::optics_part(scene, "bench/floor"), part);
	}
	// (the Judge, 2027-01-02) its bottom is as thick as its walls and its outlet is seen in it
	const float *floor = rect_of(scene, lab::optics_part(scene, "tap/sink floor left"));
	CHECK(floor[1] == doctest::Approx(foot).epsilon(0.001));
	CHECK(floor[3] == doctest::Approx(out[3]).epsilon(0.001));
	CHECK(out[3] / rim[2] == doctest::Approx(10.0 / 203.0).epsilon(0.03));
	double hole[3] = {}, resin[3] = {};
	lab::optics_area_truth(scene, static_cast<int>(out[0] + 0.5f * out[2]), static_cast<int>(out[1] + 0.5f * out[3]), 2, hole);
	lab::optics_area_truth(scene, static_cast<int>(floor[0] + 0.5f * floor[2]), static_cast<int>(floor[1] + 0.5f * floor[3]), 2, resin);
	MESSAGE("the outlet " << hole[1] << ", the bottom beside it " << resin[1]);
	CHECK(hole[1] < 0.4 * resin[1]);
	shot(scene, "sink_cup");
}

TEST_CASE("sink seen: salt poured into it lies there as a heap, and the water in it is seen; empty, neither is drawn (Stage 1940)") {
	auto ui = bench(R"({"sodium_chloride": {"g": 40, "particles": 4000000}})");
	frames(*ui, 10);
	CHECK(lab::optics_body(ui->optics(), "tap~heap") < 0);
	CHECK(lab::optics_body(ui->optics(), "tap~sink") < 0);
	shot(ui->optics(), "sink_empty");
	must(*ui, R"({"do": "hold", "item": "beaker", "over": "tap"})");
	for (int k = 0; k < 80 && solid_in_sink_ml(*ui) < 18.0; ++k) {
		must(*ui, R"({"do": "pour", "from": "beaker", "rate": 1.0})");
		frames(*ui, 30);
	}
	must(*ui, R"({"do": "unpour", "item": "beaker"})");
	must(*ui, R"({"do": "place", "item": "beaker", "at": [34, 22]})");
	frames(*ui, 30);
	const double ml = solid_in_sink_ml(*ui);
	REQUIRE(ml > 15.0); // (40 g of salt)
	{
		const lab::OpticsScene &scene = ui->optics();
		const int heap = lab::optics_body(scene, "tap~heap"), back = lab::optics_part(scene, "tap/sink outlet");
		REQUIRE(heap >= 0);
		// its height as it is seen: up its middle from the sink's floor, as far as it is lighter than the sink beside it (its body's
		// rectangle is its path's box, far wider and higher than the cone)
		const Inside in = inside_of(scene);
		const double cm = in[3] / 14.7, floor = in[1] + in[3], middle_x = in[0] + 0.5 * in[2];
		const auto light = [&](double x, double y) {
			double of[3] = {};
			lab::optics_area_truth(scene, static_cast<int>(x), static_cast<int>(y), 1, of);
			return of[1];
		};
		const double beside = light(in[0] + 0.15 * in[2], floor - 1.0 * cm);
		int seen = 0;
		while (seen < in[3] && light(middle_x, floor - 1.5 - seen) > 1.15 * beside) {
			++seen;
		}
		const double high = seen / cm, is = std::cbrt(3.0 * 0.49 * 2.0 * ml / 3.14159265); // (a cone at 35 degrees, half of it salt)
		const double left = light(middle_x - 0.7 * is * cm, floor - 0.25 * is * cm), right = light(middle_x + 0.7 * is * cm, floor - 0.25 * is * cm);
		MESSAGE(ml << " mL of salt: a heap seen " << high << " cm high, " << is << " by its volume; its light " << left << " and " << right << " at its sides, the sink's " << beside);
		CHECK(high == doctest::Approx(is).epsilon(0.1)); // (from the sink's floor up, unbroken: it lies on it, before the outlet's middle)
		CHECK(heap > back);
		CHECK(left > 1.15 * beside);
		CHECK(right > 1.15 * beside);
		CHECK(light(middle_x - 2.2 * is * cm, floor - 0.25 * is * cm) < 1.05 * beside); // (no wider than it is)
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
	CHECK(w[2] > in[2] * (1.0f - 2.0f * (0.64f + 1.8f) / 20.3f) - 1.0f);
	CHECK(w[0] + 0.5f * w[2] == doctest::Approx(in[0] + 0.5f * in[2]).epsilon(0.005));
	shot(ui->optics(), "sink_water");
}

// (the Judge, 2027-01-02) the basin's far wall is behind all the water in it: nearer than the water's back, the water
// showed the room's pale wall and its lines in the basin's place. A full tap and a poured beaker leave a millimetre or
// so, as the drain keeps up: so a save in which a full beaker and the sink have changed places (nothing made or lost)
TEST_CASE("sink seen: through 2 cm of water its own far wall is seen, not the room's (Stage 1940)") {
	std::string why;
	auto was = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000},
		"items": [{"id": "tap", "kind": "water_tap", "at": [20, 18], "hangs": true},
		{"id": "beaker", "kind": "vessel", "glassware": "beaker", "volume_ml": 2000, "wall": "glass", "wall_g": 500, "at": [36, 20], "contents": {"water": {"g": 1400}}}]})",
			why);
	REQUIRE_MESSAGE(was != nullptr, why);
	frames(*was, 10);
	double dry[3] = {};
	const Inside in = inside_of(was->optics());
	const double cm = in[3] / 14.7;
	const int x = static_cast<int>(in[0] + 0.3f * in[2]), y = static_cast<int>(in[1] + in[3] - 0.7 * cm);
	lab::optics_area_truth(was->optics(), x, y, 4, dry);
	nlohmann::json save = nlohmann::json::parse(was->lab().save());
	nlohmann::json *sink = nullptr, *beaker = nullptr;
	for (nlohmann::json &c : save.at("cells")) {
		sink = c.at("name") == "tap~sink" ? &c : sink;
		beaker = c.at("name") == "beaker" ? &c : beaker;
	}
	REQUIRE(sink != nullptr);
	REQUIRE(beaker != nullptr);
	for (const char *held : { "amount", "energy" }) {
		std::swap(sink->at(held), beaker->at(held));
	}
	auto ui = lab::Ui::open(save.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	double deep_cm = 0.0;
	for (const lab::ItemView &v : ui->lab().view().items) {
		deep_cm = v.id == "tap" ? v.sink_ml / (6.0 * lab::glass::square_cm() * 30.0) : deep_cm;
	}
	MESSAGE("the water stands " << deep_cm << " cm");
	REQUIRE(deep_cm > 2.0);
	frames(*ui, 1);
	REQUIRE(lab::optics_body(ui->optics(), "tap~sink") >= 0);
	double wet[3] = {};
	lab::optics_area_truth(ui->optics(), x, y, 4, wet);
	MESSAGE("the far wall dry " << dry[1] << ", through the water " << wet[1]);
	CHECK(wet[1] < 1.05 * dry[1]); // (the room's wall is lighter than the basin's)
	CHECK(wet[1] > 0.6 * dry[1]);
	// (and it is seen to be there: its surface is a line, or its water darker or lighter than the wall over it)
	const Inside at = inside_of(ui->optics());
	double least = 1.0e9, most = 0.0;
	for (int up = static_cast<int>(1.2 * cm); up < static_cast<int>(3.2 * cm); ++up) {
		double of[3] = {};
		lab::optics_area_truth(ui->optics(), x, static_cast<int>(at[1] + at[3]) - up, 1, of);
		least = std::min(least, of[1]);
		most = std::max(most, of[1]);
	}
	MESSAGE("about its surface the light goes from " << least << " to " << most);
	CHECK(most > 1.03 * least);
	shot(ui->optics(), "sink_deep");
}
