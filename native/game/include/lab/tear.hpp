#pragma once

#include "lab/optics_scene.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// What moves is shown where it is (Stage 578, GAME_SPEC §12.3, §18 O50, docs/TDD_578_WHAT_MOVES.md; R-SMOOTH-1): while
// a body moves across the screen, what a frame shows of it is held to the truth of that frame's scene, pixel by pixel,
// and a pixel visibly off it is asked what it shows instead. One that shows an earlier frame's truth is torn: a piece of
// the body where it was (lagging), a piece of it not there yet (a hole), or the body where it no longer is (a ghost).
// A picture torn so reads as a thing shattered; one that is merely noisy, or a frame behind as a whole, does not.
namespace lab {

// A frame's count, over the sampled pixels of the boxes of the bodies that moved in the last frames.
struct TearFrame {
	bool moved = false; // a body's rectangle moved between the scene before and this one
	bool judged = false; // a move within the frames held: the counts below are of this frame
	int64_t pixels = 0; // the sampled pixels judged
	int64_t covered = 0; // of them, those a moved body's rectangle holds now and a body covers
	int64_t changed = 0; // those whose truth the moves held changed by more than Tear::CHANGED (what a move asks to be drawn anew)
	int64_t ghost = 0; // shows a moved body that is no longer there
	int64_t hole = 0; // a moved body is there, and what was there before it is shown
	int64_t lagging = 0; // a moved body was there and is: it is shown as it was
	int64_t off = 0; // visibly off the truth, and no earlier frame's truth explains it (a first batch's noise, what is seen through glass)
	// (Stage 583) of those, the places where a moved body is over another: one a moved body covers now, within the rectangle of
	// a body that bends the view and has not moved (what is seen there is both, and only one of them went)
	int64_t over = 0, over_changed = 0, over_torn = 0, over_off = 0;
	double over_share() const { return over_changed > 0 ? static_cast<double>(over_torn) / static_cast<double>(over_changed) : 0.0; }
	// (Stage 583) jumped: what a place shows changed since the frame before by visibly more than its truth did (EYE_VISIBLE
	// more on the eye metric), of the places a move changed; and of those over another. A place that waits shows an earlier
	// frame and then catches up at once: in tiles side by side that do so on different frames, a picture in strips that
	// flicker, which the eye reads as broken where the count of what is torn in a frame sees no worse than blocks of a
	// pixel or two of now (the user's look, 2026-12-19)
	int64_t jumps = 0, over_jumps = 0;
	double jump_share() const { return changed > 0 ? static_cast<double>(jumps) / static_cast<double>(changed) : 0.0; }
	double over_jump_share() const { return over_changed > 0 ? static_cast<double>(over_jumps) / static_cast<double>(over_changed) : 0.0; }
	int64_t torn() const { return ghost + hole + lagging; }
	// the torn share of what the moves changed (0 with nothing changed)
	double share() const { return changed > 0 ? static_cast<double>(torn()) / static_cast<double>(changed) : 0.0; }
};

// A body whose rectangle on the screen moved between two scenes (left, top, width, height: as it was and as it is), told
// from one scene to the next as the scene's own composing tells it: by its id, and which of that id's bodies it is.
struct TearMove {
	float id = 0.0f;
	int nth = 0;
	std::array<float, 4> was{}, is{};
};
std::vector<TearMove> tear_moves(const OpticsScene &before, const OpticsScene &now);

// The measure, a play's frames given one by one. The truth is read once a scene (optics_pixel, on every `step`-th
// pixel of the screen from step / 2: the same places at every frame), and kept for the last KEPT scenes at each place.
class Tear {
public:
	static constexpr int KEPT = 8; // the scenes before this one whose truth a place keeps
	static constexpr int HELD = 16; // the frames after a move its boxes are still judged (the longest stride is 8)
	static constexpr int VIEW_HELD = 40; // (Stage 621) after a view's change: an arrival's turns are 32 frames at the most
	static constexpr double CHANGED = 4.0; // the eye metric: half of what is visible side by side (SmoothMeasure::moved)
	explicit Tear(int step = 2) : step_(step < 1 ? 1 : step) {}
	// (Stage 621) the room's part of the screen (Ui::view_room), judged whole on a view's change; none: the whole screen
	void room(int x0, int y0, int x1, int y1) { room_ = { x0, y0, x1, y1 }; }
	// (Stage 621) Only the places within (left, top, right, bottom) judged: the part of the screen a study's frames hold
	// (a view's change moves all of it)
	void within(int x0, int y0, int x1, int y1) { within_ = { x0, y0, x1, y1 }; }
	// What the pass shows at a pixel of the screen (sRGB-encoded, as OpticsFrames::shown and a host's picture; alpha 0
	// where it leaves the pixel clear for a panel painted over it: such a pixel is not judged).
	using Shown = std::function<void(int x, int y, double rgba[4])>;
	// One frame: its scene, and what is shown of it.
	TearFrame frame(const OpticsScene &scene, const Shown &shown);
	// The box of everything judged in the last frame (left, top, right, bottom; empty: right <= left).
	std::array<int, 4> box() const { return box_; }
	// The last frame's judged box as it was shown, for a picture of it later (tear_strip): what each pixel showed and the
	// kind of the sample's place it is nearest. Cheap: nothing of the truth is read.
	struct Shot {
		std::array<int, 4> box = { 0, 0, 0, 0 };
		std::vector<uint8_t> shown; // rgb, rows from the top
		std::vector<uint8_t> kinds; // 0 as the truth, 1 ghost, 2 hole, 3 lagging, 4 off
	};
	Shot shot(const Shown &shown) const;
	int64_t truths() const { return truths_; } // the pixels' truths read so far (the measure's cost)
	// (Stage 1747) What reads a pixel's truth (none: optics_pixel), for a study that holds several pictures to one truth
	// and reads it once (called from several threads at once)
	using Truth = std::function<void(const OpticsScene &scene, int x, int y, double rgba[4])>;
	void truth(Truth read) { truth_ = std::move(read); }
	// (Stage 1747) a place's truth in the frame being judged, L*a*b*, for a Shown that asks it; none: not a place judged
	const std::array<float, 3> *truth_now(int x, int y) const;

private:
	struct Moment {
		std::array<float, 3> lab{};
		bool in_moved = false; // a moved body's rectangle held the place then, and a body covered it
		bool over = false; // (Stage 583) and the rectangle of a body that bends the view and has not moved held it too
	};
	struct Place {
		std::array<Moment, KEPT + 1> ring{}; // [0] the scene now, then the scenes before it, the latest first
		int count = 0;
		uint8_t kind = 0; // the last frame's: 0 as the truth, 1 ghost, 2 hole, 3 lagging, 4 off
		std::array<float, 3> seen_last{}, truth_last{}; // (Stage 583) what it showed in the frame before, and its truth then
		bool judged_last = false;
	};
	struct Box {
		int x0 = 0, y0 = 0, x1 = 0, y1 = 0, frame = 0, held = HELD;
	};
	int step_;
	std::array<int, 4> room_ = { 0, 0, 1 << 30, 1 << 30 };
	std::array<int, 4> within_ = { 0, 0, 1 << 30, 1 << 30 };
	int frame_ = 0;
	bool have_ = false;
	OpticsScene before_; // the scene of the frame before
	std::vector<Box> boxes_; // the moved bodies' rectangles of the frames held, as they were and as they are
	std::vector<std::pair<float, int>> moved_; // the bodies that moved in the frames held: each its id and which of that id's it is
	std::unordered_map<uint32_t, Place> places_;
	std::array<int, 4> box_ = { 0, 0, 0, 0 };
	int64_t truths_ = 0;
	Truth truth_;
};

// A shot as a picture for a person: what was shown, the truth of `scene` (the shot's frame's), and where each kind is
// (ghost red, hole blue, lagging yellow, off grey, over the truth dimmed), side by side; rgb, rows from the top. The truth
// is read at every `every`-th pixel of the box across and down (thousands of rays each): for the frames worth a look alone.
std::vector<uint8_t> tear_strip(const OpticsScene &scene, const Tear::Shot &shot, int &w, int &h, int every = 2);

// O50 (GAME_SPEC §18): in a judged frame of a straight move, of the pixels the move changed no more than `ghosts` show a
// body that has gone, no more than `holes` lack one that has come, and no more than `share` are torn in all; a count of
// `few` pixels or fewer is let be (a rim's row in a small sample). "" when it holds, else what, with the id.
struct TearLimits {
	double ghosts = 0.08, holes = 0.08, share = 0.20;
	int64_t few = 8;
};
std::string check_O50(const TearFrame &frame, const TearLimits &limits);

// A play's frames gathered mark by mark, and in all: the rows `chem_tool study carry` prints and records (bench/carry/),
// of the CPU's frames and of a host's own (cg_ui_tear: the GPU's).
class TearMarks {
public:
	// One frame of the play under `mark` (`frame`: the play's, said of the worst): its counts added to the mark's row.
	void add(const std::string &mark, int frame, const TearFrame &t);
	bool empty() const { return marks_.empty(); }
	// The rows as lines ("carry <id> <mark> frames ...", and a line where O50 does not hold), the marks as met, then all.
	std::string lines(const std::string &id) const;
	static constexpr int REST = 12; // the frames after a move's last from which a judged frame is one at rest (the longest stride is 8)
	// The rows as a record (chem-carry/1, tools/carry_record.py); `step`: the sample's.
	std::string record(const std::string &id, int step) const;

private:
	struct Mark {
		std::string name;
		int64_t frames = 0, judged = 0, moves = 0;
		int64_t pixels = 0, covered = 0, changed = 0, ghost = 0, hole = 0, lagging = 0, off = 0;
		double share_sum = 0.0, share_worst = 0.0;
		int64_t ghost_worst = 0, hole_worst = 0, lagging_worst = 0, off_worst = 0;
		int worst_frame = -1; // the play's frame of the worst share
		int64_t clean_sum = 0, cleans = 0; // the frames from a move's last frame until under a hundredth is torn, and how many moves ended
		int clean_most = 0;
		int64_t o50 = 0; // the judged frames O50 does not hold in
		// (Stage 583) where a moved body is over another: the frames with such places changed, their counts, shares and worst
		int64_t over_frames = 0, over = 0, over_changed = 0, over_torn = 0, over_off = 0;
		double over_share_sum = 0.0, over_share_worst = 0.0;
		// (Stage 583) the jumps: their shares' sums and the worst, and over another body's
		double jump_sum = 0.0, jump_worst = 0.0, over_jump_sum = 0.0;
		int over_worst_frame = -1;
		// (Stage 583) what stands where nothing moves: the judged frames REST and more after a move's last, their shares (a
		// pass that draws under limits of its own differs from the truth there at rest too: a carry's tear is what is over it)
		int64_t rest_frames = 0, rest_over_frames = 0;
		double rest_share_sum = 0.0, rest_over_share_sum = 0.0;
		int after_move = -1; // frames since the last frame of a move (-1: none yet)
		std::string o50_first; // the first's
		// (Stage 1597) each frame O50 does not hold in, for a known-wrong row scoped by frame (tools/carry_record.py): its
		// frame, every clause it broke ("ghost", "hole", "share", joined by "+") and the holes' share where they are one,
		// else the first's (percent)
		struct Broken {
			int frame = 0;
			std::string clause;
			double percent = 0.0;
		};
		std::vector<Broken> o50_frames;
		int since_move = -1; // frames since the last frame of a move (-1: none ended yet, or its clean frame was found)
		bool moving = false;
	};
	std::vector<Mark> rows() const; // the marks as met, then all, their names without spaces
	std::vector<Mark> marks_;
	Mark all_;
};

} // namespace lab
