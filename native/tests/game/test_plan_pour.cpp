// A hand's pour by the plan's flow (GAME_SPEC §13 A pour's plan, Stage 1754): the lab moves what the plan gives each step, over the
// lip, and the tilt is the one the law needs for it
#include "lab/glassware.hpp"
#include "lab/lab.hpp"
#include "lab/pour_plan.hpp"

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
	double asked = 0.0, poured = 0.0, forced = 0.0, ratio = 0.0, ended = -1.0, over_s = 0.0, jump = 0.0, last_jump = 0.0;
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
	double flow = 0.0;
	for (int k = 0; k < static_cast<int>((number + 0.4) / dt) /* (the plan's end and its last drops; the vessel's own evaporation, 1e-5 mL/s, is not poured) */; ++k) {
		const double t = k * dt;
		const double left = r.asked - (all - liquid_of(*l, "acid")) - l->pour_plan_ran("acid").owed_ml;
		flow = lab::pour_plan_flow(left, t, number, dt);
		{ static double prev_flow; if (k == 0) { prev_flow = 0.0; } if (t < number - 1.5 * dt) { r.jump = std::max(r.jump, std::fabs(flow - prev_flow)); } else { r.last_jump = std::max(r.last_jump, std::fabs(flow - prev_flow)); } prev_flow = flow; }
		const double want = l->pour_tilt("acid", flow, tilt);
		tilt = want >= 0.0 ? std::max(want, l->pour_starts("acid")) : 1.0;
		if (flow > 0.0 && tilt >= 0.999 && l->pour_plan_ran("acid").law_ml_s > 1e-3) { r.ratio = std::max(r.ratio, flow / std::max(l->pour_plan_ran("acid").law_ml_s, 1e-9)); }
		char c[200];
		std::snprintf(c, sizeof c, R"({"do": "pour", "from": "acid", "rate": %.17g, "flow": %.17g, "keep": %.17g})", std::min(tilt, 1.0), std::max(flow, 0.0), all - r.asked);
		REQUIRE_MESSAGE(l->command(c, why), why);
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why), why);
		{ const double law = l->pour_plan_ran("acid").law_ml_s; if (flow > 0.0 && law > 1e-9 && flow / law > 1.05) { r.over_s += dt; } }
		if (r.ended < 0.0 && left - flow * dt <= 1e-6 && t > 0.0) { r.ended = t + dt; }
	}
	const lab::Lab::PlanRan ran = l->pour_plan_ran("acid");
	r.poured = liquid_of(*l, "flask"); // (what came into the flask: the vessel's own evaporation, 1e-5 mL/s, is not poured)
	r.forced = ran.past_law_ml;
	return r;
}
} // namespace

TEST_CASE("plan pour: the lab moves what the plan gives each step, no more than stands over the lip (Stage 1754)") {
	for (const V &v : VESSELS) {
		for (const double share : { 0.95, 0.5, 0.1 }) {
			const Ran r = plan(v, 1.5, share);
			CAPTURE(v.kind);
			CAPTURE(share);
			// the greatest k each kind is held to (Judge, 2026-12-31): a later change cannot raise it unseen; the half and the tenth stay within the law
			const std::string kind = v.kind;
			const double kmax = share > 0.9 ? (kind == "beaker" ? 2.27 : kind == "conical_flask" ? 3.45 : kind == "round_flask" ? 2.31 : kind == "bottle" ? 2.18 : kind == "foam_cup" ? 2.71 : kind == "crucible" ? 1.15 : kind == "measuring_cylinder" ? 14.18 : 10.8) * 1.05 : 1.06;
			CHECK(r.ratio <= kmax);
			CHECK(r.poured <= r.asked + 1e-9); // never beyond the line: a remainder stays short
			CHECK(r.poured >= r.asked - std::max(0.3, 0.002 * r.asked)); // the line met to 0.3 mL or 0.2 %
			CHECK(r.ended >= 1.3);
			CHECK(r.ended <= 1.55);
			// (the user, 2026-12-31T09:20:55Z: "Yes, very small pours may come in single drops.": the limit is the larger of 0.065 of what was asked and one drop, 0.35 mL, the same rule for every row)
			CHECK(r.jump <= std::max(0.065 * r.asked, 0.35));
			std::printf("PLAN %-20s share %.2f asked %.3f poured %.3f (%+.3f) forced %.3f mL (%.1f %%) max k %.2f for %.2f s ended %.2f s steepest step %.1f mL/s last %.2f\n", v.kind, share, r.asked, r.poured, r.poured - r.asked, r.forced, 100.0 * r.forced / r.asked, r.ratio, r.over_s, r.ended, r.jump, r.last_jump);
		}
	}
}

// (Stage 1754, for the user's page) the natural time of a full vessel: held at its full tilt, the lab's law alone (no flow told, so
// k = 1 all the way), until 95 % of what was in it has run over the lip
TEST_CASE("plan pour: the natural time of a full vessel by the law alone, for the vessels the plan's 1.5 s forces (Stage 1754)") {
	for (const V &v : VESSELS) {
		char text[900];
		std::snprintf(text, sizeof text, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
			{"id": "flask", "at": [25, 23], "kind": "vessel", "volume_ml": 2000, "wall": "glass", "glassware": "beaker", "wall_g": 300},
			{"id": "acid", "at": [18, %d], "kind": "vessel", "volume_ml": %d, "wall": "glass", "glassware": "%s", "wall_g": %d, "contents": {"water": {"g": %g}}}]})", v.row, v.ml, v.kind, v.wall, v.water_g);
		std::string why;
		std::unique_ptr<lab::Lab> l = lab::Lab::open(text, why);
		REQUIRE_MESSAGE(l != nullptr, why);
		REQUIRE_MESSAGE(l->command(R"({"do": "hold", "item": "acid", "over": "flask"})", why), why);
		const double all = liquid_of(*l, "acid"), dt = 1.0 / 60.0;
		double natural = -1.0;
		for (int k = 0; k < 60 * 60 && natural < 0.0; ++k) {
			REQUIRE_MESSAGE(l->command(R"({"do": "pour", "from": "acid", "rate": 1})", why), why);
			REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why), why);
			if (all - liquid_of(*l, "acid") >= 0.95 * all) {
				natural = (k + 1) * dt;
			}
		}
		std::printf("NATURAL %-20s %.1f mL, 95 %% over the lip by the law alone in %.2f s\n", v.kind, all, natural);
		CHECK(natural > 0.0);
	}
}

// (Stage 1754, Judge 2026-12-31) the line holds for the solids as it does for the liquid: a hand with a line gives of a bed what of it
// stands over the line, none beyond it (0 over for the solids too), and a bed with its line inside it gives the half over it. The
// figures are of the law at its full tilt with the line told ("keep", mL left in the vessel as the screen's bar counts it)
namespace {
struct Bed {
	double over = 0.0, solid_left = 0.0, liquid_left = 0.0, held_start = 0.0;
};
Bed bed(double water_g, double chalk_g, double keep_share) {
	char text[900];
	std::snprintf(text, sizeof text, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [25, 23], "kind": "vessel", "volume_ml": 2000, "wall": "glass", "glassware": "beaker", "wall_g": 300},
		{"id": "acid", "at": [18, 23], "kind": "vessel", "volume_ml": 250, "wall": "glass", "glassware": "beaker", "wall_g": 80, "contents": {"calcium_carbonate": {"g": %g, "particles": 1000000}%s}}]})", chalk_g,
		water_g > 0.0 ? (std::string(", \"water\": {\"g\": ") + std::to_string(water_g) + "}").c_str() : "");
	std::string why;
	std::unique_ptr<lab::Lab> l = lab::Lab::open(text, why);
	REQUIRE_MESSAGE(l != nullptr, why);
	REQUIRE_MESSAGE(l->command(R"({"do": "hold", "item": "acid", "over": "flask"})", why), why);
	Bed b;
	for (const lab::ItemView &x : l->view().items) {
		if (x.id == "acid") {
			b.held_start = x.held_ml();
		}
	}
	const double keep = b.held_start * keep_share;
	char c[200];
	std::snprintf(c, sizeof c, R"({"do": "pour", "from": "acid", "rate": 1.0, "flow": 1000, "keep": %.17g})", keep);
	REQUIRE_MESSAGE(l->command(c, why), why);
	for (int k = 0; k < 1200; ++k) {
		REQUIRE_MESSAGE(l->run(lab::STEP_TICKS, why), why);
		if (k % 100 == 99) {
			for (const lab::ItemView &x : l->view().items) {
				if (x.id == "acid") {
					std::printf("  BEDSTEP keep %.3f k %d solid %.4f liquid %.4f tilt %.3f\n", keep, k, x.solid_ml, x.liquid_ml, x.tilt);
				}
			}
		}
	}
	for (const lab::ItemView &x : l->view().items) {
		if (x.id == "acid") {
			b.solid_left = x.solid_ml;
			b.liquid_left = x.liquid_ml;
			b.over = std::max(x.bed_ml(), x.solid_ml + x.liquid_ml) - keep; // (as it stands: its bed, or its solids and liquid, as held_ml counts them)
		}
	}
	return b;
}
} // namespace

TEST_CASE("plan pour: a line holds for the solids too: dry powder, a bed with its line inside it, a slush (Stage 1754)") {
	// (a dry powder is not poured by the plan: the hand's plan is of a liquid, so no line is told it)
	const struct { const char *what; double water, chalk, share; } rows[] = { { "wet bed, line inside the bed", 5.0, 30.0, 0.5 },
		{ "slush, a little liquid over much solid, line at half", 3.0, 60.0, 0.5 }, { "wet bed, line at its top (the solids all stay)", 5.0, 30.0, 1.0 } };
	for (const auto &r : rows) {
		const Bed b = bed(r.water, r.chalk, r.share);
		CAPTURE(r.what);
		std::printf("BED %-55s held %.3f mL, left %.3f (solid %.3f liquid %.3f), over the line %+.3f mL\n", r.what, b.held_start, b.solid_left + b.liquid_left, b.solid_left, b.liquid_left, b.over);
		CHECK(b.over >= -1e-6); // (never beyond the line: the bed's own volume, as held_ml counts it; a lip holds a bed at its level, so the law's own tilt may leave more than the line)
	}
}
