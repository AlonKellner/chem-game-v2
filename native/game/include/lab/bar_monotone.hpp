#pragma once
// BM1 (GAME_SPEC §18; Stage 1709; the user, 2026-12-28: "full monotonicity guaranteed"): as the pointer goes one way, no line of the pair it
// drives goes the other, and the other pair's, by conservation, goes the opposite way and as steadily
#include <cmath>
#include <span>
#include <string>
#include <vector>

namespace lab {

// a frame of the pour bars: the pointer's height, the press's (the pairs' centre), the four drawn lines' heights (the pouring pair's mL then
// layers' column, the target pair's mL then layers'; negative where not drawn), and what the frame is
struct BarFrame {
	float pointer_y = 0.0f, centre = 0.0f;
	float line[4] = { -1.0f, -1.0f, -1.0f, -1.0f };
	bool liquid_moving = false; // (a pour's own motion, or the frame after it: the lines are the liquid's then)
	int active = -1; // (a side crossing's ease: the line of the pair and column the pointer is on, else -1)
};

// "" where it holds; else "BM1: ..." naming the frame: a line moving against the pointer (the pouring pair's lines go the pointer's way from the
// press, the target pair's the opposite), or, in a crossing's ease, the active line farther from the pointer than it was by more than the
// pointer's step and a stop's window `window_px`
inline std::vector<std::string> faults_BM1(std::span<const BarFrame> frames, float window_px = 15.5f, float eps = 1.0e-4f, bool leaps_ok = false, size_t *leapt = nullptr) {
	std::vector<std::string> found;
	for (size_t k = 1; k < frames.size(); ++k) {
		const BarFrame &a = frames[k - 1], &b = frames[k];
		if (b.liquid_moving || a.liquid_moving) {
			continue;
		}
		if (b.active >= 0) {
			const float was = std::fabs(a.line[b.active] - a.pointer_y), is = std::fabs(b.line[b.active] - b.pointer_y), step = std::fabs(b.pointer_y - a.pointer_y);
			const float moved = std::fabs(b.line[b.active] - a.line[b.active]);
			// (the line goes toward the pointer and not past it: no farther than it was by more than a step, and no more than a third of the gap a
			// frame while the gap is wider than a stop's window: a ease, not a jump)
			if (a.line[b.active] >= 0.0f && b.line[b.active] >= 0.0f && ((is > was + step + eps && is > window_px) || (was > window_px && moved > 0.35f * was + step + eps && !(moved <= window_px + 1.0f + step && is <= was)))) {
				found.push_back("BM1: frame " + std::to_string(k) + ": the active line " + std::to_string(a.line[b.active]) + " -> " + std::to_string(b.line[b.active]) + " against the pointer at " + std::to_string(b.pointer_y));
			}
			continue;
		}
		const float dd = std::fabs(b.pointer_y - b.centre) - std::fabs(a.pointer_y - a.centre);
		for (int i = 0; i < 4; ++i) {
			const float sign = i < 2 ? -1.0f : 1.0f; // (the pouring pair's lines go up as the pointer goes away, the target's down)
			if (a.line[i] >= 0.0f && b.line[i] >= 0.0f && (dd > 0.0f ? 1.0f : dd < 0.0f ? -1.0f : 0.0f) * (b.line[i] - a.line[i]) * sign < -eps) {
				// (a leap: where a pour would overflow the target the line leaps by what is over the brim, the pointer's own way: no turn, counted)
				const float stepped = b.pointer_y - a.pointer_y, moved = b.line[i] - a.line[i];
				if (leaps_ok && stepped * moved > 0.0f && std::fabs(moved) > std::fabs(stepped) + 1.0f) {
					if (leapt != nullptr) {
						++*leapt;
					}
					continue;
				}
				found.push_back("BM1: frame " + std::to_string(k) + ": line " + std::to_string(i) + " " + std::to_string(a.line[i]) + " -> " + std::to_string(b.line[i]) + " as the pointer went " + (dd > 0.0f ? "away" : "toward") + " at " + std::to_string(b.pointer_y));
			}
		}
	}
	return found;
}

// "" where it holds, else the first fault
inline std::string check_BM1(std::span<const BarFrame> frames, float window_px = 15.5f, float eps = 1.0e-4f) {
	const std::vector<std::string> found = faults_BM1(frames, window_px, eps);
	return found.empty() ? "" : found.front();
}

} // namespace lab
