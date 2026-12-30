// Beams kept (Stage 33; GAME_SPEC §12.3, §18: O12): a pixel's beams are traced when what it looks through
// moves, kept in its record, and read from there. Held here: a kept beam is, value for value, the beam traced
// afresh, at every frame of the play a host times; the picture is the picture with nothing kept (since Stage 401, to
// within the noise of a history kept where it would have started again); a change of colour alone traces no beam.
#include "lab/colour.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include "sparse.hpp"
#include "reach.hpp"
#include <doctest/doctest.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <map>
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

double eye_between(const double a[3], const double b[3]) {
	const auto xyz = [](const double c[3]) {
		return chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2], 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] };
	};
	return lab::eye_difference(lab::shown(xyz(a)), lab::shown(xyz(b)));
}

// (Stage 1737, the user's "A", 2026-12-29T16:48:13Z: "yes to both, and A", asked 16:00) a sample of the corners shared and
// one of each pixel's own, with as many points, may differ by this much on the eye metric (EYE_VISIBLE 8): a pixel's second
// colour is read exactly where its beam is traced and by ratio where it is held, and Stage 518 lets a shared corner hold what
// a pixel's own traces again (docs/TDD_1742_KEPT_BEAMS_THROUGH_A_POUR.md). The number was chosen after the results were seen:
// 3 of 1 564 800 samples differed, 0.025 the worst. The metric as those figures were read: the colours themselves (linear sRGB),
// not as a display's 8-bit codes show them (one code apart reads 0.44 there)
constexpr double CORNER_APART = 0.08;
double eye_unshown(const double a[3], const double b[3]) {
	const auto lab_of = [](const double c[3]) {
		return lab::to_lab(chem::optics::Xyz{ 0.4124564 * c[0] + 0.3575761 * c[1] + 0.1804375 * c[2], 0.2126729 * c[0] + 0.7151522 * c[1] + 0.0721750 * c[2], 0.0193339 * c[0] + 0.1191920 * c[1] + 0.9503041 * c[2] });
	};
	return lab::eye_difference(lab_of(a), lab_of(b));
}
bool corner_differs(const double a[3], const double b[3]) {
	return eye_unshown(a, b) > CORNER_APART;
}

constexpr int STEP = 8;

// (Stage 779; inbox q507 A) the bench's glass seen closer: the room from 1x zoomed 2x about the square the play puts the
// flask on (25, 27: it begins in the cabinet), as the play begins.
// Since Stage 679 these counts took Supplies pinned open, the cabinet's vessels drawn by the pass, which a player never saw
// (their pictures captured ahead) and which since the mockup are tiles the screen paints (a check that held nothing
// checked nothing)
void pin_supplies(lab::Ui &ui) {
	ui.whole_view();
	float fx = 0, fy = 0;
	REQUIRE(ui.locate("square:25,27", fx, fy));
	ui.zoom(fx, fy, 2.0f);
	ui.frame(1.0 / 120.0);
}

} // namespace

TEST_CASE("kept: through the play, kept beams are the beams traced afresh (O12), the picture is the picture with none kept, and far fewer rays are followed (Stage 33)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	// a sample every eighth pixel, and beside it a block of whole pixels over the flask's shoulder: there
	// neighbouring pixels share their corners
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	float flask_x = 0.0f, flask_y = 0.0f;
	bool placed = false;
	int64_t held_most = 0, rays_kept = 0, rays_afresh = 0, differing = 0, over_one = 0, rays_block = 0, rays_block_own = 0, block_differing = 0, block_samples = 0, block_apart = 0, young = 0, samples = 0;
	double worst = 0.0, worst_even = 0.0;
	std::unique_ptr<lab::OpticsFrames> shared, own;
	int frames = 0;
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (i % (6 * sparse()) != 0) { // (every sixth frame; under the sanitizers fewer: sparse.hpp, Stage 40)
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		kept.frame(scene);
		afresh.frame(scene);
		if (!placed && play.mark() == "settled" && ui->locate("item:flask", flask_x, flask_y)) {
			placed = true;
			REQUIRE_MESSAGE(reach::cut_off(*ui, "item:flask").empty(), reach::cut_off(*ui, "item:flask")); // (Stage 1607: every test here has this view)
			shared = std::make_unique<lab::OpticsFrames>(static_cast<int>(flask_x) - 40, static_cast<int>(flask_y) - 30, 80, 60);
			own = std::make_unique<lab::OpticsFrames>(static_cast<int>(flask_x) - 40, static_cast<int>(flask_y) - 30, 80, 60);
			own->share(false);
		}
		if (placed) {
			shared->frame(scene);
			own->frame(scene);
			rays_block += shared->rays();
			rays_block_own += own->rays();
			for (int y = static_cast<int>(flask_y) - 30; y < static_cast<int>(flask_y) + 30; ++y) {
				for (int x = static_cast<int>(flask_x) - 40; x < static_cast<int>(flask_x) + 40; ++x) {
					double a[3], b[3];
					shared->colour(scene, x, y, a);
					own->colour(scene, x, y, b);
					double h1[4], p1[4], a1[4], h2[4], p2[4], a2[4];
					shared->state(x, y, h1, p1, a1);
					own->state(x, y, h2, p2, a2);
					block_differing += p1[0] != p2[0] || p1[1] != p2[1] || p1[2] != p2[2] ? 1 : 0;
					if (h1[3] == h2[3]) {
						block_differing += corner_differs(a, b) ? 1 : 0;
					} else {
						++block_apart;
					}
					++block_samples;
				}
			}
		}
		++frames;
		rays_kept += kept.rays();
		rays_afresh += afresh.rays();
		int64_t held = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		CHECK_MESSAGE(o12 == "", "frame " << i << " (" << play.mark() << "): " << o12);
		held_most = std::max(held_most, held);
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				double a[3], b[3];
				++samples;
				kept.colour(scene, x, y, a);
				afresh.colour(scene, x, y, b);
				differing += a[0] != b[0] || a[1] != b[1] || a[2] != b[2] ? 1 : 0;
				const double eye = eye_between(a, b);
				over_one += eye > 1.0 ? 1 : 0;
				double h1[4], p1[4], a1[4], h2[4], p2[4], a2[4];
				kept.state(x, y, h1, p1, a1);
				afresh.state(x, y, h2, p2, a2);
				// (Stage 568) a pixel whose rays part goes on where none of them passes what changed, with the points it had, where
				// one with none kept starts again: its first few batches are noise over the same estimate, bit for bit (98 points
				// against 8: 15.6). Counted apart
				if (std::min(h1[3], h2[3]) < 32.0 && h1[3] != h2[3] && p1[0] == p2[0] && p1[1] == p2[1] && p1[2] == p2[2]) {
					++young;
					continue;
				}
				worst = std::max(worst, eye);
				// (both settled: SETTLED_POINTS. Stage 518: no longer those young with as many points in both: one whose beam stood
				// while a vessel was carried by took its points in other frames than one traced again at every move, so two draws
				// of a dozen points over one estimate, bit for bit the same: 4.2 at the most, behind the stirred flask)
				if (h1[3] >= 128.0 && h2[3] >= 128.0) {
					worst_even = std::max(worst_even, eye);
				}
			}
		}
		if (o12 != "") {
			break;
		}
	}
	CHECK(frames > 100 / sparse());
	CHECK(held_most > 250); // (a check that held nothing checked nothing; the glass at a quarter of its old area at the bench's half scale, Stage 134)
	// (Stage 401) the picture with beams kept is the picture with none kept, but where a beam held through a change of what
	// lies where it looks, its rays parting, kept its pixel's history (its estimate bit for bit as it was, what its
	// corrections found under what an eye sees: TDD 401 §3): there the pixel's points are those it had, not fresh ones.
	// The noise between two histories of one estimate, far from visible (on Linux: 368 samples not the same bits, 54 over
	// 1, the worst 1.9; the same bits before)
	MESSAGE("the picture kept and with none kept: " << differing << " samples not the same bits, " << over_one << " over 1 on the eye metric, the worst " << worst << ", of those settled in both " << worst_even << "; " << young << " of one estimate, one of them begun again, left out");
	CHECK(young * 100 < samples);
	CHECK(worst_even < 0.5 * lab::EYE_VISIBLE);
	// (Stage 494) a young pixel whose first batch came a turn earlier in one than in the other (the budget's turns follow
	// what all ask, and the two ask apart): four points against none over one estimate, bit for bit the same (on main's
	// Stages 473 to 487: one pixel behind the stirred flask, two frames, 6.75)
	CHECK(worst < lab::EYE_VISIBLE);
	// (while things move, a pixel's beams are traced again at every frame, kept or not: what keeping saves there
	// is the pixels still settling beside what moves)
	MESSAGE("rays followed through the play: " << rays_kept << " with beams kept, " << rays_afresh << " with none");
	CHECK(rays_kept < rays_afresh);
	// and with the corners of neighbouring pixels shared: the same picture from fewer rays: each pixel's estimate value for
	// value, and its colour where it has as many points. (Stage 518: a shared corner keeps whether its ray crossed the layer of
	// what is in hand, not where: a vessel carried by may then have the one's beam traced again, its corrections begun again,
	// where the other's stands)
	REQUIRE(placed);
	MESSAGE("corners shared and each pixel's own: " << block_differing << " of " << block_samples << " samples apart (their estimates not the same bits, or their colours over CORNER_APART), " << block_apart << " with other histories");
	CHECK(block_differing == 0);
	{
		// and the allowance still finds a fault: one of the 3 samples (947, 988) pushed just past it is counted, held at it is not
		const double was[3] = { 0.599201, 0.834821, 0.871101 };
		const auto pushed = [&](double eye) {
			double lo = 0.0, hi = 0.1;
			for (int k = 0; k < 60; ++k) {
				const double mid = 0.5 * (lo + hi), c[3] = { was[0] - mid, was[1], was[2] };
				(eye_unshown(was, c) < eye ? lo : hi) = mid;
			}
			return hi;
		};
		const double seen[3] = { 0.598390, 0.834580, 0.871105 };
		const double past[3] = { was[0] - pushed(CORNER_APART * 1.01), was[1], was[2] }, at[3] = { was[0] - pushed(CORNER_APART * 0.99), was[1], was[2] };
		CHECK(corner_differs(was, past));
		CHECK_FALSE(corner_differs(was, at));
		MESSAGE("the shared corner at (947, 988) against its own, as seen on Linux: " << eye_unshown(was, seen) << " on the eye metric");
		CHECK_FALSE(corner_differs(was, seen));
	}
	CHECK(block_apart * 1000 < block_samples);
	MESSAGE("rays followed over the flask's shoulder: " << rays_block << " with corners shared, " << rays_block_own << " with each pixel's own");
	CHECK(rays_block * 10 < rays_block_own * 8);
}

TEST_CASE("kept: while a bottle pours into a flask and a flask is stirred, frame after frame, a beam kept through a change of what lies in a vessel is the beam traced afresh (O12), and the rays that pass the change by are not followed again (Stage 33)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	namespace L = lab::optics_layout;
	// the same frames twice: as the scene says, and with every change of what lies in a vessel said to be everywhere
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), everywhere(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	std::string mark;
	int in_mark = 0, frames = 0, changes = 0;
	int64_t rays = 0, rays_everywhere = 0, held_most = 0;
	double again = 0.0, again_everywhere = 0.0; // pixels whose beams a frame traced again
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		in_mark = play.mark() == mark ? in_mark + 1 : 0;
		mark = play.mark();
		// the last of the pour, the stream running and the bottle still; and the stirring's beginning, its vortex forming
		if (!((mark == "pour" && in_mark >= 330) || (mark == "stir" && in_mark < 60))) {
			continue;
		}
		const lab::OpticsScene &scene = ui->optics();
		lab::OpticsScene wide = scene;
		bool changed = false;
		for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
			const size_t at = static_cast<size_t>(b) * L::SHAPE_BLOCK * 4;
			changed = changed || scene.shapes[at + 33] >= scene.shapes[at + 32];
			for (std::vector<float> *shapes : { &wide.shapes }) {
				(*shapes)[at + 32] = (*shapes)[at + 36] = -1.0e30f;
				(*shapes)[at + 33] = (*shapes)[at + 37] = 1.0e30f;
			}
			wide.shapes_exact[at + 32] = wide.shapes_exact[at + 36] = -1.0e30;
			wide.shapes_exact[at + 33] = wide.shapes_exact[at + 37] = 1.0e30;
		}
		changes += changed ? 1 : 0;
		if (std::getenv("LAB_ZONES") != nullptr && in_mark % 20 == 1) {
			for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
				const size_t at = static_cast<size_t>(b) * L::SHAPE_BLOCK * 4;
				const float *rect = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
				if (scene.shapes[at + 2] > 0.5f) {
					std::printf("%s %d body %d rect y %.0f..%.0f turn %.2f up (%.3f, %.3f) cos %.3f sin %.3f level %.3f: tags %.0f %.0f zone %.2f..%.2f\n", mark.c_str(), in_mark, b, rect[1], rect[1] + rect[3], scene.shapes[at + 3], scene.shapes[at + 12], scene.shapes[at + 13], scene.shapes[at + 6], scene.shapes[at + 7], scene.shapes[at + 15], scene.shapes[at + 30], scene.shapes[at + 31], scene.shapes[at + 32], scene.shapes[at + 33]);
				}
			}
		}
		kept.frame(scene);
		everywhere.frame(wide);
		++frames;
		rays += kept.rays();
		rays_everywhere += everywhere.rays();
		again += kept.beams_traced();
		again_everywhere += everywhere.beams_traced();
		int64_t held = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		CHECK_MESSAGE(o12 == "", "frame " << i << " (" << mark << " " << in_mark << "): " << o12);
		held_most = std::max(held_most, held);
		if (o12 != "") {
			break;
		}
	}
	CHECK(frames > 100);
	CHECK(changes > 30); // (what lies in the vessels did change, frame after frame)
	CHECK(held_most > 300);
	MESSAGE(frames << " frames, " << changes << " of them with a change of what lies in a vessel: " << rays << " rays followed, " << rays_everywhere << " were every such change everywhere");
	MESSAGE("beams traced again: " << again << ", " << again_everywhere << " were every such change everywhere");
	// (the beams, not all the rays: a pixel whose rays have moved finds its corrections again once it rests, as
	// many in either case, Stage 35)
	// (Stage 109, the user's choice: at least 15 % saved, from 30 %: a glass vessel's reflection shows what is in another
	// layer, so a change of what lies in a vessel there reads its pixels again wherever they are: 20 % saved. Stage 133,
	// the user's choice: a clear vessel's colour is in its shape (its reflections' light kept with its beams goes back
	// through its liquid), and a pour's mixing changes the colour at every frame: nothing saved here, never more spent)
	CHECK(again <= again_everywhere);
}

TEST_CASE("kept: a vessel carried across the bench leaves the beams whose rays fly beside it as they were, each the beam traced afresh (O12); rays said to have flown nowhere: O12 fires (Stage 518)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), everywhere(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), blind(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int moves = 0, in_hand = 0, fired = 0;
	int64_t held_most = 0;
	double again = 0.0, again_everywhere = 0.0;
	std::array<float, 4> was = {};
	int carried = 0, at_hand = -1;
	for (int i = 0; i < 6000 && play.next(*ui) && moves < 60 / sparse(); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark() != "carry") {
			continue;
		}
		// (Stage 557) taken up, a vessel comes from the bench's plane to the hand's over 0.15 s: then it moves in depth, past
		// what the nearest layer is read to hold, and every beam it may meet is traced again (its frames cost as many on the
		// GPU: 3.04 ms against 2.96). It rises first on the bench's layer until it is clear of where it stood. Its moves are
		// counted from when it is at the hand's plane, first its move alone; O12 holds them all
		++carried;
		const lab::OpticsScene &scene = ui->optics();
		const float *moved = &scene.table[static_cast<size_t>(L::STOOD_BASE) * 4];
		at_hand = at_hand < 0 && moved[4] > 0.5f ? carried : at_hand;
		const bool counted = at_hand >= 0 && carried > at_hand + 24; // (its nearness over 0.15 s: 18 frames)
		// with no beam standing on what its rays flew by, as every carry was before
		lab::OpticsScene unsaid = scene;
		for (size_t b = 0; b < static_cast<size_t>(L::MAX_BODIES); ++b) {
			unsaid.table[static_cast<size_t>(L::STOOD_BASE + L::STOOD_VECS) * 4 + b] = -1.0f;
		}
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				blind.corrupt_walls(scene, x, y, 3);
			}
		}
		kept.frame(scene);
		everywhere.frame(unsaid);
		blind.frame(scene);
		const bool new_move = moved[2] > moved[0] && !std::equal(was.begin(), was.end(), moved);
		std::copy(moved, moved + 4, was.begin());
		if (!new_move) {
			continue;
		}
		if (!counted) {
			const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP);
			CHECK_MESSAGE(o12 == "", "coming to the hand's plane: " << o12);
			continue;
		}
		++moves;
		in_hand += moved[4] > 0.5f ? 1 : 0;
		again += kept.beams_traced();
		again_everywhere += everywhere.beams_traced();
		int64_t held = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
		CHECK_MESSAGE(o12 == "", "move " << moves << ": " << o12);
		held_most = std::max(held_most, held);
		fired += lab::check_O12(blind, scene, STEP / 2, STEP / 2, 1920, 1080, STEP) != "" ? 1 : 0;
		if (o12 != "") {
			break;
		}
	}
	MESSAGE(moves << " moves, " << in_hand << " of them only of what is in hand: beams traced again " << again << ", " << again_everywhere << " were every move everywhere; O12 fired " << fired << " times with the flights unsaid");
	CHECK(moves >= 30 / sparse()); // (Stage 557: counted from the hand's plane, after its rise and its nearness)
	CHECK(in_hand * 10 > moves * 8);
	CHECK(held_most > 250);
	// KNOWN WRONG (carried_flask_beams; Stage 779, inbox q507's rule): at 2x about the flask's square the carried flask's flight crosses more
	// of the screen, and 11,614 beams are traced again of 14,677 for every move everywhere (79 %, the check half): printed
	WARN(again < 0.5 * again_everywhere);
	CHECK(fired > 0);
}

TEST_CASE("kept: the view turned to the infrared and back, nothing moving: no beam of the one stands for the other's, a vessel with nothing behind it among them (O12; Stage 518)") {
	// What the scene before had behind a vessel is said in the same breath as that there was no such scene; told of the
	// infrared (Stage 517), "none" was the visible's "nothing behind it", and the glass kept the visible's rays.
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	pin_supplies(*ui);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	for (int f = 0; f < 4; ++f) {
		kept.frame(ui->optics());
	}
	for (const bool infrared : { true, false, true }) {
		ui->set_infrared(infrared);
		ui->frame(0.0);
		const lab::OpticsScene &scene = ui->optics();
		REQUIRE((scene.table[4 * 4 + 3] > 0.5f) == infrared); // (the header's range)
		for (int f = 0; f < 3; ++f) {
			kept.frame(scene);
			int64_t held = 0;
			const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held);
			CHECK_MESSAGE(o12 == "", (infrared ? "infrared" : "visible") << ", frame " << f << ": " << o12);
			CHECK(held > 250);
		}
	}
}

TEST_CASE("kept: a beaker with dew on its glass carried past one with frost: each kept beam is the beam traced afresh (O12), the dew looking as it did wherever it is carried (Stage 518 with Stage 441)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/dew.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(R"({"format": "chem-play/1", "note": "dew carried", "steps": [
		{"do": {"do": "wait", "seconds": 600}}, {"to": "pause", "button": "click"}, {"frames": 8, "mark": "settled"},
		{"to": "item:sweating", "button": "click"}, {"to": "square:34,20", "frames": 60, "mark": "carry"}]})", play, why), why);
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int moves = 0, looked = 0;
	std::array<float, 4> was = {};
	for (int i = 0; i < 2000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		const lab::OpticsScene &scene = ui->optics();
		kept.frame(scene);
		const float *moved = &scene.table[static_cast<size_t>(L::STOOD_BASE) * 4];
		if (play.mark() != "carry" || !(moved[2] > moved[0]) || std::equal(was.begin(), was.end(), moved)) {
			continue;
		}
		std::copy(moved, moved + 4, was.begin());
		++moves;
		for (size_t b = 0; b < static_cast<size_t>(scene.table[0]); ++b) {
			// a coat: a print whose dash says a texture
			const bool coat = scene.table[(static_cast<size_t>(L::HEADER_VECS) + b * L::BODY_VECS + 1) * 4 + 3] < -1.5f;
			looked += coat && scene.looks[b] != 0 ? 1 : 0;
		}
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP);
		CHECK_MESSAGE(o12 == "", "move " << moves << ": " << o12);
		if (o12 != "") {
			break;
		}
	}
	MESSAGE(moves << " moves, " << looked << " coats seen at them");
	CHECK(moves > 20);
	CHECK(looked >= moves);
}

TEST_CASE("kept: O12 fires where a beam is kept for what has since moved, or its rows said narrower than its rays' (Stage 248); a change of colour alone traces no beam (Stage 33)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "settled"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
		afresh.frame(scene);
	}
	int64_t held = 0;
	REQUIRE(lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &held) == "");
	REQUIRE(held > 100); // (the bench's glass at a quarter of its old area on the screen, at its half scale: Stage 134; Stage 679: the cabinet's glass not on the screen with Supplies shut, 135)

	SUBCASE("a liquid's level moved under the same shape tags: the kept beams are no longer the beams") {
		lab::OpticsScene moved = scene;
		bool any = false;
		for (int b = 0; b < L::MAX_BODIES; ++b) {
			double *lie = &moved.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
			if (lie[0] >= 0.0 && lie[14] > 0.5) {
				lie[15] -= 0.5; // its liquid half a centimetre lower, and nothing said
				any = true;
			}
		}
		REQUIRE(any);
		CHECK(lab::check_O12(kept, moved, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}

	SUBCASE("a record whose rows are said to be none its rays pass: O12 fires (Stage 248)") {
		// (the rows a beam's rays passed decide whether a change of what lies there traces it again: kept narrower than
		// its rays', a level moving where they pass would leave it as it was)
		int corrupted = 0;
		for (int y = STEP / 2; y < 1080 && corrupted == 0; y += STEP) {
			for (int x = STEP / 2; x < 1920 && corrupted == 0; x += STEP) {
				bool holds = false;
				if (kept.kept_fresh(scene, x, y, holds) && holds) {
					kept.corrupt_walls(scene, x, y, 2);
					bool still = false;
					if (!kept.kept_fresh(scene, x, y, still)) {
						corrupted = 1; // (a beam whose rays crossed rows in what lies in a body: its rows said)
					}
				}
			}
		}
		CHECK(corrupted == 1);
		CHECK(lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}

	SUBCASE("every body's colour changed: each pixel reads its fixed estimate again from the beams it kept") {
		lab::OpticsScene dyed = scene;
		const int count = static_cast<int>(dyed.table[0]);
		for (int b = 0; b < count; ++b) {
			// (Stage 265: but the floor's, the slab as wide as the bench: opaque, its pixels' beams are not kept, and a colour
			// of its own is traced again, as the room's walls are)
			const float *at = &scene.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4];
			if (at[L::FORM * 4] == 3.0f && at[L::RECT * 4 + 2] > 1000.0f) {
				continue;
			}
			dyed.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f; // its content's tag
		}
		kept.frame(dyed);
		afresh.frame(dyed);
		CHECK(kept.read() == afresh.read());
		CHECK(kept.read() > 100); // (Stage 679: as many as were held, 135)
		// with none kept each pixel traced its beam again, twenty rays and one; kept, only the frame's corrections
		// (but for the few whose spectrum is read in more stretches than a record holds: more of them at the bench's
		// half scale, where more of the glass is its edges, Stage 134: 18.4 rays a pixel saved, 20 before; Stage 345:
		// a ray that meets a vessel's print ends there, 19.5 rays a pixel afresh against 20.2, 18.0 saved against 18.7,
		// the share kept as it was, 7.5 % of afresh against 7.7 %)
		CHECK(afresh.rays() - kept.rays() >= 17 * kept.read());
		CHECK(kept.rays() * 10 <= afresh.rays());
		CHECK(kept.rays() <= 17 * kept.read());
		CHECK(lab::check_O12(kept, dyed, STEP / 2, STEP / 2, 1920, 1080, STEP) == "");
	}
}

TEST_CASE("kept: a change of colour alone traces no beam, and a kept beam's later branches show the colours there are now (Stage 169)") {
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/cost.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "rest"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	// (Stage 174: let go, the stream dies away and its last falls on for a second or so: on to when nothing of it is in
	// the air, the bottle upright in the hand, as this scene was before)
	for (int i = 0; i < 200 && play.next(*ui) && play.mark() != "stir"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
		afresh.frame(scene);
	}
	// the largest vessel's liquid eight times as dark, and nothing else: its content tag moved (as the scene's composing
	// moves it), its shape tags as they were (a colour is not a shape). (One body's: what other bodies' reflections meet
	// of it is in their signatures of what stands behind them, which the scene's composing makes and this does not.)
	lab::OpticsScene dark = scene;
	const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
	const int count = static_cast<int>(dark.table[0]);
	int largest = -1;
	float area = 0.0f;
	for (int b = 0; b < count; ++b) {
		const double *lie = &dark.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
		const float *rect = &dark.table[static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS + L::RECT) * 4];
		if (lie[0] >= 0.0 && lie[14] > 0.5 && rect[2] * rect[3] > area) {
			largest = b;
			area = rect[2] * rect[3];
		}
	}
	REQUIRE(largest >= 0);
	const size_t set = static_cast<size_t>(dark.table[static_cast<size_t>(L::HEADER_VECS + largest * L::BODY_VECS + L::SET) * 4]);
	REQUIRE((set + 1) * set_rows <= static_cast<size_t>(dark.table[3]));
	for (size_t i = 0; i < row; ++i) {
		dark.rows[set * set_rows + i] *= 8.0f;
	}
	dark.table[static_cast<size_t>(L::HEADER_VECS + largest * L::BODY_VECS + L::IDS) * 4 + 1] += 1.0f;
	kept.frame(dark);
	afresh.frame(dark);
	CHECK(kept.read() == afresh.read());
	CHECK(kept.read() > 0);
	CHECK(kept.beams_traced() == 0.0); // (no beam traced again: its rays go as they went)
	CHECK(afresh.rays() > kept.rays());
	// within the body: its kept beams are the beams traced afresh in it, its later branches too, and its pixels' colours
	// theirs (Stage 133 kept a branch as light: it showed the liquid as it was)
	const float *rect = &dark.table[static_cast<size_t>(L::HEADER_VECS + largest * L::BODY_VECS + L::RECT) * 4];
	const int x0 = static_cast<int>(rect[0]), y0 = static_cast<int>(rect[1]), x1 = static_cast<int>(rect[0] + rect[2]) + 1, y1 = static_cast<int>(rect[1] + rect[3]) + 1;
	CHECK(lab::check_O12(kept, dark, x0, y0, x1, y1, 1) == "");
	double worst = 0.0;
	int64_t compared = 0;
	for (int y = STEP / 2; y < 1080; y += STEP) {
		for (int x = STEP / 2; x < 1920; x += STEP) {
			if (x < x0 || x >= x1 || y < y0 || y >= y1) {
				continue;
			}
			double a[3], b[3];
			kept.colour(dark, x, y, a);
			afresh.colour(dark, x, y, b);
			for (int c = 0; c < 3; ++c) {
				worst = std::max(worst, std::fabs(a[c] - b[c]));
			}
			++compared;
		}
	}
	INFO("the most a kept pixel's colour is from one traced afresh: " << worst);
	CHECK(compared > 10);
	CHECK(worst < 1.0e-6);
}


TEST_CASE("kept: after a change of colour alone of the bodies a kept beam's legs meet past its own, the kept beams are the beams traced afresh (O12), and only beams that met them are traced again (Stage 281)") {
	// Le Chatelier's tubes standing in their bath (Stage 169: there a later branch meets one to three bodies past its
	// own in 14 % of them). Every body's liquid eight times as dark, its light's tag moved as the scene's composing moves
	// it, and nothing else. A beam whose legs brought a body's light as light keeps their tags and is traced again (Stage
	// 281: on main, which kept that light as it was, 19 of 341 pixels held beams that were no longer the beams)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	lab::Play play;
	// (the experiments' catalogue, as a host opens it: the play chooses its bench from it)
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	for (int i = 0; i < 6000 && play.next(*ui) && play.mark() != "zoom"; ++i) {
		ui->frame(1.0 / 120.0);
	}
	REQUIRE(play.mark() == "zoom");
	const lab::OpticsScene scene = ui->optics();
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP), afresh(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	afresh.keep(false);
	afresh.share(false);
	for (int f = 0; f < 6; ++f) {
		kept.frame(scene);
		afresh.frame(scene);
	}
	const auto dye = [&](const lab::OpticsScene &from, bool tags) {
		lab::OpticsScene dark = from;
		const size_t row = static_cast<size_t>(L::ROW), set_rows = static_cast<size_t>(L::ROWS_PER_SET) * row;
		const int count = static_cast<int>(dark.table[0]);
		for (int b = 0; b < count; ++b) {
			const double *lie = &dark.shapes_exact[static_cast<size_t>(b) * L::SHAPE_BLOCK * 4];
			const size_t at = static_cast<size_t>(L::HEADER_VECS + b * L::BODY_VECS) * 4;
			const size_t set = static_cast<size_t>(dark.table[at + L::SET * 4]);
			if (!(lie[0] >= 0.0 && lie[14] > 0.5) || (set + 1) * set_rows > dark.rows.size()) {
				continue;
			}
			for (size_t i = 0; i < row; ++i) {
				dark.rows[set * set_rows + i] *= 8.0f;
			}
			dark.table[at + L::IDS * 4 + 1] += 1.0f;
			if (tags) {
				dark.table[at + L::BUBBLES_DRAWN * 4 + 3] += 1.0f; // (its light's tag, Stage 281)
			}
		}
		return dark;
	};
	const auto stale_of = [&](const lab::OpticsFrames &frames, const lab::OpticsScene &at, int64_t &holds) {
		int64_t stale = 0;
		holds = 0;
		for (int y = STEP / 2; y < 1080; y += STEP) {
			for (int x = STEP / 2; x < 1920; x += STEP) {
				bool held = false;
				stale += frames.kept_fresh(at, x, y, held) ? 0 : 1;
				holds += held ? 1 : 0;
			}
		}
		return stale;
	};
	SUBCASE("their tags moved: the beams that met them traced again, every kept beam the beam") {
		const lab::OpticsScene dark = dye(scene, true);
		kept.frame(dark);
		afresh.frame(dark);
		int64_t holds = 0;
		const int64_t stale = stale_of(kept, dark, holds);
		MESSAGE("beams traced again " << kept.beams_traced() << " of " << kept.read() << " pixels read; pixels holding kept beams " << holds << ", stale " << stale);
		CHECK(holds > 100);
		CHECK(stale == 0);
		CHECK(kept.beams_traced() > 0.0);
		CHECK(kept.beams_traced() < 0.1 * static_cast<double>(kept.read()));
		CHECK(lab::check_O12(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP) == "");
	}
	SUBCASE("self-test: their tags as they were (a guard that misses): O12 fires") {
		const lab::OpticsScene dark = dye(scene, false);
		kept.frame(dark);
		int64_t holds = 0;
		CHECK(stale_of(kept, dark, holds) > 0);
		CHECK(lab::check_O12(kept, dark, STEP / 2, STEP / 2, 1920, 1080, STEP) != "");
	}
}

TEST_CASE("kept: through Le Chatelier's tubes in their bath, played on, kept beams are the beams traced afresh (O12; Stage 281)") {
	// (the bath's later branches meet the tubes in it, of its own layer, whose colours move as their equilibria do:
	// on main, which kept that light as it was, O12 failed at 75 of 82 of these checks)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	int frames = 0, checked = 0;
	int64_t held = 0;
	for (int i = 0; i < 6000 && play.next(*ui); ++i) {
		ui->frame(1.0 / 120.0);
		if (play.mark().empty() || i < 40) {
			continue;
		}
		const lab::OpticsScene scene = ui->optics();
		kept.frame(scene);
		if (++frames % 15 != 0) {
			continue;
		}
		int64_t holds = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &holds);
		INFO("frame " << frames << ", mark " << play.mark());
		CHECK(o12 == "");
		held += holds;
		++checked;
	}
	MESSAGE(frames << " frames, O12 at " << checked << " of them, " << held << " pixels holding kept beams");
	CHECK(checked > 60);
	CHECK(held > 1000);
}

TEST_CASE("kept: Le Chatelier's bath carried sideways with its tubes and set down: at each change of what lies in a tube after, each kept beam is the beam traced afresh (O12) (Stage 1756)") {
	// A beam's record keeps the rows and (Stage 1756) the columns of the screen its rays passed in bodies that something lies
	// in; a change traces it again only where both meet the change's. A record stands only where its rays are as they were
	// (its shape key, its pixel, where its rays flew: Stage 518), so a carry leaves the columns of the records it leaves
	// standing as true as their rows. Here the bath is carried across the bench with its tubes and set down, and at every
	// frame a tube's contents change after, O12 holds. (How many were held by their columns alone, their rows meeting the
	// change's, is told: at this view's sparse grid there may be none; rekey.2 holds that some are, seen close.)
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	std::string text = read("data/plays/tubes.json");
	const std::string last = "{\"frames\": 120, \"mark\": \"set down\"}";
	const size_t at = text.find(last);
	REQUIRE(at != std::string::npos);
	text.replace(at, last.size(), "{\"frames\": 2400, \"mark\": \"set down\"}"); // (until its changes are met)
	lab::Play play;
	REQUIRE_MESSAGE(lab::Play::read(text, play, why), why);
	namespace L = lab::optics_layout;
	lab::OpticsFrames kept(STEP / 2, STEP / 2, 1920 / STEP, 1080 / STEP, 16.0, STEP);
	std::vector<lab::OpticsPixelWork> work;
	kept.study(&work);
	bool watching = false, set_down = false;
	int changes = 0;
	std::map<int, double> tag_was; // (a body's content tag at the frame before: a change is the frame it moves)
	int64_t by_columns = 0, traced = 0, read_pixels = 0;
	for (int i = 0; i < 9000 && play.next(*ui) && changes < 6; ++i) {
		ui->frame(1.0 / 120.0);
		watching = watching || play.mark() == "whole";
		set_down = set_down || play.mark() == "set down";
		if (!watching) {
			continue;
		}
		const lab::OpticsScene scene = ui->optics();
		kept.frame(scene);
		bool content = false;
		for (int b = 0; b < static_cast<int>(scene.table[0]); ++b) {
			const double *lie = &scene.lies[static_cast<size_t>(b * L::SHAPE_BLOCK) * 4];
			// (a change whose rows are said: a body whose rows run over the whole screen, -1e30 to 1e30, is no
			// tube's change but one every ray through it meets)
			const auto was = tag_was.find(b);
			const bool moved = was != tag_was.end() && was->second != lie[30];
			tag_was[b] = lie[30];
			content = content || (moved && lie[32] <= lie[33] && lie[32] > -1.0e29 && lie[33] < 1.0e29);
		}
		if (!set_down || !content) {
			continue;
		}
		++changes;
		int64_t columns = 0, again = 0;
		for (const lab::OpticsPixelWork &w : work) {
			const double spread = 1.0 + 0.25 * std::max(w.keep_span[1] - w.keep_span[0], 0.0);
			const bool rows = w.keep_span[0] <= w.keep_span[1] && w.keep_span[1] + spread >= w.keep_span[2] && w.keep_span[0] - spread <= w.keep_span[3];
			columns += w.keep == 7 && rows ? 1 : 0;
			again += w.traced ? 1 : 0;
		}
		by_columns += columns;
		traced += again;
		read_pixels += kept.read();
		int64_t holds = 0;
		const std::string o12 = lab::check_O12(kept, scene, STEP / 2, STEP / 2, 1920, 1080, STEP, &holds);
		MESSAGE("change ", changes, " (frame ", i, "): ", again, " traced again of ", kept.read(), " read, ", columns, " held by their columns alone, ", holds, " holding kept beams");
		CHECK_MESSAGE(o12 == "", "change " << changes << ": " << o12);
		if (o12 != "") {
			break;
		}
	}
	MESSAGE(changes, " changes after the carry: ", traced, " traced again of ", read_pixels, " read, ", by_columns, " held by their columns alone");
	CHECK(changes >= 3);
	CHECK(traced > 0); // (a change that traced nothing again checked nothing of what it met)
}
