// What the pixels the lean pass leaves cost (Stage 221; GAME_SPEC §12.3; the roadmap's T-GPU-4). On the GPU, Le
// Chatelier's bath seen close spends some 55 ms a frame in the full pass over a few thousand listed pixels: a pass so
// small runs as long as its slowest pixel. Here the CPU's mirror of the pass steps the same frames, and each pixel
// stepped in full is recorded (OpticsFrames::study): its time and what it did. A study, printed where
// LAB_LISTED_STUDY is set (LAB_LISTED_POINTS: the rays' budget, 30,000 the governor's floor; LAB_LISTED_SETTLE and
// LAB_LISTED_FRAMES: the frames before and the frames studied).
#include "lab/governor.hpp"
#include "lab/optics_scene.hpp"
#include "lab/play.hpp"
#include "lab/ui.hpp"

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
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

int env_int(const char *name, int otherwise) {
	const char *v = std::getenv(name);
	return v != nullptr ? std::atoi(v) : otherwise;
}

// what a set of pixels' steps did, summed
struct Sum {
	int pixels = 0;
	double us = 0.0, most_us = 0.0;
	int64_t rays = 0, walls = 0, corrections = 0, traced = 0;
	void add(const lab::OpticsPixelWork &w) {
		++pixels;
		us += w.us;
		most_us = std::max(most_us, w.us);
		rays += w.rays;
		walls += w.walls;
		corrections += w.corrections;
		traced += w.traced ? 1 : 0;
	}
	void print(const char *what) const {
		std::printf("  %-34s %6d px %9.0f us (most %7.0f) rays %8lld walls %7lld corrections %6lld traced %5lld\n", what, pixels, us, most_us,
				static_cast<long long>(rays), static_cast<long long>(walls), static_cast<long long>(corrections), static_cast<long long>(traced));
	}
};

} // namespace

TEST_CASE("listed: what the pixels the lean pass leaves cost, Le Chatelier's bath seen close, printed where LAB_LISTED_STUDY is set (Stage 221)") {
	if (std::getenv("LAB_LISTED_STUDY") == nullptr) {
		return;
	}
	std::string why;
	std::unique_ptr<lab::Ui> ui = lab::Ui::open(read("data/benches/lab.json"), why);
	REQUIRE_MESSAGE(ui != nullptr, why);
	// the experiments' catalogue, as the host gives it (the play opens Le Chatelier's from the menu)
	REQUIRE_MESSAGE(ui->experiments(read("data/experiments.json"), why, [](const std::string &path) -> std::optional<std::string> { return read("data/" + path); }), why);
	lab::Play play;
	const char *play_path = std::getenv("LAB_LISTED_PLAY");
	const std::string studied_mark = std::getenv("LAB_LISTED_MARK") != nullptr ? std::getenv("LAB_LISTED_MARK") : "close";
	if (play_path != nullptr) {
		std::ifstream in(play_path);
		REQUIRE_MESSAGE(static_cast<bool>(in), play_path);
		std::ostringstream text;
		text << in.rdbuf();
		REQUIRE_MESSAGE(lab::Play::read(text.str(), play, why), why);
	} else {
		REQUIRE_MESSAGE(lab::Play::read(read("data/plays/tubes.json"), play, why), why);
	}
	constexpr double FRAME_S = 1.0 / 120.0;
	for (int i = 0; i < 60000 && play.next(*ui, FRAME_S) && play.mark() != studied_mark; ++i) {
		ui->frame(FRAME_S);
	}
	REQUIRE(play.mark() == studied_mark);
	REQUIRE_MESSAGE(play.missed().empty(), "the play missed ", play.missed());
	// the zoom come to rest, and the scene made at its view (while the view moves, the scene stands at the view it was made at)
	for (int i = 0; i < 120 && ui->view_moving(); ++i) {
		play.next(*ui, FRAME_S);
		ui->frame(FRAME_S);
	}
	for (int i = 0; i < 4; ++i) {
		play.next(*ui, FRAME_S);
		ui->frame(FRAME_S);
	}
	REQUIRE(!ui->view_moving());
	lab::OpticsScene scene = ui->optics();
	// the rectangles' bounds: where pixels are read by their own rays
	int x0 = 1920, y0 = 1080, x1 = 0, y1 = 0;
	for (size_t i = 0; i + 3 < scene.rectangles.size(); i += 4) {
		x0 = std::min(x0, std::max(0, static_cast<int>(scene.rectangles[i])));
		y0 = std::min(y0, std::max(0, static_cast<int>(scene.rectangles[i + 1])));
		x1 = std::max(x1, std::min(1920, static_cast<int>(scene.rectangles[i + 2])));
		y1 = std::max(y1, std::min(1080, static_cast<int>(scene.rectangles[i + 3])));
	}
	REQUIRE(x1 > x0);
	std::printf("listed: %zu rectangles, their bounds (%d, %d) to (%d, %d); the view's scale %.3f, the scene's %.3f\n", scene.rectangles.size() / 4, x0, y0, x1, y1,
			static_cast<double>(ui->view().scale), static_cast<double>(ui->scene_view().scale));
	lab::OpticsFrames frames(x0, y0, x1 - x0, y1 - y0, 16.0, 1);
	frames.split(true);
	frames.ray_points(env_int("LAB_LISTED_POINTS", static_cast<int>(lab::Governor::FLOOR)));
	std::vector<lab::OpticsPixelWork> work;
	const int settle = env_int("LAB_LISTED_SETTLE", 60), studied = env_int("LAB_LISTED_FRAMES", 8), every = std::max(1, env_int("LAB_LISTED_EVERY", 1));
	std::vector<lab::OpticsPixelWork> all;
	std::vector<double> lies_before;
	for (int f = 0; f < settle + studied; ++f) {
		if (f > 0) {
			if (play.next(*ui, FRAME_S)) {
				ui->frame(FRAME_S);
			}
			scene = ui->optics();
		}
		// (Stage 347) which of each body's lie values changed since the frame before (LAB_LISTED_LIES): what moves the zone
		if (std::getenv("LAB_LISTED_LIES") != nullptr && f >= settle && !lies_before.empty() && lies_before.size() == scene.lies.size()) {
			std::string moved;
			const size_t block = static_cast<size_t>(lab::optics_layout::SHAPE_BLOCK) * 4;
			for (size_t b = 0; b * block < scene.lies.size(); ++b) {
				for (size_t k = 0; k < block && b * block + k < scene.lies.size(); ++k) {
					const double was = lies_before[b * block + k], now = scene.lies[b * block + k];
					if (was != now && k != 32 && k != 33) {
						char one[96];
						std::snprintf(one, sizeof one, " b%zu[%zu] %.6g>%.6g", b, k, was, now);
						moved += one;
					}
				}
				if (b * block + 33 < scene.lies.size() && scene.lies[b * block + 32] >= 0.0) { // (its rows, packed: Stage 1818)
					char one[64];
					std::snprintf(one, sizeof one, " b%zu zone %.0f..%.0f", b, std::floor(scene.lies[b * block + 32] / 4096.0) - 1024.0, 3071.0 - std::fmod(scene.lies[b * block + 32], 4096.0));
					moved += one;
				}
			}
			std::printf("listed: frame %d lies:%s\n", f, moved.c_str());
		}
		lies_before = scene.lies;
		const bool study = f >= settle && (f - settle) % every == 0;
		frames.study(study ? &work : nullptr);
		frames.frame(scene);
		if (!study) {
			if (f % 10 == 0) {
				std::printf("listed: settling, frame %d: %lld read, %lld lean\n", f, static_cast<long long>(frames.read()), static_cast<long long>(frames.lean()));
			}
			continue;
		}
		Sum sum, traced, corrected, walled, rest;
		for (const lab::OpticsPixelWork &w : work) {
			sum.add(w);
			(w.traced ? traced : w.corrections > 0 ? corrected : w.walls > 0 ? walled : rest).add(w);
		}
		std::printf("listed: frame %d (mark %s): %lld read, %lld lean, %d full\n", f, play.mark().c_str(), static_cast<long long>(frames.read()),
				static_cast<long long>(frames.lean()), sum.pixels);
		sum.print("all stepped in full");
		traced.print("a beam traced now");
		corrected.print("corrections taken (no beam traced)");
		walled.print("walls found (neither)");
		rest.print("none of these");
		// (Stage 347) why each kept record was or was not held (OpticsPixelWork::keep, the per-pixel source's OPTICS_KEEP_HOOK)
		int keeps[9] = {};
		for (const lab::OpticsPixelWork &w : work) {
			++keeps[std::clamp(w.keep + 1, 0, 8)];
		}
		std::printf("  keep: none asked %d, held %d, shape key %d, what lies there %d, rows %d, branch colour %d, none for it %d, none fit %d, held at a change %d\n",
				keeps[0], keeps[1], keeps[2], keeps[3], keeps[4], keeps[5], keeps[6], keeps[7], keeps[8]);
		all.insert(all.end(), work.begin(), work.end());
	}
	// the slowest steps of all the frames studied, and what each did
	std::sort(all.begin(), all.end(), [](const lab::OpticsPixelWork &a, const lab::OpticsPixelWork &b) { return a.us > b.us; });
	std::printf("listed: the slowest of %zu steps (us; rays, walls, corrections, traced; work: bodies tried, meetings, quadrics, tori, quartics, roots, past 8, every meeting)\n", all.size());
	for (size_t i = 0; i < all.size() && i < 25; ++i) {
		const lab::OpticsPixelWork &w = all[i];
		std::printf("  (%4d, %4d) %8.0f us; %6lld %5lld %3lld %d;", w.x, w.y, w.us, static_cast<long long>(w.rays), static_cast<long long>(w.walls),
				static_cast<long long>(w.corrections), w.traced ? 1 : 0);
		for (int k = 1; k < 8; ++k) {
			std::printf(" %lld", static_cast<long long>(w.work[k]));
		}
		std::printf("\n");
	}
	// how the time is spread: the share of all the steps' time in the slowest tenth, hundredth and thousandth
	double total = 0.0;
	for (const lab::OpticsPixelWork &w : all) {
		total += w.us;
	}
	for (const double share : { 0.001, 0.01, 0.1 }) {
		double t = 0.0;
		const size_t n = std::max<size_t>(1, static_cast<size_t>(share * static_cast<double>(all.size())));
		for (size_t i = 0; i < n && i < all.size(); ++i) {
			t += all[i].us;
		}
		std::printf("listed: the slowest %.1f%% of steps (%zu): %.0f%% of their time\n", share * 100.0, n, total > 0.0 ? 100.0 * t / total : 0.0);
	}
	CHECK(!all.empty());
}
