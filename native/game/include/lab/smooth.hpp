#pragma once

#include "lab/optics_scene.hpp"

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

// Nothing on the bench changes at once (Stage 526, GAME_SPEC §12.8, §18 SM1, docs/TDD_526_SMOOTH.md; R-SMOOTH-1): a play
// is walked in large frames; where a frame moves the picture by much it is played again from before it in two halves,
// and so on, until no frame moves it by much or a frame is one tick of the lab's clock long. What still moves it then
// changed at once.
namespace lab {

// How a frame's move is measured. The picture is read at samples: the screen in tiles, a tile in cells, a sample in each
// cell at a place of its own, so that a line of pixels along the grid meets the same few samples of a tile wherever it
// lies (an edge that passes a pixel's middle is a line of pixels changed, and no jump). A sample moved where what the
// screen shows of it differs by more than `moved` on the eye metric; a frame moved the picture by much where more than
// `most` samples of one tile moved. Where to halve is found by a pixel's first frame (smooth_first: the renderer's own
// estimate with no history, the same each time, a seventh of the truth's cost); what changed at once is the truth's to
// say (optics_truth, on the tiles the estimate found).
struct SmoothMeasure {
	int screen_w = 1920, screen_h = 1080; // the screen's pixels: what is read lies on it
	int tile_px = 32; // a tile's side
	int cell_px = 4; // a cell's: a tile's samples (tile_px / cell_px) squared
	double moved = 4.0; // (half of what is visible side by side, lab::EYE_VISIBLE)
	int most = 4; // (a line along the grid meets two samples of a tile: two lines' worth)
	// a sample that differs has not moved where what it shows lies within what the other picture shows this many pixels
	// from it or nearer, each way (each of L*, a*, b* between the least and the most of them): a picture shifted by a
	// pixel, or by a part of one, is the same picture. What came from nowhere, or went, lies outside them.
	int reach_px = 1;
	// How far what moved is from what is about it, both ways (what the truth tells); not: that it moved, by one way alone.
	bool exact = false;
	// whether a display's pixels are judged (an instrument's screen, a sensor's: a slab whose light is its image). Not,
	// where displays are declared to change at once (data/smooth.json's "displays"): what differs on one is counted
	bool displays = true;
	// (Stage 1466) whether an indicator lamp's pixels are judged (a part's alarm lamp, a pump's run lamp: a body drawn as
	// "<item>/lamp"). Not, where indicator lamps are declared (data/smooth.json's "indicator_lamps"): counted, as displays
	bool lamps = true;
	std::vector<float> lamp_tags; // (their bodies' signatures where they are not judged: SmoothWalk sets them each frame)
	// what a pixel shows, linear sRGB (smooth_first where none is given)
	std::function<void(const OpticsScene &, int x, int y, double rgb[3])> pixel;
	// A half that moved a tile by no more than this share of what its whole frame moved it by is motion, and is not
	// halved again (a thing that moves changes a picture by its frame's length; what changes at once changes one half by
	// all of it). 0: every piece that moved the picture by much is halved, to the shortest frame
	double scaling = 0.8;
	// whether a change at once is held to the truth before it is one
	bool confirm = true;
	int confirm_tiles = 8; // the tiles the truth reads of it at most, one after another until one holds: those that moved most
	// (Stage 529) how many tiles of a frame are followed into its halves at a time, those that moved most first: one
	// change at once in one tile is all a frame needs, and only where the first few come out smooth are the rest read
	// (0: all at once)
	int follow = 2;
	// and for how many halvings a sample that differs is held to the pixels about it (reach_px: nine pixels read for one);
	// past them what differs is followed as it is, and held to them again where the halving ends
	int about_depth = 3;
	// (Stage 529) how many halvings a piece gone into is played for at a time: in 2 to this many slices, one after another,
	// from one return to its beginning (a hand's costs every frame since it was last empty), and halved among their
	// pictures. The play's own frame is halved once: most of what moves comes out smooth there
	int played_halvings = 3;
	// (Stage 529) whether a frame that differs as one before it did, where that one held a change at once, is taken for
	// another of the same: walked the second time, the fourth, the eighth, ..., and counted the times between
	// (SmoothFound::alike). Never a frame the hand acts in, which begins afresh
	bool alike = true;
	// (Stage 529) how many of the play's frames are looked at in one, at most (1: each): where they moved the picture by
	// much between them, they are halved among the pictures kept of them, down to the frames that did. One at a time
	// where much moves, twice as many after each look that found nothing; never past an act of the hand, nor past a
	// frame in which a body comes or goes or the room's light changes
	int stride = 8;
};
// A pixel's first frame: what the renderer's own frames show of a scene where they have no history (linear sRGB)
void smooth_first(const OpticsScene &scene, int x, int y, double rgb[3]);

// A scene with what was read of it: each sample's colour as the screen shows it, read once.
class SmoothPicture {
public:
	// (the mean scene: what the frame's phase draws, bubbles, a flame's flicker, flocs, shimmer, as its mean, the way an
	// instrument reads it. An animation is a closed form of the time and smooth by its own tests, R-LIQ-8: what is held here
	// is what it is drawn from)
	explicit SmoothPicture(OpticsScene scene) : scene_(std::move(scene)) {
		scene_.phase = -1.0f;
		scene_.phase_span = 0.0f;
		scene_.phase_moved = false;
	}
	const OpticsScene &scene() const { return scene_; }
	// the samples at these pixels read (those not read yet, side by side: the reference's threads)
	void read(const std::vector<std::pair<int, int>> &at, const SmoothMeasure &measure);
	// one sample's L*, a*, b* (read before)
	const std::array<float, 3> &at(int x, int y) const { return read_.at(key(x, y)); }
	// what `from` read, but in the tiles at these corners: where the two scenes do not differ a sample is as it was
	void carry(const SmoothPicture &from, const std::vector<std::pair<int, int>> &corners, int tile);
	size_t samples() const { return read_.size(); } // how many were read: what the picture cost

private:
	static uint64_t key(int x, int y) { return (static_cast<uint64_t>(static_cast<uint32_t>(y)) << 32) | static_cast<uint32_t>(x); }
	OpticsScene scene_;
	std::unordered_map<uint64_t, std::array<float, 3>> read_;
};

// A frame's move: the tile most of whose samples moved.
struct SmoothMove {
	int samples = 0; // how many of that tile's samples moved (0: nothing did)
	double eye = 0.0; // the most one of them moved, on the eye metric
	int x = 0, y = 0; // the tile's corner (pixels)
	int tiles = 0; // how many tiles had more than the measure's `most` move (or differ: Tile::sure)
	int on_displays = 0; // samples that differed on a display and were not judged (SmoothMeasure::displays)
	int on_lamps = 0; // (Stage 1466) and on an indicator lamp (SmoothMeasure::lamps)
	struct Tile {
		int x = 0, y = 0, samples = 0;
		double eye = 0.0;
		// (Stage 529) how many of its samples differ, moved or not; and whether those that did were held to the pixels
		// about them: where not, `samples` is as many as differ, the most that can have moved
		int differ = 0;
		bool sure = true;
	};
	std::vector<Tile> much_tiles; // each of them, the sure ones first
	std::vector<Tile> moved_tiles; // every tile a sample of which moved
	// (Stage 529) what differs of itself between the two scenes: each body's id (its IDS x) and which of its numbers, its
	// spectra, its shape or its image, as one number; the room's own as body 0. Not what is only seen through a body
	std::vector<std::pair<float, uint64_t>> differ;
	// the body the tile's most moved sample lies on: its place among the later scene's bodies (`body_after`), or, where
	// none lies there in it, the earlier scene's; -1: none in either, the wall
	int body = -1;
	bool body_after = true;
	bool much(const SmoothMeasure &measure) const { return samples > measure.most; }
};
// Two scenes' pictures held to each other: nothing read where they are one scene (smooth_same: their revisions and what
// a frame sets, its phase and exposure); else the tiles under what differs between them (a body whose numbers, spectra
// or lie differ, or that the frame's phase draws; what is over a source of heat; the screen, where the room's own does).
bool smooth_same(const OpticsScene &a, const OpticsScene &b);
// (a study's) why scenes were read where they were, each reason's count since the process began
const std::map<std::string, int64_t> &smooth_reasons();
// `only`: of those tiles, the ones at these corners alone (the rest are taken as they were).
// (Stage 529) How many samples that differ are held to the pixels about them: all of them; none; or, as much as says
// whether the picture moved by much, those of the tiles that differ most, some at a time until one tile moved by much
enum class SmoothAbout { Enough, All, None };
SmoothMove smooth_move(SmoothPicture &before, SmoothPicture &after, const SmoothMeasure &measure, const std::vector<SmoothMove::Tile> *only = nullptr,
		SmoothAbout about = SmoothAbout::Enough);
// What is declared to change at once (data/smooth.json, GAME_SPEC §12.8: rare, each by name with why): the causes a
// frame from `before` to `after` shows, by the names the game knows them by ("room_lights": the room's lights' level).
// One more is no frame's cause but the measure's own: "displays", an instrument's screen, whose pixels are then not
// judged at all (SmoothMeasure::displays; SmoothWalk sets it where its excluded list names it); and (Stage 1466)
// "indicator_lamps", a part's alarm lamp or a pump's run lamp, likewise (SmoothMeasure::lamps).
std::vector<std::string> smooth_causes(const OpticsScene &before, const OpticsScene &after);
// every cause the game knows
const std::vector<std::string> &smooth_known_causes();
// The declared exceptions as their file says them (data/smooth.json, chem-smooth/1): each cause's name, what it is and
// why it may change at once. False with why where the text is no such file, or names a cause the game does not know.
struct SmoothExcluded {
	std::string id, what, why;
};
bool smooth_excluded(const std::string &text, std::vector<SmoothExcluded> &excluded, std::string &refused);

// What is walked: something that plays frames, and can be put back where it stood.
class SmoothTimeline {
public:
	virtual ~SmoothTimeline() = default;
	// where it stands, kept until dropped: a mark
	virtual int keep() = 0;
	// put back at a mark (the mark stays kept). False where it cannot stand there: then it stands where the play does,
	// and a frame asked of it before the next `back` plays nothing (the play itself is never played on by the walk)
	virtual bool back(int mark) = 0;
	virtual void drop(int mark) = 0;
	// a frame of `seconds` of the screen's clock played
	virtual void frame(double seconds) = 0;
	// the shortest frame where it stands: one tick of the lab's clock (of the screen's, where the lab's runs no faster)
	virtual double least_s() const = 0;
	// (Stage 529) whether the hand acts in the frame to come: a press, a release or a key, not a pointer's way alone
	virtual bool hand_acts() { return false; }
	// what the screen shows now
	virtual const OpticsScene &scene() = 0;
	// (Stage 1466) the items it is drawn for, by id: an indicator lamp's body is "<id>/lamp" (none: no lamp is known)
	virtual std::vector<std::string> things() { return {}; }
	// where it stands, for a report: the lab's seconds
	virtual double lab_s() const = 0;
};

// One change at once: a frame of the shortest length that moved the picture by much.
struct SmoothFound {
	double screen_s = 0.0, lab_s = 0.0; // where its frame began: the screen's seconds since the walk began, the lab's
	double frame_s = 0.0; // its frame's length
	SmoothMove move;
	std::vector<std::string> causes; // what it shows of the causes the game knows
	std::string excluded; // the declared cause it is excluded by ("": none, a violation)
	int64_t alike = 0; // (Stage 529) frames after it that differed as its frame did, taken for more of it (SmoothMeasure::alike)
	std::shared_ptr<const OpticsScene> before, after; // its two scenes, kept where asked for (SmoothWalk::keep_scenes)
};

struct SmoothReport {
	std::vector<SmoothFound> found; // violations and the excluded, in the play's order
	int64_t shown = 0; // (Stage 545) frames of the play that showed a thing: none, and the walk saw nothing to judge
	int unresolved = 0; // frames whose halving spent its budget before it came out: neither held nor broken
	int unplaced = 0; // and frames that could not be played again from before them (counted in `unresolved` too)
	std::vector<std::pair<double, double>> unresolved_at; // each one's screen seconds and length
	int64_t frames = 0, refined = 0; // frames walked, and of them the halvings' own
	int64_t again = 0; // (Stage 973) pieces halved among pictures played for other tiles of their frame
	int64_t large = 0; // walked frames that moved the picture by much
	int64_t left = 0; // pieces not halved further, a violation found in their frame already: a frame holds one
	int64_t alike = 0; // (Stage 529) frames that moved it by much and were taken for more of one found (SmoothFound::alike)
	int64_t held_whole = 0; // and of them those not halved, as asked (SmoothWalk::frame)
	std::vector<std::pair<double, SmoothMove>> held_whole_at; // each one's screen seconds and its move
	int64_t samples = 0; // samples read: the walk's cost
	int64_t on_displays = 0; // samples that differed on a display and were not judged: displays declared to change at once
	int64_t on_lamps = 0; // (Stage 1466) and on an indicator lamp: indicator lamps declared
	int64_t confirmed = 0, estimate_only = 0; // shortest frames the estimate found: those the truth held, those it did not
	double read_s = 0.0, truth_s = 0.0; // (a study's: the walk's own time, reading by the estimate and by the truth: not the same twice)
	int64_t afresh = 0; // shortest frames that moved the picture only between two screens' drawings of one place
	// (Stage 1738) pictures not read, for a number of their scene is none (not finite: a ray by it lands nowhere, and what is
	// read there is read past its table); the first of them: where in the play, and what of the scene (`scene_no_number`)
	int64_t no_numbers = 0;
	std::string no_number;
	int violations() const;
};

// (Stage 1738) What of a scene is no number (an infinity, or none at all): "" where every number of it is one, else the table
// and the place in it, and of a set's spectra whose body's
std::string scene_no_number(const OpticsScene &scene);

// The walk (the user's method, 2026-12-15): `frame` plays one frame of the play; where it moved the picture by much it is
// halved from before it, the half that moved it most first, until every piece moves it by little, a piece is the
// shortest frame and a violation (one a frame of the play: its other pieces are left), or `budget` frames were spent on it. The timeline is left where the frame as given left it: what is
// walked goes its own way, whatever was found.
class SmoothWalk {
public:
	SmoothWalk(SmoothTimeline &timeline, SmoothMeasure measure, std::vector<std::string> excluded = {});
	void set_budget(int frames) { budget_ = frames; }
	void keep_scenes(bool on) { keep_scenes_ = on; }
	// (`halve` false: the frame is held as given and no further, where what is played again cannot stand where the play
	// stood; counted, `SmoothReport::held_whole`)
	// A frame is looked at with those after it (SmoothMeasure::stride): `finish` looks at what is still to be.
	void frame(double seconds, bool halve = true);
	void finish();
	const SmoothReport &report() const { return report_; }
	const SmoothMeasure &measure() const { return measure_; }

private:
	struct Piece {
		int mark = -1; // the timeline as its frame begins
		double screen_s = 0.0, lab_s = 0.0, seconds = 0.0;
		SmoothMove move;
		std::shared_ptr<SmoothPicture> before, after;
	};
	// Frames played one after another by one screen: each one's beginning, and the picture before it and after the last
	struct Played {
		std::vector<int> marks;
		std::vector<double> lab_s;
		std::vector<std::shared_ptr<SmoothPicture>> pictures; // one more than the frames
		double screen_s = 0.0, each_s = 0.0;
	};
	// A piece being halved: some of the frames played (`from` to `to`), the tiles of it still to follow, those that moved
	// most first, and how many halvings under the play's own frame it lies
	struct Halved {
		std::shared_ptr<const Played> played;
		size_t from = 0, to = 1;
		std::vector<SmoothMove::Tile> follow;
		int depth = 0;
		double seconds() const { return static_cast<double>(to - from) * played->each_s; }
		double screen_s() const { return played->screen_s + static_cast<double>(from) * played->each_s; }
	};
	// A frame of the play, played and to be looked at: the timeline as it begins, and the picture after it
	struct Seen {
		int mark = -1;
		double screen_s = 0.0, lab_s = 0.0, seconds = 0.0;
		bool acts = false, halve = true;
		std::shared_ptr<SmoothPicture> after;
	};
	void looked(size_t from, size_t to); // some of the frames played held together; halved where they moved much
	void large(const Seen &frame, const std::shared_ptr<SmoothPicture> &before, SmoothMove move); // one that did
	SmoothMove moved(SmoothPicture &before, SmoothPicture &after, const std::vector<SmoothMove::Tile> *only = nullptr, SmoothAbout about = SmoothAbout::Enough);
	std::shared_ptr<SmoothPicture> pictured(const std::shared_ptr<SmoothPicture> &before); // what the timeline shows now (`before`, where nothing changed)
	bool held_to_truth(Piece &piece);
	bool refine(Piece first); // (whether it found a violation)
	bool played_again(Halved &at, int &spent); // a piece of one frame played again in halves and theirs; false: the frames allowed are spent
	void shortest(Piece piece, const std::vector<SmoothMove::Tile> &whole, std::vector<Halved> &open, std::vector<SmoothFound> &found);
	void given_up(std::vector<Halved> &open); // the pieces still open neither held nor broken: their frame counted
	void let_go(const Played &played);
	void hold(int mark);
	void let_go(int mark);
	SmoothTimeline &timeline_;
	SmoothMeasure measure_;
	std::vector<std::string> excluded_;
	SmoothReport report_;
	std::shared_ptr<SmoothPicture> last_; // the picture before the frames still to be looked at
	std::vector<Seen> seen_; // those frames
	size_t stride_ = 1; // how many are looked at together now
	// what was found since the hand last acted, by what differed in its frame: which one, and how many frames differed so
	std::map<std::vector<std::pair<float, uint64_t>>, std::pair<size_t, int64_t>> alike_;
	std::map<int, int> held_; // marks, and how many pieces begin at each
	double screen_s_ = 0.0;
	int budget_ = 4096;
	bool keep_scenes_ = false;
};

// SM1 (GAME_SPEC §18): "" where a walk found nothing that changed at once but what is declared to, and left nothing
// unresolved; else what, starting with the id.
std::string check_SM1(const SmoothReport &report);

} // namespace lab
