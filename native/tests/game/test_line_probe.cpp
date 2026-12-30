// PROBE (Stage 1754, never lands): how far over its line a hand's pour runs, by vessel, fill, line and frame rate, on main
#include "lab/glassware.hpp"
#include "lab/hand.hpp"
#include "lab/lab.hpp"
#include "lab/ui.hpp"
#include "lab/play.hpp"
#include "lab/screen_replay.hpp"
#include "pupil.hpp"
#include "part.hpp"
#include <algorithm>
#include <array>
#include <map>
#include <optional>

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

struct Tr { double since, out, flow_cap; };
std::vector<Tr> g_trace;
double g_P = 0.0;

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
		{ double ps = 0, pm = 0, pt = 0; ui->probe_pour(ps, pm, pt); if (ps >= 0.0 && !released) { g_trace.push_back({ ps, all - l, 0.0 }); g_P = pm - pt; } }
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


// way 1 and way 2 at the number (Judge 2026-12-30): HAND_POUR_PACE 1, the plan's number T seconds, the turn up to 150 deg, the turn-on for the last bit
TEST_CASE("probe: the number, ways 1 and 2") {
	const double SS = std::getenv("SS") ? std::atof(std::getenv("SS")) : 0.6, ST = std::getenv("ST") ? std::atof(std::getenv("ST")) : 0.12;
	const double fps = 60.0;
	setenv("PROBE_PACE", "1", 1);
	setenv("PROBE_150", "1", 1);
	setenv("PROBE_NUM", "1", 1);
	if (std::getenv("WITH_ON") != nullptr) { setenv("PROBE_ON", "0.8", 1); }
	for (const double T : { 0.5, 1.0, 2.0 }) {
		if (std::getenv("ONLY_T") != nullptr && std::atof(std::getenv("ONLY_T")) != T) { continue; }
		char b[32];
		std::snprintf(b, sizeof b, "%g", T);
		setenv("PROBE_T", b, 1);
		std::snprintf(b, sizeof b, "%g", SS);
		setenv("PROBE_SS", b, 1);
		std::snprintf(b, sizeof b, "%g", ST);
		setenv("PROBE_ST", b, 1);
		for (const char *kind : { "beaker", "bottle", "crucible", "conical_flask" }) {
			if (std::getenv("ONLY_KIND") != nullptr && std::string(std::getenv("ONLY_KIND")) != kind) { continue; }
			const V *vp = nullptr;
			for (const V &v : VS) { if (std::string(v.kind) == kind) { vp = &v; } }
			REQUIRE(vp != nullptr);
			const lab::glass::Vessel *g = lab::glass::find(vp->kind, vp->ml);
			REQUIRE(g != nullptr);
			for (const double keep : { 0.5, 0.05 }) {
				if (std::getenv("ONLY_KEEP") != nullptr && std::atof(std::getenv("ONLY_KEEP")) != keep) { continue; }
				g_trace.clear();
				g_P = 0.0;
				double over = 0, poured = 0, asked = 0, secs = 0;
				const bool ok = one(*vp, "water", 0.95 * g->capacity() * 0.998, "", keep, fps, 1.0, over, poured, asked, secs);
				if (!ok || g_trace.empty() || g_P <= 0.0) {
					std::printf("NUM T %.1f %s keep %.2f SKIPPED\n", T, kind, keep);
					continue;
				}
				const double P = g_P, S = SS * T, TE = ST * T, t1 = std::max(S - TE, 0.0);
				const auto sch = [&](double t) { return t <= 0.0 ? 0.0 : t <= t1 ? P * t / S : P * (1.0 - (TE / S) * std::exp(-(t - t1) / TE)); };
				double reach = -1.0, last = 0.0, maxover = 0.0, flow0 = -1.0;
				for (const Tr &r : g_trace) {
					if (reach < 0.0 && r.out >= P - 0.05) { reach = r.since; }
					if (flow0 < 0.0 && r.out > 0.01) { flow0 = r.since; }
					maxover = std::max(maxover, r.out - P);
				}
				for (size_t k = 1; k < g_trace.size(); ++k) { if (std::fabs(g_trace[k].out - g_trace[k - 1].out) > 1e-4) { last = g_trace[k].since; } }
				double forced0 = 0, forced1 = 0, maxd0 = 0, maxd1 = 0, prev0 = 0, prev1 = 0;
				for (const Tr &r : g_trace) {
					const double d0 = std::max(sch(r.since) - r.out, 0.0), d1 = std::max(sch(r.since - std::max(flow0, 0.0)) - r.out, 0.0);
					forced0 += std::max(d0 - prev0, 0.0);
					forced1 += std::max(d1 - prev1, 0.0);
					prev0 = d0;
					prev1 = d1;
					maxd0 = std::max(maxd0, d0);
					maxd1 = std::max(maxd1, d1);
				}
				std::printf("NUM T %.1f %-14s keep %.2f P %7.2f mL: stream from %.3f s, reaches the line at %.3f s (%+.0f frames off T), last change %.3f s (%+.0f frames), over %+.3f mL, final over %+.3f | plan from press: forced %.1f%% max lack %.1f%% | plan from first flow: forced %.1f%% max lack %.1f%%\n", T, kind, keep, P, flow0, reach, (reach - T) * fps, last, (last - T) * fps, maxover, over, 100 * forced0 / P, 100 * maxd0 / P, 100 * forced1 / P, 100 * maxd1 / P);
			}
		}
	}
}

// the second run (Judge 2026-12-30): T from the aim's end, an up-and-down schedule, the follower scaled to T (MODE=follow) or none (MODE=lim)
TEST_CASE("probe: the number second run") {
	const char *mode = std::getenv("MODE") != nullptr ? std::getenv("MODE") : "follow";
	setenv("PROBE_PACE", "1", 1);
	setenv("PROBE_150", "1", 1);
	setenv("PROBE_NUM2", "1", 1);
	if (std::string(mode) == "brake1" || std::string(mode) == "brake2") { setenv("PROBE_BRAKE", "1", 1); setenv("PROBE_ACCM", std::string(mode) == "brake2" ? "2" : "1", 1); } else if (std::string(mode) == "lim") { setenv("PROBE_LIM", "1", 1); } else { setenv("PROBE_FOLLOW", "1", 1); }
	for (const double T : { 1.0, 1.25, 1.5, 1.75, 2.0 }) {
		if (std::getenv("ONLY_T") != nullptr && std::atof(std::getenv("ONLY_T")) != T) { continue; }
		char b[32];
		std::snprintf(b, sizeof b, "%g", T);
		setenv("PROBE_T", b, 1);
		for (const char *kind : { "beaker", "conical_flask", "round_flask", "bottle", "crucible", "foam_cup", "measuring_cylinder", "test_tube" }) {
			if (std::getenv("ONLY_KIND") != nullptr && std::string(std::getenv("ONLY_KIND")) != kind) { continue; }
			const V *vp = nullptr;
			for (const V &v : VS) { if (std::string(v.kind) == kind) { vp = &v; } }
			REQUIRE(vp != nullptr);
			const lab::glass::Vessel *g = lab::glass::find(vp->kind, vp->ml);
			REQUIRE(g != nullptr);
			for (const double keep : { 0.5, 0.05 }) {
				if (std::getenv("ONLY_KEEP") != nullptr && std::atof(std::getenv("ONLY_KEEP")) != keep) { continue; }
				g_trace.clear();
				g_P = 0.0;
				lab::g_ps = lab::ProbeStat{};
				double over = 0, poured = 0, asked = 0, secs = 0;
				const bool ok = one(*vp, "water", 0.95 * g->capacity() * 0.998, "", keep, 60.0, 1.0, over, poured, asked, secs);
				if (!ok || g_trace.empty() || g_P <= 0.0) {
					std::printf("NUM2 %s T %.1f %s keep %.2f SKIPPED\n", mode, T, kind, keep);
					continue;
				}
				const double P = g_P;
				double reach = -1.0, last = 0.0, maxover = 0.0;
				for (const Tr &r : g_trace) {
					if (reach < 0.0 && r.out >= P - 0.05) { reach = r.since; }
					maxover = std::max(maxover, r.out - P);
				}
				for (size_t k = 1; k < g_trace.size(); ++k) { if (std::fabs(g_trace[k].out - g_trace[k - 1].out) > 1e-4) { last = g_trace[k].since; } }
				const lab::ProbeStat &s = lab::g_ps;
				std::printf("NUM2 %s T %.2f %-14s keep %.2f P %7.2f mL: line at %+.0f frames off (0.5+T), last change %+.0f, over %+.3f mL, short %+.3f mL | max turn %.0f deg/s, %.0f deg/s2 (1739: 1550) | schedule over law at 150: %.1f%%, over law at limited hand's best: %.1f%%\n", mode, T, kind, keep, P, (reach - 0.5 - T) * 60.0, (last - 0.5 - T) * 60.0, maxover, P - g_trace.back().out, s.vmax * 150.0, s.amax * 150.0, 100.0 * s.w150 / std::max(s.tot, 1e-9), 100.0 * s.wlim / std::max(s.tot, 1e-9));
			}
		}
	}
}

// ---- puzzle 1's layers (Judge 2026-12-30): the oil poured to the line on its mark, the water that goes into C (limit 0.5 g)
namespace pz {
// the layered beaker taken up (a click) and carried over the green bottle on the layers bench, the button NOT pressed
struct Held {
	std::unique_ptr<lab::Ui> ui;
	float x = 880.0f, y = 600.0f;
	explicit Held(int rest_frames = 90, bool to_green = true, const std::string &exp = "layers", const std::string &from = "beaker", const std::string &to = "green", bool puzzle = false, bool record = false) {
		std::string why;
		ui = lab::Ui::open(pupil::read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(ui->experiments(pupil::read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
		if (record) {
			ui->record("test"); // (Stage 1745: a journal is kept, replayed by a test)
		}
		if (puzzle) {
			REQUIRE_MESSAGE(ui->puzzles(pupil::puzzles_from_one(), why, [](const std::string &path) -> std::optional<std::string> { return pupil::read("data/" + path); }), why);
			ui->frame(1.0 / 60.0);
		}
		lab::Play play;
		REQUIRE_MESSAGE(lab::Play::read(std::string(R"({"format": "chem-play/1", "steps": [{"to": "menu:experiments", "button": "click"}, )") + (puzzle ? R"({"to": "menu:puzzles", "button": "click"}, )" : "") + R"({"to": "experiment:)" + exp + R"(", "button": "click"}, {"to": "view:whole", "frames": 20, "button": "click"}, {"to": "item:)" + from + R"(", "frames": 20, "button": "click"}, {"to": ")" + (to_green ? "item:" + to : "item:" + from) + R"(", "frames": 60}, {"frames": )" + std::to_string(std::max(rest_frames, 1)) + "}]}", play, why), why);
		while (play.next(*ui)) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics(); // (the host's: the scene made each frame, the bars' colours taken from it)
			ui->draw();
			REQUIRE_MESSAGE(play.missed().empty(), play.missed());
		}
		float cx = 0, cy = 0;
		REQUIRE(ui->locate("item:" + to, cx, cy));
		x = cx;
		y = cy;
	}
	void frames(int n) {
		for (int k = 0; k < n; ++k) {
			ui->frame(1.0 / 60.0);
			(void)ui->optics();
			ui->draw();
		}
	}
};

double held_ml(lab::Ui &ui, const std::string &id) {
	for (const lab::ItemView &v : ui.lab().view().items) {
		if (v.id == id) {
			return v.held_ml();
		}
	}
	return -1.0;
}
struct Columns {
	float ml = 0.0f, layers = 0.0f; // the columns' centres
	float top = 1e9f, boundary = 1e9f, foot = 0.0f; // the layers column: its fills' top, the upper fill's foot, its foot
};
Columns columns(lab::Ui &ui) {
	Columns k;
	std::vector<lab::DrawCommand> col;
	for (const lab::DrawCommand &c : ui.draw().commands) {
		if (c.type == lab::DrawCommand::Rect && std::fabs(c.w - 26.0f) < 0.01f && c.h > 1.5f) {
			col.push_back(c);
		}
	}
	float left = 1e9f, right = 0.0f;
	for (const lab::DrawCommand &c : col) {
		left = std::min(left, c.x);
		right = std::max(right, c.x);
	}
	k.ml = left + 13.0f;
	k.layers = right + 13.0f;
	for (const lab::DrawCommand &c : col) {
		if (c.x > right - 1.0f) {
			k.top = std::min(k.top, c.y);
			k.boundary = std::min(k.boundary, c.y + c.h);
			k.foot = std::max(k.foot, c.y + c.h);
		}
	}
	return k;
}
} // namespace pz

TEST_CASE("probe: puzzle layers at the number") {
	const char *mode = std::getenv("MODE") != nullptr ? std::getenv("MODE") : "follow";
	setenv("PROBE_PACE", "1", 1);
	setenv("PROBE_150", "1", 1);
	setenv("PROBE_NUM2", "1", 1);
	unsetenv("PROBE_BRAKE");
	unsetenv("PROBE_FOLLOW");
	unsetenv("PROBE_LIM");
	if (std::string(mode) == "main") { unsetenv("PROBE_NUM2"); unsetenv("PROBE_150"); } else if (std::string(mode) == "brake1" || std::string(mode) == "brake2") { setenv("PROBE_BRAKE", "1", 1); setenv("PROBE_ACCM", std::string(mode) == "brake2" ? "2" : "1", 1); } else { setenv("PROBE_FOLLOW", "1", 1); }
	for (const double T : { 1.0, 1.5, 2.0 }) {
		char b[32];
		std::snprintf(b, sizeof b, "%g", T);
		setenv("PROBE_T", b, 1);
		lab::g_ps = lab::ProbeStat{};
		pz::Held h(90, true, "pour_apart", "layers", "cup_c", true);
		const pz::Columns k = pz::columns(*h.ui);
		const double before = pz::held_ml(*h.ui, "layers");
		h.ui->pointer(k.layers, k.boundary, false);
		h.frames(30);
		h.ui->pointer(k.layers, k.boundary, true);
		h.frames(900);
		const double after = pz::held_ml(*h.ui, "layers");
		const lab::ProbeStat &s = lab::g_ps;
		std::printf("PZ %s T %.2f: layers held %.2f -> %.2f mL (the line 50): the oil+water out %.2f mL, water past the line %+.3f mL | max turn %.0f deg/s, %.0f deg/s2 | over law at 150: %.1f%%, over hand's reach: %.1f%%\n", mode, T, before, after, before - after, 50.0 - after, s.vmax * 150.0, s.amax * 150.0, 100.0 * s.w150 / std::max(s.tot, 1e-9), 100.0 * s.wlim / std::max(s.tot, 1e-9));
	}
}
