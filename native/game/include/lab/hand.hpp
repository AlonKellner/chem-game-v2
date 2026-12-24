#pragma once

#include <cstdint>
#include <vector>

// A hand's way across the screen (Stage 1039, GAME_SPEC §13.21, docs/TDD_1039_PLAYED_BY_HAND.md): places in, the pointer a
// frame out. Pure: the same reach is the same frames, so a play by hand replays (D9).
namespace lab::hand {

constexpr double FRAME_S = 1.0 / 60.0;

struct Point {
	float x = 0.0f, y = 0.0f;
};

// how long a hand takes over `distance` pixels to something `size` pixels across: longer for the further and the smaller
// (Fitts's law's form; its two constants are a brisk hand's, chosen here, not measured)
double seconds_for(float distance, float size);

struct Reach {
	float size = 24.0f; // what is reached for, across (pixels): it sets the time where `seconds` is 0
	double seconds = 0.0; // the time asked; 0: a hand's own
	uint32_t nth = 0; // which reach of the play this is: its bow and its overshoot come from it
};

// from `a` to `b`, one point a frame, the last `b` itself: eased as a minimum-jerk reach, bowed a little aside, past `b` a
// little and back
std::vector<Point> reach(Point a, Point b, const Reach &how = {});

} // namespace lab::hand
