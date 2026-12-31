// Internal to the lab layer: the renderer's own frames (lab/optics_scene.hpp: OpticsFrames), behind one face for
// the per-pixel source compiled in float64 (the reference, optics_reference.cpp) and compiled whole in single
// precision as the GPU runs it (optics_single.cpp; GAME_SPEC §12.3, Stage 35).
#pragma once

#include "lab/optics_scene.hpp"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <thread>
#include <vector>

namespace lab {

// The reference's loops over pixels and rays are run in pieces on a few threads: `piece(i)` for each i of `count`
// pieces, each done whole by one thread. A piece is the same piece on every machine and results are joined in
// the pieces' order, so a sum comes out the same however many threads there are. The scene in use is each
// thread's own (shader::current): a piece names its own.
// (Stage 529) A piece's own loops run on its thread (one flag for them all, so not the template's): a frame of one pixel
// inside such a loop started a thread for each of its two rows of corners, and starting them cost more than the pixel.
inline thread_local bool in_a_piece = false;
template <typename Piece>
void in_pieces(int count, const Piece &piece) {
	// half the machine's threads, six at most (measured on six fast cores and six slow ones: 20 s on one thread,
	// 7.6 s on four, 14 s on twelve); or LAB_THREADS, where several such loops run side by side (ctest)
	static const int most = [] {
		const char *asked = std::getenv("LAB_THREADS");
		const int n = asked != nullptr ? std::atoi(asked) : static_cast<int>(std::min(6u, std::thread::hardware_concurrency() / 2));
		return n < 1 ? 1 : n > 64 ? 64 : n;
	}();
	const int threads = in_a_piece ? 1 : std::max(1, std::min(count, most));
	if (threads == 1) {
		for (int i = 0; i < count; ++i) {
			piece(i);
		}
		return;
	}
	std::atomic<int> next{ 0 };
	std::vector<std::thread> workers;
	for (int t = 0; t < threads; ++t) {
		workers.emplace_back([&] {
			in_a_piece = true;
			for (int i = next.fetch_add(1); i < count; i = next.fetch_add(1)) {
				piece(i);
			}
		});
	}
	for (std::thread &w : workers) {
		w.join();
	}
}

// The pixels of a sample and their histories, stepped a frame at a time by the per-pixel source in one
// arithmetic. What goes in and out is in double whatever the arithmetic is.
struct OpticsFramesCore {
	// a frame's settings in; its totals out (the next frame's budgets are scaled by them)
	struct Frame {
		int number = 0;
		double budget = 16.0;
		bool keeping = true, sharing = true;
		bool splitting = false, lean_blind = false; // (Stage 201) the lean pass's step first; (O36's self-test) its stub for the wall blind
		bool apart = false, apart_blind = false; // (Stage 221) a kept beam's parts read apart; (O37's self-test) without their corrections
		// (Stage 242) the source's per-thread globals as declared before each corner and pixel, as a GPU's invocation
		// begins; (its self-test) each pixel begun with what another might have left, the range fixed on the long waves
		bool fresh = false, stale = false;
		double asked = 0.0, ray_asked = 0.0, beams_traced = 0.0, points = 0.0;
		int64_t read = 0, rays = 0, most_rays = 0;
		int64_t corrections = 0; // (Stage 167) the corrections' rays among them
		int64_t walls = 0; // (Stage 201) the walls found under fixed estimates' steps, not read from a kept beam
		int64_t lean = 0; // (Stage 201) the pixels the lean pass's step stepped
		std::vector<OpticsPixelWork> *study = nullptr; // (Stage 221) the pixels stepped in full, where asked
		double ray_points = optics_layout::RAY_POINTS; // (Stage 221) the rays' budget over the whole screen
		// (Stage 495) a step that would leave its pixel as it is not taken (O41; `idle_blind`, its self-test: skipped
		// whether a batch came since its last step or not); a pixel whose content changed while its record is its own
		// coloured again on its tile's turn under the rays' budget, as the GPU's lean pass (O42; `turns_blind`, its
		// self-test: the turns never move on). `changed`: such pixels this frame, out; `kept`: the count kept of them
		// from frame to frame (the most of a frame's and seven eighths of what was kept), in: the stride is by it
		bool idle = false, idle_blind = false, turns = false, turns_blind = false;
		bool turns_unforeseen = false; // (Stage 534: O42's self-test, the stride by `kept` alone)
		double changed = 0.0, kept = 0.0;
		int64_t idled = 0, waiting = 0; // the steps not taken; the changed pixels left waiting
		int most_waited = 0; // the most frames on end any pixel has now waited
		// (Stage 537) the pixels whose own record's rays moved, of them those left waiting, and the count kept of them (the
		// caller's, as `kept`)
		double moved = 0.0, moved_kept = 0.0;
		int64_t moved_waiting = 0;
		// (Stage 583) of them, apart: those that look through a carried vessel and another that stood (carried_over_another),
		// their turns by their own count (with `carry`)
		double urgent = 0.0, urgent_kept = 0.0;
		int64_t urgent_waiting = 0;
		// (Stage 1759) and those slipped from their turned body (CARRIED_BEHIND), by their own count: the frame's (slipped_stride)
		double slipped = 0.0;
		int64_t slipped_waiting = 0;
		int64_t behind = 0, behind_waiting = 0; // (a study's: those the slip marks, slip or none, and of them those left waiting)
		double slipped_a_frame = 0.0; // (their bound a frame, in pixels: MOVED_A_FRAME but in a case that sets it lower)
		// (Stage 550) a pixel at rest not looked at while its tile's squares say what they said (O46; `rest_blind`, its
		// self-test: whatever they say); how many were not
		bool rest = false, rest_blind = false;
		int64_t rested = 0;
		// (Stage 553) whether a pixel goes on where only what lies in its vessels moved, off its rays' rows (O48): 0 no, 1, 2 its
		// self-test, the rows not asked; how many did
		int lay = 1;
		int64_t laid = 0;
		// (Stage 622, O51) the second colour by ratio: 0 as the game; 1 the exact colour read as well and each one by ratio
		// held to it; 2 that with the ratio skewed (its self-test). Out: how many went by ratio, how many were read, how many
		// lay over 1 on the eye metric from the exact, the worst, the most changes since an exact read
		int ratio = 0;
		int64_t ratio_taken = 0, ratio_read = 0, ratio_over = 0;
		double ratio_worst = 0.0;
		int ratio_most_since = 0;
		// (Stage 578) a pixel no body covers takes the wall's key and asks nothing, as the GPU's screen pass leaves it: a body
		// that comes over it starts its history (else it keeps the state it had when something last covered it)
		bool bare = false;
		// (Stage 578, GAME_SPEC §12.3 "What moves is shown where it is") whether a body that moved straight carries its pixels'
		// picture with it, as the GPU's carry pass; the revision of the scene these frames stepped last (the scene's carries
		// are from one scene, and taken once); how many pixels were carried, and how many a carried body left start again
		bool carry = false;
		bool slip = true; // (Stage 1759) a turned carry's slipped pixel traced at once (off: the self-test's corrupted trace)
		bool slip_every = false; // (Stage 1759) every carried pixel counted slipped: O42's self-test, its slipped bound's corrupted trace
		// (Stage 583) the over-another class's turns pixel by pixel (interleaved_turn) rather than by tile, and its fill:
		// one that waits takes the picture of the nearest traced this frame (as the GPU's resample pass's mode 4)
		bool urgent_interleaved = true, urgent_fill = true;
		uint64_t carry_from = 0;
		int64_t carried = 0, left = 0;
	};
	virtual ~OpticsFramesCore() = default;
	// (false, and nothing done, where the scene is not one the source can read)
	virtual bool frame(const OpticsScene &scene, Frame &f, std::vector<uint8_t> &restarted) = 0;
	// (Stage 529) the sample begun again elsewhere, every pixel new; the corners traced so far kept, each by what it was
	// traced for
	virtual void move(int x, int y) = 0;
	virtual void colour(const OpticsScene &scene, int x, int y, double rgb[3]) const = 0;
	virtual void shown(const OpticsScene &scene, int x, int y, double rgba[4]) const = 0;
	virtual void bend(const OpticsScene &scene, double x, double y, double out[2]) const = 0; // (Stage 319)
	virtual void seen_box(const OpticsScene &scene, double x, double y, double size, double out[4]) const = 0; // (Stage 319)
	virtual bool kept_fresh(const OpticsScene &scene, int x, int y, bool &holds) const = 0;
	virtual bool walls_fresh(const OpticsScene &scene, int x, int y, bool &holds) const = 0; // (Stage 201: O35)
	virtual bool went_on_fresh(const OpticsScene &scene, int x, int y, bool &holds) const = 0; // (Stage 553: O48)
	virtual void corrupt_walls(const OpticsScene &scene, int x, int y, int how) = 0;
	virtual double spent(int x, int y) const = 0;
	// A view's change (Stage 42; GAME_SPEC §12.3): a pixel's state as it stands (the nearest of the sample's to x, y),
	// in double; and every pixel's state carried from another's, made at the view `from`, to the view `now` (each
	// (scale, x, y, 0): a point l of the layout at l * scale + (x, y) on the screen). `full_key`: the scene's whole
	// content key given to each (O20's self-test: no estimate read again).
	virtual void state(int x, int y, double hist[4], double prox[4], double aux[4]) const = 0;
	// the screen's rectangle the sample spans: left, top, right, bottom
	virtual void bounds(double out[4]) const = 0;
	virtual void resample(const OpticsScene &scene, const OpticsFramesCore &anchor, const double now[4], const double from[4], bool full_key, const double *view) = 0;
};
// (`step`: every step-th pixel across and down, from (x, y); w and h are then how many across and down)
OpticsFramesCore *optics_frames_exact(int x, int y, int w, int h, int step);
OpticsFramesCore *optics_frames_single(int x, int y, int w, int h, int step);

} // namespace lab
