// A balloon's shape (GAME_SPEC §13 "A balloon's shape", Stage 1429; docs/TDD_1429_BALLOON_SHAPES.md): its rubber simulated
// at build time (lab/balloon_solve.hpp), held to its source; its few numbers to the simulation; its drawn rubber to the gas
// it holds, to its own rubber's volume and to SM1. Every limit here was written before the number it holds was read.
#include "lab/balloon.hpp"
#include "lab/balloon_solve.hpp"
#include "lab/optics_scene.hpp"
#include "lab/tear.hpp"
#include "reach.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace solve = lab::balloon::solve;
constexpr double PI = std::numbers::pi;

nlohmann::json repo_json(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	return nlohmann::json::parse(in);
}

solve::Rubber rubber_of(const nlohmann::json &j) {
	const nlohmann::json &r = j.at("rubber");
	return { r.at("c1_pa").get<double>(), r.at("c2_pa").get<double>(), r.at("jm").get<double>() };
}

// the rubber's volume as drawn: what its outside encloses less what its inside does, cm^3
double rubber_cm3(const lab::glass::Vessel &v) {
	return v.outside_below(v.height) - v.capacity();
}

// (the fill seen on the pass's own frames) the demo's flask, its malachite and acid in, its balloon on, the fizz filling it
std::unique_ptr<lab::Ui> fizzing() {
	nlohmann::json bench = repo_json("data/benches/demo.json");
	bench["setup"] = nlohmann::json::parse(R"([{"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true}, {"do": "pour", "from": "acid", "to": "flask", "ml": 40}, {"do": "attach", "item": "balloon", "to": "flask"}])");
	std::string why;
	auto ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	return ui;
}

// The balloon's frames through `frames` frames of 60 Hz (at 600 times from frame `fast`; never: -1), on the pass's own frames
// as the GPU's are (its turns, its kept beams, the carry and the fill) over the part of the screen the balloon reaches, each
// held to its scene's truth (lab::Tear, every second pixel): each frame's count from frame `from` on
std::vector<lab::TearFrame> balloon_frames(int frames, int fast, int from) {
	const auto click = [](lab::Ui &ui, const char *what) {
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(ui, what, x, y)); // (Stage 779: the speed is in the clock's menu)
		ui.pointer(x, y, true);
		ui.frame(1.0 / 60.0);
		ui.pointer(x, y, false);
	};
	const auto balloon_box = [](lab::Ui &ui, int box[4]) {
		for (const lab::a11y::Element &e : ui.elements()) {
			if (e.name == "item:balloon") {
				box[0] = std::min(box[0], static_cast<int>(std::floor(e.x)) - 8);
				box[1] = std::min(box[1], static_cast<int>(std::floor(e.y)) - 8);
				box[2] = std::max(box[2], static_cast<int>(std::ceil(e.x + e.w)) + 8);
				box[3] = std::max(box[3], static_cast<int>(std::ceil(e.y + e.h)) + 8);
			}
		}
	};
	int box[4] = { 1920, 1080, 0, 0 };
	{ // where it reaches
		auto ui = fizzing();
		for (int f = 0; f < frames; ++f) {
			if (f == fast) {
				click(*ui, "speed:600");
			}
			ui->frame(1.0 / 60.0);
			balloon_box(*ui, box);
		}
	}
	REQUIRE(box[2] > box[0]);
	auto ui = fizzing();
	lab::OpticsFrames pass(box[0], box[1], box[2] - box[0], box[3] - box[1], 16.0, 1, true);
	pass.split(true);
	pass.apart(true);
	pass.fresh(true);
	pass.idle(true);
	pass.rest(true);
	pass.turns(true);
	pass.bare(true);
	pass.carry(true);
	lab::Tear tear(2);
	tear.within(box[0], box[1], box[2], box[3]);
	std::vector<lab::TearFrame> out;
	for (int f = 0; f < frames; ++f) {
		if (f == fast) {
			click(*ui, "speed:600");
		}
		ui->frame(1.0 / 60.0);
		const lab::OpticsScene &scene = ui->optics();
		pass.frame(scene);
		const lab::TearFrame t = tear.frame(scene, [&](int x, int y, double rgba[4]) { pass.shown(scene, x, y, rgba); });
		if (f >= from) {
			out.push_back(t);
		}
	}
	return out;
}

} // namespace

TEST_CASE("balloon: the simulated rubber is Mangan and Destrade's balloon at its own conditions (Stage 1429)") {
	// Mangan and Destrade 2015, Table 1: the Gent-Gent constants fitted to Merritt and Weinhaus's balloon, rest radius
	// 1.9173 cm, at the 0.5 mm they assume. Their eq. 2.14, a thin sphere's pressure P = delta W'(l) / l^2, is the curve
	// the published fit draws; the membrane solver, which knows no sphere, is held to it on a hemisphere held at its
	// equator (the sphere's own half, by symmetry). Limits: 0.1 % of the pressure at each stretch (96 pieces of a
	// meridian), the hump's top within 0.03 of the formula's stretch and 0.1 % of its pressure, its trough the same.
	const nlohmann::json j = repo_json("data/balloon.json");
	const solve::Rubber rubber = rubber_of(j);
	const double radius = j.at("source").at("rest_radius_cm").get<double>(), thick = j.at("source").at("thickness_mm").get<double>() / 10.0;
	const solve::Rest half{ radius, radius, thick };
	// the formula's own hump, by a fine walk
	double top_l = 0.0, top_p = 0.0, low_l = 0.0, low_p = 1e300;
	for (double l = 1.001; l < 5.0; l += 0.001) {
		const double p = solve::sphere_pressure(rubber, thick / radius, l);
		if (p > top_p && l < 2.0) {
			top_p = p;
			top_l = l;
		}
		if (p < low_p && l > 2.0) {
			low_p = p;
			low_l = l;
		}
	}
	MESSAGE("eq. 2.14 at the source's conditions: its hump's top " << top_p << " Pa at a stretch of " << top_l << ", its trough " << low_p << " Pa at " << low_l);
	// and a thin sphere's pressure from its energy by differences (the formula's own check: W' along l = l1 = l2)
	for (const double l : { 1.2, 2.0, 3.5 }) {
		const auto w = [&](double x) {
			const double i1 = 2.0 * x * x + 1.0 / (x * x * x * x), i2 = x * x * x * x + 2.0 / (x * x);
			return -rubber.c1 * rubber.jm * std::log(1.0 - (i1 - 3.0) / rubber.jm) + rubber.c2 * std::log(i2 / 3.0);
		};
		const double by_energy = thick / radius * (w(l + 1e-6) - w(l - 1e-6)) / 2e-6 / (l * l);
		CHECK(solve::sphere_pressure(rubber, thick / radius, l) == doctest::Approx(by_energy).epsilon(1e-6));
	}
	solve::Solved at = solve::rest_state(half);
	double solved_top_l = 0.0, solved_top_p = 0.0, solved_low_l = 0.0, solved_low_p = 1e300;
	for (double l = 1.02; l < 4.6; l += 0.02) {
		at = solve::settle(rubber, half, l * radius, 2.0 / 3.0 * PI * std::pow(l * radius, 3.0), at);
		REQUIRE_MESSAGE(at.ok, "no hemisphere at a stretch of " << l);
		const double want = solve::sphere_pressure(rubber, thick / radius, l);
		CHECK_MESSAGE(std::abs(at.pressure / want - 1.0) < 1e-3, "at a stretch of " << l << ": " << at.pressure << " Pa, the formula's " << want);
		if (at.pressure > solved_top_p && l < 2.0) {
			solved_top_p = at.pressure;
			solved_top_l = l;
		}
		if (at.pressure < solved_low_p && l > 2.0) {
			solved_low_p = at.pressure;
			solved_low_l = l;
		}
	}
	MESSAGE("the solver's: its top " << solved_top_p << " Pa at " << solved_top_l << ", its trough " << solved_low_p << " Pa at " << solved_low_l);
	CHECK(std::abs(solved_top_l - top_l) < 0.03);
	CHECK(std::abs(solved_top_p / top_p - 1.0) < 1e-3);
	CHECK(std::abs(solved_low_l - low_l) < 0.03);
	CHECK(std::abs(solved_low_p / low_p - 1.0) < 1e-3);
	// the hump: it rises, falls, and rises again as the law nears its limit
	CHECK(top_l > 1.0);
	CHECK(low_l > top_l);
	CHECK(solve::sphere_pressure(rubber, thick / radius, 4.5) > low_p);
}

TEST_CASE("balloon: latex's index is Wood and Tilton's (Stage 1429)") {
	// Wood and Tilton 1949, Table 6: pale crepe rubber at 25 C, n at the C, D, e, F and g lines; held exactly as read
	const nlohmann::json n = repo_json("data/optics/media.json").at("indices").at("latex").at("table");
	const double read[][2] = { { 435.83, 1.536292 }, { 486.13, 1.528536 }, { 546.07, 1.522415 }, { 589.29, 1.519093 }, { 656.27, 1.515345 } };
	REQUIRE(n.size() == 5);
	for (size_t i = 0; i < 5; ++i) {
		CHECK(n[i][0].get<double>() == read[i][0]);
		CHECK(n[i][1].get<double>() == read[i][1]);
	}
}

TEST_CASE("balloon: its few numbers hold each simulated shape within half a pixel, and a shape solved now is the stored one (Stage 1429)") {
	// limit: half a pixel of the bench's glass (lab::glass::PX_PER_CM), at every stored volume on every mouth
	const double limit_cm = 0.5 / lab::glass::PX_PER_CM;
	double worst = 0.0;
	int taut = 0;
	for (const lab::balloon::Stored &s : lab::balloon::stored()) {
		CHECK_MESSAGE(s.worst_cm < limit_cm, "mouth " << s.mouth_cm << " cm, " << s.ml << " mL: " << s.worst_cm << " cm");
		worst = std::max(worst, s.worst_cm);
		taut += s.kind == 0 ? 1 : 0;
	}
	MESSAGE("the fit's worst: " << worst << " cm (" << worst * lab::glass::PX_PER_CM << " px), " << taut << " shapes simulated");
	CHECK(taut > 100);
	// the stored numbers are the solver's now: a balloon of 2 g on a 1 cm mouth, inflated on its neck, its rim walked out,
	// filled to 300 mL by 2 % steps, against the profile drawn from the table there (within the same half pixel)
	const nlohmann::json j = repo_json("data/balloon.json");
	const solve::Rubber rubber = rubber_of(j);
	solve::Rest rest{ j.at("rest").at("radius_cm").get<double>(), j.at("rest").at("neck_cm").get<double>(), lab::balloon::rest_thickness_cm(2.0) };
	solve::Solved s = solve::rest_state(rest);
	for (double w = s.ml * 1.02; s.ml < 45.0; w *= 1.02) {
		s = solve::settle(rubber, rest, rest.neck, std::min(w, 45.0), s);
		REQUIRE(s.ok);
	}
	for (int k = 1; k <= 20; ++k) {
		s = solve::settle(rubber, rest, rest.neck + (1.0 - rest.neck) * k / 20.0, s.ml, s);
		REQUIRE(s.ok);
	}
	for (double w = s.ml * 1.02; s.ml < 300.0; w *= 1.02) {
		s = solve::settle(rubber, rest, 1.0, std::min(w, 300.0), s);
		REQUIRE(s.ok);
	}
	const lab::balloon::Profile p = lab::balloon::profile(300.0, 1.0);
	CHECK(p.height == doctest::Approx(s.height).epsilon(limit_cm / s.height));
	double widest = 0.0;
	for (const double r : s.r) {
		widest = std::max(widest, r);
	}
	CHECK(p.widest == doctest::Approx(widest).epsilon(limit_cm / widest));
	MESSAGE("300 mL on a 1 cm mouth: solved " << s.height << " cm tall, " << widest << " cm in radius, " << s.pressure << " Pa; drawn " << p.height << ", " << p.widest);
}

TEST_CASE("balloon: the drawn rubber holds the gas it holds, and its own rubber's volume (Stage 1429)") {
	// limits: its inside's volume within 1 % of the gas's at every volume on every mouth; its rubber's own volume (2 g at
	// 0.92 g/cm3: incompressible) within 10 % once taut
	const double rubber_should = 2.0 / 0.92;
	for (const double mouth : { 0.5, 1.1, 1.7, 2.4 }) {
		for (const double ml : { 1.0, 4.0, 15.0, 30.0, 45.0, 120.0, 500.0, 1500.0, 3000.0 }) {
			const auto v = lab::balloon::vessel(ml, mouth, 2.0);
			REQUIRE(v != nullptr);
			CHECK_MESSAGE(std::abs(v->capacity() / ml - 1.0) < 0.01, "mouth " << mouth << " cm, " << ml << " mL: holds " << v->capacity());
			if (ml >= 45.0) {
				CHECK_MESSAGE(std::abs(rubber_cm3(*v) / rubber_should - 1.0) < 0.10, "mouth " << mouth << " cm, " << ml << " mL: rubber " << rubber_cm3(*v) << " cm3");
			}
		}
	}
}

TEST_CASE("balloon: its rubber thins as it stretches, and absorbs less (Stage 1429)") {
	// its top's thickness h0 / (l1 l2) falls as it fills past its rest; the latex curve's optical depth goes with it, so
	// what passes through its top at 550 nm rises (the curve is the rubber's at balloon::curve_cm)
	const double h0 = lab::balloon::rest_thickness_cm(2.0);
	CHECK(h0 == doctest::Approx(lab::balloon::curve_cm()).epsilon(0.02));
	double was = 1e300;
	for (const double ml : { 40.0, 60.0, 100.0, 200.0, 400.0, 800.0, 1600.0, 3000.0 }) {
		const auto v = lab::balloon::vessel(ml, 1.1, 2.0);
		CHECK_MESSAGE(v->floor < was, ml << " mL: its top " << v->floor << " cm thick");
		CHECK(v->floor <= h0);
		was = v->floor;
	}
	// at 3000 mL its top is stretched some 4.6 times each way (a sphere of 3 L over the rest's 1.92 cm): some 1/21 as thick
	const double t = lab::balloon::vessel(3000.0, 1.1, 2.0)->floor / h0;
	MESSAGE("at 3000 mL its top is " << t << " of its rest thickness");
	CHECK(t < 0.08);
	CHECK(t > 0.03);
}

TEST_CASE("balloon: its drawn shape changes smoothly with its volume, across its rest volume too (SM1) (Stage 1429)") {
	// limit: from each volume to one 1 % more, its height, its width and its top's thickness change by no more than 2 %
	// (a sphere's size by a third of a per cent); on every mouth, from 1 mL to 4000
	for (const double mouth : { 0.5, 0.8, 1.1, 1.7, 2.4 }) {
		CHECK(lab::balloon::rest_ml(mouth) > 25.0);
		CHECK(lab::balloon::rest_ml(mouth) < 45.0);
		const auto was = lab::balloon::vessel(1.0, mouth, 2.0);
		double h = was->height, d = was->diameter, f = was->floor, worst = 0.0, worst_at = 0.0;
		for (double ml = 1.01; ml < 4000.0; ml *= 1.01) {
			const auto v = lab::balloon::vessel(ml, mouth, 2.0);
			const double step = std::max({ std::abs(v->height / h - 1.0), std::abs(v->diameter / d - 1.0), std::abs(v->floor / f - 1.0) });
			if (step > worst) {
				worst = step;
				worst_at = ml;
			}
			h = v->height;
			d = v->diameter;
			f = v->floor;
		}
		MESSAGE("mouth " << mouth << " cm: its greatest change for 1 % more gas " << worst * 100.0 << " % at " << worst_at << " mL (rest " << lab::balloon::rest_ml(mouth) << " mL)");
		CHECK(worst < 0.02);
	}
}

TEST_CASE("balloon: filled by the fizz frame by frame at a person's pace, its drawn shape and its rubber never change at once (Stage 1429)") {
	// the demo's flask, its malachite and acid in, its balloon on: the gas fills it from slack past its rest volume, each
	// frame at 60 Hz as the screen runs. Limits: its drawn box moves by no more than 2 px a frame, and its top's thickness
	// by no more than 2 % (what the rubber's colour goes by); and the shape drawn, held while it moves by a quarter of the
	// screen's pixel, is within 0.26 px of the one it holds (its top and its widest)
	nlohmann::json bench = repo_json("data/benches/demo.json");
	bench["setup"] = nlohmann::json::parse(R"([{"do": "tip", "species": "malachite", "from": "jar", "to": "flask", "all": true}, {"do": "pour", "from": "acid", "to": "flask", "ml": 40}, {"do": "attach", "item": "balloon", "to": "flask"}])");
	std::string why;
	auto ui = lab::Ui::open(bench.dump(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	double clock_ms = 0.0;
	ui->set_clock([&clock_ms] { return clock_ms += 0.25; });
	const auto box = [&](float &w, float &h) {
		for (const lab::a11y::Element &e : ui->elements()) {
			if (e.name == "item:balloon") {
				w = e.w;
				h = e.h;
				return true;
			}
		}
		return false;
	};
	const auto held = [&] {
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.id == "balloon") {
				return v.gas_ml + v.condensed_ml;
			}
		}
		return 0.0;
	};
	// its mouth: the flask's (its glass's outside at its brim), as the screen draws it on
	const lab::glass::Vessel *flask = lab::glass::find("conical_flask", 250.0);
	REQUIRE(flask != nullptr);
	const double mouth = std::max(flask->radius_outside(flask->height), lab::balloon::neck_cm());
	float w = 0.0f, h = 0.0f;
	ui->frame(1.0 / 60.0);
	REQUIRE(box(w, h));
	const double first = held();
	double thick = lab::balloon::vessel(first, mouth, 2.0)->floor, worst_px = 0.0, worst_thick = 0.0, worst_off = 0.0;
	const double px_cm = static_cast<double>(w) / lab::balloon::vessel(first, mouth, 2.0)->diameter; // (the screen's px a cm)
	int held_frames = 0;
	int frames = 0;
	for (; frames < 60 * 120 && held() < 60.0; ++frames) {
		ui->frame(1.0 / 60.0);
		float w2 = 0.0f, h2 = 0.0f;
		REQUIRE(box(w2, h2));
		worst_px = std::max({ worst_px, static_cast<double>(std::abs(w2 - w)), static_cast<double>(std::abs(h2 - h)) });
		const double t = lab::balloon::vessel(held(), mouth, 2.0)->floor;
		const auto exact = lab::balloon::vessel(held(), mouth, 2.0);
		worst_off = std::max({ worst_off, std::abs(static_cast<double>(h2) - exact->height * px_cm), std::abs(static_cast<double>(w2) - exact->diameter * px_cm) / 2.0 });
		held_frames += w2 == w && h2 == h ? 1 : 0;
		worst_thick = std::max(worst_thick, std::abs(t / thick - 1.0));
		w = w2;
		h = h2;
		thick = t;
	}
	MESSAGE("on a mouth of " << mouth << " cm, " << frames << " frames from " << first << " mL to " << held() << " mL: its box moved at most " << worst_px << " px a frame, its top's thickness " << worst_thick * 100.0 << " %; held " << held_frames << " frames, the drawn shape at most " << worst_off << " px from the one it holds");
	CHECK(first < 25.0);
	CHECK(held() >= 60.0); // (past its rest volume)
	CHECK(worst_px <= 2.0);
	CHECK(worst_thick <= 0.02);
	CHECK(worst_off <= 0.26);
}

TEST_CASE("balloon: at the fill's jump at 600 times, no pixel within its new outline shows an earlier shape's picture, on the pass's own frames (Stage 1429)") {
	// 600 times from the 40th frame: the balloon goes from some 19 px high to 125 in one frame and on to 164 over some ten.
	// The pixels it covered wait their turns (Stage 537), and until then showed the smaller balloon inside the new (the
	// pictures' ghost). Limit: no lagging piece (lab::Tear: a place the balloon covered then and now, shown as it was) in
	// any frame from the jump on, and O50 holds in each
	const std::vector<lab::TearFrame> frames = balloon_frames(40 + 24, 40, 40);
	int64_t lagging = 0, changed = 0, judged = 0, worst = 0;
	std::string o50;
	for (size_t i = 0; i < frames.size(); ++i) {
		const lab::TearFrame &t = frames[i];
		judged += t.judged ? 1 : 0;
		lagging += t.lagging;
		changed += t.changed;
		worst = std::max(worst, t.lagging);
		if (const std::string broken = lab::check_O50(t, lab::TearLimits{}); !broken.empty() && o50.empty()) {
			o50 = "frame " + std::to_string(i) + ": " + broken;
		}
		MESSAGE("frame " << i << ": changed " << t.changed << ", lagging " << t.lagging << ", ghost " << t.ghost << ", hole " << t.hole << ", off " << t.off << ", jumps " << t.jumps);
	}
	MESSAGE(judged << " frames judged: " << changed << " places changed, " << lagging << " lagging (" << worst << " at the worst)");
	CHECK(judged >= 10);
	CHECK(changed > 1000);
	// KNOWN WRONG balloon_jump_lag (Stage 1429; the user, 2026-12-26 (q1655): known wrong until Stage 1552, owner Torch): 610 lagging places
	// in the 24 frames (51 at the worst; the jump's own frame none) against none, the limit written before it was read. Before
	// the reshaped rule 13,934; by turns and the fill 1,463 (the fill's neighbour a pixel or two aside, traced that frame,
	// shows what stood here before as the lens grows); traced at once, the rest are pixels traced that frame whose fresh
	// estimate stands nearer an earlier truth (a history started again changes none of them). Not widened
	WARN(lagging == 0);
	CHECK_MESSAGE(o50.empty(), o50);
}

TEST_CASE("balloon: filled at a person's pace, its pixels on the pass's own frames never jump and are never torn (SM1, O50) (Stage 1429)") {
	// the fizz at 1x, its balloon filling by some 0.7 px a frame at first: what the pass shows of it follows the truth.
	// Limits: O50 holds in every frame judged, and no frame's jumps (lab::Tear: a place whose picture changed visibly more
	// than its truth did) are over 5 % of what the move changed
	const std::vector<lab::TearFrame> frames = balloon_frames(90, -1, 30);
	int64_t judged = 0;
	double worst_jump = 0.0;
	std::string o50;
	for (size_t i = 0; i < frames.size(); ++i) {
		const lab::TearFrame &t = frames[i];
		judged += t.judged ? 1 : 0;
		worst_jump = std::max(worst_jump, t.jump_share());
		if (const std::string broken = lab::check_O50(t, lab::TearLimits{}); !broken.empty() && o50.empty()) {
			o50 = "frame " + std::to_string(i) + ": " + broken;
		}
	}
	MESSAGE(judged << " frames judged; the most jumped " << worst_jump * 100.0 << " %");
	CHECK(judged >= 30);
	// KNOWN WRONG balloon_fill_grid_lag (Stage 1429; the user, 2026-12-26 (q1628): known wrong, owner Screen, until Screen's history-rule stage):
	// 5.94 % against the 5 % written before it was read (8.97 % after merging main of 2026-12-26, its screen Stage 779's).
	// No pixel is behind at 1x (each is stepped every frame); the places that jump are the bench's grid seen through the lens
	// and the row on the flask's mouth, trailing by the history rule (Stages 316, 1241: a pixel whose rays moved and whose
	// estimate moved by under a quarter keeps half its history), which every body shares: docs/TDD_1429_BALLOON_SHAPES.md,
	// "Open, for a later attempt". Not widened
	WARN(worst_jump <= 0.05);
	CHECK_MESSAGE(o50.empty(), o50);
}



// (Stage 1647, a fault on main since Stage 1429: with a filled balloon on the bench and a burner's card up, a pointer move cost
// 309 ms) every hit test re-solved and compared outlines (a Supplies copy sharing the id: not on this bench); a move that changes no balloon's state compares none. Counts, never milliseconds.
TEST_CASE("balloon: on the lab bench with a filled balloon taken from the cabinet, a burner lit and its card up, a pointer move compares no balloon shape (Stage 1647)") {
	// Watch's measure: data/benches/lab.json (every item a supply: the cabinet's balloon and the bench's copy bear one id);
	// the flask, chalk and acid, the balloon on, filled by the fizz; the burner under it, lit, its card up
	const auto moves = [](bool legacy) {
		std::string why;
		std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/benches/lab.json");
		std::stringstream text;
		text << in.rdbuf();
		std::unique_ptr<lab::Ui> ui = lab::Ui::open(text.str(), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_balloon_hold_legacy(legacy);
		const auto must = [&](const nlohmann::json &command) {
			std::string said;
			REQUIRE_MESSAGE(ui->lab().command(command.dump(), said), command.dump() << ": " << said);
		};
		must({ { "do", "take" }, { "supply", "flask" }, { "at", { 20, 22 } } });
		must({ { "do", "take" }, { "supply", "chalk" }, { "at", { 12, 23 } } });
		must({ { "do", "take" }, { "supply", "hydrochloric" }, { "at", { 6, 23 } } });
		must({ { "do", "take" }, { "supply", "balloon" }, { "at", { 26, 25 } } });
		must({ { "do", "take" }, { "supply", "burner" }, { "at", { 34, 27 } } });
		must({ { "do", "tip" }, { "from", "chalk" }, { "to", "flask" }, { "species", "calcium_carbonate" }, { "all", true } });
		must({ { "do", "pour" }, { "from", "hydrochloric" }, { "to", "flask" }, { "ml", 40 } });
		must({ { "do", "attach" }, { "item", "balloon" }, { "to", "flask" } });
		must({ { "do", "heat" }, { "burner", "burner" }, { "vessel", "flask" } });
		must({ { "do", "valve" }, { "burner", "burner" }, { "to", 0.3 } });
		must({ { "do", "wait" }, { "seconds", 300 } }); // (the fizz fills the balloon: the lab's clock, not the screen's frames)
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
		}
		double gas = 0.0;
		for (const lab::ItemView &v : ui->lab().view().items) {
			if (v.kind == "balloon") {
				gas = std::max(gas, v.gas_ml);
			}
		}
		float x = 0.0f, y = 0.0f;
		REQUIRE(reach::locate(*ui, "item:burner", x, y));
		ui->pointer(x, y, false);
		for (int k = 0; k < 15; ++k) { // (a quarter second's rest: its card follows the pointer, Stage 779)
			ui->frame(1.0 / 60.0);
		}
		float kx = 0.0f, ky = 0.0f;
		REQUIRE_MESSAGE(ui->locate("knob:gas:burner@0", kx, ky), "the burner's card is up");
		ui->pointer(x + 1.0f, y, false); // (settled: every shape asked for once at this state)
		const int64_t before = ui->balloon_compares(), swept = ui->item_asks();
		for (int k = 0; k < 10; ++k) {
			ui->pointer(x + static_cast<float>(k & 1), y + 1.0f, false);
		}
		const int64_t compared = ui->balloon_compares() - before;
		std::fprintf(stderr, "[1647] lab bench, balloon %.0f mL, burner card up, ten pointer moves (hold of 1429: %d): compared %lld, items swept %lld\n", gas,
			legacy ? 1 : 0, static_cast<long long>(compared), static_cast<long long>(ui->item_asks() - swept));
		REQUIRE_MESSAGE(gas > 50.0, "a filled balloon: " << gas << " mL");
		return compared;
	};
	const int64_t fixed = moves(false), legacy = moves(true);
	CHECK(fixed == 0);
	CHECK_MESSAGE(legacy > 100, "the hold of Stage 1429 compared " << legacy << " times: the scenario does not reproduce the fault"); // (Watch: hundreds)
}

// (Stage 1647, the user played puzzle 35: "the frame rate was very low, especially moving, placing and joining things") its
// own moves at a person's pace, a pointer move and a frame each step: for each action, what the balloon's shape was asked,
// compared, and what the hit tests swept, as the fix leaves it and as Stage 1429's hold left it (a test switch). Counts only.
namespace {
struct Spent {
	std::string action;
	int64_t asks = 0, compares = 0, sweeps = 0;
};
std::vector<Spent> play_35(bool legacy) {
	std::string why;
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/data/puzzles/balloon_full.json");
	std::stringstream text;
	text << in.rdbuf();
	auto ui = lab::Ui::open(text.str(), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	ui->set_balloon_hold_legacy(legacy);
	std::vector<Spent> out;
	const auto act = [&](const std::string &name, const auto &gesture) {
		const int64_t a = ui->balloon_asks(), c = ui->balloon_compares(), i = ui->item_asks();
		gesture();
		for (int k = 0; k < 30; ++k) { // (half a second at 60 Hz, the pointer moving)
			ui->pointer(600.0f + static_cast<float>(k), 500.0f, false);
			ui->frame(1.0 / 60.0);
		}
		out.push_back({ name, ui->balloon_asks() - a, ui->balloon_compares() - c, ui->item_asks() - i });
	};
	std::string missed;
	const auto lands = [&](bool landed) { CHECK_MESSAGE(landed, "a gesture did not land: " << missed); };
	act("pour the acid into the flask", [&] { lands(lab::drag(*ui, "item:acid", "item:flask", missed)); });
	act("join the balloon to the flask", [&] { lands(lab::drag(*ui, "item:balloon", "item:flask", missed)); });
	act("tip the chalk into the flask", [&] { lands(lab::drag(*ui, "item:chalk", "item:flask", missed)); });
	act("the fizz fills the balloon (2 s)", [&] {
		for (int k = 0; k < 120; ++k) {
			ui->frame(1.0 / 60.0);
		}
	});
	float x = 0.0f, y = 0.0f;
	REQUIRE(reach::locate(*ui, "item:burner", x, y));
	{
		act("rest on the burner: its card up", [&] {
			ui->pointer(x, y, false);
			for (int k = 0; k < 15; ++k) {
				ui->frame(1.0 / 60.0);
			}
		});
	}
	return out;
}
} // namespace

TEST_CASE("balloon: puzzle 35 played action by action, the balloon's shape is compared no more than the hold of Stage 1429 did, counts logged (Stage 1647)") {
	const std::vector<Spent> now = play_35(false), before = play_35(true);
	REQUIRE(now.size() == before.size());
	int64_t compared_now = 0, compared_before = 0;
	for (size_t k = 0; k < now.size(); ++k) {
		MESSAGE(now[k].action << ": shape asked " << before[k].asks << " -> " << now[k].asks << " times, compared " << before[k].compares << " -> "
			<< now[k].compares << ", items swept by hit tests " << before[k].sweeps << " -> " << now[k].sweeps);
		std::fprintf(stderr, "[1647] %s: asked %lld -> %lld, compared %lld -> %lld, swept %lld -> %lld\n", now[k].action.c_str(), static_cast<long long>(before[k].asks),
			static_cast<long long>(now[k].asks), static_cast<long long>(before[k].compares), static_cast<long long>(now[k].compares), static_cast<long long>(before[k].sweeps),
			static_cast<long long>(now[k].sweeps));
		compared_now += now[k].compares;
		compared_before += before[k].compares;
	}
	CHECK(compared_now <= compared_before);
	CHECK(compared_now <= 4 * static_cast<int64_t>(now.size()) * 30); // (at most a compare or two a frame: the fill itself)
}
