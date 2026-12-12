#pragma once

#include <string>
#include <vector>

// The frame's ray budget held to what a frame costs (GAME_SPEC §12.2, Stage 187; the redesign's T-GPU-4, and the
// governor of docs/roadmap/GPU_QUALITY.md §4). The optical pass spends the rays its pixels ask, up to the frame's
// budget (Stage 33: 300,000 points); where many pixels ask at once (a vessel seen close, its pixels unsettled; a
// stir's spin-up; every history started again) a frame at the whole budget costs many refreshes. A host times each
// frame (one frame to the next: the GPU gives no timestamps on Metal) and its CPU's part, and traces the next
// frame's rays under the budget this gives: lowered while frames miss the target and the GPU is what is slow, raised
// again while they keep it (Stage 293: where the CPU's part is itself over the target, the frame is held to that part,
// not left at the ceiling). What the rays find is the same: a pixel settles over more frames.
namespace lab {

class Governor {
public:
	static constexpr double TARGET_MS = 1000.0 / 120.0; // a refresh of the user's display (R-GPU-5)
	static constexpr double SLACK = 1.1; // a frame within a tenth over the target keeps it (a display hands out whole refreshes)
	static constexpr double FLOOR = 30000.0; // the least budget (a zoomed bath's frame 50 ms at it on the M3 Pro, 170 at 300k)
	static constexpr double STALL_MS = 1000.0; // a frame longer than this is a stall (a shader's first compile), not the pass
	// (Stage 216) misses among the last WINDOW frames before it lowers: one slow frame is not a trend, and a load that
	// misses every other frame (a zoomed bath re-coloured at each lab step, at rest between) is one. O34's own measure:
	// nine frames in ten keep the target
	static constexpr int MISSES = 2;
	static constexpr int WINDOW = 10;
	static constexpr double LEAST_CUT = 0.5, MOST_CUT = 0.9; // a lowering's factor, within these
	static constexpr double RAISE = 1.25;
	static constexpr int RAISE_AFTER = 8, RAISE_AFTER_MOST = 128; // frames kept before a raise; doubled when a raise misses, halved when one holds
	// a cut is judged by the frames after it: where they are shorter by less than FUTILE of what the cut would buy a
	// frame that is all rays (a settled bench's re-keying, the CPU's steps), it is taken back and the budget held so
	// (Stage 293: eight, from four, after the first two, which are the budget's before it: the GPU a frame or two behind,
	// and the tubes seen close 14 to 100 ms a frame by turns, where four took back good cuts by chance)
	static constexpr int PROBE_FRAMES = 8, JUDGE_SKIP = 2;
	// (Stage 434: 0.15, from a quarter: fizz's cuts bought a fifth, its frames between its heap's asking under the budget)
	static constexpr double FUTILE = 0.15;
	static constexpr double PROBE_FUTILE = 0.125; // a probe's raise taken back where it costs this share (Stage 293's half a quarter)
	static constexpr int HOLD = 120;
	static constexpr double HOLD_BROKEN = 1.5; // (Stage 293) the last four frames' mean over the judged ones' by this: a new load
	// (Stage 303) frames after a cut that take past their CPU's part under this share of what the frames before it took:
	// the GPU hides under the CPU now, and the budget before the cut is tried again at once (the room's view come to
	// rest: 30 ms to 13 at a CPU's 10, at any budget)
	static constexpr double QUIET = 0.25;

	// The tunables, for the check's self-tests (O34): a governor made wrong on purpose.
	struct Rules {
		int raise_after = RAISE_AFTER;
		bool back_off = true; // a raise followed soon by a miss doubles the wait before the next
		// (Stage 293) a frame comes down to its CPU's part at best: a miss is a frame over the longer of the target and
		// its CPU's part, and a cut aims at that; a frame its CPU's part explains lowers nothing
		bool cpu_holds = true;
		bool cpu_blocks = false; // (the self-test's: Stage 187's rule, a CPU's part over the target lowered nothing at all)
		bool probes = true; // (Stage 293) misses no cut answers (at the floor, held) try a raise, judged
		bool judges = true; // a cut that shortens nothing is taken back
		bool falls = true; // (Stage 303) a cut whose frames came down to their CPU's part tries the budget before it again
		bool in_a_row = false; // (Stage 216's self-test: misses counted only in a row, as Stage 187 counted them)
		double futile = FUTILE; // (Stage 434's test: Stage 293's quarter)
	};

	// target_ms 0 or less: off, the budget always the ceiling
	explicit Governor(double ceiling, double target_ms = TARGET_MS) : Governor(ceiling, target_ms, Rules{}) {}
	Governor(double ceiling, double target_ms, Rules rules);

	// One frame's measure: its time from the frame before to it, and its CPU's part (what no budget of rays
	// shortens: the screen, the scene, the pass sent, the list painted), ms. Returns the next frame's budget.
	double frame(double frame_ms, double cpu_ms);
	double points() const { return points_; }
	double ceiling() const { return ceiling_; }
	double target_ms() const { return target_ms_; }
	// whether it is holding the budget under its ceiling now (what a player is shown, GPU_QUALITY §4.4)
	bool lowered() const { return points_ < ceiling_; }

private:
	double ceiling_, target_ms_;
	Rules rules_;
	double points_;
	int misses_ = 0, kept_ = 0, wait_ = RAISE_AFTER, since_raise_ = 1 << 20;
	// (Stage 216) the last WINDOW frames, whether each missed and its time (a ring, `recent_at` the next)
	bool recent_missed_[WINDOW] = {};
	double recent_ms_[WINDOW] = {};
	int recent_at_ = 0;
	void forget(); // (the window emptied: a cut's frames are judged afresh)
	bool cut_since_raise_ = false;
	// the cut being judged: the budget before it, the frames that missed before it, the frames since
	bool judging_ = false;
	double before_points_ = 0.0, before_ms_ = 0.0, cut_ = 1.0, reach_ms_ = 0.0, cut_cpu_ms_ = 0.0;
	// (Stage 293) the raise being judged is a probe's (`judging_` too); the misses no cut answered since the last kept
	// frame or cut, and their sum
	bool probing_ = false;
	int stuck_ = 0, stuck_missed_ = 0, probe_wait_ = RAISE_AFTER, since_probe_ = 1 << 20;
	double stuck_ms_ = 0.0, stuck_past_ms_ = 0.0, before_past_ms_ = 0.0; // (and what each took past its CPU's part)
	void calm_reset();
	double after_[JUDGE_SKIP + PROBE_FRAMES] = {};
	double after_past_[JUDGE_SKIP + PROBE_FRAMES] = {}; // (Stage 303) what each took past its CPU's part
	int afters_ = 0, hold_ = 0;
	double hold_ms_ = 0.0; // (Stage 293) the frames that judged the held cut
	double miss_ms_ = 0.0; // the missed frames' mean, for the cut's judgement
	void judge();
};

// O34 (GAME_SPEC §18): a governor on a GPU whose frame costs base + per_k * points / 1000 ms (and a CPU's part of
// cpu_ms) holds the frame; (Stage 216) where `period` is over 1, one frame in `period` so, the rest `light_ms` whatever
// the budget (a zoomed bath re-coloured at each lab step, at rest between). Over `frames` frames from its ceiling, after the first `settle`: (a) at least nine frames
// in ten keep the target where the floor can (base + per_k * FLOOR / 1000 within it); (b) its mean budget is at least
// six tenths of the most that keeps the target (it does not starve the pass), or its ceiling where that keeps it;
// (c) its budget never leaves [FLOOR, ceiling], and a frame its CPU's part explains never lowers it. (Where the rays cost
// nothing, per_k 0, the most that keeps the target is its ceiling: a cut there buys nothing.) (Stage 293) The target
// in (a) and (b) is the longer of the target and the CPU's part (what fewer rays can bring a frame to), and (d) where
// the rays cost a steady load something and its ceiling misses that, its mean frame is within a quarter of the frame
// at the most budget that keeps it, the floor's where none does. (Stage 303) (e) Where the first `heavy` frames are
// `heavy_ms` whatever the budget (a view come to rest, its pixels starting again), the mean budget over the
// FALLEN_FRAMES after them is at least eight tenths of the most that keeps the load that follows. "" when it holds,
// else what failed, starting "O34".
constexpr int FALLEN_FRAMES = 60;
std::string check_governor(Governor governor, double base_ms, double per_k, double cpu_ms, int frames = 600, int settle = 120, int period = 1, double light_ms = 0.0, int heavy = 0, double heavy_ms = 0.0);

} // namespace lab
