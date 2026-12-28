// A balloon's bursts (GAME_SPEC §13 "A balloon bursts", Stage 1430; docs/TDD_1430_BALLOON_BURSTS.md): by stretch at the
// law's own limit on its mouth, by heat through a rubber of its own (a patch the flame washes and the rest), found inside
// the step; a hole in slack rubber leaking by density; BB1; its picture's snap-back in screen frames. Limits were written before the
// numbers they hold were read, except those the TDD names as re-set from a law after (the slack balloon's 10.8 s, q1759 (a);
// the hole test's reference, Pack's word) and the one known wrong (slack_balloon_step_10x, q1788).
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
#include <iterator>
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
	double step_s = 0.0; // the longest step the lab took, in seconds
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
	o.most_steps = 1; // (one step at a time: its length is what `done` says)
	OverFlame out;
	int64_t longest = 0;
	for (int64_t ticks = 0; ticks < static_cast<int64_t>(seconds * 60.0) * lab::STEP_TICKS;) {
		int64_t done = 0;
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS * speed, why, o, &done), why);
		REQUIRE(!l->failed());
		REQUIRE(done > 0);
		ticks += done;
		longest = std::max(longest, done);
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
	out.step_s = static_cast<double>(longest) / (60.0 * static_cast<double>(lab::STEP_TICKS));
	out.burst_s = out.burst_s >= 0.0 ? out.burst_s - start : out.burst_s;
	out.holed_s = out.holed_s >= 0.0 ? out.holed_s - start : out.holed_s;
	return out;
}

struct HoleLoss {
	double first = 0.0, lost = 0.0, carried = 0.0;
};

// a slack balloon holed over the flame: its carbon dioxide's loss over its first 10 %, and what the orifice law carries of it summed
// step by step: with the kernel's mean-temperature convention (Pack's word) or the plain law (c = its own concentration)
HoleLoss hole_loss(bool kernel_mean) {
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
		carried += q * (before / (v.gas_ml * 1e-6)) * (kernel_mean ? t_in / t_mean : 1.0) * (clock_s(*l) - was_s);
		lost = first - gas_g(of(*l, "balloon"), "carbon_dioxide");
	}
	MESSAGE("its gas at " << of(*l, "balloon").celsius << " C, the room's " << l->view().room_celsius << " C");
	MESSAGE("hole " << of(*l, "balloon").hole_mm << " mm: " << lost << " g of " << first << " g lost in " << steps << " steps, the orifice's " << carried << " g");
	return HoleLoss{ first, lost, carried };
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
	// (the review's, independent of the generator) every mouth's burst volume against a free sphere of the same rubber at the same
	// law's limit: equibiaxial stretch l with I1 = 2 l^2 + 1 / l^4 = 3 + Jm, V = 4/3 pi (r0 l)^3 (r0 the rest radius). A mouth
	// clamps its neighbourhood, so the balloon stretches a little less than the free sphere: within 10 % under it, and not over
	// it by more than 1 % (the generator's straight line past its last solved shape)
	{
		double lo = 1.0, hi = 20.0; // 2 l^2 + l^-4 rises with l: bisected
		for (int k = 0; k < 80; ++k) {
			const double mid = 0.5 * (lo + hi);
			(2.0 * mid * mid + 1.0 / (mid * mid * mid * mid) < 3.0 + jm ? lo : hi) = mid;
		}
		const double r = j.at("rest").at("radius_cm").get<double>() * lo, sphere_ml = 4.0 / 3.0 * PI * r * r * r;
		for (const lab::balloon::Burst &b : lab::balloon::bursts()) {
			MESSAGE("mouth " << b.mouth_cm << " cm: " << b.burst_ml << " mL, " << b.burst_ml / sphere_ml << " of a free sphere's " << sphere_ml << " mL");
			CHECK(b.burst_ml >= 0.90 * sphere_ml);
			CHECK(b.burst_ml <= 1.01 * sphere_ml);
		}
	}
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

// (Stage 1430, the review) an empty balloon's gas cell holds nothing, so it has no temperature of its own: the view and the
// report read its rubber's, never absolute zero; on the benches that carry a balloon (the demo, the fizz, the lab, puzzle 35)
TEST_CASE("balloon burst: an empty or burst balloon reads its rubber's temperature, never absolute zero, on every bench that has one (Stage 1430)") {
	int bags_all = 0;
	for (const char *path : { "data/benches/demo.json", "data/benches/fizz.json", "data/benches/lab.json", "data/puzzles/balloon_full.json" }) {
		std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + path);
		REQUIRE_MESSAGE(static_cast<bool>(in), path);
		const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
		std::string why;
		auto l = lab::Lab::open(text, why);
		REQUIRE_MESSAGE(l != nullptr, path << ": " << why);
		REQUIRE_MESSAGE(l->advance(30, why), why);
		for (const lab::ItemView &v : l->view().items) {
			if (v.kind == "balloon") {
				++bags_all;
				MESSAGE(path << ": " << v.id << " at " << v.celsius << " C, holding " << v.gas_ml << " mL");
				CHECK(v.celsius > -50.0);
			}
		}
		const nlohmann::json report = nlohmann::json::parse(l->report());
		for (const nlohmann::json &item : report.at("items")) {
			if (item.at("kind") == "balloon") {
				CHECK(item.at("celsius").get<double>() > -50.0);
			}
		}
	}
	CHECK(bags_all >= 2);
}

// (Stage 1430, the review) two balloons popping in the same step: each torn edge made before any gas moves, each balloon holds
// no gas after (BB1 holds on every step), the edges closed by the next step
TEST_CASE("balloon burst: two balloons filled past their burst pop in the same step, each empty after it (Stage 1430)") {
	const double mol = lab::balloon::burst_ml(lab::balloon::neck_cm()) * 1.001 * 1e-6 * 101325.0 / (8.314462618 * 293.15);
	const std::string contents = R"({"nitrogen": {"mol": )" + std::to_string(mol) + "}}";
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "one", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [8, 7], "contents": )" + contents + R"(},
		{"id": "two", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [16, 7], "contents": )" + contents + "}]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	for (int k = 0; k < 20; ++k) {
		REQUIRE_MESSAGE(l->advance(1, why), why);
		REQUIRE(!l->failed());
	}
	for (const char *id : { "one", "two" }) {
		CHECK(of(*l, id).burst);
		CHECK(gas_g(of(*l, id)) == 0.0);
	}
}

// (Stage 1430, the review) a balloon with a hole melted in it holds nothing on a mouth: it is not attached
TEST_CASE("balloon burst: a holed balloon cannot be put on a flask (Stage 1430)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "lamp", "kind": "spirit_burner", "fuel_g": 30, "at": [4, 12]},
		{"id": "flask", "kind": "vessel", "glassware": "conical_flask", "volume_ml": 250, "wall": "glass", "wall_g": 80, "at": [2, 2]},
		{"id": "balloon", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [16, 7], "contents": )" + air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm())) + "}]}", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "balloon"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "light", "burner": "lamp"})", why), why);
	for (int k = 0; k < 20 && l->event_seconds("balloon", "holed") < 0.0; ++k) {
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS * 60, why), why);
	}
	REQUIRE(l->event_seconds("balloon", "holed") >= 0.0);
	REQUIRE_MESSAGE(l->command(R"({"do": "unheat", "burner": "lamp"})", why), why);
	CHECK_FALSE(l->command(R"({"do": "attach", "item": "balloon", "to": "flask"})", why));
	MESSAGE("refused: " << why);
	CHECK(why.find("hole") != std::string::npos);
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
		MESSAGE(speed << "x: burst at " << fast.burst_s << " s (1x's " << one.burst_s << "), its longest step " << fast.step_s << " s (the frame's " << speed / 60.0 << ")");
		CHECK(fast.burst_s >= 0.0);
		CHECK(std::abs(fast.burst_s - one.burst_s) <= std::max(fast.step_s, one.step_s)); // (the step actually taken)
	}
}

// (the user's word, q1759 (a), the Inbox, 2026-12-27) the plan's "holed within 5 s" was a guess written before reading: re-set
// from the law at 1.2 times the heat balance's own time. Slack rubber (half the rest volume) is 0.73 mm thick, its patch holds
// 0.42 g of latex against the taut one's 0.12 g; the heat balance gives 9.0 s, 1.2 times is 10.8 s. The same at 1x, 10x and
// 100x within one step.
TEST_CASE("balloon burst: a slack balloon of air over a spirit burner is holed within 10.8 s, not burst (Stage 1430, q1759 (a))") {
	const OverFlame slack = over_flame(air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm())), 1, 15.0, false);
	MESSAGE("slack: holed at " << slack.holed_s << " s, burst " << slack.burst_s << ", its patch at most " << slack.patch_most_c << " C");
	CHECK(slack.holed_s >= 0.0);
	CHECK(slack.holed_s <= 10.8);
	CHECK(slack.burst_s < 0.0);
}

TEST_CASE("balloon burst: a slack balloon holes at 100x within one step of its moment at 1x (Stage 1430, q1759 (a))") {
	const std::string slack_air = air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm()));
	const OverFlame slack = over_flame(slack_air, 1, 15.0, false);
	const OverFlame fast = over_flame(slack_air, 100, 15.0, false);
	MESSAGE("100x: holed at " << fast.holed_s << " s (1x's " << slack.holed_s << "), its longest step " << fast.step_s << " s");
	CHECK(fast.holed_s >= 0.0);
	CHECK(std::abs(fast.holed_s - slack.holed_s) <= std::max(fast.step_s, slack.step_s)); // (the step actually taken)
}

TEST_CASE("balloon burst: a slack balloon holes at 10x within one step of its moment at 1x (Stage 1430, q1759 (a))" * doctest::may_fail()) {
// KNOWN WRONG slack_balloon_step_10x (the user, 2026-12-27, q1788 (c)): the one-step limit stays exactly as written, and its
// row fails (doctest::may_fail: reported, the gate not red): slack holes 0.21 s (2.3 %) late at 10x (9.05 s at 1x, 9.26 s at
// 10x, 9.12 s at 100x): the lab's edges are set from a step's starting temperatures (Stage 101). Owner Pack. The taut
// balloon's row (above) holds at one step.
	const std::string slack_air = air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm()));
	const OverFlame slack = over_flame(slack_air, 1, 15.0, false);
	const OverFlame fast = over_flame(slack_air, 10, 15.0, false);
	MESSAGE("10x: holed at " << fast.holed_s << " s (1x's " << slack.holed_s << ")");
	CHECK(fast.holed_s >= 0.0);
	CHECK(std::abs(fast.holed_s - slack.holed_s) <= 10 / 60.0);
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
	const HoleLoss h = hole_loss(true);
	CHECK(h.lost >= 0.1 * h.first);
	CHECK(h.lost == doctest::Approx(h.carried).epsilon(0.05));
}

// (this case waits for the user's answer: the reference as first written, the orifice law with the balloon's own concentration and
// no mean-temperature factor, which the lab's gas leaves 10.5 % over; the case above, the reference at the kernel's convention, is the
// guard beside it; docs/TDD_1430_BALLOON_BURSTS.md "Waits for the user's answer")
TEST_CASE("balloon burst: a hole in slack rubber lets its carbon dioxide out at the plain orifice law's rate, as first written (Stage 1430)" * doctest::skip()) {
	const HoleLoss h = hole_loss(false);
	CHECK(h.lost >= 0.1 * h.first);
	CHECK(h.lost == doctest::Approx(h.carried).epsilon(0.05));
}

// (the review's: burst_balloons runs last in the step, after passes that book transfers: a pop then could connect nothing, its gas
// stayed and BB1 stopped the lab) a jug poured over a small cup onto the floor (follow_puddles books a transfer each step) while a
// taut balloon over a burner bursts: the pop waits for a step whose ledger is clear, the lab does not stop, the gas goes out
TEST_CASE("balloon burst: a balloon popping in a step that a pour onto the floor books still lets its gas out, the lab not stopped (Stage 1430)") {
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hob", "at": [4, 12], "kind": "burner", "celsius": 1927, "conductance": 0.25},
		{"id": "jug", "at": [20, 3], "kind": "vessel", "glassware": "beaker", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"water": {"g": 200}}},
		{"id": "cup", "at": [14, 3], "kind": "vessel", "glassware": "beaker", "volume_ml": 50, "wall": "glass", "wall_g": 30},
		{"id": "balloon", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [16, 7], "contents": )" + air_ml(500.0) + R"(}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "hob", "vessel": "balloon"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "hob", "to": 1})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "hold", "item": "jug", "over": "cup"})", why), why);
	REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "jug", "rate": 1.0})", why), why);
	lab::Lab::RunOptions o;
	for (int f = 0; f < 60 * 20 && l->event_seconds("balloon", "burst") < 0.0; ++f) {
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why, o), why);
		REQUIRE_MESSAGE(!l->failed(), "the lab stopped at " << clock_s(*l) << " s");
	}
	REQUIRE(l->event_seconds("balloon", "burst") >= 0.0);
	for (int f = 0; f < 60 * 3; ++f) {
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why, o), why);
		REQUIRE_MESSAGE(!l->failed(), "the lab stopped at " << clock_s(*l) << " s");
	}
	const lab::ItemView v = of(*l, "balloon");
	MESSAGE("3 s after it burst the balloon holds " << v.gas_ml << " mL");
	CHECK(v.gas_ml < 1.0);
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

// (Stage 1430, the review's mends) the rubber's patch is by exposure: a burner (a Bunsen, whose reach is set each step) under a taut
// balloon bursts it, and an oven (110 C, no flame to reach it: the whole balloon is its patch) warms it with no burst, and an empty
// balloon in it never reads absolute zero.
TEST_CASE("balloon burst: a burner under a taut balloon bursts it, an oven under it only warms it (Stage 1430)") {
	const auto under = [&](const std::string &heater, double seconds, bool &burst, double &gas_c) {
		std::string why;
		auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "hob", "at": [4, 12], )" + heater + R"(},
			{"id": "balloon", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [16, 7], "contents": )" + air_ml(500.0) + R"(}]})", why);
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "hob", "vessel": "balloon"})", why), why);
		l->command(R"({"do": "valve", "burner": "hob", "to": 1})", why); // (an oven has no valve to turn: refused, and already on)
		for (int s = 0; s < static_cast<int>(seconds) && l->event_seconds("balloon", "burst") < 0.0; ++s) {
			REQUIRE_MESSAGE(l->run(lab::STEP_TICKS * 60, why), why);
			REQUIRE(!l->failed());
		}
		burst = l->event_seconds("balloon", "burst") >= 0.0;
		gas_c = of(*l, "balloon").celsius;
	};
	bool burst = false;
	double gas_c = 0.0;
	under(R"("kind": "burner", "celsius": 1927, "conductance": 0.25)", 60.0, burst, gas_c);
	CHECK_MESSAGE(burst, "a burner burst it: " << burst);
	under(R"("kind": "oven", "celsius": 110, "conductance": 0.3)", 300.0, burst, gas_c);
	CHECK_FALSE(burst);
	CHECK_MESSAGE(gas_c > 50.0, "its gas warmed by the oven: " << gas_c << " C");
	// an empty balloon in the oven reads its rubber's temperature, wherever its latex is (all in the patch)
	std::string why;
	auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
		{"id": "hob", "at": [4, 12], "kind": "oven", "celsius": 110, "conductance": 0.3},
		{"id": "balloon", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [16, 7]}]})", why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "hob", "vessel": "balloon"})", why), why);
	REQUIRE_MESSAGE(l->run(lab::STEP_TICKS * 60, why), why);
	const lab::ItemView e = of(*l, "balloon");
	CHECK_MESSAGE(e.celsius > -50.0, "an empty balloon in an oven reads " << e.celsius << " C");
	for (const double c : e.rubber_c) {
		CHECK(c > -50.0);
	}
}

// a holed patch is gone: no heat goes into it, so the gas (and what it heats) does not go on warming past the hole
TEST_CASE("balloon burst: once holed, a slack balloon takes no more heat into its patch (Stage 1430)") {
	std::string why;
	auto l = lab::Lab::open(balloon_bench(air_ml(0.5 * lab::balloon::rest_ml(lab::balloon::neck_cm()))), why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE(l->command(R"({"do": "heat", "burner": "lamp", "vessel": "balloon"})", why));
	REQUIRE(l->command(R"({"do": "light", "burner": "lamp"})", why));
	lab::Lab::RunOptions o;
	for (int f = 0; f < 60 * 30 && l->event_seconds("balloon", "holed") < 0.0; ++f) {
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why, o), why);
	}
	REQUIRE(l->event_seconds("balloon", "holed") >= 0.0);
	const double at_hole = of(*l, "balloon").celsius;
	double rest_most = -1e9;
	for (int f = 0; f < 60 * 20; ++f) {
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why, o), why);
		const lab::ItemView v = of(*l, "balloon");
		rest_most = std::max(rest_most, v.rubber_c[0]);
	}
	const lab::ItemView v = of(*l, "balloon");
	MESSAGE("at the hole " << at_hole << " C; 20 s after " << v.celsius << " C, its rest of rubber at most " << rest_most << " C");
	CHECK(v.celsius <= at_hole + 1.0);
	CHECK(rest_most < lab::balloon::fail_kelvin() - 273.15);
}

// the moment found inside a step: a Bunsen's steps are not held to 1/60 s (a lit spirit burner's are), so the frame at 10x and
// 100x may be long steps (the guide chooses them, at most the frame's), and fail_rubbers' search places the burst where the
// short steps of 1x put it, within the 1x step and 2 % of the time
TEST_CASE("balloon burst: a taut balloon over a burner bursts where 1x puts it when its steps may be long (Stage 1430)") {
	struct Run {
		double burst_s = -1.0;
		int64_t longest_ticks = 0; // the longest step the lab took
	};
	const auto burst_at = [&](int speed) {
		std::string why;
		auto l = lab::Lab::open(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "hob", "at": [4, 12], "kind": "burner", "celsius": 1927, "conductance": 0.25},
			{"id": "balloon", "kind": "balloon", "wall": "latex", "wall_g": 2, "at": [16, 7], "contents": )" + air_ml(500.0) + R"(}]})", why);
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE_MESSAGE(l->command(R"({"do": "heat", "burner": "hob", "vessel": "balloon"})", why), why);
		REQUIRE_MESSAGE(l->command(R"({"do": "valve", "burner": "hob", "to": 1})", why), why);
		lab::Lab::RunOptions o;
		o.longest = lab::STEP_TICKS * speed;
		o.most_steps = 1; // (one step at a time: its length is what `done` says)
		Run out;
		for (int n = 0; n < 60 * 60 * 10 && l->event_seconds("balloon", "burst") < 0.0; ++n) {
			int64_t done = 0;
			REQUIRE_MESSAGE(l->run(lab::STEP_TICKS * speed, why, o, &done), why);
			out.longest_ticks = std::max(out.longest_ticks, done);
		}
		out.burst_s = l->event_seconds("balloon", "burst");
		return out;
	};
	const Run one = burst_at(1);
	REQUIRE(one.burst_s > 0.0);
	for (const int speed : { 10, 100 }) {
		const Run fast = burst_at(speed);
		const double step_s = static_cast<double>(fast.longest_ticks) / (60.0 * static_cast<double>(lab::STEP_TICKS));
		MESSAGE(speed << "x: burst at " << fast.burst_s << " s, 1x's " << one.burst_s << "; its longest step " << step_s << " s (1x's " << static_cast<double>(one.longest_ticks) / (60.0 * static_cast<double>(lab::STEP_TICKS)) << ")");
		CHECK(fast.burst_s > 0.0);
		MESSAGE(speed << "x: its longest step is " << static_cast<double>(fast.longest_ticks) / static_cast<double>(std::max<int64_t>(one.longest_ticks, 1)) << " of 1x's");
		CHECK(fast.longest_ticks >= 8 * one.longest_ticks); // (steps well over the limit (1x's step and 2 %): the search inside a step is what places the burst) // (reported, not held: the guide chooses the steps)
		// 1x's step and 2 % of the time, as before the steps were measured: a burst put at its step's end fails this
		CHECK(std::abs(fast.burst_s - one.burst_s) <= 0.02 * one.burst_s + 1.0 / 60.0);
	}
}

// a person's hand: the lamp carried onto the balloon, struck, and the balloon watched to its burst, at a person's pace
TEST_CASE("balloon burst: the hand carries a burner under a balloon, lights it, and the balloon bursts (Stage 1430)") {
	std::string why;
	auto ui = lab::Ui::open(balloon_bench(air_ml(500.0)), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	float x = 960.0f, y = 20.0f;
	const auto frames = [&](int n, bool down) {
		for (int k = 0; k < n; ++k) {
			ui->pointer(x, y, down);
			ui->frame(1.0 / 60.0);
		}
	};
	const auto glide = [&](const std::string &what, bool down) {
		std::vector<std::array<float, 2>> way;
		REQUIRE_MESSAGE(reach::way_to(*ui, what, x, y, down, way), "not on the screen: " << what);
		for (const auto &to : way) {
			const float from_x = x, from_y = y;
			for (int k = 1; k <= 45; ++k) {
				x = from_x + (to[0] - from_x) * static_cast<float>(k) / 45.0f;
				y = from_y + (to[1] - from_y) * static_cast<float>(k) / 45.0f;
				frames(1, down);
			}
		}
	};
	glide("item:lamp", false);
	frames(30, false);
	frames(6, true); // taken up
	glide("item:balloon", true);
	frames(6, true);
	frames(1, false); // let go over it
	frames(30, false);
	bool under = false;
	for (const lab::ItemView &v : ui->lab().view().items) {
		under = under || (v.id == "lamp" && v.place == "under");
	}
	REQUIRE_MESSAGE(under, "the lamp is not under the balloon: " << ui->message());
	glide("light:lamp", false);
	frames(30, false);
	frames(1, true);
	frames(6, true);
	frames(1, false);
	for (int f = 0; f < 60 * 20 && !of(ui->lab(), "balloon").burst; ++f) {
		frames(1, false);
	}
	CHECK(of(ui->lab(), "balloon").burst);
}

// (the review's: keyed by id and place, a balloon popped ON A MOUTH goes from "on" to "bench" in the step it bursts, and the first burst
// frame found no entry to snap back from: it was drawn torn at once) a balloon filled to its burst by a flask of malachite heated
// under it, at a person's pace at 600x: its picture snaps back over 3 screen frames
TEST_CASE("balloon burst: popped on a flask's mouth, its picture snaps back over 3 screen frames from where it was drawn whole (Stage 1430)") {
	// (the review's: keyed by id and place, a balloon popped ON A MOUTH goes from "on" to "bench" in the step it bursts, and the first
	// burst frame found no entry, or an older one of the bench's: it was drawn torn at once, or from a wrong size) malachite heated
	// under a balloon on a flask, at 600x; the balloon first in the cabinet, first on the bench, and filled, detached and put on again
	for (const int variant : { 0, 1, 2 }) {
		INFO("variant " << variant << (variant == 0 ? ": first in the cabinet" : variant == 1 ? ": first on the bench" : ": filled, detached to the bench, put on again"));
		std::string why;
		auto ui = lab::Ui::open(std::string(R"({"format": "chem-bench/2", "grid": [28, 15], "room": {"celsius": 20, "air_mol": 1000}, "items": [
			{"id": "flask", "at": [4, 8], "kind": "vessel", "volume_ml": 250, "wall": "glass", "wall_g": 100, "contents": {"malachite": {"g": 50, "particles": 25000000}}},
			{"id": "bag", )") + (variant != 0 ? R"("at": [14, 8], )" : "") + R"("kind": "balloon", "wall": "latex", "wall_g": 2},
			{"id": "flame", "kind": "burner", "celsius": 1927, "conductance": 0.25}]})",
				why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		ui->set_balloon_log(true);
		for (int f = 0; f < 3; ++f) {
			ui->frame(1.0 / 60.0); // (shown where it stands: the bench's entry)
		}
		const auto command = [&](const char *c) { REQUIRE_MESSAGE(ui->lab().command(c, why), why); };
		command(R"({"do": "heat", "burner": "flame", "vessel": "flask"})");
		command(R"({"do": "attach", "item": "bag", "to": "flask"})");
		command(R"({"do": "valve", "burner": "flame", "to": 1})");
		float sx = 0.0f, sy = 0.0f;
		REQUIRE(reach::locate(*ui, "speed:600", sx, sy));
		int seen = -1, n = 0;
		const auto frames = [&](int count) {
			for (int k = 0; k < count && (seen < 0 || n < seen + 10); ++k, ++n) {
				if (n == 1) {
					ui->pointer(sx, sy, true);
				}
				ui->frame(1.0 / 60.0);
				if (n == 1) {
					ui->pointer(sx, sy, false);
				}
				if (seen < 0 && of(ui->lab(), "bag").burst) {
					seen = n;
				}
			}
		};
		if (variant == 2) {
			frames(8); // (filled part way: the bench's entry holds this size, after it is put on again the mouth's holds a larger)
			REQUIRE(seen < 0);
			command(R"({"do": "detach", "item": "bag"})");
			frames(2);
			command(R"({"do": "attach", "item": "bag", "to": "flask"})");
		}
		frames(60 * 60);
		REQUIRE_MESSAGE(seen > 0, "the balloon did not burst in a minute of screen at 600x");
		// where it was drawn from: the largest it was drawn whole at on the mouth; the first burst frame is a third of the way
		double whole = 0.0, first = 0.0, torn = lab::balloon::torn_ml();
		int drawn = 0;
		for (const std::string &state : ui->balloon_states()) {
			double ml = 0.0;
			if (state.find(" place on gas ") != std::string::npos && std::sscanf(state.c_str() + state.find(" gas ") + 5, "%lf", &ml) == 1) {
				whole = std::max(whole, ml);
			} else if (state.find(" burst drawn ") != std::string::npos && std::sscanf(state.c_str() + state.find(" drawn ") + 7, "%lf", &ml) == 1) {
				first = std::max(first, ml);
				++drawn;
			}
		}
		MESSAGE("burst seen at frame " << seen << ", drawn whole up to " << whole << " mL, then as " << drawn << " sizes, the first " << first << " mL");
		REQUIRE(whole > torn);
		CHECK(drawn >= 3); // (torn at once: 1)
		CHECK(drawn <= 4);
		CHECK(first == doctest::Approx(lab::balloon::between_ml(whole, torn, 1.0 / 3.0)).epsilon(1e-3));
	}
}
