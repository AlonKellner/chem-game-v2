#pragma once
// The ease of a pour bar's line after a side crossing (GAME_SPEC §13, Stage 1709; the user, 2026-12-28: "full monotonicity guaranteed"):
// one pure function, heights in px. The line goes toward its target and never past it or away from it on its own: while it may close it
// closes, a frame, g0 x dt / ease_s (g0 the gap it had when it began to close, again after a hold) plus the move the target made that frame
// (`follow`, no more than the pointer's own step); while it may not (the pointer goes the wrong way) it holds and the count is cleared.
// A new crossing starts a fresh state, always (the caller makes `BarEase{ true, 0, 0 }`).
#include <algorithm>
#include <cmath>

namespace lab {

struct BarEase {
	bool on = false;
	double g0 = 0.0;   // (the gap the ease closes in its time, 0 until it may begin)
	double gap0 = 0.0; // (the gap's sign at the start, 0 until the first frame)
};

struct BarEaseOut {
	double shown = 0.0;
	BarEase state;
};

inline BarEaseOut ease_bar(double shown, double target, double follow, bool may_close, double dt, BarEase st, double ease_s) {
	if (!st.on) {
		return { target, BarEase{} };
	}
	const double gap = target - shown;
	if (st.gap0 == 0.0) {
		st.gap0 = gap;
	}
	if (gap * st.gap0 <= 0.0 || std::fabs(gap) < 1.0e-3) { // (the pointer has reached the line, or the line the pointer)
		return { target, BarEase{} };
	}
	if (!may_close) {
		st.g0 = 0.0;
		return { shown, st };
	}
	if (st.g0 <= 0.0) {
		st.g0 = std::fabs(gap);
	}
	const double step = st.g0 * std::min(dt, ease_s) / ease_s;
	const double to = shown + (gap > 0.0 ? step : -step) + follow;
	if (std::fabs(gap) <= step || (to - target) * gap >= 0.0) {
		return { target, BarEase{} };
	}
	return { to, st };
}

} // namespace lab
