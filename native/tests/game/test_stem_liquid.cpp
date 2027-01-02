// A liquid on its way down an outlet's stem is seen down it, to the drop (Stage 1857, GAME_SPEC §12.3 The air between; the
// user, 2026-12-27: "an empty tube below them, and then the drops start from thin air").
#include "lab/lab.hpp"
#include "lab/optics_scene.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace {

using Box = std::array<float, 4>;

// a blue solution poured on a paper in a filter funnel, in a separating funnel, a burette and a pipette, each over a beaker
std::string bench(const std::string &glassware, int ml, double grams) {
	return R"({"format": "chem-bench/2", "seed": 7, "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
	{"id": "over", "kind": "vessel", "glassware": ")" + glassware + R"(", "volume_ml": )" + std::to_string(ml) + R"(, "wall": "glass", "wall_g": 60, "at": [15, 10],
		"contents": {"water": {"g": )" + std::to_string(grams) + R"(}, "copper_sulfate_aq": {"mol": )" + std::to_string(grams * 1.0e-3) + R"(}}},
	{"id": "under", "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "at": [22, 23]}]})";
}

Box box(const lab::OpticsScene &scene, const std::string &id) {
	const int b = lab::optics_body(scene, id);
	REQUIRE(b >= 0);
	Box r{};
	std::copy_n(&scene.table[static_cast<size_t>(lab::optics_layout::HEADER_VECS + b * lab::optics_layout::BODY_VECS + lab::optics_layout::RECT) * 4], 4, r.data());
	return r;
}

// how blue the truth is there: its blue over its red, as a share
double blue(const lab::OpticsScene &scene, float x, float y) {
	double c[3] = {};
	lab::optics_area_truth(scene, static_cast<int>(x), static_cast<int>(y), 1, c);
	return c[2] > 0.0 ? 1.0 - c[0] / c[2] : 0.0;
}

// (a look: STEM_SHOTS=dir writes the instrument and the vessel under it as the truth draws them, a PPM)
void shot(const lab::Ui &ui, const std::string &name) {
	const char *dir = std::getenv("STEM_SHOTS");
	if (dir == nullptr) {
		return;
	}
	const lab::OpticsScene &scene = const_cast<lab::Ui &>(ui).optics();
	const Box a = box(scene, "over"), b = box(scene, "under");
	const int x0 = static_cast<int>(a[0] + 0.5f * a[2]) - 24, x1 = x0 + 48;
	const int y0 = std::max(static_cast<int>(a[1]), static_cast<int>(a[1] + a[3]) - 110), y1 = std::min(static_cast<int>(a[1] + a[3]) + 50, static_cast<int>(b[1] + b[3]) + 4);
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

} // namespace

namespace {

struct Bench {
	std::unique_ptr<lab::Ui> ui;
	std::string why;
	explicit Bench(const std::string &glassware, int ml, double grams) {
		ui = lab::Ui::open(bench(glassware, ml, grams), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->reset_view();
		run(R"({"do": "attach", "item": "over", "to": "under"})");
	}
	void run(const std::string &command) { REQUIRE_MESSAGE(ui->lab().command(command, why), command << ": " << why); }
	void cap(double to) { run(R"({"do": "cap", "item": "over", "to": )" + std::to_string(to) + "}"); }
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
		}
	}
	lab::ItemView over() { return ui->lab().view().items[0]; }
	// how blue its stem is on its axis, at `n` heights from its tip to where its liquid stands, the tip's first
	std::vector<double> down(double stem_cm, double tall_cm, int n) {
		const lab::OpticsScene &scene = ui->optics();
		const Box r = box(scene, "over");
		std::vector<double> out;
		for (int k = 0; k < n; ++k) {
			out.push_back(blue(scene, r[0] + 0.5f * r[2], r[1] + r[3] * static_cast<float>(1.0 - (k + 0.5) / n * stem_cm / tall_cm)));
		}
		return out;
	}
	// what of its stem's liquid is drawn from its top down: its height in pixels (none: 0)
	float column(const char *part) {
		const lab::OpticsScene &scene = ui->optics();
		return lab::optics_body(scene, std::string("over") + part) >= 0 ? box(scene, std::string("over") + part)[3] : 0.0f;
	}
};

constexpr double BLUE = 0.15; // (a bore's half centimetre of this solution takes more of the red than this; clear glass takes none)

} // namespace

TEST_CASE("stem: what a filter funnel and a separating funnel let go is seen all the way down their stems while it runs (Stage 1857)") {
	struct Case { const char *glassware; int ml; double grams, cap, stem_cm, tall_cm; };
	for (const Case &c : { Case{ "filter_funnel", 100, 30.0, -1.0, 7.5, 14.0 }, Case{ "separating_funnel", 250, 60.0, 0.02, 8.0, 28.5 } }) {
		CAPTURE(c.glassware);
		Bench b(c.glassware, c.ml, c.grams);
		if (c.cap >= 0.0) {
			b.cap(c.cap);
		}
		b.frames(90);
		const lab::ItemView v = b.over();
		REQUIRE(v.drips_ml_s + v.drains_ml_s > 0.0);
		shot(*b.ui, c.glassware);
		for (const double at : b.down(c.stem_cm, c.tall_cm, 6)) {
			CHECK(at > BLUE);
		}
	}
}

TEST_CASE("stem: a separating funnel's tap opened, its liquid comes down the stem; shut, it falls out of it to the plug its bore holds, neither at once (Stage 1857, SM1)") {
	Bench b("separating_funnel", 250, 60.0);
	b.frames(5);
	CHECK(b.column("~stem") == 0.0f); // (shut: dry under its tap)
	CHECK(b.down(8.0, 28.5, 6)[3] < BLUE);
	const float whole = box(b.ui->optics(), "over")[3] * 8.3f / 28.5f; // (and 3 mm into the liquid over it)
	b.cap(0.02);
	float before = 0.0f, most = 0.0f;
	for (int k = 0; k < 30; ++k) {
		b.frames(1);
		const float now = b.column("~stem");
		CHECK(now >= before - 1.0f);
		most = std::max(most, now - before);
		// (no drop, and no stream, under a stem its liquid has not come down yet)
		if (now < 0.75f * whole) {
			CHECK(lab::optics_body(b.ui->optics(), "over~stream") < 0);
			CHECK(b.column("~drop1") <= 3.0f);
		}
		before = now;
	}
	CHECK(before == doctest::Approx(whole).epsilon(0.08));
	CHECK(most < 0.25f * whole);
	b.frames(60);
	b.cap(0.0);
	shot(*b.ui, "shutting_0");
	before = b.column("~stem"); // (its box a little past its ends)
	most = 0.0f;
	for (int k = 0; k < 90; ++k) {
		b.frames(1);
		const float now = std::max(b.column("~stem"), b.column("~plug"));
		CHECK(now <= before + 1.0f);
		most = std::max(most, before - now);
		before = now;
		if (k == 24) {
			shot(*b.ui, "shutting_24");
		}
	}
	shot(*b.ui, "shut");
	CHECK(most < 0.1f * whole);
	CHECK(before < 0.15f * whole); // (4 l^2 / D: some 7 mm of 80)
	CHECK(b.down(8.0, 28.5, 6)[3] < BLUE);
}

TEST_CASE("stem: an outlet whose liquid stands at its tip has no stem's column (Stage 1857)") {
	struct Case { const char *glassware; int ml; double grams, cap; };
	for (const Case &c : { Case{ "burette", 50, 30.0, 0.05 }, Case{ "pipette", 25, 20.0, 0.1 } }) {
		CAPTURE(c.glassware);
		Bench b(c.glassware, c.ml, c.grams);
		b.cap(c.cap);
		b.frames(90);
		shot(*b.ui, c.glassware);
		CHECK(b.column("~stem") == 0.0f);
		CHECK(b.column("~plug") == 0.0f);
	}
}
