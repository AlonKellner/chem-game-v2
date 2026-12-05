#include "lab/governor.hpp"

#include <algorithm>
#include <cstdio>

namespace lab {

// GAME_SPEC §12.2, Stage 187: modelled on a dynamic resolution's governor (a budget, a history, a threshold, a least
// period between changes, a drop after misses in a row)
Governor::Governor(double ceiling, double target_ms, Rules rules) : ceiling_(std::max(ceiling, FLOOR)), target_ms_(target_ms), rules_(rules), points_(ceiling_) {
	wait_ = rules_.raise_after;
}

double Governor::frame(double frame_ms, double cpu_ms) {
	if (target_ms_ <= 0.0) {
		points_ = ceiling_;
		return points_;
	}
	if (!(frame_ms > 0.0) || frame_ms > STALL_MS) {
		return points_; // (a stall: nothing learnt of the pass)
	}
	++since_raise_;
	if (hold_ > 0) {
		--hold_;
	}
	if (judging_) {
		after_[afters_++] = frame_ms;
		if (afters_ >= PROBE_FRAMES) {
			judge();
		}
		return points_;
	}
	const bool missed = frame_ms > target_ms_ * SLACK;
	// (Stage 216) each frame into the window: a GPU's miss, or not (a frame kept, the CPU's, one while held)
	const auto remember = [&](bool gpu_missed) {
		recent_missed_[recent_at_] = gpu_missed;
		recent_ms_[recent_at_] = frame_ms;
		recent_at_ = (recent_at_ + 1) % WINDOW;
	};
	if (!missed) {
		misses_ = 0;
		remember(false);
		if (++kept_ >= wait_ && points_ < ceiling_) {
			if (!cut_since_raise_) {
				wait_ = std::max(rules_.raise_after, wait_ / 2); // (the last raise held: the load has eased)
			}
			cut_since_raise_ = false;
			points_ = std::min(ceiling_, points_ * RAISE);
			kept_ = 0;
			since_raise_ = 0;
			forget(); // (a raise is a new trial: the misses before it were another budget's)
			if (points_ >= ceiling_) {
				wait_ = rules_.raise_after; // (at its ceiling: a later load is a new one)
			}
		}
		return points_;
	}
	kept_ = 0;
	if (rules_.cpu_holds && cpu_ms >= target_ms_) {
		misses_ = 0; // (the CPU's frame: fewer rays shorten nothing)
		remember(false);
		return points_;
	}
	if (hold_ > 0) {
		misses_ = 0; // (held: a cut that bought nothing is not tried again yet)
		remember(false);
		return points_;
	}
	remember(true);
	++misses_;
	// (Stage 216) the misses among the last WINDOW frames (Stage 187's: in a row, which a load that misses every other
	// frame never makes), and their mean
	int counted = 0;
	double sum = 0.0;
	for (int k = 1; k <= WINDOW; ++k) {
		const int at = (recent_at_ - k + WINDOW) % WINDOW;
		if (rules_.in_a_row ? k > misses_ : !recent_missed_[at]) {
			continue;
		}
		++counted;
		sum += recent_ms_[at];
	}
	if (counted < MISSES) {
		return points_;
	}
	miss_ms_ = sum / counted;
	misses_ = 0;
	forget();
	const double cut = std::clamp(target_ms_ / frame_ms, LEAST_CUT, MOST_CUT);
	const double was = points_;
	points_ = std::max(FLOOR, points_ * cut);
	if (rules_.judges && points_ < was) {
		judging_ = true;
		afters_ = 0;
		before_points_ = was;
		before_ms_ = miss_ms_;
		cut_ = points_ / was;
	}
	if (rules_.back_off && since_raise_ <= 2 * wait_ && points_ < was) {
		wait_ = std::min(2 * wait_, RAISE_AFTER_MOST); // (the raise was too much: wait longer before the next)
		cut_since_raise_ = true;
	}
	return points_;
}

void Governor::forget() {
	for (int k = 0; k < WINDOW; ++k) {
		recent_missed_[k] = false;
		recent_ms_[k] = 0.0;
	}
	recent_at_ = 0;
}

void Governor::judge() {
	judging_ = false;
	// (Stage 216) the frames after it that still missed, against those before it that did: a load that misses every
	// other frame is judged by its slow frames, not by a median halfway to its quick ones. None missed: it bought the
	// target.
	double sum = 0.0;
	int missed = 0;
	for (int k = 0; k < PROBE_FRAMES; ++k) {
		if (after_[k] > target_ms_ * SLACK) {
			sum += after_[k];
			++missed;
		}
	}
	if (missed == 0) {
		return;
	}
	const double after = sum / missed;
	const double could = before_ms_ * (1.0 - cut_); // (what the cut buys a frame that is all rays)
	if (could > 0.0 && (before_ms_ - after) < FUTILE * could) {
		points_ = before_points_; // (it bought nothing: taken back, and held)
		hold_ = HOLD;
		cut_since_raise_ = false;
	}
}

std::string check_governor(Governor governor, double base_ms, double per_k, double cpu_ms, int frames, int settle, int period, double light_ms) {
	const double target = governor.target_ms();
	const double ceiling = governor.ceiling();
	const auto cost = [&](double points) { return std::max(base_ms + per_k * points / 1000.0, cpu_ms); };
	// the most it may spend and keep the target (to its ceiling)
	const double best = per_k > 0.0 ? std::clamp((target * Governor::SLACK - base_ms) * 1000.0 / per_k, Governor::FLOOR, ceiling) : ceiling;
	const bool can = cost(Governor::FLOOR) <= target * Governor::SLACK;
	int kept = 0, counted = 0;
	double spent = 0.0;
	double points = governor.points();
	char why[256];
	for (int i = 0; i < frames; ++i) {
		const double ms = period > 1 && i % period != 0 ? std::max(light_ms, cpu_ms) : cost(points); // (Stage 216: a light frame)
		const double next = governor.frame(ms, cpu_ms);
		if (next < Governor::FLOOR - 1e-9 || next > ceiling + 1e-9) {
			std::snprintf(why, sizeof why, "O34: frame %d: the budget %.0f is outside [%.0f, %.0f]", i, next, Governor::FLOOR, ceiling);
			return why;
		}
		if (cpu_ms >= target && next < points) {
			std::snprintf(why, sizeof why, "O34: frame %d: the budget lowered (%.0f to %.0f) for a frame whose CPU's part (%.1f ms) is over the target", i, points, next, cpu_ms);
			return why;
		}
		if (i >= settle) {
			++counted;
			kept += ms <= target * Governor::SLACK ? 1 : 0;
			spent += points;
		}
		points = next;
	}
	if (can && cpu_ms < target && kept * 10 < counted * 9) {
		std::snprintf(why, sizeof why, "O34: %d of %d frames kept the target (%.2f ms) on a GPU of %.1f ms + %.3f ms a thousand points", kept, counted, target, base_ms, per_k);
		return why;
	}
	if (cpu_ms < target && counted > 0 && spent / counted < 0.6 * best) {
		std::snprintf(why, sizeof why, "O34: a mean budget of %.0f where %.0f keeps the target (on a GPU of %.1f ms + %.3f ms a thousand points)", spent / counted, best, base_ms, per_k);
		return why;
	}
	return "";
}

} // namespace lab
