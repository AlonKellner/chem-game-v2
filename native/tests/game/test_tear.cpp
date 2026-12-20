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
	lab::Tear truth(8 * sparse()), behind(8 * sparse()), catching(8 * sparse());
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
	CHECK(share_least > 0.1);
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
	std::unique_ptr<lab::Ui> ui;
	lab::Play play;
	int box[4] = { 1920, 1080, 0, 0 };
	std::string why;

	void open() {
		ui = lab::Ui::open(read("data/benches/lab.json"), why);
		REQUIRE_MESSAGE(ui != nullptr, why);
		REQUIRE_MESSAGE(lab::Play::read(read("data/plays/carried.json"), play, why), why);
	}
	// the part of the screen its first `moves` moves cross
	void find(int moves) {
		open();
		lab::OpticsScene was;
		for (int i = 0, n = 0; i < 6000 && n < moves && play.next(*ui, FRAME_S); ++i) {
			ui->frame(FRAME_S);
			const lab::OpticsScene &scene = ui->optics();
			if (play.mark() == "across") {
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
					  "\"lagging_most\": 20, \"off_most\": 0, \"clean_most\": 1, \"o50\": 1, \"over_frames\": 0, \"over_share\": 0.00, \"over_share_worst\": 0.00, \"rest_frames\": 0, \"rest_share\": 0.00, \"rest_over_share\": 0.00, \"jump_share\": 0.00, \"jump_share_worst\": 0.00, \"over_jump_share\": 0.00}, \"other\": {\"judged\": 1, ") == 0);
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
		const std::vector<lab::TearMove> moved = a.play.mark() == "across" ? lab::tear_moves(was, scene) : std::vector<lab::TearMove>{};
		if (!moved.empty()) {
			// what is carried waits its turn as what moved did (O42), and no beam is kept for a place it was not traced at (O12)
			const std::string o42 = lab::check_O42(*with, kept_before, moved_before, urgent_before);
			CHECK_MESSAGE(o42 == "", "frame " << i << ": " << o42);
			int64_t held = 0;
			const std::string o12 = lab::check_O12(*with, scene, a.box[0], a.box[1], a.box[2], a.box[3], 4, &held);
			CHECK_MESSAGE(o12 == "", "frame " << i << ": " << o12);
			beams_held += held;
		}
		if (lab::tear_moves(was, scene).empty()) { // (nothing moved: Stage 612, a bottle taken up is carried scaled before the mark)
			carried_at_rest += with->carried();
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

TEST_CASE("tear: a vessel that grows as it is taken up (Stage 557) is carried scaled: the scene says its scale, its size before over its size now, and a straight move's carry keeps a scale of 1 and whole pixels (Stage 612)") {
	Across a;
	a.open();
	using lab::optics_layout::CARRY_BASE;
	lab::OpticsScene was;
	int64_t sized = 0, scaled = 0, straight = 0;
	for (int i = 0; i < 6000 && a.play.next(*a.ui, FRAME_S); ++i) {
		a.ui->frame(FRAME_S);
		const lab::OpticsScene &scene = a.ui->optics();
		if (was.revision != scene.revision && !was.table.empty()) {
			std::vector<double> ratios;
			for (const lab::TearMove &m : lab::tear_moves(was, scene)) {
				if (m.is[2] > 0.0f && m.is[3] > 0.0f && (m.is[2] != m.was[2] || m.is[3] != m.was[3])) {
					ratios.push_back(static_cast<double>(m.was[2]) / static_cast<double>(m.is[2]));
				}
			}
			sized += ratios.empty() ? 0 : 1;
			const int n = static_cast<int>(scene.table[static_cast<size_t>(CARRY_BASE) * 4]);
			for (int j = 0; j < n; ++j) {
				const float *c = &scene.table[static_cast<size_t>(CARRY_BASE + 1 + j) * 4];
				if (c[3] == 1.0f) {
					++straight;
					CHECK(c[1] == std::round(c[1])); // (whole pixels: a picture carried many times never drifts from its body)
					CHECK(c[2] == std::round(c[2]));
					continue;
				}
				++scaled;
				CHECK(std::any_of(ratios.begin(), ratios.end(), [&](double r) { return std::abs(r - static_cast<double>(c[3])) < 0.02 * r; }));
			}
		}
		if (was.revision != scene.revision || was.table.empty()) {
			was = scene;
		}
	}
	MESSAGE(sized << " scenes in which a body changed size, " << scaled << " scaled carries, " << straight << " straight ones");
	CHECK(sized > 0);
	CHECK(scaled > 0);
	CHECK(straight > 0);
}
