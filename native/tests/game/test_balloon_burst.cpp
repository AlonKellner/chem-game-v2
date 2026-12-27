// A balloon's bursts (GAME_SPEC §13 "A balloon bursts", Stage 1430; docs/TDD_1430_BALLOON_BURSTS.md): by stretch at the
// law's own limit on its mouth, by heat through a rubber of its own (a patch the flame washes and the rest), found inside
// the step; a hole in slack rubber leaking by density; BB1; its picture's snap-back in screen frames. Every limit here was
// written before the number it holds was read.
#include "lab/balloon.hpp"
#include "lab/balloon_solve.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/walls.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>
#include <nlohmann/json.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <memory>
#include <numbers>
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

double most_i1(const solve::Solved &s) {
	double most = 3.0;
	for (size_t k = 0; k < s.l1.size(); ++k) {
		const double a = s.l1[k], b = s.l2[k];
		most = std::max(most, a * a + b * b + 1.0 / (a * a * b * b));
	}
	return most;
}

lab::ItemView of(const lab::Lab &l, const std::string &id) {
	for (const lab::ItemView &i : l.view().items) {
		if (i.id == id) {
			return i;
		}
	}
	FAIL("no item " << id);
	return lab::ItemView{};
}

double clock_s(const lab::Lab &l) {
	return static_cast<double>(l.ticks()) / (60.0 * static_cast<double>(lab::STEP_TICKS));
}

double gas_g(const lab::ItemView &v, const std::string &species = "") {
	double g = 0.0;
	for (const lab::SubstanceView &s : v.contents) {
		g += s.phase == 'g' && (species.empty() || s.species == species) ? s.g : 0.0;
	}
	return g;
}

// a balloon standing on the bench, holding `contents`, a spirit burner beside it (`setup`: the bench's own commands)
std::string balloon_bench(const std::string &contents, const std::string &setup = "[]") {
	return R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "setup": )" + setup + R"(,
		"items": [
			{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [4, 12]},
			{"id": "balloon", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [16, 7], "contents": )" +
		contents + R"(}
		]})";
}

// air at 20 C for a volume, as the bench's contents
std::string air_ml(double ml) {
	const double mol = ml * 1e-6 * 101325.0 / (8.314462618 * 293.15);
	return R"({"nitrogen": {"mol": )" + std::to_string(0.79 * mol) + R"(}, "oxygen": {"mol": )" + std::to_string(0.21 * mol) + "}}";
}

struct OverFlame {
	double burst_s = -1.0, holed_s = -1.0, patch_most_c = -1e9, ran_s = 0.0;
	bool liquid = true; // its water stayed liquid
};

// the burner put under it and lit, the clock run at `speed` (a frame's span its longest step) for `seconds`, or till it
// bursts or is holed (`through`: the whole time)
OverFlame over_flame(const std::string &contents, int speed, double seconds, bool through) {
	std::string why;
	auto l = lab::Lab::open(balloon_bench(contents), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "balloon"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "light", "burner": "lamp"})", why), why);
	const double start = clock_s(*l);
	lab::Lab::RunOptions o;
	o.longest = lab::STEP_TICKS * speed;
	OverFlame out;
	for (int frame = 0; frame * speed < seconds * 60.0; ++frame) {
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS * speed, why, o), why);
		REQUIRE(!l->failed());
		const lab::ItemView v = of(*l, "balloon");
		REQUIRE(v.rubber_c.size() == 2);
		out.patch_most_c = std::max(out.patch_most_c, v.rubber_c[1]);
		out.liquid = out.liquid && v.liquid_ml > 0.0;
		out.burst_s = l->event_seconds("balloon", "burst");
		out.holed_s = l->event_seconds("balloon", "holed");
		out.ran_s = clock_s(*l) - start;
		if (!through && (out.burst_s >= 0.0 || out.holed_s >= 0.0)) {
			break;
		}
	}
	out.burst_s = out.burst_s >= 0.0 ? out.burst_s - start : out.burst_s;
	out.holed_s = out.holed_s >= 0.0 ? out.holed_s - start : out.holed_s;
	return out;
}

} // namespace

TEST_CASE("balloon burst: by stretch at the law's own limit on each mouth, short of a latex film's break (Stage 1430)") {
	// limits: on each mouth its burst past the most its simulated family reaches, that family's most stretched point short
	// of the law's limit (3 + Jm); on the 1 cm mouth the burst found again here, the family walked and its last four shapes'
	// line in I1 carried to the limit, within 0.5 % of the stored one
	const nlohmann::json j = repo_json("data/balloon.json");
	const double jm = j.at("rubber").at("jm").get<double>();
	for (const lab::balloon::Burst &b : lab::balloon::bursts()) {
		MESSAGE("mouth " << b.mouth_cm << " cm: bursts at " << b.burst_ml << " mL; its family reaches " << b.most_ml << " mL, I1 " << b.reached_i1 << " of " << 3.0 + jm);
		CHECK(b.burst_ml > b.most_ml);
		CHECK(b.reached_i1 < 3.0 + jm);
		CHECK(lab::balloon::burst_ml(b.mouth_cm) == b.burst_ml);
	}
	const solve::Rubber rubber{ j.at("rubber").at("c1_pa").get<double>(), j.at("rubber").at("c2_pa").get<double>(), jm };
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
	std::vector<solve::Solved> last;
	for (solve::Solved at = s; at.ml < 4000.0 * 1.02;) {
		const solve::Solved t = solve::settle(rubber, rest, 1.0, at.ml * 1.02, at);
		if (!t.ok) {
			break;
		}
		last.push_back(at = t);
		if (last.size() > 4) {
			last.erase(last.begin());
		}
	}
	REQUIRE(last.size() == 4);
	double n = 0.0, sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
	for (const solve::Solved &x : last) {
		n += 1.0, sx += most_i1(x), sy += x.ml, sxx += most_i1(x) * most_i1(x), sxy += most_i1(x) * x.ml;
	}
	const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx), here = (sy - slope * sx) / n + slope * (3.0 + jm);
	// (beside it: the same last shape scaled as a sphere would be, V as I1^3/2, for the TDD)
	MESSAGE("1 cm mouth: found here " << here << " mL, stored " << lab::balloon::burst_ml(1.0) << " mL; a sphere's scaling of its last shape " << last.back().ml * std::pow((3.0 + jm) / most_i1(last.back()), 1.5) << " mL");
	CHECK(lab::balloon::burst_ml(1.0) == doctest::Approx(here).epsilon(0.005));
	// a latex film's break (Chang-In et al. 2026: 1153 % in uniaxial tension, ASTM D412 type C) lies past the law's limit:
	// stretch 12.53, I1 = l^2 + 2 / l
	const double l = 1.0 + j.at("film").at("break_pct").get<double>() / 100.0;
	CHECK(l * l + 2.0 / l > 3.0 + jm);
	CHECK(j.at("film").at("strength_mpa").get<double>() == 22.13);
	CHECK(lab::balloon::fail_kelvin() == doctest::Approx(357.75 + 273.15));
}

TEST_CASE("balloon burst: filled past its burst on its mouth, it bursts in that step, its gas the room's, and none comes back (Stage 1430)") {
	// limits: a balloon of nitrogen at 0.1 % past its burst bursts in its first step and holds no gas from then on (100 steps
	// more); one at 0.1 % under it does not burst in 100 steps
	for (const double past : { 1.001, 0.999 }) {
		const double ml = lab::balloon::burst_ml(lab::balloon::neck_cm()) * past;
		const double mol = ml * 1e-6 * 101325.0 / (8.314462618 * 293.15);
		std::string why;
		auto l = lab::Lab::open(balloon_bench(R"({"nitrogen": {"mol": )" + std::to_string(mol) + "}}"), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE_MESSAGE(l->advance(1, why), why);
		const bool burst = of(*l, "balloon").burst;
		MESSAGE((past > 1.0 ? "past" : "under") << " its burst (" << ml << " mL): burst " << burst << ", holding " << of(*l, "balloon").gas_ml << " mL");
		CHECK(burst == (past > 1.0));
		for (int k = 0; k < 100; ++k) {
			REQUIRE_MESSAGE(l->advance(1, why), why); // (BB1 checked on every step)
			REQUIRE(!l->failed());
			if (burst) {
				REQUIRE(gas_g(of(*l, "balloon")) == 0.0);
			}
		}
		CHECK(of(*l, "balloon").burst == (past > 1.0));
		CHECK(of(*l, "balloon").capacity_ml == doctest::Approx(lab::balloon::burst_ml(lab::balloon::neck_cm())));
	}
}

// (docs/DATA_SOURCES.md "A balloon bursts (Stage 1430)") the film's numbers held to their sources at the sources' own conditions:
// Chang-In et al. 2026 (ASTM D412 type C, 500 mm/min: 22.13 MPa, 1153 %; thermogravimetry at 10 K/min: onset 357.75 C) and
// The Engineering ToolBox's 0.13 W/m K for natural rubber.
TEST_CASE("sources: a balloon's rubber is held to its sources at their own conditions (Stage 1430)") {
	const nlohmann::json film = repo_json("data/balloon.json").at("film");
	CHECK(film.at("break_pct").get<double>() == doctest::Approx(1153.0));
	CHECK(film.at("strength_mpa").get<double>() == doctest::Approx(22.13));
	CHECK(film.at("fail_c").get<double>() == doctest::Approx(357.75));
	CHECK(lab::balloon::fail_kelvin() == doctest::Approx(357.75 + 273.15));
	const nlohmann::json species = repo_json("data/species.json");
	double k = 0.0;
	for (const nlohmann::json &sp : species.at("species")) {
		if (sp.at("id") == "latex") {
			k = sp.at("conductivity").get<double>();
		}
	}
	CHECK(k == doctest::Approx(0.13));
}

TEST_CASE("balloon burst: BB1 catches a burst balloon that still holds a quantum of gas (Stage 1430)") {
	using lab::balloon::BurstRow;
	CHECK(lab::balloon::check_BB1({ BurstRow{ "a", true, 0 }, BurstRow{ "b", false, 900 } }).empty());
	CHECK(lab::balloon::check_BB1({ BurstRow{ "b", false, 5 } }).empty()); // (bursting in this step: its gas leaves after it)
	const std::string caught = lab::balloon::check_BB1({ BurstRow{ "a", true, 0 }, BurstRow{ "c", true, 1 } });
	CHECK(caught.find("BB1") == 0);
	CHECK(caught.find("c ") != std::string::npos);
}

TEST_CASE("balloon burst: a bench's capacity and loss for a balloon are warned of and ignored (Stage 1430)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20},
		"items": [{"id": "bag", "kind": "balloon", "wall": "latex", "wall_g": 2, "loss": 0.5, "capacity_ml": 300, "at": [16, 7]}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	bool warned = false;
	for (const lab::Notice &n : l->view().notices) {
		warned = warned || (n.says.find("capacity_ml") != std::string::npos && n.says.find("loss") != std::string::npos);
	}
	CHECK(warned);
	CHECK(of(*l, "bag").capacity_ml == doctest::Approx(lab::balloon::burst_ml(lab::balloon::neck_cm())));
}

TEST_CASE("balloon burst: a taut balloon of air over a spirit burner bursts within 5 s, at the same moment at 1x, 10x and 100x within one step (Stage 1430)") {
	const OverFlame one = over_flame(air_ml(500.0), 1, 10.0, false);
	MESSAGE("1x: burst at " << one.burst_s << " s, holed " << one.holed_s << ", its patch at most " << one.patch_most_c << " C");
	CHECK(one.burst_s >= 0.0);
	CHECK(one.burst_s <= 5.0);
	CHECK(one.holed_s < 0.0);
	for (const int speed : { 10, 100 }) {
		const OverFlame fast = over_flame(air_ml(500.0), speed, 10.0, false);
		MESSAGE(speed << "x: burst at " << fast.burst_s << " s (1x's " << one.burst_s << ", a step " << speed / 60.0 << " s)");
		CHECK(fast.burst_s >= 0.0);
		CHECK(std::abs(fast.burst_s - one.burst_s) <= speed / 60.0);
	}
}

// (the user's word, q1759 (a), the Inbox, 2026-12-27) the plan's "holed within 5 s" was a guess written before reading: re-set
// from the law at 1.2 times the heat balance's own time. Slack rubber (half the rest volume) is 0.73 mm thick, its patch holds
// 0.42 g of latex against the taut one's 0.12 g; the heat balance gives 9.0 s, 1.2 times is 10.8 s. The same at 1x, 10x and
// 100x within one step.
TEST_CASE("balloon burst: a slack balloon of air over a spirit burner is holed within 10.8 s, not burst, at 1x, 10x and 100x within one step (Stage 1430, q1759 (a))") {
	const std::string slack_air = air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm()));
	const OverFlame slack = over_flame(slack_air, 1, 15.0, false);
	MESSAGE("slack: holed at " << slack.holed_s << " s, burst " << slack.burst_s << ", its patch at most " << slack.patch_most_c << " C");
	CHECK(slack.holed_s >= 0.0);
	CHECK(slack.holed_s <= 10.8);
	CHECK(slack.burst_s < 0.0);
	for (const int speed : { 10, 100 }) {
		const OverFlame fast = over_flame(slack_air, speed, 15.0, false);
		MESSAGE(speed << "x: holed at " << fast.holed_s << " s (1x's " << slack.holed_s << ")");
		CHECK(fast.holed_s >= 0.0);
		CHECK(std::abs(fast.holed_s - slack.holed_s) <= speed / 60.0);
	}
}

// (q1759 (a)) model-independent: the heat to the melting patch is the flame's, so the time to hole goes by the patch's latex,
// 0.42 g slack against 0.12 g taut = 3.5. The heat balance has a fixed part that does not go by the latex (the flame's first
// seconds warming the flask's wall and the gas, the patch's own conduction), so the ratio of times is under the ratio of
// latex and over its share: measured 9.0 / 3.1 = 2.9. Held to 2.4 .. 3.5 (a time ratio over the latex ratio would mean heat
// that no patch took).
TEST_CASE("balloon burst: a slack balloon holes later than a taut one by about the ratio of their patches latex (Stage 1430, q1759 (a))") {
	const OverFlame taut = over_flame(air_ml(500.0), 1, 10.0, false);
	const OverFlame slack = over_flame(air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm())), 1, 15.0, false);
	REQUIRE(taut.burst_s > 0.0);
	REQUIRE(slack.holed_s > 0.0);
	const double ratio = slack.holed_s / taut.burst_s, latex_ratio = 0.42 / 0.12;
	MESSAGE("slack " << slack.holed_s << " s over taut " << taut.burst_s << " s = " << ratio << " (the patches' latex " << latex_ratio << ")");
	CHECK(ratio >= 2.4);
	CHECK(ratio <= latex_ratio);
}

TEST_CASE("balloon burst: a balloon of water over a spirit burner survives 120 s, its wet patch never past 110 C, at 1x, 10x and 100x (Stage 1430)") {
	for (const int speed : { 1, 10, 100 }) {
		const OverFlame wet = over_flame(R"({"water": {"g": 200}, "nitrogen": {"mol": 0.0033}, "oxygen": {"mol": 0.0009}})", speed, 120.0, true);
		MESSAGE(speed << "x: over " << wet.ran_s << " s its patch at most " << wet.patch_most_c << " C; burst " << wet.burst_s << ", holed " << wet.holed_s << ", liquid " << wet.liquid);
		CHECK(wet.burst_s < 0.0);
		CHECK(wet.holed_s < 0.0);
		CHECK(wet.liquid);
		CHECK(wet.patch_most_c < 110.0);
	}
}

TEST_CASE("balloon burst: a hole in slack rubber lets its carbon dioxide out at the orifice's rate by density (Stage 1430)") {
	// limits: holed over the flame, its carbon dioxide's loss over its first 10 % within 5 % of what the turned opening's
	// exchange (walls::exchange_flow_turned: the hole's diameter, the rubber's thickness, its gas's density and the room's air's,
	// facing down) carries of it, summed step by step. (Corrected before landing, the limit unchanged: the reference is the
	// orifice law at the kernel's convention, Pack's word 2026-12-27: a volume crosses each way carrying c = p / (R t), t and
	// p the two cells' means as the step began, sim.cpp 3103-3104, Stages 50, 101 and 111. The slack balloon is at the
	// room's pressure, its rubber's not fed to the kernel, so its carbon dioxide's share times that c is its own
	// concentration times its temperature over the mean.)
	const double ml = 0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm());
	const double mol = ml * 1e-6 * 101325.0 / (8.314462618 * 293.15);
	std::string why;
	auto l = lab::Lab::open(balloon_bench(R"({"carbon_dioxide": {"mol": )" + std::to_string(mol) + "}}"), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "balloon"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "light", "burner": "lamp"})", why), why);
	for (int k = 0; k < 600 && of(*l, "balloon").hole_mm == 0.0; ++k) {
		REQUIRE_MESSAGE(l->advance(1, why), why);
	}
	REQUIRE(of(*l, "balloon").hole_mm > 0.0);
	const double first = gas_g(of(*l, "balloon"), "carbon_dioxide");
	double lost = 0.0, carried = 0.0;
	int steps = 0;
	for (; steps < 60 * 600 && lost < 0.1 * first; ++steps) {
		const lab::ItemView v = of(*l, "balloon");
		const lab::balloon::Profile p = lab::balloon::profile(v.gas_ml + v.condensed_ml, lab::balloon::neck_cm());
		double area = 0.0;
		for (size_t k = 0; k + 1 < p.points.size(); ++k) {
			area += PI * (p.points[k].r + p.points[k + 1].r) * std::hypot(p.points[k + 1].r - p.points[k].r, p.points[k + 1].y - p.points[k].y);
		}
		const double thick_m = lab::balloon::rubber_cm3(v.wall_g) / area * 1e-2;
		const double rho = gas_g(v) * 1e-3 / (v.gas_ml * 1e-6), rho_room = l->view().air_kg_m3;
		const double q = lab::walls::exchange_flow_turned(v.hole_mm * 1e-3, thick_m, rho, rho_room, PI);
		const double before = gas_g(v, "carbon_dioxide");
		const double was_s = clock_s(*l);
		const double t_in = v.celsius + 273.15, t_mean = 0.5 * (t_in + l->view().room_celsius + 273.15);
		REQUIRE_MESSAGE(l->advance(1, why), why);
		carried += q * (before / (v.gas_ml * 1e-6)) * (t_in / t_mean) * (clock_s(*l) - was_s);
		lost = first - gas_g(of(*l, "balloon"), "carbon_dioxide");
	}
	MESSAGE("its gas at " << of(*l, "balloon").celsius << " C, the room's " << l->view().room_celsius << " C");
	MESSAGE("hole " << of(*l, "balloon").hole_mm << " mm: " << lost << " g of " << first << " g lost in " << steps << " steps, the orifice's " << carried << " g");
	CHECK(lost >= 0.1 * first);
	CHECK(lost == doctest::Approx(carried).epsilon(0.05));
}

TEST_CASE("balloon burst: popped over a flame frame by frame at a person's pace, its picture snaps back over 3 screen frames, at 1x and 600x (Stage 1430)") {
	// limits: from the first frame the screen shows it burst, the torn shape drawn on the 3rd frame and every frame after;
	// each of those frames moves its box by no more than 0.5 of the whole move (width, height and place), toward the torn
	// shape; the same 3 frames at 1x and at 600x
	for (const int speed : { 1, 600 }) {
		std::string why;
		auto ui = lab::Ui::open(balloon_bench(air_ml(500.0), R"([{"do": "heat", "burner": "lamp", "vessel": "balloon"}, {"do": "light", "burner": "lamp"}])"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		const auto box = [&](float b[4]) {
			for (const lab::a11y::Element &e : ui->elements()) {
				if (e.name == "item:balloon") {
					b[0] = e.x, b[1] = e.y, b[2] = e.w, b[3] = e.h;
					return true;
				}
			}
			return false;
		};
		// (a frame drawn whole at 1x first, as a person sees it before choosing 600x: at 600x the frame of the click may
		// hold the pop, its 10 s of the lab)
		std::vector<std::array<float, 4>> boxes;
		ui->frame(1.0 / 60.0);
		{
			float b[4] = {};
			REQUIRE(box(b));
			REQUIRE_FALSE(of(ui->lab(), "balloon").burst);
			boxes.push_back({ b[0], b[1], b[2], b[3] });
		}
		int seen = -1;
		float sx = 0.0f, sy = 0.0f;
		REQUIRE(reach::locate(*ui, "speed:" + std::to_string(speed), sx, sy));
		for (int f = 1; f < 60 * 20 && (seen < 0 || f < seen + 10); ++f) {
			if (f == 1 && speed != 1) {
				ui->pointer(sx, sy, true);
			}
			ui->frame(1.0 / 60.0);
			if (f == 1 && speed != 1) {
				ui->pointer(sx, sy, false);
			}
			float b[4] = {};
			REQUIRE(box(b));
			boxes.push_back({ b[0], b[1], b[2], b[3] });
			if (seen < 0 && of(ui->lab(), "balloon").burst) {
				seen = f;
			}
		}
		REQUIRE(seen > 0);
		const std::array<float, 4> &from = boxes[static_cast<size_t>(seen - 1)], &to = boxes.back();
		int moved = 0;
		for (size_t f = static_cast<size_t>(seen); f < boxes.size(); ++f) {
			for (int k = 0; k < 4; ++k) {
				const float whole = std::abs(to[k] - from[k]), step = std::abs(boxes[f][k] - boxes[f - 1][k]);
				CHECK_MESSAGE(step <= 0.5f * whole + 0.01f, speed << "x frame " << f - seen << " coordinate " << k << ": " << step << " of " << whole);
				CHECK((to[k] - boxes[f][k]) * (to[k] - from[k]) >= -0.01f); // (toward it)
			}
			moved += boxes[f] != boxes[f - 1] ? 1 : 0;
			if (f >= static_cast<size_t>(seen) + 2) {
				CHECK(boxes[f] == to);
			}
		}
		MESSAGE(speed << "x: burst seen at frame " << seen << ", box " << from[2] << " x " << from[3] << " px to " << to[2] << " x " << to[3] << " px over " << moved << " frames");
		CHECK(moved == 3);
	}
}

// DIAG-1430 (temporary)
TEST_CASE("zzdiag balloon holed time by speed") {
	const std::string slack_air = air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm()));
	for (const int speed : { 1, 2, 3, 5, 10, 20, 50, 100 }) {
		std::string why;
		auto l = lab::Lab::open(balloon_bench(slack_air), why);
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "balloon"})", why));
		REQUIRE(l->command(R"({"do": "light", "burner": "lamp"})", why));
		const double start = clock_s(*l);
		lab::Lab::RunOptions o;
		o.longest = lab::STEP_TICKS * speed;
		int64_t steps0 = l->step();
		double holed = -1.0, share_at_1 = -1.0;
		for (int frame = 0; frame * speed < 15.0 * 60.0 && holed < 0.0; ++frame) {
			REQUIRE(l->run(lab::STEP_TICKS * speed, why, o));
			const lab::ItemView v = of(*l, "balloon");
			if (frame == 0 || frame * speed < 60) {
				MESSAGE("speed " << speed << " frame " << frame << " t " << clock_s(*l) - start << " rubber_c " << v.rubber_c[0] << " " << v.rubber_c[1] << " steps " << l->step() - steps0);
			}
			holed = l->event_seconds("balloon", "holed");
		}
		MESSAGE("SPEED " << speed << ": holed at " << holed - start << " s, " << l->step() - steps0 << " steps, ran " << clock_s(*l) - start << " s");
	}
}
