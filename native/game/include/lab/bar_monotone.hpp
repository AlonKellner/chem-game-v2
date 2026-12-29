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
	bool crossing = false; // (within CROSSING_S of a side crossing, counted from the crossing frame: the line glides to the pointer's, main's plain ease)
};

// the crossing's ease, seconds (CROSS_EASE_S of the screen): the only time a drawn line may go against the pointer
constexpr double CROSSING_S = 0.25;

// "" where it holds; else "BM1: ..." naming the frame: a line moving against the pointer (the pouring pair's lines go the pointer's way from the
// press, the target pair's the opposite). A frame within the crossing's 0.25 s is not judged (the line glides to the pointer's height then)
inline std::vector<std::string> faults_BM1(std::span<const BarFrame> frames, float eps = 1.0e-4f) {
	std::vector<std::string> found;
	for (size_t k = 1; k < frames.size(); ++k) {
		const BarFrame &a = frames[k - 1], &b = frames[k];
		if (b.liquid_moving || a.liquid_moving || b.crossing || a.crossing) {
			continue;
		}
		const float dd = std::fabs(b.pointer_y - b.centre) - std::fabs(a.pointer_y - a.centre);
		for (int i = 0; i < 4; ++i) {
			const float sign = i < 2 ? -1.0f : 1.0f; // (the pouring pair's lines go up as the pointer goes away, the target's down)
			if (a.line[i] >= 0.0f && b.line[i] >= 0.0f && (dd > 0.0f ? 1.0f : dd < 0.0f ? -1.0f : 0.0f) * (b.line[i] - a.line[i]) * sign < -eps) {
				found.push_back("BM1: frame " + std::to_string(k) + ": line " + std::to_string(i) + " " + std::to_string(a.line[i]) + " -> " + std::to_string(b.line[i]) + " as the pointer went " + (dd > 0.0f ? "away" : "toward") + " at " + std::to_string(b.pointer_y));
			}
		}
	}
	return found;
}

// "" where it holds, else the first fault
inline std::string check_BM1(std::span<const BarFrame> frames, float eps = 1.0e-4f) {
	const std::vector<std::string> found = faults_BM1(frames, eps);
	return found.empty() ? "" : found.front();
}

} // namespace lab
