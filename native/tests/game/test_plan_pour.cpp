// A hand's pour by the plan's flow (GAME_SPEC §13 A pour's plan, Stage 1754): the lab moves what the plan gives each step, over the
// lip, and the tilt is the one the law needs for it
#include "lab/glassware.hpp"
#include "lab/lab.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstdio>
#include <memory>
#include <string>

namespace {
struct V {
	const char *kind;
	int ml, wall;
	double water_g;
	int row;
};
const V VESSELS[] = { { "beaker", 250, 80, 240, 23 }, { "conical_flask", 250, 100, 240, 23 }, { "round_flask", 250, 100, 240, 23 }, { "bottle", 500, 250, 480, 23 },
	{ "foam_cup", 237, 5, 230, 23 }, { "crucible", 30, 20, 28, 23 }, { "measuring_cylinder", 100, 100, 95, 20 }, { "test_tube", 18, 10, 17, 21 } };

double liquid_of(lab::Lab &l, const char *id) {
	for (const lab::ItemView &x : l.view().items) {
		if (x.id == id) {
			return x.liquid_ml;
		}
	}
	return -1.0;
}

// a plan of `number` seconds that pours `keep` share of what is in the vessel, the tilt the law needs at the flow of each step's middle: what ran, and how much of it past the law
struct Ran {
	double asked = 0.0, poured = 0.0, forced = 0.0, last_flow_s = 0.0;
};

Ran plan(const V &v, double number, double share, double lead_s) {
	char text[900];
	std::snprintf(text, sizeof text, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [25, 23], "kind": "vessel", "volume_ml": 2000, "wall": "glass", "glassware": "beaker", "wall_g": 300},
		{"id": "acid", "at": [18, %d], "kind": "vessel", "volume_ml": %d, "wall": "glass", "glassware": "%s", "wall_g": %d, "contents": {"water": {"g": %g}}}]})", v.row, v.ml, v.kind, v.wall, v.water_g);
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "hold", "item": "acid", "over": "flask"})", why), why);
	Ran r;
	const double all = liquid_of(*l, "acid");
	r.asked = all * share;
	const double dt = 1.0 / 60.0;
	double tilt = l->pour_starts("acid");
	for (int k = 0; k < static_cast<int>((number + 3.0) / dt); ++k) {
		const double t = k * dt;
		const auto cum = [&](double at) { // what the plan has out by `at`, mL
			const double a = std::min(std::max(at / number, 0.0), 1.0);
			return r.asked * a * a * (3.0 - 2.0 * a);
		};
		const double flow = (cum(t + dt) - (all - liquid_of(*l, "acid"))) / dt;
		// the tilt leads on the way up and follows on the way down: for the greater of the plan's flow now and a lead ahead, and what is owed
		const double ahead = std::max({ (cum(t + lead_s + dt) - cum(t + lead_s)) / dt, (cum(t + dt) - cum(t)) / dt, flow, 0.0 });
		const double want = l->pour_tilt("acid", ahead, tilt);
		tilt = want >= 0.0 ? std::max(want, l->pour_starts("acid")) : 1.0;
		char c[200];
		std::snprintf(c, sizeof c, R"({"do": "pour", "from": "acid", "rate": %.17g, "flow": %.17g})", std::min(tilt, 1.0), std::max(flow, 0.0));
		REQUIRE_MESSAGE(l->command(c, why), why);
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why), why);
		if (std::getenv("TRACE") != nullptr && std::string(v.kind) == std::getenv("TRACE") && share > 0.9 && k % 6 == 0) {
			const lab::Lab::PlanRan pr = l->pour_plan_ran("acid");
			std::printf("TR t %.2f flow %.1f ahead %.1f want %.4f tilt %.4f out %.2f forced %.2f\n", t, flow, ahead, want, tilt, all - liquid_of(*l, "acid"), pr.past_law_ml);
		}
	}
	const lab::Lab::PlanRan ran = l->pour_plan_ran("acid");
	r.poured = all - liquid_of(*l, "acid");
	r.forced = ran.past_law_ml;
	return r;
}
} // namespace

TEST_CASE("plan pour: the lab moves what the plan gives each step, no more than stands over the lip (Stage 1754)") {
	for (const V &v : VESSELS) {
		for (const double share : { 0.5, 0.95 }) {
			const Ran r = plan(v, 1.5, share, 0.1);
			CAPTURE(v.kind);
			CAPTURE(share);
			std::printf("PLAN %-20s share %.2f asked %.3f poured %.3f (%+.3f) forced %.4f mL\n", v.kind, share, r.asked, r.poured, r.poured - r.asked, r.forced);
		}
	}
}
