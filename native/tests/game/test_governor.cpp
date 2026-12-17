// The frame's ray budget held to what a frame costs (GAME_SPEC §12.2, §18: O34; Stage 187). The governor is the
// host's (a frame's time is measured there), its rule the lab's: here it is run on GPUs made of a frame's cost, as
// the M3 Pro was measured (docs/TDD_187_GOVERNOR.md): a frame costs base + per_k ms a thousand points of the budget.
#include "lab/governor.hpp"
#include "lab/optics_scene.hpp"

#include <doctest/doctest.h>

#include <algorithm>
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
	eager.back_off = eager.remembers = false;
	const std::string a = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, eager), 4.0, 0.03, 3.0);
	CHECK(a.rfind("O34", 0) == 0);
	MESSAGE(a);
	lab::Governor::Rules blind;
	blind.cpu_holds = false;
	// (Stage 293: a CPU's part of 15 ms, over the GPU's at the ceiling: every frame the CPU's. At 12 ms the GPU's 13 was
	// the longer, and a cut there is the governor's to make)
	const std::string b = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, blind), 4.0, 0.03, 15.0);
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

TEST_CASE("governor: O34 where the CPU's part is over the target: the stood tubes seen close lowered to what their CPU's part allows, a frame the CPU explains left as it is (Stage 293)") {
	// (measured on the M3 Pro after Stage 287, data/plays/tubes.json, the budget fixed: the scene composed in 10 ms a
	// frame at every mark; the tubes close's mean frame 32.7 ms at 30,000 points, 40.3 at 75,000, 53.5 at 150,000 and
	// 74.6 at 300,000: TUBES_BASE + TUBES_PER_K ms a thousand points, docs/TDD_293_GOVERNOR_CPU.md §2)
	constexpr double TUBES_BASE = 28.0, TUBES_PER_K = 0.155, TUBES_CPU = 10.0;
	struct Load {
		const char *what;
		double base_ms, per_k, cpu_ms;
	};
	const Load loads[] = {
		{ "the stood tubes seen close", TUBES_BASE, TUBES_PER_K, TUBES_CPU },
		{ "a load whose floor keeps the CPU's part", 2.0, 0.1, 10.0 },
		{ "a CPU's part over the target, the GPU's a little over it", 6.0, 0.02, 10.0 },
		{ "the CPU's part far over, the rays a little", 4.0, 0.03, 20.0 },
	};
	for (const Load &l : loads) {
		CAPTURE(l.what);
		CHECK(lab::check_governor(lab::Governor(CEILING), l.base_ms, l.per_k, l.cpu_ms) == "");
	}
	// where it comes to: the tubes at the floor, the load the floor keeps lowered to what its CPU's part allows, the CPU's
	// frame at the ceiling
	const auto after = [&](double base_ms, double per_k, double cpu_ms, int frames) {
		lab::Governor g(CEILING);
		double points = g.points();
		for (int i = 0; i < frames; ++i) {
			points = g.frame(std::max(base_ms + per_k * points / 1000.0, cpu_ms), cpu_ms);
		}
		return points;
	};
	CHECK(after(TUBES_BASE, TUBES_PER_K, TUBES_CPU, 240) < 0.5 * CEILING);
	const double kept = after(2.0, 0.1, 10.0, 600);
	CHECK(kept < CEILING);
	CHECK(kept >= 0.6 * (10.0 * lab::Governor::SLACK - 2.0) * 1000.0 / 0.1);
	CHECK(after(4.0, 0.03, 20.0, 300) == CEILING);
	// a hold is the load's that judged its cut: the tubes seen close after a bench that no budget shortens (its cut taken
	// back and held) are cut within a third of a hold, not after it
	lab::Governor held(CEILING);
	for (int i = 0; i < 40; ++i) {
		held.frame(14.0, 3.0);
	}
	double points = held.points();
	int cut_at = -1;
	for (int i = 0; i < lab::Governor::HOLD && cut_at < 0; ++i) {
		points = held.frame(std::max(TUBES_BASE + TUBES_PER_K * points / 1000.0, TUBES_CPU), TUBES_CPU);
		cut_at = points < CEILING ? i : -1;
	}
	MESSAGE("the tubes cut after " << cut_at << " frames of them");
	CHECK(cut_at >= 0);
	CHECK(cut_at < lab::Governor::HOLD / 3);
}

namespace {

// a governor the stood tubes seen close have brought to the floor (240 frames of 28 ms + 0.155 a thousand points, the
// CPU's part 10 ms)
lab::Governor after_the_tubes(lab::Governor::Rules rules = {}) {
	lab::Governor g(CEILING, lab::Governor::TARGET_MS, rules);
	double points = g.points();
	for (int i = 0; i < 240; ++i) {
		points = g.frame(std::max(28.0 + 0.155 * points / 1000.0, 10.0), 10.0);
	}
	return g;
}

} // namespace

TEST_CASE("governor: O34 after the tubes: the bench seen whole again, its frames the CPU's and the host's whatever the budget, brings the budget back to its ceiling; the zoomed bath's floor held (Stage 293)") {
	// (measured, data/plays/tubes.json governed: after the close the bench's frames 12 to 14 ms at the floor's budget and
	// at the ceiling's alike, the CPU's part 9 to 10 ms, the rest the host's own)
	const lab::Governor g = after_the_tubes();
	// (near the floor: probes' raises held up to where a quarter more rays costs some sixteenth more frame, 28 / (3 x
	// 0.155) = 60 thousand points)
	REQUIRE(g.points() < 0.3 * CEILING);
	struct Load {
		const char *what;
		double base_ms, per_k, cpu_ms;
	};
	const Load loads[] = {
		{ "the bench seen whole, 13 ms whatever the budget, the CPU's 10", 13.0, 0.0, 10.0 },
		{ "the same, a little in its rays", 13.0, 0.003, 10.0 },
		{ "a bench of 10 ms whatever the budget, the CPU's 3", 10.0, 0.0, 3.0 },
		{ "the zoomed bath", 37.0, 0.44, 3.0 },
	};
	for (const Load &l : loads) {
		CAPTURE(l.what);
		CHECK(lab::check_governor(g, l.base_ms, l.per_k, l.cpu_ms) == "");
	}
	// back at the ceiling within three seconds where no budget shortens the frame
	lab::Governor h = g;
	int back = -1;
	for (int i = 0; i < 1000 && back < 0; ++i) {
		back = h.frame(13.0, 10.0) >= CEILING ? i + 1 : -1;
	}
	MESSAGE("back at the ceiling after " << back << " frames");
	CHECK(back > 0);
	CHECK(back <= 360);
	// (measured, data/plays/viewer.json: the carry's frames 10.5 and 11.5 ms by turns about a CPU's part of 10, whatever
	// the budget) a governor a stir left lowered comes back up where the frames keep and miss by turns
	lab::Governor stirred(CEILING);
	double points = stirred.points();
	for (int i = 0; i < 600; ++i) {
		points = stirred.frame(std::max(4.0 + 0.03 * points / 1000.0, 3.0), 3.0);
	}
	REQUIRE(points < 0.8 * CEILING);
	CHECK(lab::check_governor(stirred, 11.5, 0.0, 10.0, 600, 120, 2, 10.5) == "");
}

TEST_CASE("governor: O34's self-test: it fires on Stage 187's rule, a CPU's part over the target lowering nothing, under the stood tubes seen close; and on a governor that only raises on kept frames, left at the floor by them (Stage 293)") {
	lab::Governor::Rules blocks;
	blocks.cpu_blocks = true;
	const std::string a = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, blocks), 28.0, 0.155, 10.0);
	CHECK(a.rfind("O34", 0) == 0);
	MESSAGE(a);
	lab::Governor::Rules kept_only;
	kept_only.probes = false;
	const std::string b = lab::check_governor(after_the_tubes(kept_only), 13.0, 0.0, 10.0);
	CHECK(b.rfind("O34", 0) == 0);
	MESSAGE(b);
}

// (measured, data/plays/viewer.json governed after Stage 293: the view come to rest, its frames 34, 30, 28, 26, 44 ms,
// then 13 whatever the budget, the CPU's part 10 throughout; the budget halved at the third, held at a half to four
// fifths for 64 frames, the pixels settled some 17 frames later than at the ceiling)
TEST_CASE("governor: O34 after a heavy spell that ends by itself: the room's view come to rest is back at its ceiling, not held at the spell's cut; a cut that buys its frames kept (Stage 303)") {
	struct Load {
		const char *what;
		double base_ms, per_k, cpu_ms, heavy_ms;
	};
	const Load loads[] = {
		{ "the room's view come to rest: 32 ms, then 13 whatever the budget, the CPU's 10", 13.0, 0.0, 10.0, 32.0 },
		{ "the same, a little in its rays", 13.0, 0.003, 10.0, 32.0 },
		{ "a bench come to rest after a pour: 30 ms, then 4 + 0.01 a thousand points, the CPU's 3", 4.0, 0.01, 3.0, 30.0 },
		{ "a spell, then a stir whose rays cost: 4 + 0.03, the CPU's 3", 4.0, 0.03, 3.0, 30.0 },
		{ "a spell, then the stood tubes seen close", 28.0, 0.155, 10.0, 90.0 },
	};
	for (const Load &l : loads) {
		CAPTURE(l.what);
		CHECK(lab::check_governor(lab::Governor(CEILING), l.base_ms, l.per_k, l.cpu_ms, 600, 120, 1, 0.0, 5, l.heavy_ms) == "");
	}
	// the view's rest itself, its frames as measured: back at the ceiling within a tenth of a second of the cut (the
	// GPU's run under Stage 293's rules: not within the 70 frames of the mark); without the retry, not within half a
	// second
	const double rest[] = { 34.0, 30.0, 28.0, 26.0, 44.0 };
	const auto back = [&](lab::Governor::Rules rules) {
		lab::Governor g(CEILING, lab::Governor::TARGET_MS, rules);
		bool cut = false;
		for (int i = 0; i < 240; ++i) {
			g.frame(i < 5 ? rest[i] : 13.0, 10.0);
			cut = cut || g.points() < CEILING;
			if (cut && g.points() >= CEILING) {
				return i + 1;
			}
		}
		return -1;
	};
	// (found on the GPU) a retry is not a raise: after rests retried one after another, a real load's cut and the load
	// gone, its kept frames raise it as before (a retry counted as a raise doubled the wait at each cut after it, and the
	// room's view stayed at 245,000 through 150 frames that kept the target)
	lab::Governor::Rules credits;
	credits.falls = false;
	const auto light_after = [&](lab::Governor::Rules rules, int rests) {
		lab::Governor r(CEILING, lab::Governor::TARGET_MS, rules);
		for (int c = 0; c < rests; ++c) {
			for (int i = 0; i < 45; ++i) {
				r.frame(i < 5 ? rest[i] : 13.0, 10.0);
			}
		}
		double points = r.points();
		for (int i = 0; i < 120; ++i) {
			points = r.frame(std::max(2.0 + 0.1 * points / 1000.0, 3.0), 3.0);
		}
		REQUIRE(points < 0.5 * CEILING);
		int up = -1;
		for (int i = 0; i < 1000 && up < 0; ++i) {
			up = r.frame(5.0, 3.0) >= CEILING ? i + 1 : -1;
		}
		return up;
	};
	const int fresh = light_after({}, 0), rested = light_after({}, 6);
	MESSAGE("a real load's cut, the load gone: back at the ceiling in " << fresh << " light frames; after six rests retried, " << rested);
	CHECK(fresh > 0);
	CHECK(rested > 0);
	CHECK(rested <= 1.2 * fresh); // (a retry counted as a raise: 301 against 208)
	const int now = back({}), then = back(credits);
	MESSAGE("after the view came to rest, back at the ceiling at frame " << now << " (crediting the cut with the fall: " << then << ")");
	CHECK(now > 0);
	CHECK(now <= 14);
	CHECK((then < 0 || then > 60));
	// a steady load whose rays cost: its cut kept (its frames fell by what the cut buys, no more)
	lab::Governor s(CEILING);
	double points = s.points();
	for (int i = 0; i < 240; ++i) {
		points = s.frame(std::max(4.0 + 0.1 * points / 1000.0, 3.0), 3.0);
	}
	CHECK(points < 0.5 * CEILING);
}

TEST_CASE("governor: O34's self-test: it fires on a governor that credits a cut with the frames' own fall, after the room's view came to rest (Stage 303)") {
	lab::Governor::Rules credits;
	credits.falls = false;
	const std::string a = lab::check_governor(lab::Governor(CEILING, lab::Governor::TARGET_MS, credits), 13.0, 0.0, 10.0, 600, 120, 1, 0.0, 5, 32.0);
	CHECK(a.rfind("O34", 0) == 0);
	MESSAGE(a);
}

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

// (measured on the M3 Pro after Stage 431, fizz waiting governed: halving the budget from 300,000 points bought its
// missed frames some 2 ms of 16.5, a fifth of what it would buy a frame that is all rays; under Stage 293's quarter
// the cut was taken back and the budget held at its ceiling 120 frames at a time, docs/TDD_434_FUTILE_CUT.md §1)
TEST_CASE("governor: a load whose rays are a fifth of its frame keeps a cut that buys a fifth of what it would buy a frame of rays; one whose rays are a tenth is held at its ceiling (Stage 434)") {
	// (13 ms + 0.012 a thousand points: 16.6 ms at the ceiling, 14.8 at half of it, 13.4 at the floor)
	const auto mean_points = [&](lab::Governor g, double base_ms, double per_k) {
		double points = g.points(), spent = 0.0;
		for (int i = 0; i < 600; ++i) {
			points = g.frame(std::max(base_ms + per_k * points / 1000.0, 3.0), 3.0);
			spent += i >= 120 ? points : 0.0;
		}
		return spent / 480.0;
	};
	// (where it comes to: cuts kept down to where the rays are 0.15 of its frame, 191k points; a probe's raise kept up to
	// where they are an eighth, 155k)
	const double fifth = mean_points(lab::Governor(CEILING), 13.0, 0.012);
	MESSAGE("a fifth in its rays: a mean budget of " << fifth);
	CHECK(fifth < 0.7 * CEILING);
	CHECK(lab::check_governor(lab::Governor(CEILING), 13.0, 0.012, 3.0) == "");
	// (Stage 293's quarter: the cut taken back, the budget at its ceiling)
	lab::Governor::Rules quarter;
	quarter.futile = 0.25;
	CHECK(mean_points(lab::Governor(CEILING, lab::Governor::TARGET_MS, quarter), 13.0, 0.012) > 0.8 * CEILING);
	// a settled bath, a tenth in its rays (13 ms + 0.005): what a cut buys it is not worth the rays
	CHECK(mean_points(lab::Governor(CEILING), 13.0, 0.005) > 0.8 * CEILING);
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

TEST_CASE("governor: a view come closer begins with the budget's share of what it was: the tubes' arrival at 6x comes down sooner than from the whole budget, a light bench's is whole again within a second, and a load that grows by less changes nothing (Stage 496)") {
	// (measured on the M3 Pro with what a vessel holds drawn as it was: the settled tubes at 3.8x ask little and keep the
	// target at any budget; come to 6x every pixel asks, some 0.05 ms a thousand points over 6 ms)
	struct Arrival {
		double mean_ms = 0.0, points = 0.0; // its first 24 frames' mean, and the budget it comes to
		int whole_after = -1; // frames until the budget is whole again
	};
	const auto arrive = [&](lab::Governor::Rules rules, double load, double base_ms, double per_k) {
		lab::Governor g(CEILING, lab::Governor::TARGET_MS, rules);
		double points = g.points();
		for (int i = 0; i < 300; ++i) {
			points = g.frame(8.0, 3.0, 400000.0); // (the view before: kept at the whole budget, which it does not spend)
		}
		REQUIRE(points == CEILING);
		Arrival out;
		for (int i = 0; i < 400; ++i) {
			const double ms = std::max(base_ms + per_k * points / 1000.0, lab::Governor::TARGET_MS);
			out.mean_ms += i < 24 ? ms / 24.0 : 0.0;
			points = g.frame(ms, 3.0, load);
			out.whole_after = out.whole_after < 0 && i > 0 && points == CEILING ? i : out.whole_after;
		}
		out.points = points;
		return out;
	};
	lab::Governor::Rules blind;
	blind.by_load = false;
	const Arrival with = arrive({}, 1000000.0, 6.0, 0.05), without = arrive(blind, 1000000.0, 6.0, 0.05);
	MESSAGE("the first 24 frames " << with.mean_ms << " ms, from the whole budget " << without.mean_ms << "; they come to " << with.points << " and " << without.points << " points");
	CHECK(with.mean_ms < 0.85 * without.mean_ms);
	CHECK(with.points > 0.6 * without.points); // (it does not starve what follows)
	// a light bench come closer: its frames kept at any budget, whole again in under a second
	const Arrival light = arrive({}, 1000000.0, 5.0, 0.004);
	MESSAGE("a light bench's budget whole again after " << light.whole_after << " frames");
	CHECK(light.whole_after > 0);
	CHECK(light.whole_after < 120);
	// views come closer while the limits are lifted (a Detail's frames, kept): the growth is counted from the last of them
	lab::Governor g(CEILING);
	g.frame(8.0, 3.0, 100000.0);
	g.lifted(8.0, 3.0, 400000.0);
	g.lifted(20.0, 3.0, 800000.0); // (missed: the closer view's, its level lowered)
	CHECK(g.frame(20.0, 3.0, 800000.0) == doctest::Approx(0.5 * CEILING));
	// a load grown by less than a quarter: as it was
	CHECK(arrive({}, 480000.0, 5.0, 0.004).whole_after == 1);
}

TEST_CASE("governor: a budget nobody asks is not raised: the tubes at rest keep the budget their last frames held, and the next view begins with it; asked, it is raised as ever; not told, as before (Stage 511)") {
	// (measured on the M3 Pro: the tubes come to 3.8x ask a million points and more, 0.12 ms a thousand over 6 ms; settled,
	// they ask a few thousand and keep the target at any budget)
	struct Seen {
		double rest = 0.0, mean_ms = 0.0; // the budget the rest ends with, the next arrival's first 24 frames
	};
	const auto two_views = [&](lab::Governor::Rules rules) {
		lab::Governor g(CEILING, lab::Governor::TARGET_MS, rules);
		const auto arrival = [&](int frames) {
			double sum = 0.0;
			for (int i = 0; i < frames; ++i) {
				const double ms = std::max(6.0 + 0.12 * g.points() / 1000.0, lab::Governor::TARGET_MS);
				sum += ms;
				g.frame(ms, 3.0, 400000.0, 1.0e6);
			}
			return sum / frames;
		};
		arrival(120);
		Seen out;
		for (int i = 0; i < 600; ++i) {
			g.frame(lab::Governor::TARGET_MS, 3.0, 400000.0, 2000.0);
		}
		out.rest = g.points();
		out.mean_ms = arrival(24);
		return out;
	};
	lab::Governor::Rules blind;
	blind.by_asked = false;
	const Seen with = two_views({}), without = two_views(blind);
	MESSAGE("the rest ends at " << with.rest << " points, raised unasked " << without.rest << "; the next arrival's first 24 frames " << with.mean_ms << " ms, and " << without.mean_ms);
	CHECK(without.rest == CEILING);
	CHECK(with.rest < 0.25 * CEILING);
	CHECK(with.mean_ms < 0.6 * without.mean_ms);
	// asked for, a budget whose frames are kept is raised to its ceiling as ever; not told, as before
	for (const double asked : { 1.0e6, -1.0 }) {
		lab::Governor g(CEILING);
		for (int i = 0; i < 60; ++i) {
			g.frame(6.0 + 0.12 * g.points() / 1000.0, 3.0, 400000.0, asked);
		}
		REQUIRE(g.lowered());
		for (int i = 0; i < 1200; ++i) {
			g.frame(6.0, 3.0, 400000.0, asked);
		}
		CHECK(g.points() == CEILING);
	}
	// and the limits' level may be lifted under a budget that holds nothing back
	lab::Governor g(CEILING);
	CHECK_FALSE(g.unspent(-1.0));
	CHECK_FALSE(g.unspent(CEILING));
	CHECK(g.unspent(0.0));
	CHECK(g.unspent(0.5 * CEILING));
}

TEST_CASE("governor: a cut made while a view arrives is not judged by the settling after it: the budget comes down to what the settling's frames hold, where judged across the two it is taken back and held (Stage 511)") {
	// (measured on the M3 Pro: the tubes come to 6x, 24 frames of 9.4 ms by their beams in turns, the budget adding a
	// hundredth of a millisecond a thousand points; then 4.5 ms and 0.17 ms a thousand)
	const auto settled = [&](lab::Governor::Rules rules) {
		lab::Governor g(CEILING, lab::Governor::TARGET_MS, rules);
		double sum = 0.0;
		for (int i = 0; i < 24; ++i) {
			g.frame(8.8 + 0.01 * g.points() / 1000.0, 3.0, 1.0e6, 1.0e6, true);
		}
		for (int i = 0; i < 96; ++i) {
			const double ms = 4.5 + 0.17 * g.points() / 1000.0;
			sum += ms;
			g.frame(ms, 3.0, 1.0e6, 1.2e6);
		}
		return sum / 96.0;
	};
	lab::Governor::Rules across;
	across.by_arrival = false;
	const double apart_ms = settled({}), across_ms = settled(across);
	MESSAGE("the settling's frames " << apart_ms << " ms, judged across " << across_ms);
	CHECK(apart_ms < 0.9 * across_ms);
	// and no frame of an arrival raises it, nor holds it once over
	lab::Governor g(CEILING);
	for (int i = 0; i < 200; ++i) {
		g.frame(20.0, 3.0, 1.0e6, 1.0e6, true);
	}
	CHECK(g.points() == lab::Governor::FLOOR);
	for (int i = 0; i < 200; ++i) {
		g.frame(6.0, 3.0, 1.0e6, 1.0e6, true);
	}
	CHECK(g.points() == lab::Governor::FLOOR);
	for (int i = 0; i < 9; ++i) {
		g.frame(6.0, 3.0, 1.0e6, 1.0e6);
	}
	CHECK(g.points() > lab::Governor::FLOOR);
}

// (measured on the M3 Pro with the display waited for, docs/TDD_559_REFRESHES_MISSED.md §5: fizz waiting, its budget fixed,
// missed 0.09 % of the refreshes at 150,000 points and 12.2 % at 300,000; its bubbles' bursts some two frames in seven)
TEST_CASE("governor: O34 on a display: bursts of heavy frames among light ones miss no refreshes a fixed budget keeps, nor starve; a frame late beside one short is no miss (Stage 559)") {
	struct Load {
		const char *what;
		double base_ms, per_k;
		int period, burst;
		double light_ms;
	};
	const Load loads[] = {
		{ "fizz's bubbles, two frames in seven", 6.0, 0.045, 7, 2, 5.0 },
		{ "the same, nearer together", 6.0, 0.045, 5, 2, 5.0 },
		{ "three frames in nine", 5.0, 0.05, 9, 3, 5.0 },
		{ "a load the display keeps at any budget", 6.0, 0.005, 7, 2, 5.0 },
		{ "a steady stir", 4.0, 0.03, 1, 1, 5.0 },
		{ "fizz's waiting: every pixel asking, 340,000 points", 4.5, 0.02, 1, 1, 5.0 },
	};
	lab::Governor::Rules each;
	each.by_refresh = each.by_mean = each.remembers = false;
	for (const Load &l : loads) {
		CAPTURE(l.what);
		const std::string what = l.what;
		const lab::Paced now = lab::paced(lab::Governor(CEILING), l.base_ms, l.per_k, 1.5, l.period, l.burst, l.light_ms), was = lab::paced(lab::Governor(CEILING, lab::Governor::TARGET_MS, each), l.base_ms, l.per_k, 1.5, l.period, l.burst, l.light_ms);
		MESSAGE(what << ": missed " << 100.0 * now.missed << " % at a mean of " << now.points << " points; each late frame a miss: " << 100.0 * was.missed << " % at " << was.points);
		CHECK(lab::check_paced(lab::Governor(CEILING), l.base_ms, l.per_k, 1.5, l.period, l.burst, l.light_ms) == "");
	}
}

TEST_CASE("governor: O34 where refreshes are lost a few in a hundred whatever the budget: what the one-second count cut is taken back (Stage 559)") {
	// (a display of 115 Hz, 8.7 ms a frame; the host's own 9.0; on a display 9.0 of the GPU's: one refresh in twelve)
	CHECK(lab::check_governor(lab::Governor(CEILING), 8.7, 0.0, 1.5, 6000, 600) == "");
	CHECK(lab::check_governor(lab::Governor(CEILING), 9.0, 0.0, 1.5, 6000, 600) == "");
	const lab::Paced p = lab::paced(lab::Governor(CEILING), 9.0, 0.0, 1.5, 1, 1, 5.0);
	MESSAGE("a mean budget of " << p.points);
	CHECK(p.points > 0.6 * CEILING);
}

TEST_CASE("governor: O34's self-test on a display: it fires on Stage 511's rule, its late frames each a miss, its cuts judged by how long a missed frame is and what failed tried again within a second; and on a budget held too low (Stage 559)") {
	lab::Governor::Rules each;
	each.by_refresh = each.by_mean = each.remembers = false;
	const std::string a = lab::check_paced(lab::Governor(CEILING, lab::Governor::TARGET_MS, each), 4.5, 0.02, 1.5, 1, 1, 5.0);
	CHECK(a.rfind("O34", 0) == 0);
	MESSAGE(a);
	const std::string b = lab::check_paced(lab::Governor(CEILING, lab::Governor::TARGET_MS, each), 5.0, 0.05, 1.5, 9, 3, 5.0);
	CHECK(b.rfind("O34", 0) == 0);
	MESSAGE(b);
	lab::Governor::Rules still; // (one that never raises again)
	still.raise_after = 1 << 20;
	still.probes = still.falls = false;
	lab::Governor low = lab::Governor(CEILING, lab::Governor::TARGET_MS, still);
	low.lift(); // (at the floor)
	const std::string d = lab::check_paced(low, 4.0, 0.03, 1.5, 1, 1, 5.0);
	CHECK(d.rfind("O34", 0) == 0);
	MESSAGE(d);
}

// (measured on the M3 Pro, precipitate's opening: nothing asked for a second, then every pixel's corrections)
TEST_CASE("governor: every pixel asking at once after a rest: the budget rested lower, and one long frame is no slow loss, whose small cut would hold the next (Stage 559)") {
	// refreshes lost over the burst's first 24 frames, 6 ms + 0.05 a thousand points spent, what is asked told two frames late
	const auto burst = [](lab::Governor::Rules rules) {
		lab::Governor g(CEILING, lab::Governor::TARGET_MS, rules);
		double points = g.points(), asks = 1683000.0, lost = 0.0;
		double told[3] = {};
		for (int i = 0; i < 144; ++i) {
			const double want = i < 120 ? 0.0 : asks, spent = std::min(want, points);
			const double ms = std::max(6.0 + 0.05 * spent / 1000.0, lab::Governor::TARGET_MS);
			asks -= i < 120 ? 0.0 : spent;
			lost += ms / lab::Governor::TARGET_MS - 1.0;
			points = g.frame(ms, 1.0, 0.0, told[2]);
			told[2] = told[1];
			told[1] = told[0];
			told[0] = want;
		}
		return lost;
	};
	lab::Governor::Rules whole;
	whole.rests = false;
	const double now = burst({}), then = burst(whole);
	MESSAGE("refreshes lost in the burst: " << now << ", from the whole budget " << then);
	CHECK(now < 0.6 * then);
	// a rest brings it no lower than that, nor raises one already lower; asked again and kept, it is whole again
	lab::Governor g(CEILING);
	for (int i = 0; i < 600; ++i) {
		g.frame(lab::Governor::TARGET_MS, 1.0, 0.0, 0.0);
	}
	CHECK(g.points() == lab::Governor::RESTING);
	int whole_at = -1;
	for (int i = 0; i < 400 && whole_at < 0; ++i) {
		whole_at = g.frame(7.0, 1.0, 0.0, 1e6) >= CEILING ? i + 1 : -1;
	}
	MESSAGE("whole again after " << whole_at << " frames");
	CHECK(whole_at > 0);
	CHECK(whole_at <= 60);
}
