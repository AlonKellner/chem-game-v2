// The frame's ray budget held to what a frame costs (GAME_SPEC §12.2, §18: O34; Stage 187). The governor is the
// host's (a frame's time is measured there), its rule the lab's: here it is run on GPUs made of a frame's cost, as
// the M3 Pro was measured (docs/TDD_187_GOVERNOR.md): a frame costs base + per_k ms a thousand points of the budget.
#include "lab/governor.hpp"
#include "lab/optics_scene.hpp"

#include <doctest/doctest.h>

#include <string>

namespace {

constexpr double CEILING = lab::optics_layout::RAY_POINTS;

} // namespace

TEST_CASE("governor: O34, the frame held: a settled bench at its ceiling, a stir lowered to what keeps the target, the zoomed bath at the floor, a CPU's frame left as it is (Stage 187)") {
	// (measured on the M3 Pro, windowed: the zoomed bath 50 ms at 30k points and 170 at 300k; a stir about 12 ms
	// with no reflection walked and 21 with all; a settled bench 7 ms whatever its budget)
	struct Load {
		const char *what;
		double base_ms, per_k, cpu_ms;
	};
	const Load loads[] = {
		{ "a settled bench", 6.9, 0.0, 6.9 },
		{ "a stir", 4.0, 0.03, 3.0 },
		{ "a stir, heavier", 2.0, 0.06, 3.0 },
		{ "the zoomed bath", 37.0, 0.44, 3.0 },
		{ "a CPU's frame (the lab's steps over the target)", 4.0, 0.03, 12.0 },
		{ "a settled bath, re-keying (14 ms whatever its budget)", 14.0, 0.0, 3.0 },
		{ "a settled bath, a little in its rays", 13.0, 0.005, 3.0 },
	};
	for (const Load &l : loads) {
		CAPTURE(l.what);
		CHECK(lab::check_governor(lab::Governor(CEILING), l.base_ms, l.per_k, l.cpu_ms) == "");
	}
	// where it comes to: the settled bench and the CPU's frame at the ceiling, the zoomed bath at the floor
	const auto after = [&](double base_ms, double per_k, double cpu_ms, int frames) {
		lab::Governor g(CEILING);
		double points = g.points();
		for (int i = 0; i < frames; ++i) {
			points = g.frame(std::max(base_ms + per_k * points / 1000.0, cpu_ms), cpu_ms);
		}
		return points;
	};
	CHECK(after(6.9, 0.0, 6.9, 300) == CEILING);
	CHECK(after(4.0, 0.03, 12.0, 300) == CEILING);
	CHECK(after(37.0, 0.44, 3.0, 300) == lab::Governor::FLOOR);
	CHECK(after(14.0, 0.0, 3.0, 300) == CEILING);
	const double stir = after(4.0, 0.03, 3.0, 600);
	CHECK(stir < CEILING);
	CHECK(stir > 0.6 * (lab::Governor::TARGET_MS * lab::Governor::SLACK - 4.0) * 1000.0 / 0.03);
}

TEST_CASE("governor: O34's self-test: it fires on a governor that raises every frame it keeps, on one that lowers for the CPU, and on one that keeps a cut that buys nothing (Stage 187)") {
	lab::Governor::Rules eager;
	eager.raise_after = 1;
	eager.back_off = false;
	const std::string a = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, eager), 4.0, 0.03, 3.0);
	CHECK(a.rfind("O34", 0) == 0);
	MESSAGE(a);
	lab::Governor::Rules blind;
	blind.cpu_holds = false;
	const std::string b = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, blind), 4.0, 0.03, 12.0);
	CHECK(b.rfind("O34", 0) == 0);
	MESSAGE(b);
	lab::Governor::Rules hasty;
	hasty.judges = false;
	const std::string c = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, hasty), 14.0, 0.0, 3.0);
	CHECK(c.rfind("O34", 0) == 0);
	MESSAGE(c);
}

TEST_CASE("governor: a stall teaches it nothing, one slow frame lowers nothing, it is off at no target, and the load gone it is back at its ceiling within three seconds (Stage 187)") {
	lab::Governor g(CEILING);
	CHECK(g.frame(133000.0, 2.0) == CEILING); // (a shader's first compile)
	CHECK(g.frame(40.0, 2.0) == CEILING); // (one slow frame)
	for (int i = 0; i < 9; ++i) {
		CHECK(g.frame(5.0, 2.0) == CEILING);
	}
	CHECK(g.frame(40.0, 2.0) == CEILING); // (another, ten frames on: one in the last ten)
	CHECK(g.frame(5.0, 2.0) == CEILING);
	CHECK(g.frame(40.0, 2.0) < CEILING); // (Stage 216: two in the last ten, a quick one between)
	CHECK(g.lowered());
	lab::Governor two(CEILING);
	CHECK(two.frame(40.0, 2.0) == CEILING);
	CHECK(two.frame(40.0, 2.0) < CEILING); // (two in a row)
	lab::Governor off(CEILING, 0.0);
	for (int i = 0; i < 10; ++i) {
		CHECK(off.frame(200.0, 2.0) == CEILING);
	}
	// the zoomed bath for two seconds, then the view settled: back at the ceiling within 360 frames (3 s at 120 Hz)
	lab::Governor h(CEILING);
	double points = h.points();
	for (int i = 0; i < 240; ++i) {
		points = h.frame(37.0 + 0.44 * points / 1000.0, 3.0);
	}
	CHECK(points == lab::Governor::FLOOR);
	int back = -1;
	for (int i = 0; i < 1000 && back < 0; ++i) {
		points = h.frame(7.0, 3.0);
		back = points >= CEILING ? i + 1 : -1;
	}
	MESSAGE("back at the ceiling after " << back << " frames");
	CHECK(back > 0);
	CHECK(back <= 360);
	CHECK(!h.lowered());
}

namespace {

// a frame of a load that is heavy one frame in `period` (base + per_k a thousand points) and light the rest
double periodic(int i, double points, double base_ms, double per_k, int period, double light_ms) {
	return i % period == 0 ? base_ms + per_k * points / 1000.0 : light_ms;
}

// where a governor comes to under such a load, after `frames` frames
double under(lab::Governor g, double base_ms, double per_k, int period, double light_ms, int frames) {
	double points = g.points();
	for (int i = 0; i < frames; ++i) {
		points = g.frame(periodic(i, points, base_ms, per_k, period, light_ms), 3.0);
	}
	return points;
}

} // namespace

TEST_CASE("governor: O34 under a load that misses every other frame: a zoomed bath re-coloured at each lab step and at rest between is lowered, as a steady load is (Stage 216)") {
	// (measured on the M3 Pro after Stage 201, Le Chatelier's bath seen close: a lab step's frame some 60 ms at 150k
	// points and 25 at 38k, the frame between some 5 ms whatever the budget)
	struct Load {
		const char *what;
		double base_ms, per_k;
		int period;
		double light_ms;
	};
	const Load loads[] = {
		{ "the zoomed bath, re-coloured every other frame", 13.0, 0.31, 2, 5.0 },
		{ "a load the floor keeps, heavy every other frame", 2.0, 0.1, 2, 5.0 },
		{ "the same, heavy one frame in three", 2.0, 0.1, 3, 5.0 },
		{ "a re-colouring every other frame that no budget shortens", 20.0, 0.0, 2, 5.0 },
	};
	for (const Load &l : loads) {
		CAPTURE(l.what);
		CHECK(lab::check_governor(lab::Governor(CEILING), l.base_ms, l.per_k, 3.0, 600, 120, l.period, l.light_ms) == "");
	}
	// where it comes to: the zoomed bath at the floor within a second (120 frames at 120 Hz), the load no budget
	// shortens at its ceiling
	lab::Governor bath(CEILING);
	CHECK(under(bath, 13.0, 0.31, 2, 5.0, 120) == lab::Governor::FLOOR);
	CHECK(under(lab::Governor(CEILING), 20.0, 0.0, 2, 5.0, 600) == CEILING);
	const double kept = under(lab::Governor(CEILING), 2.0, 0.1, 2, 5.0, 600);
	CHECK(kept < CEILING);
	CHECK(kept >= 0.6 * (lab::Governor::TARGET_MS * lab::Governor::SLACK - 2.0) * 1000.0 / 0.1);
}

TEST_CASE("governor: O34 fires on a governor that counts misses only in a row, under a load that misses every other frame (Stage 216)") {
	lab::Governor::Rules row;
	row.in_a_row = true;
	const std::string a = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, row), 2.0, 0.1, 3.0, 600, 120, 2, 5.0);
	CHECK(a.rfind("O34", 0) == 0);
	MESSAGE(a);
	// and on the steady loads it holds them as the window does
	CHECK(lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, row), 4.0, 0.03, 3.0) == "");
}
