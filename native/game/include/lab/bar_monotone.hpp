#pragma once
// BM1 (GAME_SPEC §18; Stage 1709; the user, 2026-12-28: "full monotonicity guaranteed"): as the pointer goes one way, no line of the pair it
// drives goes the other, and the other pair's, by conservation, goes the opposite way and as steadily
#include <cmath>
#include <span>
#include <string>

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
inline std::string check_BM1(std::span<const BarFrame> frames, float window_px = 15.5f, float eps = 1.0e-4f) {
	for (size_t k = 1; k < frames.size(); ++k) {
		const BarFrame &a = frames[k - 1], &b = frames[k];
		if (b.liquid_moving || a.liquid_moving) {
			continue;
		}
		if (b.active >= 0) {
			const float was = std::fabs(a.line[b.active] - a.pointer_y), is = std::fabs(b.line[b.active] - b.pointer_y), step = std::fabs(b.pointer_y - a.pointer_y);
			if (a.line[b.active] >= 0.0f && b.line[b.active] >= 0.0f && is > was + step + 0.01f && is > window_px) {
				return "BM1: frame " + std::to_string(k) + ": the active line " + std::to_string(a.line[b.active]) + " -> " + std::to_string(b.line[b.active]) + " against the pointer at " + std::to_string(b.pointer_y);
			}
			continue;
		}
		const float dd = std::fabs(b.pointer_y - b.centre) - std::fabs(a.pointer_y - a.centre);
		for (int i = 0; i < 4; ++i) {
			const float sign = i < 2 ? -1.0f : 1.0f; // (the pouring pair's lines go up as the pointer goes away, the target's down)
			if (a.line[i] >= 0.0f && b.line[i] >= 0.0f && (dd > 0.0f ? 1.0f : dd < 0.0f ? -1.0f : 0.0f) * (b.line[i] - a.line[i]) * sign < -eps) {
				return "BM1: frame " + std::to_string(k) + ": line " + std::to_string(i) + " " + std::to_string(a.line[i]) + " -> " + std::to_string(b.line[i]) + " as the pointer went " + (dd > 0.0f ? "away" : "toward") + " at " + std::to_string(b.pointer_y);
			}
		}
	}
	return "";
}

} // namespace lab
