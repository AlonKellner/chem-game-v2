// The level of detail the picture's rays are traced at, held to the frame (GAME_SPEC §12.3, §18: O40; Stage 484,
// docs/TDD_484_LIMITS_BY_THE_FRAME.md). Its rule is the lab's (`lab::Detail`, beside the rays' governor): here it is
// run on GPUs made of a frame's cost at each level, as the M3 Pro was measured (TDD 465 §3: what lifting each limit
// multiplies a frame's rays by), with a display that hands out whole refreshes and without.
#include "lab/governor.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <string>

namespace {

constexpr double TARGET = lab::Governor::TARGET_MS;
// a frame's rays at each level, as a multiple of level 0's (the tubes seen close: the meetings, the branch, the
// wavelengths, the one-way pixels' corrections)
constexpr double MULT[lab::Detail::LEVELS] = { 1.0, 1.3, 1.75, 2.6, 3.6 };

// the levels a Detail goes through on a steady GPU of base + rays * MULT[level] (whole refreshes), as (frame, level)
struct Walk {
	int changes = 0, last = 0, highest = 0;
};
Walk walk(lab::Detail d, double base_ms, double rays_ms, int frames, bool whole = true) {
	Walk w;
	int level = d.level();
	for (int i = 0; i < frames; ++i) {
		const double ms = std::ceil(std::max(base_ms + rays_ms * MULT[level], 3.0) / TARGET - 1.0e-9) * TARGET;
		const int next = d.frame(ms, 3.0, whole, rays_ms);
		w.changes += next != level ? 1 : 0;
		w.highest = std::max(w.highest, next);
		level = next;
	}
	w.last = level;
	return w;
}

} // namespace

TEST_CASE("detail: the limits at each level: level 0 is Stage 465's five, the last the picture with none, each level lifts what the one before had (Stage 484)") {
	const lab::RayLimits five = lab::Detail::limits(0);
	CHECK(five.legs == 2);
	CHECK(five.wavelengths == 1);
	CHECK(five.turns == 0);
	CHECK(five.meetings == 4);
	CHECK(five.one_way == 0);
	const lab::RayLimits none = lab::Detail::limits(lab::Detail::LEVELS - 1);
	CHECK(none.legs == 3);
	CHECK(none.wavelengths == 4);
	CHECK(none.turns == 4);
	CHECK(none.meetings == 16);
	CHECK(none.one_way == 1);
	for (int k = 1; k < lab::Detail::LEVELS; ++k) {
		const lab::RayLimits a = lab::Detail::limits(k - 1), b = lab::Detail::limits(k);
		CHECK(b.legs >= a.legs);
		CHECK(b.wavelengths >= a.wavelengths);
		CHECK(b.turns >= a.turns);
		CHECK(b.meetings >= a.meetings);
		CHECK(b.one_way >= a.one_way);
		CHECK((b.legs != a.legs || b.wavelengths != a.wavelengths || b.turns != a.turns || b.meetings != a.meetings || b.one_way != a.one_way));
	}
	// as made, a RayLimits is level 0's: what a host draws with before any frame is measured
	const lab::RayLimits made;
	CHECK(made.legs == five.legs);
	CHECK(made.meetings == five.meetings);
}

TEST_CASE("detail: O40, the frame held and what it affords shown: a light bench at the picture with none, a bath at the level its frame keeps, a view seen close at level 0, with a display's whole refreshes and without (Stage 484)") {
	struct Load {
		const char *what;
		double base_ms, rays_ms, cpu_ms;
	};
	const Load loads[] = {
		{ "a settled bench: every level keeps the target", 2.0, 1.0, 3.0 },
		{ "a bath: the branch's level is the last that keeps it", 2.0, 3.5, 3.0 },
		{ "a view seen close: level 0 alone keeps it", 2.0, 6.5, 3.0 },
		{ "the tubes at 6x: no level keeps it", 2.0, 20.0, 3.0 },
		{ "a CPU's part over the target: no lift shortens it", 2.0, 1.0, 10.0 },
	};
	for (const Load &l : loads) {
		CAPTURE(l.what);
		CHECK(lab::check_detail(lab::Detail(TARGET), l.base_ms, l.rays_ms, MULT, l.cpu_ms, true) == "");
		CHECK(lab::check_detail(lab::Detail(TARGET), l.base_ms, l.rays_ms, MULT, l.cpu_ms, false) == "");
	}
	// a load that changes: a view zoomed into (the level comes down at once), one zoomed out of (it is lifted again),
	// a bath that comes to rest
	CHECK(lab::check_detail(lab::Detail(TARGET), 2.0, 1.0, MULT, 3.0, true, 14400, 3600, 4000, 6.5) == "");
	CHECK(lab::check_detail(lab::Detail(TARGET), 2.0, 20.0, MULT, 3.0, true, 14400, 3600, 4000, 1.0) == "");
	CHECK(lab::check_detail(lab::Detail(TARGET), 2.0, 5.0, MULT, 3.0, true, 14400, 3600, 4000, 2.5) == "");
}

TEST_CASE("detail: O40's self-test: it fires on a Detail that tries a failed lift again at once, on one that never lifts, and on one that keeps its level under a load come by itself (Stage 484)") {
	lab::Detail::Rules eager;
	eager.backs_off = false;
	const std::string a = lab::check_detail(lab::Detail(TARGET, eager), 2.0, 4.0, MULT, 3.0);
	CHECK(a.rfind("O40", 0) == 0);
	MESSAGE(a);
	lab::Detail::Rules never;
	never.lifts = false;
	const std::string b = lab::check_detail(lab::Detail(TARGET, never), 2.0, 1.0, MULT, 3.0);
	CHECK(b.rfind("O40", 0) == 0);
	MESSAGE(b);
	lab::Detail::Rules stuck;
	stuck.lowers = false;
	const std::string c = lab::check_detail(lab::Detail(TARGET, stuck), 2.0, 1.0, MULT, 3.0, true, 14400, 3600, 4000, 6.5);
	CHECK(c.rfind("O40", 0) == 0);
	MESSAGE(c);
}

TEST_CASE("detail: a lift taken back waits four times as long before the next, and a load fallen by a quarter is tried at once (Stage 484)") {
	// level 1 keeps the target, level 2 does not (2 + 4 * 1.75 = 9 ms: two refreshes): the lifts to it in two minutes
	lab::Detail d(TARGET);
	int level = 0, lifts_to_two = 0;
	int at[8] = {};
	for (int i = 0; i < 14400; ++i) {
		const double ms = std::ceil((2.0 + 4.0 * MULT[level]) / TARGET - 1.0e-9) * TARGET;
		const int next = d.frame(ms, 3.0, true, 4.0);
		if (next == 2 && level == 1 && lifts_to_two < 8) {
			at[lifts_to_two++] = i;
		}
		level = next;
	}
	CHECK(level == 1);
	REQUIRE(lifts_to_two >= 3);
	CHECK(lifts_to_two <= 5); // (2, 8, 32 and 60 s after each failure: five in two minutes)
	CHECK(at[2] - at[1] > 3 * (at[1] - at[0]));
	// the same Detail, the load fallen to where every level keeps: lifted to the picture with none within a second
	for (int i = 0; i < 120; ++i) {
		const double ms = std::ceil((2.0 + 1.0 * MULT[level]) / TARGET - 1.0e-9) * TARGET;
		level = d.frame(ms, 3.0, true, 1.0);
	}
	CHECK(level == lab::Detail::LEVELS - 1);
}

TEST_CASE("detail: no lift while the rays' budget is lowered; off, the level stays; a stall teaches nothing (Stage 484)") {
	// the rays' governor holding its budget under the ceiling: a frame that cannot afford its rays affords no detail
	CHECK(walk(lab::Detail(TARGET), 2.0, 1.0, 1200, false).highest == 0);
	// off (a setting, a timing): level 0, whatever the frames
	CHECK(walk(lab::Detail(0.0), 2.0, 1.0, 1200).highest == 0);
	CHECK(walk(lab::Detail(), 2.0, 1.0, 1200).highest == 0);
	// on: a light bench is at the picture with none after half a second, in one lift (its pixels traced again once)
	const Walk light = walk(lab::Detail(TARGET), 2.0, 1.0, 90);
	CHECK(light.last == lab::Detail::LEVELS - 1);
	CHECK(light.changes == 1);
	// a stall (a shader's first compile: a frame of two seconds) lowers nothing
	lab::Detail d(TARGET);
	int level = 0;
	for (int i = 0; i < 600; ++i) {
		level = d.frame(TARGET, 3.0, true, 1.0);
	}
	REQUIRE(level == lab::Detail::LEVELS - 1);
	for (int i = 0; i < 4; ++i) {
		level = d.frame(2000.0, 3.0, true, 1.0);
	}
	CHECK(level == lab::Detail::LEVELS - 1);
	// one slow frame is not a trend; two in ten are
	level = d.frame(3.0 * TARGET, 3.0, true, 1.0);
	CHECK(level == lab::Detail::LEVELS - 1);
	for (int i = 0; i < 20; ++i) {
		level = d.frame(TARGET, 3.0, true, 1.0);
	}
	level = d.frame(2.0 * TARGET, 3.0, true, 1.0);
	level = d.frame(2.0 * TARGET, 3.0, true, 1.0);
	CHECK(level < lab::Detail::LEVELS - 1);
}

TEST_CASE("detail: a host's own slow frame now and then (one in 36 on the M3 Pro) neither lowers the level nor keeps it from lifting (Stage 484)") {
	// the bottle at the fit on the GPU (TDD 484 §4): frames of 4 to 7 ms and one of 12 to 15 every 190 ms; a wait that
	// started again at each never came to its half second, and the level stood at 0 through 250 frames
	lab::Detail d(TARGET);
	int level = 0, changes = 0;
	for (int i = 0; i < 240; ++i) {
		const int next = d.frame(i % 36 == 35 ? 14.0 : 5.5, 3.0, true, 1.0);
		changes += next != level ? 1 : 0;
		level = next;
	}
	CHECK(level == lab::Detail::LEVELS - 1);
	CHECK(changes == 1);
	// a display's pacing (the M3 Pro's window: a frame of 9.6 ms and the next of 7.0, now and then one of 13 and one
	// of 4.4, and a picture saved in 54): frames late and made up, none lost. Read as misses, two in ten took a lift
	// back at every view of the bottle
	lab::Detail paced(TARGET);
	level = 0;
	changes = 0;
	for (int i = 0; i < 1200; ++i) {
		const int at = i % 40;
		const double ms = at == 5 || at == 9 || at == 14 ? 9.6 : at == 6 || at == 10 || at == 15 ? 7.0 : at == 25 ? 13.2 : at == 26 ? 4.4 : i == 700 ? 54.0 : i == 701 ? 6.7 : i == 702 ? 5.3 : TARGET;
		const int next = paced.frame(ms, 3.0, true, 1.0);
		changes += next != level ? 1 : 0;
		level = next;
	}
	CHECK(level == lab::Detail::LEVELS - 1);
	CHECK(changes == 1);
	// and O40 with it, on the loads of the check
	CHECK(lab::check_detail(lab::Detail(TARGET), 2.0, 1.0, MULT, 3.0, true, 14400, 3600, 0, 0.0, 36) == "");
	CHECK(lab::check_detail(lab::Detail(TARGET), 2.0, 3.5, MULT, 3.0, true, 14400, 3600, 0, 0.0, 36) == "");
	CHECK(lab::check_detail(lab::Detail(TARGET), 2.0, 3.5, MULT, 3.0, false, 14400, 3600, 0, 0.0, 36) == "");
}

TEST_CASE("detail: the tag moves with a lift alone: a lowering traces nothing again (Stage 484)") {
	lab::Detail d(TARGET);
	int level = 0;
	// (twelve hundred frames: ten seconds, past the span in which missed frames are still a lift's)
	for (int i = 0; i < 1200; ++i) {
		level = d.frame(TARGET, 3.0, true, 1.0);
	}
	REQUIRE(level == lab::Detail::LEVELS - 1);
	CHECK(d.lifts() == 1);
	CHECK(d.tag() == 1);
	// frames a fifth over (seven of them: a refresh and a quarter behind): the one-way pixels' corrections no longer
	// asked
	for (int i = 0; i < 7; ++i) {
		level = d.frame(1.2 * TARGET, 3.0, true, 1.0);
	}
	CHECK(level == lab::Detail::LEVELS - 2);
	CHECK(d.tag() == 1);
	// asked again (the load fallen: tried at the first wait): a pixel at rest asks only where its key moved
	for (int i = 0; i < 120; ++i) {
		level = d.frame(TARGET, 3.0, true, 0.7);
	}
	REQUIRE(level == lab::Detail::LEVELS - 1);
	CHECK(d.lifts() == 2);
	CHECK(d.tag() == 2);
	for (int i = 0; i < 1200; ++i) {
		level = d.frame(TARGET, 3.0, true, 0.7);
	}
	// a view seen close: three refreshes a frame, long after the last lift. Down past the wavelengths', the branch's
	// and the meetings' usual cost; what was kept at the higher level stays (the better picture, and no dearer: TDD
	// 484 §3, the bottle lowered at 6x), what the view moved is traced at level 0
	for (int i = 0; i < 2; ++i) {
		level = d.frame(3.0 * TARGET, 3.0, true, 6.0);
	}
	CHECK(level == 0);
	CHECK(d.lifts() == 2);
	CHECK(d.tag() == 2);
}

TEST_CASE("detail: frames missed as a view comes closer are the view's, not the last lift's: no wait grows, and the levels its frames keep are back within two seconds (Stage 484)") {
	// the bottle on the GPU (TDD 484 §4): lifted at one view, the next view's arrival (every pixel traced again: two
	// refreshes a frame, the pixels read by rays 2.4 times as many) lowered it, and blamed on the lift it stood two
	// seconds under a level its frames kept
	lab::Detail d(TARGET);
	int level = 0;
	for (int i = 0; i < 300; ++i) {
		level = d.frame(TARGET, 3.0, true, 100000.0);
	}
	REQUIRE(level == lab::Detail::LEVELS - 1);
	for (int i = 0; i < 2; ++i) {
		level = d.frame(2.0 * TARGET, 3.0, true, 240000.0); // (within three seconds of the lift)
	}
	CHECK(level == lab::Detail::LEVELS - 3); // (twice over: past the one-way pixels' and the wavelengths' usual cost)
	// each step it came down is tried alone now, at the first wait
	for (int i = 0; i < 70; ++i) {
		level = d.frame(TARGET, 3.0, true, 240000.0);
	}
	CHECK(level == lab::Detail::LEVELS - 2);
	for (int i = 0; i < 70; ++i) {
		level = d.frame(TARGET, 3.0, true, 240000.0);
	}
	CHECK(level == lab::Detail::LEVELS - 1);
	// the same misses under the load the lift was made under are the lift's: down by what they missed by, and the
	// step up from there not tried again for two seconds
	lab::Detail same(TARGET);
	for (int i = 0; i < 300; ++i) {
		level = same.frame(TARGET, 3.0, true, 100000.0);
	}
	REQUIRE(level == lab::Detail::LEVELS - 1);
	for (int i = 0; i < 2; ++i) {
		level = same.frame(2.0 * TARGET, 3.0, true, 100000.0);
	}
	CHECK(level == lab::Detail::LEVELS - 3);
	for (int i = 0; i < 200; ++i) {
		level = same.frame(TARGET, 3.0, true, 100000.0);
	}
	CHECK(level == lab::Detail::LEVELS - 3);
	for (int i = 0; i < 60; ++i) {
		level = same.frame(TARGET, 3.0, true, 100000.0);
	}
	CHECK(level == lab::Detail::LEVELS - 2);
}
