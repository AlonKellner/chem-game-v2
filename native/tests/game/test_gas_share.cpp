// The plumes' reader (T-SMELL-6, Stage 813; GAME_SPEC §12.5 A mouth's gas at a point; lab/gas_share.hpp): a mouth's
// gas's share at a point, and the smell there on a real bench (lab::Ui::gases_at, smell_at).
#include "lab/gas_share.hpp"
#include "lab/smell.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>

namespace {

constexpr double PI = 3.14159265358979323846;

lab::gas_share::Emitter weak(double q) {
	lab::gas_share::Emitter e;
	e.x = 0.0;
	e.y = 0.1;
	e.radius_m = 0.02;
	e.out_m3_s = q;
	e.excess = { { 3, 0.2 } };
	return e;
}

} // namespace

TEST_CASE("measured: a weak mouth's gas spreads in a still room as Cheng's near field, Q / (4 pi K r), giving way to the room's over (K / ACH)^(1/2) (Stage 813)") {
	const lab::gas_share::Constants &c = lab::gas_share::constants();
	CHECK(c.eddy_m2_s == 0.0019);
	CHECK(c.decay_m == doctest::Approx(std::sqrt(0.0019 / (0.17 / 3600.0))));
	const lab::gas_share::Emitter e = weak(1e-6);
	for (const double r : { 0.25, 0.5, 1.0, 2.0, 5.0 }) { // (the paper's monitors' distances)
		const double near = e.out_m3_s / (4.0 * PI * c.eddy_m2_s * r) * std::exp(-r / c.decay_m);
		const double t = r / (c.reach * c.decay_m), window = (1.0 - t * t) * (1.0 - t * t);
		CHECK(lab::gas_share::share(e, r, e.y) == doctest::Approx(near * window).epsilon(1e-3));
	}
	CHECK(lab::gas_share::share(e, 0.0, e.y) == 1.0); // (its mouth's own gas at its mouth)
	CHECK(lab::gas_share::share(e, c.reach * c.decay_m + 0.01, e.y) == 0.0); // (past its reach: nought)
}

TEST_CASE("the plumes' reader: nothing sent leaves the room's air exactly the room's, bit for bit, and its check fires on one bit changed (SM-R1) (Stage 813)") {
	const std::vector<double> room = { 0.78, 0.21, 0.0093, 4e-4, 0.0 };
	std::vector<double> out;
	lab::gas_share::Emitter none = weak(0.0), still = weak(1e-6);
	still.excess.clear();
	const lab::gas_share::Emitter both[] = { none, still };
	for (const double x : { 0.0, 0.03, 0.4 }) {
		lab::gas_share::fractions_at(room, both, x, 0.12, 0.0, out);
		CHECK(lab::smell::check_room(room, out, false).empty());
		lab::gas_share::fractions_at(room, both, x, 0.12, 0.05, out);
		CHECK(lab::smell::check_room(room, out, false).empty());
	}
	std::vector<double> bent = room;
	bent[3] = std::nextafter(bent[3], 1.0);
	CHECK(!lab::smell::check_room(room, bent, false).empty());
	bent = room;
	bent[4] = -1e-18;
	CHECK(!lab::smell::check_room(room, bent, true).empty());
}

TEST_CASE("the plumes' reader: a warm mouth's plume carries what it sends up its axis, narrowing to the room's dispersal, with no step across it or up it (Stage 813)") {
	lab::gas_share::Emitter e = weak(2e-5);
	e.plume_w = 3.0; // (a warm beaker's)
	const lab::gas_share::Emitter still = weak(2e-5);
	// (from a mouth's radius over it: nearer, a weak source's own gas gives way to the room's within a few millimetres,
	// as steeply as its near field says)
	double last = 2.0;
	for (int k = 10; k <= 300; ++k) {
		const double y = e.y + 0.002 * k;
		const double s = lab::gas_share::share(e, e.x, y);
		CHECK(s <= last + 1e-12); // (the higher, the more diluted)
		CHECK(s >= lab::gas_share::share(still, still.x, y));
		CHECK((last > 1.0 || last - s < 0.05));
		last = s;
	}
	CHECK(lab::gas_share::share(e, e.x, e.y + 0.2) > 3.0 * lab::gas_share::share(still, still.x, still.y + 0.2));
	double was = lab::gas_share::share(e, -0.3, e.y + 0.15);
	for (int k = 1; k <= 600; ++k) { // (across it, 15 cm up)
		const double s = lab::gas_share::share(e, -0.3 + 0.001 * k, e.y + 0.15);
		CHECK(std::fabs(s - was) < 0.01);
		was = s;
	}
}

TEST_CASE("the plumes' reader: a heavy gas's pool on the bench holds its share to its edge, less above it and beyond it; overlapping mouths add and stay within 0 and 1 (Stage 813)") {
	lab::gas_share::Emitter e = weak(1e-6);
	e.floor_y = 0.0;
	e.pool_x = 0.0;
	e.pool_radius_m = 0.1;
	e.pool_depth_m = 0.01;
	e.pool_share = 0.4;
	e.pool_excess = { { 3, 0.5 } };
	CHECK(lab::gas_share::pool_share(e, 0.05, 0.0) == doctest::Approx(0.4));
	CHECK(lab::gas_share::pool_share(e, 0.05, 0.01) < 0.4 * 0.4);
	CHECK(lab::gas_share::pool_share(e, 0.13, 0.0) < 0.01);
	CHECK(lab::gas_share::pool_share(e, 0.05, -0.001) == 0.0);
	const std::vector<double> room = { 0.78, 0.21, 0.0093, 0.9, 0.0 };
	const lab::gas_share::Emitter two[] = { e, e };
	std::vector<double> out;
	lab::gas_share::fractions_at(room, two, 0.0, 0.0, 0.0, out);
	CHECK(out[3] == 1.0);
	CHECK(lab::smell::check_room(room, out, true).empty());
}

namespace {

std::shared_ptr<const lab::Smells> table() {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/smell/table.json");
	std::stringstream text;
	text << in.rdbuf();
	std::string why;
	auto out = lab::Smells::read(text.str(), why);
	REQUIRE_MESSAGE(out != nullptr, why);
	return out;
}

} // namespace

TEST_CASE("the smell at a point: over an open beaker of acetone it smells of acetone, less the further, smoothly, and of nothing on a bench with nothing odorous (SM-N1, SM-M2) (Stage 813)") {
	const auto smells = table();
	std::string why;
	auto ui = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "solvent", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
			"contents": {"acetone": {"g": 40}}},
		{"id": "water", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [40, 22],
			"contents": {"water": {"g": 100}}}]})", why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->whole_view();
	for (int k = 0; k < 120; ++k) {
		ui->frame(1.0 / 60.0);
		(void)ui->optics();
	}
	float bx = 0, by = 0, wx = 0, wy = 0;
	REQUIRE(ui->locate("item:solvent", bx, by));
	REQUIRE(ui->locate("item:water", wx, wy));
	const auto gases = ui->gases_at(bx, by - 120.0f, 0.0f);
	REQUIRE(gases.contains("acetone_vapour"));
	const lab::smell::Point over = ui->smell_at(bx, by - 120.0f, 0.0f, smells.get());
	MESSAGE("over the acetone: its vapour " << gases.at("acetone_vapour") << ", its smell's intensity " << over.intensity);
	CHECK(over.intensity > 0.0);
	std::vector<lab::smell::Point> walk;
	for (int k = 0; k <= 400; ++k) { // (from over it to past the water, a pixel at a time)
		walk.push_back(ui->smell_at(bx + static_cast<float>(k), by - 120.0f, 0.0f, smells.get()));
	}
	CHECK(lab::smell::check_smooth(walk, 0.02).empty());
	CHECK(walk.back().intensity < over.intensity);
	CHECK(lab::smell::check_neutral(ui->smell_at(wx, wy - 120.0f, 0.0f, nullptr)).empty()); // (no table: nothing smells)
	// (a jump made in the walk: its check fires)
	walk[200].intensity += 0.1;
	CHECK(!lab::smell::check_smooth(walk, 0.02).empty());
	auto neutral = lab::Ui::open(R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "water", "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "at": [26, 22],
			"contents": {"water": {"g": 100}}}]})", why);
	REQUIRE_MESSAGE(neutral != nullptr, why);
	neutral->whole_view();
	neutral->frame(1.0 / 60.0);
	(void)neutral->optics();
	REQUIRE(neutral->locate("item:water", wx, wy));
	for (int k = -200; k <= 200; k += 10) {
		const lab::smell::Point p = neutral->smell_at(wx + static_cast<float>(k), wy - 100.0f, 30.0f, smells.get());
		CHECK(lab::smell::check_neutral(p).empty());
	}
	lab::smell::Point corrupt;
	corrupt.intensity = 1e-12;
	CHECK(!lab::smell::check_neutral(corrupt).empty());
}
