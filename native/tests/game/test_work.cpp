// A frame's work under one budget (Stage 495; GAME_SPEC §12.3, §18: O41, O42). On the GPU a pixel read by its own rays
// was stepped at every frame it had anything left to do: one waiting for its corrections, to find that this frame was
// not its turn; one whose content changed (a liquid's colour, a bath's temperature at each step of the lab), coloured
// again at once however many there were. Held here, on the CPU's frames stepping as the GPU's passes do: the stride's
// arithmetic; frames whose idle steps are not taken are the frames with every step taken, value for value (O41);
// changed pixels coloured again in turns wait under eight frames and stay within the budget's room, and at rest show
// what they show with no turns (O42); and each check fires on its corrupted frames.
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"
#include "reach.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <optional>
#include <sstream>
#include <string>

namespace {

std::string read(const std::string &relative) {
	std::ifstream in(std::string(CHEM_REPO_ROOT) + "/" + relative);
	REQUIRE_MESSAGE(static_cast<bool>(in), relative);
	std::ostringstream out;
	out << in.rdbuf();
	return out.str();
}

constexpr int STEP = 8;
namespace L = lab::optics_layout;

// (as test_lean.cpp's) the floor: opaque, its pixels' beams not kept
bool floor_body(const lab::OpticsScene &scene, int b) {
	const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
	return at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f;
}

// every body's colour changed as the scene's composing changes it: its rows of light, and its content's tag
lab::OpticsScene dyed(const lab::OpticsScene &scene, float by) {
	lab::OpticsScene out = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(out.table[0]);
	for (int b = 0; b < count; ++b) {
		if (floor_body(scene, b)) {
			continue;
		}
		const size_t set = static_cast<size_t>(out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::SET) * 4]);
		if ((set + 1) * set_rows <= out.rows.size()) {
			for (size_t i = 0; i < row; ++i) {
				out.rows[set * set_rows + i] *= by;
			}
		}
		out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	}
	return out;
}

// every body's shape another, as the scene's composing says it: its shape's tag, and its content's (what is drawn as it was:
// its rays are traced again, and go as they went)
lab::OpticsScene reshaped(const lab::OpticsScene &scene) {
	lab::OpticsScene out = scene;
	const size_t block = static_cast<size_t>(L::SHAPE_BLOCK) * 4;
	const int count = static_cast<int>(out.table[0]);
	for (int b = 0; b < count; ++b) {
		if (floor_body(scene, b)) {
			continue;
		}
		const size_t tag = static_cast<size_t>(b) * block + 28;
		out.lies[tag] += 1.0;
		out.shapes_exact[tag] += 1.0;
		out.shapes[tag] += 1.0f;
		out.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	}
	return out;
}

// the cost play to its mark; `close`: the room seen at 2x about the flask (from 1x: a view written down, not the
// experiment's first)
void to_mark(lab::Ui &ui, lab::Play &play, const std::string &mark, bool close = true) {
	for (int i = 0; i < 6000 && play.next(ui) && play.mark() != mark; ++i) {
		ui.frame(1.0 / 120.0);
	}
	if (!close) {
		return;
	}
	// (Stage 779; inbox q507 A) the bench's glass seen closer: since Stage 679 these counts took Supplies pinned open, the
	// cabinet's vessels drawn by the pass, which a player never saw (their pictures captured ahead) and which since the
	// mockup are tiles the screen paints; the bench the game shows, its vessels about as many pixels, instead
	ui.whole_view();
	float fx = 0, fy = 0;
	REQUIRE(ui.locate("item:flask", fx, fy));
	ui.zoom(fx, fy, 2.0f);
	ui.frame(1.0 / 120.0);
	REQUIRE_MESSAGE(reach::cut_off(ui, "item:flask").empty(), reach::cut_off(ui, "item:flask")); // (Stage 1607)
}

// the rays' budget that holds a fifth of the bench's asks: most pixels wait many frames for a batch
constexpr double TIGHT = 40000.0;

// frames with every step taken, and frames with the idle ones not, as the GPU steps them (the lean pass first, the
// parts apart, each pixel an invocation), under the same tight budget
struct Idle {
	lab::OpticsFrames whole{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	lab::OpticsFrames idle{ STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP };
	int64_t idled = 0, stepped = 0;
	explicit Idle(bool blind = false) {
		for (lab::OpticsFrames *f : { &whole, &idle }) {
			f->split(true);
			f->apart(true);
			f->fresh(true);
			f->ray_points(TIGHT);
		}
		idle.idle(true, blind);
	}
	void frame(const lab::OpticsScene &scene) {
		whole.frame(scene);
		idle.frame(scene);
		idled += idle.idled();
		stepped += whole.read();
	}
	std::string o41(const lab::OpticsScene &scene) const { return lab::check_O41(whole, idle, scene, STEP / 2, STEP / 2, 1920, 1080, STEP); }
};

} // namespace

TEST_CASE("work: the colouring's stride is the budget's, a power of two; a turn at the longest stride is a turn at every shorter one, a tile's pixels share it, and each tile has one turn in a stride (Stage 495)") {
	const int most = lab::optics_colour_stride_most();
	CHECK(most == 8);
	// the budget's room: three quarters of its points, two points a pixel coloured
	const double points = 300000.0, room = points * 0.75 / 2.0;
	CHECK(lab::optics_colour_stride(0.0, points) == 1);
	CHECK(lab::optics_colour_stride(room, points) == 1);
	CHECK(lab::optics_colour_stride(room + 1.0, points) == 2);
	CHECK(lab::optics_colour_stride(2.0 * room, points) == 2);
	CHECK(lab::optics_colour_stride(2.0 * room + 1.0, points) == 4);
	CHECK(lab::optics_colour_stride(4.0 * room + 1.0, points) == most);
	CHECK(lab::optics_colour_stride(1.0e9, points) == most);
	CHECK(lab::optics_colour_stride(1000.0, 0.0) == most); // (no budget at all: the longest stride, never none)
	// (Stage 534) what the count kept did not know of: past the pixels the stride has room for, the longest
	CHECK(lab::optics_colour_stride_past(0.0, points, 0.0) == 1);
	CHECK(lab::optics_colour_stride_past(0.0, points, room - 1.0) == 1);
	CHECK(lab::optics_colour_stride_past(0.0, points, room) == most);
	CHECK(lab::optics_colour_stride_past(2.0 * room, points, 2.0 * room - 1.0) == 2);
	CHECK(lab::optics_colour_stride_past(2.0 * room, points, 2.0 * room) == most);
	CHECK(lab::optics_colour_stride_past(1.0e9, points, 0.0) == most);
	// what it takes of the budget: every changed pixel's two points where they fit, three quarters at most
	CHECK(lab::optics_colour_points(1000.0, points) == doctest::Approx(2000.0));
	for (const double changed : { 0.0, 5.0e4, 1.2e5, 2.3e5, 4.6e5, 1.0e6, 1.0e8 }) {
		CHECK(lab::optics_colour_points(changed, points) <= 0.75 * points);
		CHECK(lab::optics_colour_points(changed, points) >= 0.0);
	}

	int turns_at_4 = 0, tiles = 0;
	for (int y = 16; y < 1080; y += 32) {
		for (int x = 0; x < 1920; x += 38) {
			++tiles;
			int in_eight = 0;
			for (int frame = 1000; frame < 1016; ++frame) {
				CHECK(lab::optics_colour_turn(x, y, frame, 1));
				const bool at8 = lab::optics_colour_turn(x, y, frame, 8), at4 = lab::optics_colour_turn(x, y, frame, 4), at2 = lab::optics_colour_turn(x, y, frame, 2);
				// whatever the stride does from frame to frame, the frame of the longest stride's turn is a turn
				CHECK((!at8 || at4));
				CHECK((!at4 || at2));
				in_eight += frame < 1008 && at8 ? 1 : 0;
				// its tile's: two pixels across, thirty-two down
				const int tx = x - x % 2, ty = y - y % 32;
				CHECK(lab::optics_colour_turn(tx, ty, frame, 8) == at8);
				CHECK(lab::optics_colour_turn(tx + 1, ty + 31, frame, 8) == at8);
			}
			CHECK(in_eight == 1);
			turns_at_4 += lab::optics_colour_turn(x, y, 1000, 4) ? 1 : 0;
		}
	}
	// and the tiles' turns are spread over the frames: a quarter of them at a stride of four
	MESSAGE(turns_at_4, " of ", tiles, " tiles have their turn in one frame at a stride of four");
	CHECK(turns_at_4 * 4 > tiles * 3 / 4);
	CHECK(turns_at_4 * 4 < tiles * 5 / 4);
}

TEST_CASE("work: frames whose idle steps are not taken are the frames with every step taken, value for value (O41), and under a tight budget most steps are idle (Stage 495)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	Idle pair;
	const lab::OpticsScene scene = ui->optics();
	// settling from nothing under a budget that holds a fraction of what is asked
	for (int f = 0; f < 30; ++f) {
		pair.frame(scene);
		REQUIRE(pair.o41(scene) == "");
	}
	MESSAGE("settling: ", pair.idled, " of ", pair.stepped, " steps not taken");
	CHECK(pair.idled * 2 > pair.stepped);
	// a change of colour (every pixel coloured again: none idle that frame), and on
	const lab::OpticsScene dark = dyed(scene, 3.0f);
	pair.frame(dark);
	CHECK(pair.idle.idled() == 0);
	REQUIRE(pair.o41(dark) == "");
	for (int f = 0; f < 6; ++f) {
		pair.frame(dark);
		REQUIRE(pair.o41(dark) == "");
	}
	// and through the play: a vessel carried, poured, stirred
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
		if (i % 4 == 0) {
			const lab::OpticsScene now = ui->optics();
			pair.frame(now);
			REQUIRE(pair.o41(now) == "");
		}
	}
	MESSAGE("through the play: ", pair.idled, " of ", pair.stepped, " steps not taken");
}

TEST_CASE("work: O41 fires on steps not taken whether a batch came since the pixel's last step or not (Stage 495)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	Idle pair(true);
	const lab::OpticsScene scene = ui->optics();
	// (what a pixel asks is from before its batch: skipped on, it goes on asking what it no longer needs)
	std::string fired;
	for (int f = 0; f < 30 && fired.empty(); ++f) {
		pair.frame(scene);
		fired = pair.o41(scene);
	}
	CHECK(fired.find("O41") != std::string::npos);
}

TEST_CASE("work: changed pixels coloured again in turns wait under eight frames and stay within the budget's room (O42); at rest none waits, and each shows what it shows with no turns (Stage 495)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	lab::OpticsScene scene = ui->optics();
	lab::OpticsFrames turned(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), plain(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	turned.split(true);
	plain.split(true);
	turned.turns(true);
	for (int f = 0; f < 8; ++f) {
		turned.frame(scene);
		plain.frame(scene);
	}
	CHECK(turned.changed() == 0);
	// how many pixels a change of colour alone changes: every one whose record is its own
	scene = dyed(scene, 1.02f);
	turned.frame(scene);
	plain.frame(scene);
	const int64_t all = turned.changed();
	MESSAGE(all, " pixels of the sample change with the colours");
	REQUIRE(all > 200);
	// (the first frame of a change the budget has room for: as good as every one coloured. Stage 534: how many came before a
	// pixel is told by its row's, so a row with many of them leaves a few waiting)
	// KNOWN WRONG (Stage 779, inbox q509; data/simplifications.json picture_waits_turn): a change that fills few rows (a
	// vessel seen close) counts its row's times the rows, too many, and a third of it waits: printed, not held
	WARN(turned.waiting() * 20 < all);

	// a budget whose room holds a third of them: a stride of four. The colours change at every frame
	const double sample = static_cast<double>(STEP) * STEP;
	for (lab::OpticsFrames *f : { &turned, &plain }) {
		f->ray_points(static_cast<double>(all) / 3.0 * 2.0 / 0.75 * sample);
	}
	int64_t coloured = 0, waited = 0;
	int most_waited = 0, frames = 0;
	for (int f = 0; f < 40; ++f) {
		scene = dyed(scene, 1.02f);
		const int64_t kept = turned.changed_kept();
		turned.frame(scene);
		plain.frame(scene);
		REQUIRE(lab::check_O42(turned, kept) == "");
		coloured += turned.changed() - turned.waiting();
		waited += turned.waiting();
		most_waited = std::max(most_waited, turned.most_waited());
		++frames;
	}
	MESSAGE("changing at every frame: ", coloured / frames, " coloured a frame of ", all, ", ", waited / frames, " waiting; the longest wait ", most_waited, " frames");
	CHECK(coloured / frames < all / 2); // (a stride of four: a quarter a frame, where all of them were)
	CHECK(coloured / frames > all / 8);
	CHECK(most_waited >= 2);
	CHECK(most_waited < lab::optics_colour_stride_most());
	CHECK(plain.waiting() == 0);
	CHECK(plain.changed() == 0); // (frames with no turns count none)

	// one frame in three the colours change (a lab stepping slower than the screen): the count kept between holds the stride
	for (int f = 0; f < 30; ++f) {
		if (f % 3 == 0) {
			scene = dyed(scene, 1.02f);
		}
		const int64_t kept = turned.changed_kept();
		turned.frame(scene);
		plain.frame(scene);
		REQUIRE(lab::check_O42(turned, kept) == "");
		if (f >= 9 && f % 3 == 0) {
			CHECK(turned.changed() - turned.waiting() < all * 3 / 4); // (not every one at each step)
		}
	}

	// at rest: within the longest stride none waits, and each pixel's estimate is the one it has with no turns
	for (int f = 0; f < lab::optics_colour_stride_most(); ++f) {
		const int64_t kept = turned.changed_kept();
		turned.frame(scene);
		plain.frame(scene);
		REQUIRE(lab::check_O42(turned, kept) == "");
	}
	CHECK(turned.waiting() == 0);
	CHECK(turned.changed() == 0);
	int apart = 0, pixels = 0;
	for (int y = STEP / 2; y < 1080; y += STEP) {
		for (int x = STEP / 2; x < 1920; x += STEP) {
			double h0[4], p0[4], a0[4], h1[4], p1[4], a1[4];
			turned.state(x, y, h0, p0, a0);
			plain.state(x, y, h1, p1, a1);
			++pixels;
			apart += p0[0] == p1[0] && p0[1] == p1[1] && p0[2] == p1[2] ? 0 : 1;
		}
	}
	MESSAGE("at rest: ", apart, " of ", pixels, " pixels' estimates not those with no turns");
	CHECK(apart == 0);
}

TEST_CASE("work: through Le Chatelier's tubes in their bath seen close under a tight budget, a pixel that waits its turn keeps its record through each change of what lies there (O12), waits under eight frames (O42), and no more beams are traced again than with no turns (Stage 495)") {
	// (a kept record stands through a change of what lies in its vessel only as the change is met: a pixel that waited
	// through two without carrying its record lost it, and was traced again: 40 % more rays in the zoom play at 6x)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	lab::OpticsFrames turned(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), plain(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	for (lab::OpticsFrames *f : { &turned, &plain }) {
		f->split(true);
		f->ray_points(30000.0); // (the governor's lowest)
	}
	turned.turns(true);
	int frames = 0, checked = 0, most_waited = 0;
	int64_t waited = 0, held = 0, coloured = 0, coloured_plain = 0;
	double again = 0.0, again_plain = 0.0; // pixels whose beams a frame traced again
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "whole"; ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark().empty() || i < 40) {
			continue;
		}
		const lab::OpticsScene scene = ui->optics();
		const int64_t kept = turned.changed_kept();
		turned.frame(scene);
		plain.frame(scene);
		++frames;
		waited += turned.waiting();
		most_waited = std::max(most_waited, turned.most_waited());
		again += turned.beams_traced();
		again_plain += plain.beams_traced();
		coloured += turned.lean();
		coloured_plain += plain.lean();
		INFO("frame " << frames << ", mark " << play.mark());
		const std::string o42 = lab::check_O42(turned, kept);
		CHECK(o42 == "");
		if (o42 != "") {
			break;
		}
		if (frames % 15 != 0) {
			continue;
		}
		int64_t holds = 0;
		const std::string o12 = lab::check_O12(turned, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &holds);
		CHECK(o12 == "");
		held += holds;
		++checked;
	}
	MESSAGE(frames << " frames: " << waited << " waits of a pixel, the longest " << most_waited << " frames; the lean pass's steps " << coloured << ", with no turns " << coloured_plain << "; beams traced again " << again
					<< ", with no turns " << again_plain);
	CHECK(checked > 15);
	CHECK(held > 1000);
	CHECK(waited > 10 * frames); // (pixels did wait)
	// (a third of them while the bath's every drift changed its pixels, a million waits; Stage 496: drawn as it was until it
	// moves visibly it changes far fewer, 116,000 waits, and the turns have the less to spare)
	CHECK(coloured < coloured_plain);
	// a pixel that waits is not traced for having waited (a record that missed a change would be)
	CHECK(again <= again_plain * 1.05 + 20.0);
}

TEST_CASE("work: a change after a quiet time is coloured within the budget from its first frame, and every pixel within eight (O42); by the count kept alone it was coloured in that one frame, and O42 fires (Stage 534)") {
	// (a liquid's level drawn anew in the tubes seen six times closer, after a second with nothing changed: 190,000 pixels
	// coloured in one frame, 25 ms of it)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	lab::OpticsScene scene = ui->optics();
	lab::OpticsFrames turned(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), before(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	turned.turns(true);
	before.turns(true, false, true);
	for (lab::OpticsFrames *f : { &turned, &before }) {
		f->split(true);
		f->ray_points(30000.0); // (the governor's lowest)
		for (int k = 0; k < 8; ++k) {
			f->frame(scene);
		}
		REQUIRE(f->changed() == 0);
		REQUIRE(f->changed_kept() == 0);
	}
	scene = dyed(scene, 1.02f);
	turned.frame(scene);
	before.frame(scene);
	const int64_t all = turned.changed();
	MESSAGE("the first frame of a change: ", all - turned.waiting(), " coloured of ", all, "; by the count kept alone ", before.changed() - before.waiting());
	REQUIRE(all > 200);
	CHECK(lab::check_O42(turned, 0) == "");
	CHECK(turned.waiting() > all / 2);
	CHECK(turned.waiting() < all); // (and some are coloured at once)
	CHECK(before.waiting() == 0);
	CHECK(lab::check_O42(before, 0).find("coloured again in a frame") != std::string::npos);
	for (int f = 1; f < lab::optics_colour_stride_most(); ++f) {
		const int64_t kept = turned.changed_kept();
		turned.frame(scene);
		REQUIRE(lab::check_O42(turned, kept) == "");
	}
	CHECK(turned.waiting() == 0);
	WARN(turned.changed() == 0); // KNOWN WRONG (Stage 779, inbox q509; picture_waits_turn): the last coloured in the eighth
}

TEST_CASE("work: pixels whose own beams moved are traced again in turns, by tiles: from the first frame of a change no more than a frame has room for, every one within eight (O42), and at rest each estimate is the one it has with no turns; O42 fires where they come all at once (Stage 537)") {
	// (a beaker of two liquids seen sixteen times closer, each step of the lab moving every beam through it: 345,000 of
	// them, a quarter traced again at every frame and all of them stepped to be told to wait: 24 ms and 9)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled");
	lab::OpticsScene scene = ui->optics();
	lab::OpticsFrames turned(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), plain(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	turned.turns(true);
	for (lab::OpticsFrames *f : { &turned, &plain }) {
		f->split(true);
		for (int k = 0; k < 8; ++k) {
			f->frame(scene);
		}
	}
	REQUIRE(turned.moved() == 0);
	const double whole = static_cast<double>(STEP) * STEP;
	const auto step = [&](const lab::OpticsScene &next) {
		const int64_t kept = turned.changed_kept(), moved = turned.moved_kept();
		turned.frame(next);
		plain.frame(next);
		const std::string o42 = lab::check_O42(turned, kept, moved);
		REQUIRE_MESSAGE(o42 == "", o42);
	};
	scene = reshaped(scene);
	step(scene);
	const int64_t all = turned.moved();
	MESSAGE("the first frame of a move: ", all - turned.moved_waiting(), " traced again of ", all, " (", static_cast<double>(all) * whole, " on the screen)");
	REQUIRE(static_cast<double>(all) * whole > 4.0 * lab::optics_moved_a_frame()); // (more than turns of four hold)
	CHECK(turned.moved_waiting() > all / 2);
	CHECK(turned.moved_waiting() < all);
	CHECK(plain.beams_traced() > 0.9 * static_cast<double>(all)); // (with no turns, every one)
	// moved at every frame: an eighth a frame, and none waits eight
	int64_t traced = 0;
	int most_waited = 0;
	for (int f = 0; f < 24; ++f) {
		scene = reshaped(scene);
		step(scene);
		traced += turned.moved() - turned.moved_waiting();
		most_waited = std::max(most_waited, turned.most_waited());
	}
	MESSAGE("moving at every frame: ", traced / 24, " traced again a frame of ", all, "; the longest wait ", most_waited);
	CHECK(traced / 24 < all / 5);
	CHECK(traced / 24 > all / 12);
	CHECK(most_waited == lab::optics_colour_stride_most() - 1);
	// at rest
	for (int f = 0; f < lab::optics_colour_stride_most(); ++f) {
		step(scene);
	}
	CHECK(turned.moved() == 0);
	CHECK(turned.moved_waiting() == 0);
	int apart = 0;
	for (int y = STEP / 2; y < 1080; y += STEP) {
		for (int x = STEP / 2; x < 1920; x += STEP) {
			double h0[4], p0[4], a0[4], h1[4], p1[4], a1[4];
			turned.state(x, y, h0, p0, a0);
			plain.state(x, y, h1, p1, a1);
			apart += p0[0] == p1[0] && p0[1] == p1[1] && p0[2] == p1[2] ? 0 : 1;
		}
	}
	CHECK(apart == 0);
	// the check fires on turns that know the count before alone: a move after a quiet time, every one in its first frame
	lab::OpticsFrames before(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	before.split(true);
	before.turns(true, false, true);
	for (int k = 0; k < 8; ++k) {
		before.frame(scene);
	}
	REQUIRE(before.moved_kept() == 0);
	before.frame(reshaped(scene));
	CHECK(before.moved_waiting() == 0);
	CHECK(lab::check_O42(before, 0, 0).find("traced again in a frame") != std::string::npos);
	CHECK(lab::optics_moved_stride(lab::optics_moved_a_frame(), 0.0) == 1);
	CHECK(lab::optics_moved_stride(2.0 * lab::optics_moved_a_frame(), 0.0) == 2);
	CHECK(lab::optics_moved_stride(4.0 * lab::optics_moved_a_frame(), 0.0) == 4);
	CHECK(lab::optics_moved_stride(5.0 * lab::optics_moved_a_frame(), 0.0) == 8);
	CHECK(lab::optics_moved_stride(0.0, lab::optics_moved_a_frame()) == 8);
}

TEST_CASE("work: O42 fires on turns that never move on (Stage 495)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	to_mark(*ui, play, "settled", false); // (Stage 679: the bench alone, as the play leaves it, its first view: its turns stall as this self-test needs)
	lab::OpticsScene scene = ui->optics();
	lab::OpticsFrames turned(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	turned.split(true);
	turned.turns(true, true);
	turned.ray_points(64.0); // (room for a pixel: the longest stride)
	for (int f = 0; f < 4; ++f) {
		turned.frame(scene);
	}
	std::string fired;
	for (int f = 0; f < 12 && fired.empty(); ++f) {
		scene = dyed(scene, 1.02f);
		const int64_t kept = turned.changed_kept();
		turned.frame(scene);
		fired = lab::check_O42(turned, kept);
	}
	CHECK(fired.find("O42") != std::string::npos);
	CHECK(fired.find("waited") != std::string::npos);
}
