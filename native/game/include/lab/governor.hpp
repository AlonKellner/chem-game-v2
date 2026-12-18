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
	// the least budget (Stage 511: half of Stage 187's, which was set by a zoomed bath of 50 ms at any: the tubes seen six
	// times closer at rest cost 6 ms and 0.19 a thousand points on the M3 Pro, 11.6 at 30,000 and 8.8 at this)
	static constexpr double FLOOR = 15000.0;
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
	// (Stage 496) a load grown by this since the budget was set for it (a view come closer, a vessel brought) begins with
	// the budget's share of what it was, not with what the light load left whole
	static constexpr double GROWN = 1.25;
	// (Stage 511) frames kept raise the budget only where the pixels asked for this share of it: one kept while nothing
	// was spent says nothing of what a frame that spends it would cost
	static constexpr double SPENT = 0.8;
	// (Stage 559) and a budget unspent for RESTING_FRAMES rests at RESTING: every pixel may ask at once in the next frame (a
	// bench first shown, its gas begun), which is traced before what it costs is known (precipitate's opening: 0 points
	// asked, then 1,683,000: frames of 14 to 38 ms for nine frames from the whole budget, 9 to 13 from a third of it)
	static constexpr int RESTING_FRAMES = 24;
	static constexpr double RESTING = 100000.0;
	// (Stage 559) a late frame within half a refresh of its target is a miss only where the frame on neither side of it makes
	// it up: a display keeps a frame or two in hand, so one 11 ms long with one of 5 beside it misses no refresh, and fizz's
	// waiting is such pairs at any budget; counted as misses, its cuts were judged by that noise and taken back, and its
	// budget wandered up to where it did miss (37 of its 218 half seconds stuttering; none at half that budget)
	static constexpr double UNSURE = 1.5;
	// (Stage 559) a budget raised and missed at is known to fail: raises come as quickly as ever up to this share of it, and
	// past it after a wait doubled at each failure, to this many frames (eight seconds: a trial costs a stutter, and what
	// it could buy is a quicker settling)
	static constexpr double NEAR_FAILED = 0.9;
	static constexpr int FAILED_WAIT_MOST = 1024;
	// (Stage 559) and a budget a little over what the display keeps loses a refresh in every ten frames or more, never two in
	// WINDOW: LOST of them in the last LOST_FRAMES (a second) lower it, by the least cut
	static constexpr int LOST_FRAMES = 120;
	static constexpr double LOST = 2.5;
	// such cuts are judged together, one being too small to tell: once they come to LEAK_CUT of the budget and refreshes are
	// lost at over LEAK_LESS of the rate they were, they bought nothing (a display of 115 Hz, the host's own time) and are taken back
	static constexpr double LEAK_CUT = 0.75, LEAK_LESS = 0.5;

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
		bool by_load = true; // (Stage 496) a grown load begins with less
		bool by_asked = true; // (Stage 511) a budget nobody asks is not raised
		bool by_arrival = true; // (Stage 511) nothing is judged, held or raised by the frames of a view still arriving
		bool by_refresh = true; // (Stage 559) a late frame the ones beside it make up is no miss
		bool by_mean = true; // (Stage 559) a cut that leaves fewer frames missed bought something, however long each still is
		bool rests = true; // (Stage 559) an unspent budget rests lower
		bool remembers = true; // (Stage 559) the budget a raise failed at is remembered
	};

	// target_ms 0 or less: off, the budget always the ceiling
	explicit Governor(double ceiling, double target_ms = TARGET_MS) : Governor(ceiling, target_ms, Rules{}) {}
	Governor(double ceiling, double target_ms, Rules rules);

	// One frame's measure: its time from the frame before to it, and its CPU's part (what no budget of rays
	// shortens: the screen, the scene, the pass sent, the list painted), ms. Returns the next frame's budget. (Stage 496)
	// `load`: the pixels read by rays, what a view's cost follows (0: not told). (Stage 511) `asked`: the points the pixels
	// asked of the budget, a few frames late (under 0: not told, and every frame kept counts toward a raise); `arriving`:
	// the frame is one of a view just come to rest, its pixels still traced in turns
	double frame(double frame_ms, double cpu_ms, double load = 0.0, double asked = -1.0, bool arriving = false);
	// (Stage 496) One that is a level of detail's (Detail, below: its misses lower the level, the budget stays): where it
	// kept the target the budget holds for its load, and a closer view's growth is counted from there. (Stage 521) A budget
	// a lift's settling lowered is raised again by such frames, as by any that spend it
	double lifted(double frame_ms, double cpu_ms, double load, double asked = -1.0);
	// (Stage 521) the limits on a ray were lifted: its pixels ask anew, of rays that cost more. A settled view's budget is
	// whole for want of asks, not because a frame that spends it keeps the target (a vessel of 3,000 pixels: one frame of
	// 42 ms on a modelled GPU), so the lift begins with the floor's points and is raised as its frames keep it
	double lift();
	double points() const { return points_; }
	double ceiling() const { return ceiling_; }
	double target_ms() const { return target_ms_; }
	// whether it is holding the budget under its ceiling now (what a player is shown, GPU_QUALITY §4.4)
	bool lowered() const { return points_ < ceiling_; }
	// (Stage 521) whether no fewer rays can answer a miss now: the budget at its floor, or held after a cut that bought nothing
	bool answered() const { return points_ > FLOOR && hold_ <= 0; }
	// (Stage 511) whether the pixels asked, and were given it all: the budget holds nothing back though it is lowered
	bool unspent(double asked) const { return rules_.by_asked && asked >= 0.0 && asked < SPENT * points_; }

private:
	double ceiling_, target_ms_;
	Rules rules_;
	double points_;
	double load_ = 0.0; // (Stage 496) the load the budget was set for
	int misses_ = 0, kept_ = 0, wait_ = RAISE_AFTER, since_raise_ = 1 << 20;
	// (Stage 216) the last WINDOW frames, whether each missed and its time (a ring, `recent_at` the next)
	bool recent_missed_[WINDOW] = {};
	double recent_ms_[WINDOW] = {};
	int recent_at_ = 0;
	void forget(); // (the window emptied: a cut's frames are judged afresh)
	bool cut_since_raise_ = false;
	// the cut being judged: the budget before it, the frames that missed before it, the frames since
	bool judging_ = false;
	double last_ms_ = 0.0; // (Stage 559) the frame before
	bool unsure_ = false; // and whether it is a miss unless this one makes it up
	bool after_late_[JUDGE_SKIP + PROBE_FRAMES] = {}; // (Stage 559) whether each of a judgement's frames missed
	double before_mean_ms_ = 0.0; // (Stage 559) the window's mean before the cut, kept frames and missed
	double failed_reach_ = 0.0; // what a frame could reach then
	double failed_ = 0.0, good_ = 0.0; // (Stage 559) the budget a raise missed at (0: none known), the one before the last raise
	int failed_wait_ = RAISE_AFTER, since_failed_ = 0; // the wait before it is tried again, the frames kept toward that
	void failed_reset();
	double lost_[LOST_FRAMES] = {}; // each frame's refreshes over its own, since the last change of the budget
	int losts_ = 0, unspent_ = 0;
	double leak_from_ = 0.0, leak_rate_ = 0.0; // the budget before the first of such cuts (0: none), and the refreshes lost a frame then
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

// (Stage 559) O34 (h): the same on a display that hands out a refresh at a time, its frames as a host measures them (from
// one's start to the next's, IN_HAND of them waiting to be shown; one start in five 3 ms late). `burst` frames in every
// `period` cost base + per_k * points / 1000 ms, the rest `light_ms`. After the first `settle` of `frames` it misses no more than PACED_MOST of the refreshes, and its mean
// budget is at least half the most that, held, misses no more than a quarter of that.
struct Paced {
	double missed = 0.0; // the share of the refreshes missed
	double points = 0.0; // the mean budget
};
constexpr double PACED_MOST = 0.01;
constexpr int IN_HAND = 2;
// (a governor of no target holds its ceiling: a budget fixed)
Paced paced(Governor governor, double base_ms, double per_k, double cpu_ms, int period, int burst, double light_ms, int frames = 6000, int settle = 600);
std::string check_paced(Governor governor, double base_ms, double per_k, double cpu_ms, int period, int burst, double light_ms);

// The limits on a ray the picture is drawn with (GAME_SPEC §12.3 "The limits the picture is drawn with", Stage 465;
// docs/TDD_484_LIMITS_BY_THE_FRAME.md): the legs of a ray walked, the wavelengths it is traced at, how often it may be
// turned back inside a body and how many of a body's surfaces it may meet, and the eighths of its corrections a pixel
// whose rays go one way asks. As made: Stage 465's five, the picture's level 0.
struct RayLimits {
	int legs = 2, wavelengths = 1, turns = 0, meetings = 4, one_way = 0;
};

// The level of detail the picture's rays are traced at, held to the frame (Stage 484, the user's ask: the limits
// turned on and off by the frame rate, as the passes are shown while others compile). The picture starts with the
// five limits (level 0); a level lifts some, in the order of what lifting shows for what it costs; the last is the
// picture with none, the truth's. A host gives each frame's time and its CPU's part, as to the rays' governor, with
// whether that governor's budget is whole (a lift is tried only then: a frame that cannot afford its rays affords no
// detail), and the frame's load (the pixels read by rays: what a view's cost follows, TDD 465 §2).
// A frame's time tells no room under the target (a display hands out whole refreshes), so a lift is a trial: after
// frames kept for a wait the level goes up, through every step not known to fail under this load (a light bench is at
// the picture with none in one lift), and comes back where its frames miss, by what they missed by; each step passed
// on the way down is known to fail under that load and is tried alone after, and a lift taken back makes its wait
// four times as long (to a minute), so a steady load tries a level it cannot afford ever more rarely. A load fallen
// by a quarter is a new one: what failed under the old is forgotten. Frames missed under a load come by itself (a
// closer view, a pour) lower the level the same way, to level 0 at the lowest, where the rays' governor takes over.
// (Stage 521) A lift is judged by its settled frames. Its pixels are traced again in turns and then ask for their
// corrections: a load of its own, as a view come to rest is, whose frames say nothing of what the level costs once it has
// settled (Le Chatelier's tubes at the fit: lifted to none, frames of 14 to 32 ms for half a second, under 6 after; judged
// by those, every lift was taken back). So after a lift nothing is judged while its pixels are traced, nor while they ask
// for all the rays' budget gives: those frames are the rays' governor's. A lift whose corrections are not in within
// SETTLE_MOST_MS, or whose frames miss with the budget at its least, is one the frame does not afford.
class Detail {
public:
	static constexpr int LEVELS = 5;
	// the frames after a change that are not the new level's: the GPU a frame or two behind, and the frame in which every
	// pixel a lift changed is traced again
	static constexpr int SKIP = 3;
	static constexpr double LIFT_AFTER_MS = 500.0; // frames kept for this long before a lift is tried
	// the frames are missed where the last Governor::WINDOW of them took this many refreshes more than their own (a
	// frame counted a refresh over at the most, half a refresh under at the least): two dropped refreshes, or every
	// frame an eighth over; a late frame the next makes up and one slow frame are not
	static constexpr double TREND = 1.25;
	static constexpr double WAIT_GROWS = 4.0, WAIT_MOST_MS = 60000.0; // a lift taken back: its wait, the longest
	// frames missed within this of a lift (or twice its wait), under the load the lift was made under (within MOVED of
	// it), are that lift's; under another (a view come closer) they are the load's
	static constexpr double BLAME_MS = 5000.0;
	static constexpr double MOVED = 0.25; // a load moved by this share is another load
	// (Stage 521) and a level is kept where its frames keep the target on the mean: the last MEAN_FRAMES of them, each
	// counted half a refresh over at the most, no more than EVEN of it (TREND alone let a steady 9.2 ms stand for 8.33)
	static constexpr int MEAN_FRAMES = 48;
	static constexpr double EVEN = 1.03;
	static constexpr double SETTLE_MOST_MS = 4000.0; // (Stage 521) how long a lift's corrections may take the whole budget
	// what each lift multiplies a frame's rays by, about (TDD 465 §3, the tubes seen close): a lowering's aim alone
	static constexpr double STEP[LEVELS - 1] = { 1.3, 1.35, 1.5, 1.4 };

	// The tunables, for the check's self-tests: a Detail made wrong on purpose.
	struct Rules {
		bool lifts = true;
		bool lowers = true;
		bool backs_off = true; // a lift taken back waits longer before the next
		bool settles = true; // (Stage 521) a lift is judged once its pixels have settled (Stage 484: from its fourth frame)
		bool answers = true; // (Stage 521) and at once where the rays' budget has no answer to its misses
		bool by_hand = true; // (Stage 580) no lift while a person works, and a miss then is answered at level 0
	};

	// The limits at a level: 0, Stage 465's five; 1, the meetings (sixteen a body, four turnings back); 2, the branch
	// inside a vessel; 3, the four wavelengths; 4, the one-way pixels' corrections: none
	static RayLimits limits(int level);

	// target_ms 0 or less: off, the level as it is (0 as made)
	explicit Detail(double target_ms = 0.0) : Detail(target_ms, Rules{}) {}
	Detail(double target_ms, Rules rules);

	// One frame's measure. Returns the level the next frame's rays are traced at. (Stage 521) `tracing`: a lift's pixels are
	// still being traced again; `least`: the
	// rays' budget has no answer to a miss (Governor::answered: at its floor, or a cut of it bought nothing)
	// (Stage 580) `working`: a person works on the screen (a hand at work, the view moving). Where a gesture changes what is
	// drawn, a frame at a lifted level costs the most (molar_volume's and isopycnic's acting frames missed at the picture with
	// none), and a level lifted while a hand moves is the one its next change finds dearest: none is lifted then (its frames
	// count toward no lift), and a miss then goes down to level 0 at once, where the rays' budget answers, not a step a
	// judgement (some twenty frames of 11 to 15 ms from the full level, TDD 559 §5)
	int frame(double frame_ms, double cpu_ms, bool whole, double load, bool tracing = false, bool least = false, bool working = false);
	// (Stage 521) whether the last lift's pixels have yet to settle: the frame is the rays' governor's
	bool settling() const { return settling_; }
	int level() const { return level_; }
	int lifts() const { return lifts_; } // how many lifts were made
	// what a pixel keeps of its rays is a lower level's where this moved: they are traced again (and a pixel at rest
	// asks again). It moves with a lift; a lowering traces nothing again: what was traced with fewer limits holds
	int tag() const { return tag_; }
	double target_ms() const { return target_ms_; }

private:
	double target_ms_;
	Rules rules_;
	int level_ = 0, lifts_ = 0, tag_ = 0, skip_ = 0;
	int lifted_to_ = -1, lifted_from_ = 0; // the level the last lift made (and from), while no lowering has answered it
	double since_lift_ms_ = 0.0, kept_ms_ = 0.0, lift_load_ = 0.0;
	bool settling_ = false; // (Stage 521)
	double settle_ms_ = 0.0; // since its last pixel was traced
	double wait_ms_[LEVELS - 1], fail_load_[LEVELS - 1] = {};
	bool recent_missed_[Governor::WINDOW] = {};
	double recent_over_[Governor::WINDOW] = {}; // a missed frame's time over what it could reach
	int recent_at_ = 0;
	double even_[MEAN_FRAMES] = {}; // (Stage 521)
	int evens_ = 0; // how many since the level was set
	void forget();
};

// O40 (GAME_SPEC §18): a Detail on a GPU whose frame at level k costs base_ms + rays_ms * mult[k] (mult[0] 1; a CPU's
// part of cpu_ms; `vsync`: handed out in whole refreshes of the target) holds the frame and shows what it affords.
// Over `frames` frames from level 0, the load `rays_ms` until frame `change` and `rays2_ms` after (change 0: one
// load), judged on the frames after the first `settle` of the last load: (a) where level 0 keeps the target, at least
// nine frames in ten keep it; (b) the mean level is within half a level of the highest that keeps the target; (c) no
// more than LIFTS_MOST lifts are made there (a steady load is not tried again and again); (d) the level never leaves
// [0, LEVELS). Where `hitch` is over 0, one frame in `hitch` takes a refresh more whatever the level (a host's own
// slow frame, measured on the M3 Pro one in some 36: TDD 484 §4), and the same holds. "" when it holds, else what
// failed, starting "O40".
constexpr int DETAIL_LIFTS_MOST = 2;
std::string check_detail(Detail detail, double base_ms, double rays_ms, const double mult[Detail::LEVELS], double cpu_ms, bool vsync = true, int frames = 14400, int settle = 3600, int change = 0, double rays2_ms = 0.0, int hitch = 0);

// How much of the screen has taken the last lift up (Stage 521, GAME_SPEC §12.3 "A lift is taken up in turns"): PIXELS of
// those read by rays a frame, as many as are traced again in some 2 ms at level 0 (Stage 464's share of moved pixels), and
// half as many after each frame that misses, down to SLOWEST (a higher level's cost more: 5 ms of them, and a level
// the frame keeps once it has them would be refused for its own tracing); a tenth more after each that keeps.
class LiftTurns {
public:
	static constexpr double PIXELS = 4096.0, SLOWEST = 1024.0;
	static constexpr int FRAMES_MOST = 480; // however many pixels
	void begin() {
		share_ = 0.0;
		pace_ = PIXELS;
	}
	// one frame made with `load` pixels read by rays, the frame before it within its target (`kept`); the share that has
	// taken it up in that frame
	double frame(double load, bool kept = true) {
		if (share_ < 1.0) {
			pace_ = kept ? (pace_ * 1.1 < PIXELS ? pace_ * 1.1 : PIXELS) : (pace_ * 0.5 > SLOWEST ? pace_ * 0.5 : SLOWEST);
			const double step = load > pace_ ? pace_ / load : 1.0;
			share_ = share_ + (step > 1.0 / FRAMES_MOST ? step : 1.0 / FRAMES_MOST);
			share_ = share_ > 1.0 ? 1.0 : share_;
		}
		return share_;
	}
	double share() const { return share_; }
	bool slowest() const { return pace_ <= SLOWEST; }

private:
	double share_ = 1.0, pace_ = PIXELS;
};

// O40 (e) (GAME_SPEC §18; Stage 521): the two held together, as a host runs them. A settled frame at level k costs
// base_ms + rays_ms * mult[k]; a pixel a lift traces again costs trace_ms * mult[k] a thousand, and then asks `asks` points
// of the rays' budget, per_k * mult[k] ms a thousand spent. Over `frames` frames from level 0: the mean level over the last
// quarter is no more than half a level under the highest that keeps the target with its pixels' corrections at the rays'
// least budget (one that keeps it only with none left misses it until then), nor over the highest whose settled frames
// keep it, and the frames of the lifts (from each to its settling) are within `LIFT_FRAMES` of the target on the mean,
// with no more than LIFT_MISSES in a row a quarter over it (where level 0 keeps it at the rays' least). "" when it holds, else what failed ("O40").
constexpr double LIFT_FRAMES = 1.3;
constexpr int LIFT_MISSES = 24; // the most frames in a row a quarter over the target (a little over it is EVEN's to find): a fifth of a second
std::string check_lifts(Detail detail, Governor governor, double load, double base_ms, double rays_ms, const double mult[Detail::LEVELS], double trace_ms, double asks, double per_k, double cpu_ms = 3.0, int frames = 4800);

} // namespace lab
