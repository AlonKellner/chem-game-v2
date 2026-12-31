// What moves is shown where it is (Stage 578; GAME_SPEC §12.3, §18: O50): while a body moves across the screen, each
// frame is held to the truth of its scene, and a pixel visibly off it that shows an earlier frame is torn: a ghost, a
// hole or a lagging piece (lab/tear.hpp). Held here: the measure itself (the truth is not torn; a picture some moves
// behind is, by every kind, and O50 fires on each), and the pass's own frames through a play carried by hand.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/tear.hpp"
#include "lab/ui.hpp"

#include "sparse.hpp"
#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

constexpr double FRAME_S = 1.0 / 120.0;

} // namespace

TEST_CASE("tear: a bottle carried across the bench, shown as the truth, is not torn; shown two moves behind it is a ghost, a hole and lagging pieces, and O50 fires on each (Stage 578)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/carried.json"), play, why), why);
	// (Stage 679: no coarser than every 16th pixel: the bottle carried across the whole screen's room changes too few of
	// every 24th to tell a share)
	lab::Tear truth(8 * std::min(sparse(), 2)), behind(8 * std::min(sparse(), 2)), catching(8 * std::min(sparse(), 2));
	int64_t jumps = 0; // (Stage 583) a picture that holds two moves behind and then catches up, turn about: it jumps
	std::deque<lab::OpticsScene> scenes; // the scenes of the last moves, the latest last
	int moves = 0, judged = 0, fired_ghost = 0, fired_hole = 0, fired_share = 0;
	int64_t ghost = 0, hole = 0, lagging = 0, changed = 0;
	double share_least = 1.0;
	const int most = sparse() > 1 ? 6 : 14;
	for (int i = 0; i < 6000 && play.next(*ui, FRAME_S) && moves < most; ++i) {
		ui->frame(FRAME_S);
		if (play.mark() != "across") {
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		if (scenes.empty() || scenes.back().revision != scene.revision) {
			scenes.push_back(scene);
			if (scenes.size() > 3) {
				scenes.pop_front();
			}
		}
		const lab::TearFrame as_is = truth.frame(scene, [&](int x, int y, double rgba[4]) { lab::optics_pixel(scene, x, y, rgba); });
		const lab::OpticsScene &then = scenes.front();
		const lab::TearFrame late = behind.frame(scene, [&](int x, int y, double rgba[4]) { lab::optics_pixel(then, x, y, rgba); });
		const lab::OpticsScene &shown_now = moves % 2 == 0 ? then : scene;
		jumps += catching.frame(scene, [&](int x, int y, double rgba[4]) { lab::optics_pixel(shown_now, x, y, rgba); }).jumps;
		if (as_is.judged) {
			++judged;
			CHECK(as_is.torn() == 0);
			CHECK(as_is.off == 0);
			CHECK(as_is.jumps == 0); // (Stage 583: the truth changes as the truth does)
			CHECK(lab::check_O50(as_is, lab::TearLimits{}) == "");
		}
		if (!as_is.moved || scenes.size() < 3) {
			continue;
		}
		++moves;
		CHECK(late.changed > 0);
		ghost += late.ghost;
		hole += late.hole;
		lagging += late.lagging;
		changed += late.changed;
		share_least = std::min(share_least, late.share());
		// O50 fires on a ghost, on a hole with the ghosts let be, and on the share with both let be
		const double any = 1.0e9;
		fired_ghost += late.ghost > 0 && lab::check_O50(late, lab::TearLimits{ 0.0, any, 1.0, 0 }).find("moved away") != std::string::npos ? 1 : 0;
		fired_hole += late.hole > 0 && lab::check_O50(late, lab::TearLimits{ any, 0.0, 1.0, 0 }).find("before a body moved over") != std::string::npos ? 1 : 0;
		fired_share += lab::check_O50(late, lab::TearLimits{ any, any, 0.05, 0 }).find("show an earlier frame") != std::string::npos ? 1 : 0;
	}
	MESSAGE(moves << " moves, " << judged << " frames judged: two moves behind, " << ghost << " ghost, " << hole << " hole and " << lagging << " lagging pixels of " << changed << " changed; the least torn share " << share_least << "; "
				  << truth.truths() << " truths read");
	CHECK(moves >= most);
	CHECK(ghost > 0);
	CHECK(hole > 0);
	CHECK(lagging > 0);
	CHECK(share_least > 0.05); // (Stage 679: the room's layout of the whole screen, its least 0.064; over the limit the share is fired at)
	CHECK(fired_ghost > 0);
	CHECK(fired_hole > 0);
	CHECK(fired_share == moves);
	CHECK(jumps > 0);
}

namespace {

// carried.json's "across" as the pass's frames step it (a host's: the lean pass first, idle steps not taken, tiles at
// rest, changed and moved pixels in turns), over the part of the screen the bottle crosses: each frame of the mark given
// to `each` with the scene before it, until it says to stop
struct Across {
	std::string played = "data/plays/carried.json", marked = "across"; // (Stage 665: another play's mark)
	std::unique_ptr<lab::Ui> ui;
	lab::Play play;
	int box[4] = { 1920, 1080, 0, 0 };
	int first = -1; // (Stage 1759) the play's first frame under the mark
	std::string why;

	void open() {
		ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(lab::Play::read(read(played), play, why), why);
	}
	// the part of the screen its first `moves` moves cross
	void find(int moves) {
		open();
		lab::OpticsScene was;
		for (int i = 0, n = 0; i < 6000 && n < moves && play.next(*ui, FRAME_S); ++i) {
			ui->frame(FRAME_S);
			const lab::OpticsScene &scene = ui->optics();
			if (play.mark() == marked) {
				first = first < 0 ? i : first;
				const std::vector<lab::TearMove> moved = lab::tear_moves(was, scene);
				n += moved.empty() ? 0 : 1;
				for (const lab::TearMove &m : moved) {
					for (const std::array<float, 4> *q : { &m.was, &m.is }) {
						box[0] = std::min(box[0], static_cast<int>((*q)[0]) - 6);
						box[1] = std::min(box[1], static_cast<int>((*q)[1]) - 6);
						box[2] = std::max(box[2], static_cast<int>((*q)[0] + (*q)[2]) + 7);
						box[3] = std::max(box[3], static_cast<int>((*q)[1] + (*q)[3]) + 7);
					}
				}
			}
			if (was.revision != scene.revision || was.table.empty()) {
				was = scene;
			}
		}
		// (Stage 1759) on the screen: a close mark's body reaches past its edges
		box[0] = std::max(box[0], 0);
		box[1] = std::max(box[1], 0);
		box[2] = std::min(box[2], 1920);
		box[3] = std::min(box[3], 1080);
		MESSAGE(marked << "'s box: " << box[0] << ", " << box[1] << " to " << box[2] << ", " << box[3]);
		REQUIRE(box[2] > box[0]);
		REQUIRE(box[3] > box[1]);
	}
	std::unique_ptr<lab::OpticsFrames> frames(bool carry) const {
		auto f = std::make_unique<lab::OpticsFrames>(box[0], box[1], box[2] - box[0], box[3] - box[1], 16.0, 1, true);
		f->split(true);
		f->apart(true);
		f->fresh(true);
		f->idle(true);
		f->rest(true);
		f->turns(true);
		f->bare(true);
		f->carry(carry);
		return f;
	}
};

} // namespace

TEST_CASE("tear: a frame O50 does not hold in is recorded with EVERY clause it breaks and the holes' share where they are one, so a known-wrong row scoped to the holes clause lets be no frame that breaks another as well (Stage 1597)") {
	lab::TearFrame f;
	f.judged = true;
	f.moved = true;
	f.pixels = 200;
	f.changed = 100;
	lab::TearFrame holes = f; // 10 of 100 holes: past O50's 8 %, the torn share 10 % within its 20 %
	holes.hole = 10;
	lab::TearFrame holes_torn = holes; // and 15 lagging: torn 25 %, past its 20 % as well
	holes_torn.lagging = 15;
	lab::TearFrame ghosts_holes = f; // 9 ghosts and 9 holes: both past 8 %, torn 18 %
	ghosts_holes.ghost = 9;
	ghosts_holes.hole = 9;
	lab::TearMarks rows;
	rows.add("m", 1, holes);
	rows.add("m", 2, holes_torn);
	rows.add("m", 3, ghosts_holes);
	const std::string record = rows.record("p", 6);
	CAPTURE(record);
	CHECK(record.find("\"o50\": 3, ") != std::string::npos);
	CHECK(record.find("\"o50_frames\": [[1, \"hole\", 10.00], [2, \"hole+share\", 10.00], [3, \"ghost+hole\", 9.00]]}") != std::string::npos);
}

TEST_CASE("tear: a mark whose worst frame changed few pixels (O50 lets it be) tells that frame, its pixels and share, and the worst of its other frames; a worst frame of more pixels is not told (Stage 1759)") {
	lab::TearFrame some;
	some.judged = true;
	some.moved = true;
	some.pixels = 100;
	some.changed = 50;
	some.lagging = 10; // (a fifth)
	lab::TearFrame one = some; // one changed pixel, shown as it was
	one.changed = 1;
	one.lagging = 1;
	lab::TearMarks rows;
	rows.add("few", 504, some);
	rows.add("few", 506, one);
	rows.add("few", 507, lab::TearFrame(some));
	rows.add("many", 3, some);
	const std::string record = rows.record("p", 6);
	CAPTURE(record);
	CHECK(record.find("\"share_worst\": 100.00, ") != std::string::npos);
	CHECK(record.find("\"few_worst\": [506, 1, 100.00, 20.00]}") != std::string::npos);
	CHECK(record.find("\"many\": {") != std::string::npos);
	CHECK(record.find("\"few_worst\"", record.find("\"many\": {")) == record.find("\"few_worst\"", record.find("\"all\": {"))); // (many: none of its own; all's is 506 again)
}

TEST_CASE("tear: a play's frames gathered mark by mark: each mark's row and all's, the worst frame, a move's end until it is clean, the frames O50 does not hold in; as lines and as a record (Stage 578)") {
	lab::TearMarks rows;
	CHECK(rows.empty());
	lab::TearFrame clean;
	clean.judged = true;
	clean.pixels = 100;
	clean.changed = 50;
	lab::TearFrame torn = clean;
	torn.moved = true;
	torn.lagging = 20; // (two fifths of what the move changed: over O50's fifth)
	rows.add("a mark", 3, torn);
	rows.add("a mark", 4, clean);
	rows.add("other", 5, clean);
	rows.add("other", 6, lab::TearFrame{}); // (not judged: counted as a frame alone)
	lab::TearFrame over = clean; // (Stage 583) a moved body over another: 10 of the 20 places changed there torn
	over.over = 30;
	over.over_changed = 20;
	over.over_torn = 10;
	over.over_off = 2;
	over.lagging = 10;
	rows.add("over", 7, over);
	CHECK(!rows.empty());
	const std::string lines = rows.lines("p");
	CAPTURE(lines);
	CHECK(lines.find("carry p a_mark frames 2 (moved in 1, judged 2): torn 20.0 % of what a move changed in the mean, 40.0 % at the worst (frame 3); a frame: changed 50 of 100 judged, ghost 0.0 (most 0), hole 0.0 (most 0), "
					 "lagging 10.0 (most 20), off 0.0 (most 0); clean 1.0 frames after a move (most 1, 1 moves)\n") == 0);
	CHECK(lines.find("carry p a_mark: O50 does not hold in 1 frames, the first frame 3: O50: 40.0 % of the 50 pixels a move changed show an earlier frame") != std::string::npos);
	CHECK(lines.find("carry p other frames 2 (moved in 0, judged 1): torn 0.0 %") != std::string::npos);
	CHECK(lines.find("carry p other: O50") == std::string::npos);
	CHECK(lines.find("carry p over: over another body, 1 frames: torn 50.0 % of what a move changed there in the mean, 50.0 % at the worst (frame 7); a frame: changed 20 of 30 there, torn 10.0, off 2.0\n") != std::string::npos);
	CHECK(lines.find("carry p a_mark: over another body") == std::string::npos);
	CHECK(lines.find("carry p all frames 5 (moved in 1, judged 4): torn 15.0 % of what a move changed in the mean, 40.0 % at the worst (frame 3)") != std::string::npos);
	CHECK(lines.find("carry p all: O50 does not hold in 1 frames, the first frame 3: ") != std::string::npos);
	const std::string record = rows.record("p", 6);
	CAPTURE(record);
	CHECK(record.find("{\"format\": \"chem-carry/1\", \"play\": \"p\", \"step\": 6, \"marks\": {\"a_mark\": {\"judged\": 2, \"share\": 20.00, \"share_worst\": 40.00, \"ghost_most\": 0, \"hole_most\": 0, "
					  "\"lagging_most\": 20, \"off_most\": 0, \"clean_most\": 1, \"o50\": 1, \"over_frames\": 0, \"over_share\": 0.00, \"over_share_worst\": 0.00, \"rest_frames\": 0, \"rest_share\": 0.00, \"rest_over_share\": 0.00, \"jump_share\": 0.00, \"jump_share_worst\": 0.00, \"over_jump_share\": 0.00, \"o50_frames\": [[3, \"share\", 40.00]]}, \"other\": {\"judged\": 1, ") == 0); // (Stage 1597: the frames O50 failed in, its clause and share)
	CHECK(record.find("\"over\": {\"judged\": 1, \"share\": 20.00, ") != std::string::npos);
	CHECK(record.find("\"over_frames\": 1, \"over_share\": 50.00, \"over_share_worst\": 50.00, \"rest_frames\": 0, \"rest_share\": 0.00, \"rest_over_share\": 0.00, \"jump_share\": 0.00, \"jump_share_worst\": 0.00, \"over_jump_share\": 0.00}, \"all\": {\"judged\": 4, \"share\": 15.00, \"share_worst\": 40.00, ") != std::string::npos);
	CHECK(record.substr(record.size() - 3) == "}}\n");
	CHECK(lines.find("at rest") == std::string::npos);
	// (Stage 583) what stands at rest: the judged frames TearMarks::REST and more after a move's last (a pass that draws
	// under limits of its own differs from the truth there too)
	lab::TearMarks still;
	still.add("m", 0, torn);
	lab::TearFrame after = clean;
	after.lagging = 5;
	after.over_changed = 10;
	after.over_torn = 2;
	for (int k = 1; k <= lab::TearMarks::REST + 1; ++k) {
		still.add("m", k, after);
	}
	const std::string rest = still.lines("p");
	CAPTURE(rest);
	CHECK(rest.find("carry p m: at rest (12 frames and more after a move), 2 frames: 10.0 % of what the move changed still nearer an earlier picture than the truth (over another body 20.0 %)") != std::string::npos);
	CHECK(still.record("p", 6).find("\"rest_frames\": 2, \"rest_share\": 10.00, \"rest_over_share\": 20.00, \"jump_share\": 0.00, ") != std::string::npos);
}

// ctest: threads 4
TEST_CASE("tear: a bottle carried across the bench takes its picture with it: most of its pixels show what the pixel they came from showed the frame before, where without the carry none does; what is carried waits its turn (O42) and keeps no beam of another place (O12); nothing is carried when nothing moves (Stage 578)") {
	constexpr int MOVES = 10;
	Across a;
	// (Stage 779, the mockup: the cabinet's jars are tiles the screen paints, no bodies behind the bottle where "across" begins,
	// so few of its pixels wait their turn there) the bottle carried before another bottle, as its play goes on
	a.marked = "before another";
	a.find(MOVES);
	a.open();
	const std::unique_ptr<lab::OpticsFrames> with = a.frames(true), without = a.frames(false);
	const int w = a.box[2] - a.box[0], h = a.box[3] - a.box[1];
	const auto picture = [&](const lab::OpticsFrames &f, const lab::OpticsScene &scene) {
		std::vector<std::array<float, 3>> out(static_cast<size_t>(w) * static_cast<size_t>(h));
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				double rgba[4];
				f.shown(scene, a.box[0] + x, a.box[1] + y, rgba);
				out[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] = { static_cast<float>(rgba[0]), static_cast<float>(rgba[1]), static_cast<float>(rgba[2]) };
			}
		}
		return out;
	};
	lab::OpticsScene was;
	std::vector<std::array<float, 3>> with_was, without_was;
	int moves = 0;
	int64_t told = 0, went_with = 0, stayed_with = 0, went_without = 0, carried = 0, left = 0, carried_at_rest = 0, beams_held = 0;
	for (int i = 0; i < 6000 && moves < MOVES && a.play.next(*a.ui, FRAME_S); ++i) {
		a.ui->frame(FRAME_S);
		const lab::OpticsScene &scene = a.ui->optics();
		const int64_t kept_before = with->changed_kept(), moved_before = with->moved_kept(), urgent_before = with->urgent_kept();
		with->frame(scene);
		without->frame(scene);
		const std::vector<lab::TearMove> any = was.table.empty() ? std::vector<lab::TearMove>{} : lab::tear_moves(was, scene); // (anything moved, in any mark)
		const std::vector<lab::TearMove> moved = a.play.mark() == a.marked ? any : std::vector<lab::TearMove>{};
		if (!moved.empty()) {
			// what is carried waits its turn as what moved did (O42), and no beam is kept for a place it was not traced at (O12)
			const std::string o42 = lab::check_O42(*with, kept_before, moved_before, urgent_before);
			CHECK_MESSAGE(o42 == "", "frame " << i << ": " << o42);
			int64_t held = 0;
			const std::string o12 = lab::check_O12(*with, scene, a.box[0], a.box[1], a.box[2], a.box[3], 4, &held);
			CHECK_MESSAGE(o12 == "", "frame " << i << ": " << o12);
			beams_held += held;
		}
		if (any.empty()) {
			carried_at_rest += with->carried(); // (nothing moved in any mark: nothing is carried)
		}
		CHECK(without->carried() == 0);
		const std::vector<std::array<float, 3>> with_now = picture(*with, scene), without_now = picture(*without, scene);
		if (!moved.empty() && !with_was.empty()) {
			++moves;
			carried += with->carried();
			left += with->left();
			// the widest of what moved is the bottle's glass: its pixels, a frame's move from where they were
			const lab::TearMove &glass = *std::max_element(moved.begin(), moved.end(), [](const lab::TearMove &l, const lab::TearMove &r) { return l.is[2] < r.is[2]; });
			const int dx = static_cast<int>(std::round(glass.is[0]) - std::round(glass.was[0])), dy = static_cast<int>(std::round(glass.is[1]) - std::round(glass.was[1]));
			for (int y = static_cast<int>(glass.is[1]) + 4; y < static_cast<int>(glass.is[1] + glass.is[3]) - 4; ++y) {
				for (int x = static_cast<int>(glass.is[0]) + 4; x < static_cast<int>(glass.is[0] + glass.is[2]) - 4; ++x) {
					const int px = x - a.box[0], py = y - a.box[1], fx = px - dx, fy = py - dy;
					if (px < 0 || py < 0 || px >= w || py >= h || fx < 0 || fy < 0 || fx >= w || fy >= h) {
						continue;
					}
					const size_t at = static_cast<size_t>(py) * static_cast<size_t>(w) + static_cast<size_t>(px), from = static_cast<size_t>(fy) * static_cast<size_t>(w) + static_cast<size_t>(fx);
					if (with_was[from] == with_was[at] || without_was[from] == without_was[at]) {
						continue; // (a place that tells nothing: it showed the same a move away)
					}
					++told;
					went_with += with_now[at] == with_was[from] ? 1 : 0;
					stayed_with += with_now[at] == with_was[at] ? 1 : 0;
					went_without += without_now[at] == without_was[from] ? 1 : 0;
				}
			}
		}
		with_was = with_now;
		without_was = without_now;
		if (was.revision != scene.revision || was.table.empty()) {
			was = scene;
		}
	}
	MESSAGE(moves << " moves: of " << told << " pixels of the bottle that tell, " << went_with << " show what the pixel they came from showed (" << stayed_with << " what their own place did), without the carry "
				  << went_without << "; " << carried << " carried, " << left << " left and started again; O12 held " << beams_held << " pixels' beams");
	CHECK(moves == MOVES);
	CHECK(told > 2000);
	CHECK(carried > told / 2);
	CHECK(carried_at_rest == 0);
	CHECK(beams_held > 100);
	CHECK(went_with * 10 > told * 4); // (those whose turn it was are traced, and show their own place's truth)
	CHECK(stayed_with * 10 < told);
	CHECK(went_without * 10 < told);
}

TEST_CASE("tear: an opaque thing carried before two bottles ends the view of every pixel it wholly covers: no vessel bends it, in each frame it moves; where it is not, the bottles bend the view as before (Stage 665)") {
	// carried_opaque.json's "camera over": the thermal camera held before a red and a yellow bottle seen 2.4 times closer.
	// The truth's rays end on it; so does the pass's view of a pixel it wholly covers (path_of): the bottle behind is none of
	// its layers, so it is the screen's at once. Before Stage 665 such a pixel looked through the bottle and on the GPU
	// waited its tile's turn, up to eight frames, showing the bottle where the camera was: columns of it in the camera
	// (make carry-gpu, bench/carry/carried_opaque_gpu.json).
	Across a;
	a.played = "data/plays/carried_opaque.json";
	a.marked = "camera over";
	a.open();
	lab::OpticsScene was;
	int moves = 0;
	int64_t over = 0, ended = 0, bottle = 0, rim = 0;
	const int step = 2 * sparse();
	using namespace lab::optics_layout;
	for (int i = 0; i < 6000 && a.play.next(*a.ui, FRAME_S); ++i) {
		a.ui->frame(FRAME_S);
		const lab::OpticsScene &scene = a.ui->optics();
		const std::vector<lab::TearMove> moved = a.play.mark() == a.marked && !was.table.empty() ? lab::tear_moves(was, scene) : std::vector<lab::TearMove>{};
		if (!moved.empty()) {
			++moves;
			// the widest of what moved is the camera's case
			const std::array<float, 4> &c = std::max_element(moved.begin(), moved.end(), [](const lab::TearMove &l, const lab::TearMove &r) { return l.is[2] < r.is[2]; })->is;
			for (const char *id : { "cobalt_chloride", "chromate" }) {
				const int b = lab::optics_body(scene, id);
				REQUIRE(b >= 0);
				const float *r = &scene.table[static_cast<size_t>(HEADER_VECS + b * BODY_VECS + RECT) * 4];
				for (int y = static_cast<int>(r[1]); y < static_cast<int>(r[1] + r[3]); y += step) {
					for (int x = static_cast<int>(r[0]); x < static_cast<int>(r[0] + r[2]); x += step) {
						// (its inner part: two in from its edge, where it covers part of a pixel, and eight from its rounded corners; and
						// none of the edge's ring)
						const float in_x = std::min(x - c[0], c[0] + c[2] - x), in_y = std::min(y - c[1], c[1] + c[3] - y);
						const bool covered = in_x > 2.0f && in_y > 2.0f && (in_x > 8.0f || in_y > 8.0f);
						const bool near = x >= c[0] - 3.0f && x < c[0] + c[2] + 3.0f && y >= c[1] - 3.0f && y < c[1] + c[3] + 3.0f;
						const int bends = lab::optics_refractor(scene, x + 0.5, y + 0.5);
						double key[4];
						lab::optics_point_key(scene, x + 0.5, y + 0.5, 1.0, key);
						if (near && !covered) {
							// (its edge covers part of a pixel: the bottle bends that one's view still, and its key says the camera is over it)
							rim += bends == b && key[0] <= -10.0 ? 1 : 0;
							continue;
						}
						if (covered) {
							over += 1;
							ended += bends < 0 ? 1 : 0;
						} else {
							bottle += bends == b && key[0] > -10.0 ? 1 : 0; // (the bottle bends the view of its own pixels the camera does not cover)
						}
					}
				}
			}
		}
		if (was.revision != scene.revision || was.table.empty()) {
			was = scene;
		}
	}
	MESSAGE(moves << " moves: of " << over << " pixels the camera wholly covers within the bottles' rectangles, " << ended << " no vessel bends; " << bottle << " of the bottles' own it does not cover a bottle bends; " << rim << " its edge covers a part of");
	CHECK(moves > 60);
	CHECK(rim > 0);
	CHECK(over > 400 / (sparse() * sparse()));
	CHECK(ended == over);
	CHECK(bottle > 400 / (sparse() * sparse()));
}

namespace {
// (Stage 1737) a turn of poured.json's bottle, by hand, the room whole in view ("tilt far" or "upright far"): each in its own case, each
// near half of the 900 s the pair took on CI
struct Main { // a frame held to main's own share of the pixels a move changed that show an earlier frame
	int frame;
	int64_t torn, changed;
};
void poured_turn(const char *marked, const std::vector<Main> &mains) {
	// poured.json's "tilt far" and "upright far": the dichromate bottle turned to pour into a beaker by hand, the room whole in
	// view, and back upright. Before Stage 1737 a body that turned was not carried (GAME_SPEC §12.3): its pixels waited their
	// tiles' turns up to eight frames, showing the bottle as it stood then, in strips. The same frames without the carry are
	// the corrupted trace O50 is proved to fire on. Every judged frame is held to O50's 20 %, those of `mains` to main's own share
	CAPTURE(marked);
	Across a;
	a.played = "data/plays/poured.json";
	a.marked = marked;
	a.find(1000);
	a.open();
	const std::unique_ptr<lab::OpticsFrames> with = a.frames(true), without = a.frames(false);
	const int step = 2 * sparse();
	lab::Tear tear_with(step), tear_without(step);
	for (lab::Tear *t : { &tear_with, &tear_without }) {
		t->within(a.box[0] + 6, a.box[1] + 6, a.box[2] - 7, a.box[3] - 7);
	}
	lab::OpticsScene was;
	int judged = 0, broke_with = 0, broke_without = 0;
	int64_t carried = 0, carried_at_rest = 0, changed = 0;
	std::string first;
	for (int i = 0; i < 6000 && a.play.next(*a.ui, FRAME_S); ++i) {
		a.ui->frame(FRAME_S);
		const lab::OpticsScene &scene = a.ui->optics();
		const int64_t kept_before = with->changed_kept(), moved_before = with->moved_kept(), urgent_before = with->urgent_kept();
		with->frame(scene);
		without->frame(scene);
		const bool any = !was.table.empty() && !lab::tear_moves(was, scene).empty();
		if (!any) {
			carried_at_rest += with->carried();
		}
		if (a.play.mark() == a.marked) {
			if (any) {
				const std::string o42 = lab::check_O42(*with, kept_before, moved_before, urgent_before);
				CHECK_MESSAGE(o42 == "", "frame " << i << ": " << o42);
				carried += with->carried();
			}
			const lab::TearFrame tw = tear_with.frame(scene, [&](int x, int y, double rgba[4]) { with->shown(scene, x, y, rgba); });
			const lab::TearFrame to = tear_without.frame(scene, [&](int x, int y, double rgba[4]) { without->shown(scene, x, y, rgba); });
			if (tw.judged) {
				++judged;
				changed += tw.changed;
				lab::TearLimits limits;
				for (const Main &m : mains) {
					if (m.frame == i) {
						limits.share = static_cast<double>(m.torn) / static_cast<double>(m.changed);
					}
				}
				const std::string o50 = lab::check_O50(tw, limits);
				broke_with += o50.empty() ? 0 : 1;
				if (first.empty()) {
					first = o50.empty() ? "" : "frame " + std::to_string(i) + ": " + o50;
				}
			}
			broke_without += to.judged && !lab::check_O50(to, lab::TearLimits{}).empty() ? 1 : 0;
		}
		if (was.revision != scene.revision || was.table.empty()) {
			was = scene;
		}
	}
	MESSAGE(marked << ": " << judged << " frames judged, " << changed << " pixels changed; O50 does not hold in " << broke_with << " with the carry (" << first << "), " << broke_without << " without; "
				   << carried << " carried, " << carried_at_rest << " at rest");
	CHECK(judged > 10);
	CHECK(carried > 0);
	CHECK(carried_at_rest == 0);
	CHECK(broke_with == 0);
	CHECK(broke_without > 0); // (the self-test: O50 fires on the frames the turn's carry would have mended)
}
} // namespace

TEST_CASE("tear: at a person's pace (data/plays/poured.json), a bottle turned to pour takes its picture with it by the turn and the shift between its lies: O50 holds in every judged frame of the turn, where without the carry it fires; nothing is carried at rest, and a carried pixel waits its turn (O42) (Stage 1737)") {
	poured_turn("tilt far", {});
}

TEST_CASE("tear: at a person's pace (data/plays/poured.json), a bottle turned back upright takes its picture with it by the turn and the shift between its lies: O50 holds in every judged frame of the turn, the righting's draining frames each held to main's own share at the step it samples (the user's word), where without the carry it fires; nothing is carried at rest, and a carried pixel waits its turn (O42) (Stage 1737)") {
	// known wrong (tear_upright_far_drain_o50; the user, 2026-12-29T15:16:28Z, "Yes to both."; owner Artifact, until the rendering
	// guard): the righting's frames where the bottle's draining liquid lags on main too (main equal to 1737 in every count over
	// frames 506 to 545) are each held to main's own share, main's counts written here at the step the test samples: every 2nd
	// pixel here, every 6th on CI (LAB_SPARSE=3), where of the drain's frames over 20 % only 522 and 523 have more than O50's
	// few torn (9 of 25 each, on main and 1737 alike, main with Stage 1742 the same)
	// (Stage 1739's frames 508 and 509 of the righting, held to their own share until Stage 1759: mended by its slip, held to 20 % again)
	REQUIRE((sparse() == 1 || sparse() == 3));
	const std::vector<Main> known_wrong = sparse() == 1 ? std::vector<Main>{ { 516, 32, 109 }, { 517, 37, 122 }, { 518, 52, 147 }, { 519, 61, 177 }, { 520, 60, 209 }, { 521, 62, 223 }, { 522, 67, 252 }, { 524, 66, 289 } } : std::vector<Main>{ { 522, 9, 25 }, { 523, 9, 25 } };
	poured_turn("upright far", known_wrong);
}

// (Stage 1759, GAME_SPEC §12.3 "What moves is shown where it is": turned) A turn's carry takes each pixel's state from the pixel
// nearest where its part was: under half a pixel a frame, that is the pixel's own, and what it shows slips behind its body until
// its tile's turn (Stage 1737: up to seven frames). A turn that starts already moving (Stage 1739's quick start) keeps much of the
// bottle under half a pixel a frame for frames on end. Here poured.json's bottle, rendered from WARM frames before its mark, its
// mark's first `quick` frames played `faster` times the frame (a start already moving), then at a person's pace; each judged
// frame of its first FRAMES is held to O50, with the slip (`OpticsFrames::slip`) and without it (the corrupted trace)
namespace {
constexpr int WARM = 60, FRAMES = 40;
struct Slip {
	int judged = 0, broke = 0;
	double worst = 0.0;
	int64_t carried = 0, slipped = 0, slipped_most = 0, slipped_waiting = 0;
	int64_t loose_most = 0; // (the most the trace at the screen's bound slipped in a frame)
	int loose_fired = 0; // (a bound set lower: the frames of a trace that kept the screen's bound which O42 held to the lower)
	int turned = 0, turning_most = 0;
	int o42 = 0, waited_most = 0; // (the frames O42 fired at, the most frames a pixel waited)
	int64_t behind = 0, behind_waiting = 0; // (those the slip marks, slip or none, and of them those left waiting)
	int held_back = 0; // (the frames within the slipped bound where one the slip marks waited: none, with the slip)
	std::string first;
};
// (Stage 1759) a scene's turned carries: each body's index and the scenes in a row it has turned, this one the first
std::vector<std::pair<int, int>> turned_carries(const lab::OpticsScene &scene) {
	std::vector<std::pair<int, int>> out;
	if (scene.table.empty()) {
		return out;
	}
	const float *base = &scene.table[static_cast<size_t>(lab::optics_layout::CARRY_BASE) * 4];
	for (int c = 0; c < std::min(static_cast<int>(base[0]), lab::optics_layout::CARRY_MOST); ++c) {
		const float *v = base + 4 * (1 + c);
		if (v[3] > lab::optics_layout::CARRY_TURNED - 1.0) {
			const int body = static_cast<int>(v[0]);
			out.emplace_back(body, static_cast<int>(std::lround((v[0] - body) * lab::optics_layout::TURNING_PARTS)));
		}
	}
	return out;
}
void slip_turn(const std::string &mark, double faster, int quick, Slip &with_slip, Slip &without_slip, double bound = -1.0) {
	CAPTURE(mark);
	Across a;
	a.played = "data/plays/poured.json";
	a.marked = mark;
	a.find(1000);
	REQUIRE(a.first > WARM);
	a.open();
	const std::unique_ptr<lab::OpticsFrames> with = a.frames(true), without = a.frames(true);
	without->slip(false);
	std::unique_ptr<lab::OpticsFrames> loose; // (a bound set lower: the self-test, a corrupted trace at the screen's bound held to the lower)
	if (bound > 0.0) {
		with->slipped_a_frame(bound);
		loose = a.frames(true);
		loose->slip_every(true); // (every carried pixel counted slipped: thousands a frame, however softly the body turns)
	}
	lab::Tear tear_with(2 * sparse()), tear_without(2 * sparse());
	for (lab::Tear *t : { &tear_with, &tear_without }) {
		t->within(a.box[0] + 6, a.box[1] + 6, a.box[2] - 7, a.box[3] - 7);
	}
	lab::OpticsScene was;
	std::vector<std::pair<int, int>> made_last; // (the turned carries the last compose that made carries made, and which it was)
	uint64_t made_at = 0;
	int marked = 0;
	for (int i = 0; i < 6000 && marked < FRAMES; ++i) {
		const double dt = a.play.mark() == a.marked && marked < quick ? FRAME_S * faster : FRAME_S;
		if (!a.play.next(*a.ui, dt)) {
			break;
		}
		a.ui->frame(dt);
		const lab::OpticsScene &scene = a.ui->optics();
		if (i >= a.first - WARM) {
			const int64_t kept_before = with->changed_kept(), moved_before = with->moved_kept(), urgent_before = with->urgent_kept();
			const int64_t without_before[3] = { without->changed_kept(), without->moved_kept(), without->urgent_kept() };
			with->frame(scene);
			without->frame(scene);
			int64_t loose_before[3] = { 0, 0, 0 };
			if (loose) {
				loose_before[0] = loose->changed_kept();
				loose_before[1] = loose->moved_kept();
				loose_before[2] = loose->urgent_kept();
				loose->slipped_a_frame(-1.0);
				loose->frame(scene);
			}
			if (a.play.mark() == a.marked) {
				++marked;
				with_slip.slipped += with->slipped();
				with_slip.slipped_most = std::max(with_slip.slipped_most, with->slipped());
				with_slip.slipped_waiting += with->slipped_waiting();
				// (the slip's own promise, which no play has to be lucky for: those it marks wait without it, and with it none
				// does while the frame's slipped ones are within their bound)
				for (int k = 0; k < 2; ++k) {
					const lab::OpticsFrames &f = k == 0 ? *with : *without;
					Slip &r = k == 0 ? with_slip : without_slip;
					r.behind += f.behind();
					r.behind_waiting += f.behind_waiting();
				}
				const double whole = static_cast<double>(with->step()) * with->step();
				if (static_cast<double>(with->slipped()) * whole <= with->slipped_a_frame() && with->behind_waiting() > 0) {
					++with_slip.held_back;
					MESSAGE("frame " << i << ": within the bound (" << with->slipped() << " slipped, " << with->slipped_waiting() << " waiting), " << with->behind_waiting() << " of " << with->behind() << " the slip marks waited");
				}
				// a body's turning counts its scenes in a row: one where the compose before did not make carries saying it turned
				// (a still scene, which says what the last said, or none), else one more
				if (scene.carries_frame == scene.frame) {
					for (const auto &[body, turning] : turned_carries(scene)) {
						int before = 0;
						for (const auto &[b, n] : made_last) {
							before = made_at + 1 == scene.frame && b == body ? n : before;
						}
						CHECK_MESSAGE(turning == std::min(before + 1, static_cast<int>(lab::optics_layout::TURNING_PARTS) - 1), "frame " << i << ": body " << body << " turning " << turning << " after " << before);
						++with_slip.turned;
						with_slip.turning_most = std::max(with_slip.turning_most, turning);
					}
				}
				if (!was.table.empty() && !lab::tear_moves(was, scene).empty()) {
					const std::string o42 = lab::check_O42(*with, kept_before, moved_before, urgent_before);
					CHECK_MESSAGE(o42 == "", "frame " << i << ": " << o42);
					with_slip.o42 += o42.empty() ? 0 : 1;
					without_slip.o42 += lab::check_O42(*without, without_before[0], without_before[1], without_before[2]).empty() ? 0 : 1;
					with_slip.waited_most = std::max(with_slip.waited_most, with->most_waited());
					without_slip.waited_most = std::max(without_slip.waited_most, without->most_waited());
					with_slip.carried += with->carried();
					if (loose) {
						loose->slipped_a_frame(bound);
						with_slip.loose_most = std::max(with_slip.loose_most, loose->slipped());
						with_slip.loose_fired += lab::check_O42(*loose, loose_before[0], loose_before[1], loose_before[2]).find("slipped") != std::string::npos ? 1 : 0;
					}
				}
				for (int k = 0; k < 2; ++k) {
					lab::OpticsFrames &f = k == 0 ? *with : *without;
					Slip &r = k == 0 ? with_slip : without_slip;
					const lab::TearFrame t = (k == 0 ? tear_with : tear_without).frame(scene, [&](int x, int y, double rgba[4]) { f.shown(scene, x, y, rgba); });
					if (t.judged) {
						++r.judged;
						r.worst = std::max(r.worst, t.share());
						const std::string o50 = lab::check_O50(t, lab::TearLimits{});
						r.broke += o50.empty() ? 0 : 1;
						if (r.first.empty() && !o50.empty()) {
							r.first = "frame " + std::to_string(i) + ": " + o50;
						}
					}
				}
			}
		}
		if (was.revision != scene.revision || was.table.empty()) {
			was = scene;
		}
		if (scene.carries_frame == scene.frame) {
			made_last = turned_carries(scene);
			made_at = scene.frame;
		}
	}
	MESSAGE(mark << ", its first " << quick << " frames " << faster << " times the frame: " << with_slip.judged << " frames judged; O50 does not hold in " << with_slip.broke << " with the slip (worst "
				  << with_slip.worst << "; " << with_slip.first << "), " << without_slip.broke << " without (worst " << without_slip.worst << "; " << without_slip.first << "); " << with_slip.carried << " carried; " << with_slip.slipped << " slipped ("
				  << with_slip.slipped_most << " in a frame at most); turned in " << with_slip.turned << " scenes, " << with_slip.turning_most << " in a row at most; the slip's marked: "
				  << without_slip.behind_waiting << " of " << without_slip.behind << " waited without it, " << with_slip.behind_waiting << " of " << with_slip.behind << " with it (" << with_slip.held_back
				  << " frames within the bound); O42 fired in " << with_slip.o42 << " with (" << with_slip.waited_most << " frames waited at most), " << without_slip.o42 << " without (" << without_slip.waited_most << ")");
	CHECK(with_slip.judged > 10);
	CHECK(with_slip.carried > 0);
	CHECK(with_slip.turning_most > 1);
	// slipped ones are traced at once within a frame's budget, past it in turns: a step's count is bounded by the screen's
	// pixels, here none takes a turn
	CHECK(with_slip.slipped_most <= 4096);
}
} // namespace

TEST_CASE("tear: a bottle turned from rest at once, much of it under half a pixel a frame, takes its picture with it: a carried pixel whose state slipped from its part, over no more frames than its body has turned in a row, is traced at once: without the slip such pixels wait past the frame, with it none does within the bound, and with it the righting and the pour's tilt tear in no frame, at worst no more than without (Stage 1759)") {
	// The slip's own promise, which no play has to be lucky for (the Judge, 2026-12-31): without it, the carried pixels it
	// marks (a quarter pixel or more behind their part) wait past the frame; with it, none waits while the frame's count is
	// within the bound. Since Stage 1739's let-go no righting started at four times the frame tears, with or without the
	// slip, far or close (close, on a runner: 0 frames each, 11.9 % and 12.4 % at worst), so the tears are checks of no
	// harm: none with the slip, its worst no more than without. At the play's own pace the close righting does tear: frame
	// 854, 47.4 % with the slip on or off (known, the user's word: carry_upright_near_854_o50; bench/carry/poured_near.json).
	// The close righting is left out here for its time (1016 s on a runner) and because it fails O42 both ways, which
	// slip_turn checks: a pixel waits 18 frames at four times the frame and 9 at the play's pace, where O42 allows seven
	// (it fires at eight, the longest stride), as many with the slip as without, so main's (docs/TDD_1759_SLIPPED.md, to be studied by 2027-01-05:
	// interleaved_turn's strides do not nest). Before 1739 the far righting failed O50 in four of its first 40 frames
	// without the slip (31.5 % at worst), in one with it
	for (const auto &[mark, quick] : { std::pair<const char *, int>{ "upright far", 5 }, { "tilt far", 4 } }) {
		Slip with_slip, without_slip;
		slip_turn(mark, 4.0, quick, with_slip, without_slip);
		CHECK(without_slip.behind_waiting > 0); // (the self-test: without the slip, those it marks wait)
		CHECK(with_slip.held_back == 0);
		CHECK(with_slip.slipped > 0);
		CHECK(with_slip.broke == 0); // (the Judge, request 2089: no worse is not enough, a start that breaks both ways would pass)
		CHECK(with_slip.worst <= without_slip.worst);
	}
	// (the Judge, request 2089) behind_waiting counts by the slip's own mark (carry_slipped), so it cannot see a wrong
	// threshold: the threshold is held here, the quarter pixel, read from its line in the shader (CARRY_SLIP_MOST)
	const std::string src = read("native/game/shader/optics_pixel.glsl");
	const std::string key = "const float CARRY_SLIP_MOST = ";
	const size_t at = src.find(key);
	REQUIRE_MESSAGE(at != std::string::npos, "CARRY_SLIP_MOST is gone from the shader");
	CHECK(std::stod(src.substr(at + key.size())) == 0.25);
}

// (Stage 1765; 1759's final review) The slip's rule itself, by the pass's own source (carry_slipped), not its constant's text:
// a pixel's slip is how far where its part was lies from the middle of the pixel whose state it takes, in pixels, times
// the frames it has waited and one more, those never more than its body has turned in a row; from a quarter pixel it is
// marked. Each figure below is worked by hand, just under and just past the quarter, so a dropped "+ 1", a wrong cap on
// the turns or another threshold fails it
TEST_CASE("tear: a carried pixel is marked slipped from a quarter pixel behind its part, its slip times the frames it waited and one more, never more frames than its body turned in a row; a neighbour's state is never marked (Stage 1765)") {
	CHECK_FALSE(lab::optics_carry_slipped(0.24, 0.0, 1.0)); // (just under a quarter, in its first frame)
	CHECK(lab::optics_carry_slipped(0.26, 0.0, 1.0)); // (just past)
	CHECK_FALSE(lab::optics_carry_slipped(0.13, 0.0, 4.0)); // (0.13 once)
	CHECK(lab::optics_carry_slipped(0.13, 1.0, 4.0)); // (0.13 twice, 0.26: waited one, and one more)
	CHECK_FALSE(lab::optics_carry_slipped(0.13, 5.0, 1.0)); // (its body turned once: what it waited before stood still, 0.13)
	CHECK_FALSE(lab::optics_carry_slipped(0.09, 5.0, 2.0)); // (turned twice: 0.18)
	CHECK(lab::optics_carry_slipped(0.09, 5.0, 3.0)); // (three times: 0.27)
	CHECK_FALSE(lab::optics_carry_slipped(0.0, 100.0, 100.0)); // (a neighbour's state, its slip 0: never marked)
}

TEST_CASE("tear: past their bound a frame, the slipped pixels wait their turns by a count of their own, none in the urgent ones', and O42 holds the frame to the bound: the far righting at four times the frame does not reach 4096 (the close-up does), so the bound is set lower for the case (Stage 1759)") {
	// (the review of d4cc16e08, before 1739's let-go was merged) the most a play's frame slipped was 3,513: the righting at four times the frame, its bound 512 (it still goes past twice the bound: below).
	// Its self-test corrupts the trace (every carried pixel slipped, the screen's bound), not the play: 1739's softer let-go
	// slipped 913 at most in a frame, under what O42 allows at 512 (1,099 there), so a trace of the play's own slips went silent
	Slip with_slip, without_slip;
	slip_turn("upright far", 4.0, 5, with_slip, without_slip, 512.0);
	CHECK(with_slip.slipped_most > 2 * 512); // (it goes past the bound)
	CHECK(with_slip.slipped_waiting > 0); // (and the rest wait, by their own count; O42 held each frame in slip_turn)
	CHECK(with_slip.held_back == 0); // (and within the bound none the slip marks waits)
	MESSAGE("the trace at the screen's bound: " << with_slip.loose_most << " slipped in a frame at most, fired at in " << with_slip.loose_fired);
	CHECK(with_slip.loose_fired > 0); // (the self-test: a corrupted trace at the screen's bound, held to the lower, is fired at)
}
