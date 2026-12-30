// PROBE (Stage 1754, never lands): how far over its line a hand's pour runs, by vessel, fill, line and frame rate, on main
#include "lab/glassware.hpp"
#include "lab/hand.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <string>
#include <vector>

namespace {
struct V { const char *kind; int ml; int wall; int row; };
const V VS[] = { { "beaker", 250, 80, 23 }, { "conical_flask", 250, 100, 23 }, { "round_flask", 250, 100, 23 }, { "bottle", 500, 250, 23 },
	{ "crucible", 30, 20, 23 }, { "foam_cup", 237, 5, 23 }, { "measuring_cylinder", 100, 100, 20 }, { "test_tube", 18, 10, 21 } };

double liquid_of(lab::Ui &ui, const char *id) {
	for (const lab::ItemView &x : ui.lab().view().items) {
		if (x.id == id) {
			return x.liquid_ml;
		}
	}
	return -1.0;
}

// one pour: returns the mL kept over the line (positive: poured past it) and the seconds it took; `let_go` the share of the way at which the hand lets go (1: held to its end)
bool one(const V &v, const char *what, double fill_g, const char *extra, double keep_share, double fps, double let_go, double &over_ml, double &poured_ml, double &asked_ml, double &secs) {
	char text[1800];
	std::snprintf(text, sizeof text, R"({"format": "chem-bench/2", "grid": [56, 30], "room": {"celsius": 20}, "items": [
		{"id": "flask", "at": [25, 23], "kind": "vessel", "volume_ml": 1000, "wall": "glass", "glassware": "beaker", "wall_g": 300},
		{"id": "acid", "at": [18, %d], "kind": "vessel", "volume_ml": %d, "wall": "glass", "glassware": "%s", "wall_g": %d, "contents": {"%s": {"g": %g}%s}}]})", v.row, v.ml, v.kind, v.wall, what, fill_g, extra);
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(text, why);
	if (ui == nullptr) {
		std::printf("LINE open failed: %s\n", why.c_str());
		return false;
	}
	const double dt = 1.0 / fps;
	const auto frames = [&](int n) { for (int k = 0; k < n; ++k) { ui->frame(dt); } };
	lab::hand::Point at{ 960.0f, 1000.0f };
	uint32_t nth = 0;
	bool down = false;
	const auto go = [&](float x, float y) {
		for (const lab::hand::Point &p : lab::hand::reach(at, { x, y }, { 24.0f, 0.0, nth++ })) {
			ui->pointer(p.x, p.y, down);
			frames(1);
			at = p;
		}
	};
	const auto press = [&](bool d) { down = d; ui->pointer(at.x, at.y, down); frames(static_cast<int>(fps * 0.1)); };
	frames(10);
	float ax = 0, ay = 0, fx = 0, fy = 0;
	if (!ui->locate("item:acid", ax, ay) || !ui->locate("item:flask", fx, fy)) {
		return false;
	}
	const lab::glass::Vessel *g = lab::glass::find(v.kind, v.ml);
	if (g == nullptr) {
		return false;
	}
	go(ax, ay);
	press(true);
	press(false);
	go(fx, fy);
	press(true); // held: the pour bar
	float bx = 0, by = 0;
	if (!ui->locate("pourbar", bx, by)) {
		std::printf("LINE %s: no pour bar\n", v.kind);
		return false;
	}
	const double all = liquid_of(*ui, "acid");
	const double keep = keep_share * g->capacity();
	if (keep >= all) {
		return false;
	}
	asked_ml = all - keep;
	const float line = by + 150.0f - static_cast<float>(keep / g->capacity() * 300.0);
	go(bx, line);
	double prev = all, t_last = 0.0, target_keep = keep, true_keep = keep, printed = 0.0, scale = 1.0;
	int still = 0;
	bool released = false;
	for (int k = 0; k < static_cast<int>(40.0 * fps); ++k) {
		ui->pointer(at.x, at.y, !released);
		frames(1);
		{
			float tx = 0, ty = 0;
			if (!released && ui->locate("pourbar:target", tx, ty)) {
				target_keep = (by + 150.0f - ty) / 300.0 * g->capacity();
				true_keep = ui->probe_bar_ml();
				printed = std::round(ui->probe_bar_ml() * ui->probe_bar_scale());
				scale = ui->probe_bar_scale();
			}
		}
		const double l = liquid_of(*ui, "acid");
		if (!released && (all - l) >= let_go * asked_ml && let_go < 1.0) {
			released = true;
			down = false;
		}
		if (std::fabs(l - prev) > 1e-4) {
			still = 0;
			t_last = (k + 1) * dt;
		} else {
			++still;
		}
		prev = l;
		if (still > static_cast<int>(1.5 * fps) && all - l > 0.0) {
			break;
		}
	}
	if (!released) {
		down = false;
		ui->pointer(at.x, at.y, false);
	}
	frames(static_cast<int>(8.0 * fps));
	const double left = liquid_of(*ui, "acid");
	poured_ml = all - left;
	over_ml = true_keep - left; // vs the Ui's own target (true mL)
	std::printf("TRUE %s fps %.0f: ui target %.4f mL, pixel read %.4f, bar says %.0f (= %.4f true mL), left %.4f; over of ui target %+.4f, over of the bar's figure %+.4f mL\n", v.kind, fps, true_keep, target_keep, printed, printed / scale, left, true_keep - left, printed / scale - left);
	asked_ml = all - target_keep;
	secs = t_last;
	return true;
}
} // namespace

TEST_CASE("probe: line overshoot by vessel") {
	const char *only = std::getenv("PROBE_FPS");
	for (const double share_let_go : { 1.0 }) for (const double fps : { 30.0, 45.0, 60.0, 120.0 }) {
		if (only != nullptr && std::atof(only) != fps) {
			continue;
		}
		for (const V &v : VS) {
			const lab::glass::Vessel *g = lab::glass::find(v.kind, v.ml);
			REQUIRE(g != nullptr);
			for (const double keep : { 0.05, 0.25, 0.5, 0.75, 0.90 }) {
				double over = 0, poured = 0, asked = 0, secs = 0;
				const bool ok = one(v, "water", 0.95 * g->capacity() * 0.998, "", keep, fps, share_let_go, over, poured, asked, secs);
				std::printf("LINE %3.0f fps %-19s cap %6.1f line %2.0f%% letgo %.2f: asked %7.3f poured %7.3f over %+8.3f mL (%+6.2f%% of asked) %.1f s %s\n", fps, v.kind, g->capacity(), keep * 100, share_let_go, asked, poured, over, asked > 0 ? 100.0 * over / asked : 0.0, secs, ok ? "" : "SKIPPED");
			}
		}
	}
}

TEST_CASE("probe: line overshoot, a slurry") {
	const char *only = std::getenv("PROBE_FPS");
	const V v = VS[0];
	const lab::glass::Vessel *g = lab::glass::find(v.kind, v.ml);
	REQUIRE(g != nullptr);
	for (const double fps : { 30.0, 45.0, 60.0, 120.0 }) {
		if (only != nullptr && std::atof(only) != fps) {
			continue;
		}
		for (const double keep : { 0.25, 0.5, 0.75 }) {
			double over = 0, poured = 0, asked = 0, secs = 0;
			const bool ok = one(v, "water", 0.8 * g->capacity() * 0.998, R"(, "quartz": {"g": 20})", keep, fps, 1.0, over, poured, asked, secs);
			std::printf("SLURRY %3.0f fps beaker + 20 g quartz line %2.0f%%: asked %7.3f poured %7.3f over %+8.3f mL (%+6.2f%% of asked) %.1f s %s\n", fps, keep * 100, asked, poured, over, asked > 0 ? 100.0 * over / asked : 0.0, secs, ok ? "" : "SKIPPED");
		}
	}
}

TEST_CASE("probe: the 44.05 g pour of DESIGN.md section 6 (50 g in the beaker, the line at 5.95 mL)") {
	const V v = VS[0];
	const lab::glass::Vessel *g = lab::glass::find(v.kind, v.ml);
	REQUIRE(g != nullptr);
	for (const double fps : { 60.0, 45.0 }) {
		double over = 0, poured = 0, asked = 0, secs = 0;
		const bool ok = one(v, "water", 50.0, "", 5.95 / g->capacity(), fps, 1.0, over, poured, asked, secs);
		std::printf("LINE44 %3.0f fps beaker 50 g: asked %7.3f poured %7.3f over %+8.4f mL %.1f s %s\n", fps, asked, poured, over, secs, ok ? "" : "SKIPPED");
	}
}

// the time a plain pour takes on main (held to its end), by vessel, size and frame rate: what the number would have to meet
TEST_CASE("probe: the time of a plain pour by vessel and size") {
	for (const double fps : { 30.0, 60.0, 120.0 }) {
		for (const V &v : VS) {
			const lab::glass::Vessel *g = lab::glass::find(v.kind, v.ml);
			REQUIRE(g != nullptr);
			for (const double keep : { 0.85, 0.5, 0.05 }) {
				double over = 0, poured = 0, asked = 0, secs = 0;
				const bool ok = one(v, "water", 0.95 * g->capacity() * 0.998, "", keep, fps, 1.0, over, poured, asked, secs);
				std::printf("TIME %3.0f fps %-19s cap %6.1f asked %7.2f mL poured %7.2f: %.2f s %s\n", fps, v.kind, g->capacity(), asked, poured, secs, ok ? "" : "SKIPPED");
			}
		}
	}
}
