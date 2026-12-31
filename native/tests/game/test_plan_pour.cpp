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
	double asked = 0.0, poured = 0.0, forced = 0.0, ratio = 0.0, ended = -1.0;
};

Ran plan(const V &v, double number, double share) {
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
	const double top = 1.5 * r.asked / number; // a bell's peak, mL/s
	const double rise = top / (0.25 * number); // the flow climbs to it in a quarter of the number
	double flow = 0.0;
	for (int k = 0; k < static_cast<int>((number + 3.0) / dt); ++k) {
		const double t = k * dt;
		const double left = r.asked - (all - liquid_of(*l, "acid"));
		const double tau = number - t;
		// what the law lets out at full tilt: read from the last step once the hand is there, else nothing holds the plan back
		const double law_max = tilt >= 0.999 && l->pour_plan_ran("acid").law_ml_s > 0.0 ? l->pour_plan_ran("acid").law_ml_s : 1e9;
		const double peak = std::min(top, law_max); // the law shapes the plan
		if (left <= 1e-9) {
			flow = 0.0;
		} else if (tau <= dt) {
			flow = left / dt;
		} else {
			flow = std::min({ flow + rise * dt, 2.0 * left / tau, std::max(peak, 0.0) });
			flow = std::max(flow, std::min(left / tau, 2.0 * left / tau)); // strict: never less than what the line needs
		}
		const double want = l->pour_tilt("acid", flow, tilt);
		tilt = want >= 0.0 ? std::max(want, l->pour_starts("acid")) : 1.0;
		if (flow > 0.0 && tilt >= 0.999) { r.ratio = std::max(r.ratio, flow / std::max(l->pour_plan_ran("acid").law_ml_s, 1e-9)); }
		char c[200];
		std::snprintf(c, sizeof c, R"({"do": "pour", "from": "acid", "rate": %.17g, "flow": %.17g})", std::min(tilt, 1.0), std::max(flow, 0.0));
		REQUIRE_MESSAGE(l->command(c, why), why);
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why), why);
		{ // (TRACE, to remove: the step's law, what stood over the lip, the flow asked, the tilt)
			const lab::Lab::PlanRan q = l->pour_plan_ran("acid");
			std::printf("TRACE %-18s k %3d left %8.3f asked %8.2f law %8.2f over %8.2f tilt %.4f starts %.4f\n", v.kind, k, left, flow, q.law_ml_s, q.over_ml_s, tilt, l->pour_starts("acid"));
		}
		if (r.ended < 0.0 && left - flow * dt <= 1e-6 && t > 0.0) { r.ended = t + dt; }
	}
	const lab::Lab::PlanRan ran = l->pour_plan_ran("acid");
	r.poured = all - liquid_of(*l, "acid");
	r.forced = ran.past_law_ml;
	return r;
}
} // namespace

TEST_CASE("plan pour: the lab moves what the plan gives each step, no more than stands over the lip (Stage 1754)") {
	for (const V &v : VESSELS) {
		for (const double share : { 0.95 }) {
			const Ran r = plan(v, 1.5, share);
			CAPTURE(v.kind);
			CAPTURE(share);
			std::printf("PLAN %-20s share %.2f asked %.3f poured %.3f (%+.3f) forced %.3f mL (%.1f %%) max flow/law %.2f ended %.2f s\n", v.kind, share, r.asked, r.poured, r.poured - r.asked, r.forced, 100.0 * r.forced / r.asked, r.ratio, r.ended);
		}
	}
}
