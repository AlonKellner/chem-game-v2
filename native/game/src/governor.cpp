#include "lab/governor.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

namespace {

// (Stage 303) the median of a judgement's frames
double median(const double *v) {
	double s[Governor::PROBE_FRAMES];
	std::copy(v, v + Governor::PROBE_FRAMES, s);
	std::sort(s, s + Governor::PROBE_FRAMES);
	return 0.5 * (s[Governor::PROBE_FRAMES / 2 - 1] + s[Governor::PROBE_FRAMES / 2]);
}

} // namespace

// GAME_SPEC §12.2, Stage 187: modelled on a dynamic resolution's governor (a budget, a history, a threshold, a least
// period between changes, a drop after misses in a row)
Governor::Governor(double ceiling, double target_ms, Rules rules) : ceiling_(std::max(ceiling, FLOOR)), target_ms_(target_ms), rules_(rules), points_(ceiling_) {
	wait_ = probe_wait_ = rules_.raise_after;
}

double Governor::frame(double frame_ms, double cpu_ms, double load, double asked, bool arriving) {
	if (target_ms_ <= 0.0) {
		points_ = ceiling_;
		return points_;
	}
	if (!(frame_ms > 0.0) || frame_ms > STALL_MS) {
		return points_; // (a stall: nothing learnt of the pass)
	}
	// (Stage 496) A load grown by a quarter (a view come closer: more pixels read, every one of them asking) is not the one
	// the budget was kept under. A settled view asks little, so its budget climbs back whole whatever a frame that spends
	// it would cost; the closer view then spent all of it, and a cut halves it once in ten frames: the tubes' arrival at 6x
	// 22 ms a frame over its first 24 where 14 at the budget it came to. It begins with as much less as the load is more,
	// and is raised as its frames keep the target.
	if (load > 0.0) {
		if (rules_.by_load && load_ > 0.0 && load > GROWN * load_) {
			points_ = std::max(FLOOR, points_ * load_ / load);
			judging_ = probing_ = cut_since_raise_ = false;
			afters_ = misses_ = kept_ = hold_ = 0;
			wait_ = probe_wait_ = rules_.raise_after;
			calm_reset();
			failed_reset();
			forget();
			load_ = load;
			return points_;
		}
		if (load_ <= 0.0 || load * GROWN < load_) {
			failed_reset(); // (Stage 559: what failed under the heavier load is not known of this one)
			load_ = load;
		}
	}
	// (Stage 293) what fewer rays can bring this frame to: the target, or its CPU's part where that is longer (the
	// tubes seen close: a scene composed in 10 ms, the frame 60 to 100 ms of passes, which Stage 187's rule left at
	// the ceiling)
	const double reach = rules_.cpu_holds && !rules_.cpu_blocks ? std::max(target_ms_, cpu_ms) : target_ms_;
	// (Stage 559) a frame a little late is told by the ones beside it: made up by the one before, or by the one after (so it is
	// counted a frame later, `missed_ms` long)
	const double most = reach * SLACK;
	bool missed = frame_ms > most;
	double missed_ms = frame_ms;
	if (rules_.by_refresh) {
		const bool before = unsure_ && 0.5 * (last_ms_ + frame_ms) > most;
		const bool surely = frame_ms > UNSURE * most;
		unsure_ = missed && !surely && 0.5 * (last_ms_ + frame_ms) > most;
		missed = surely || before;
		missed_ms = surely ? frame_ms : last_ms_;
		last_ms_ = frame_ms;
	}
	// (Stage 511) A view still arriving (its pixels traced a share a frame) is a load of its own: most of its frame is
	// those beams and few of its pixels ask yet. A cut made in its last frames was judged on the settling's first, dearer
	// by themselves: it seemed to have bought nothing, was taken back and held 120 frames (the tubes come to 6x: 67,000 to
	// 120,000 points and 12 to 25 ms a frame where 25,000 keep 8.6). Its frames that miss lower the budget, and nothing is
	// judged, held or raised by them.
	arriving = arriving && rules_.by_arrival;
	if (failed_ > 0.0 && reach > SLACK * failed_reach_) {
		failed_reset(); // (Stage 559: the CPU holds the frame now; what rays it has room for is not what failed)
	}
	if (arriving) {
		if (probing_) {
			points_ = before_points_;
		}
		judging_ = probing_ = cut_since_raise_ = false;
		afters_ = hold_ = kept_ = 0;
		calm_reset();
	}
	++since_raise_;
	++since_probe_;
	if (!judging_) {
		lost_[losts_++ % LOST_FRAMES] = std::clamp(frame_ms / reach - 1.0, -0.5, 1.0);
	}
	if (hold_ > 0) {
		--hold_;
	}
	if (judging_) {
		// (Stage 293) a probe is judged by what each frame takes past its CPU's part (the composing's spikes, 18 ms one
		// frame in eleven on the tubes' bench, are the CPU's), a cut by the frame; the first JUDGE_SKIP frames after a
		// change are the budget's before it (the GPU a frame or two behind), not judged
		after_past_[afters_] = frame_ms - std::min(cpu_ms, frame_ms); // (Stage 303: a cut's too, where its frames came down to their CPU's part)
		after_late_[afters_] = missed;
		after_[afters_] = probing_ ? after_past_[afters_] : missed ? missed_ms : frame_ms;
		++afters_;
		if (afters_ >= JUDGE_SKIP + PROBE_FRAMES) {
			judge();
		}
		return points_;
	}
	// (Stage 216) each frame into the window: a GPU's miss, or not (a frame kept, the CPU's, one while held)
	const auto remember = [&](bool gpu_missed) {
		recent_missed_[recent_at_] = gpu_missed;
		recent_ms_[recent_at_] = gpu_missed ? missed_ms : frame_ms;
		recent_at_ = (recent_at_ + 1) % WINDOW;
	};
	// (Stage 293) a frame no cut answers (kept, or a miss held or at the floor): counted toward a raise; where any of them
	// missed the raise is a probe, judged. A frame the CPU's part and the host's own explain is kept and missed by turns
	// (the viewer's carry: 11 ms about a CPU's 10), and counting the two apart neither would ever raise
	// (Stage 511) and none of it where the budget was not spent: at rest a close view asks nothing, its frames are kept
	// whatever the budget, and it climbed back to its ceiling; the next view's first frames then spent all of that (the
	// tubes' arrival at 3.8x: nine to twenty-nine milliseconds of corrections a frame). It stays at what frames that spent
	// it kept the target with
	const bool idle = arriving || unspent(asked);
	unspent_ = unspent(asked) ? unspent_ + 1 : 0;
	if (rules_.rests && unspent_ >= RESTING_FRAMES && points_ > RESTING && !arriving) {
		points_ = RESTING;
		good_ = 0.0;
		kept_ = 0;
	}
	const auto calm = [&](bool miss) {
		if (idle) {
			return;
		}
		++stuck_;
		stuck_ms_ += frame_ms;
		stuck_past_ms_ += frame_ms - std::min(cpu_ms, frame_ms);
		stuck_missed_ += miss ? 1 : 0;
		if (!rules_.probes || stuck_missed_ == 0 || points_ >= ceiling_ || stuck_ < probe_wait_) {
			return;
		}
		judging_ = probing_ = true;
		afters_ = 0;
		since_probe_ = 0;
		before_points_ = points_;
		before_ms_ = stuck_ms_ / stuck_;
		before_past_ms_ = stuck_past_ms_ / stuck_;
		points_ = std::min(ceiling_, points_ * RAISE);
		calm_reset();
		kept_ = 0;
		since_raise_ = 0;
		forget();
	};
	if (!missed) {
		misses_ = 0;
		remember(false);
		calm(false);
		if (judging_) {
			return points_; // (a probe's raise, just made)
		}
		// (Stage 559) near the budget a raise failed at, a wait of its own
		if (failed_ > 0.0 && points_ >= failed_ && kept_ >= LOST_FRAMES) {
			failed_reset(); // (it held: the load has eased)
		}
		const bool near = rules_.remembers && failed_ > 0.0 && points_ * RAISE > NEAR_FAILED * failed_;
		if (!idle && near) {
			++since_failed_;
		}
		if (!idle && ++kept_ >= wait_ && points_ < ceiling_ && (!near || since_failed_ >= failed_wait_)) {
			if (near) {
				since_failed_ = 0;
			}
			good_ = points_;
			calm_reset();
			probe_wait_ = rules_.raise_after; // (frames kept in a row: the load the probes waited on is gone)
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
	if (rules_.cpu_blocks && cpu_ms >= target_ms_) {
		misses_ = 0; // (Stage 187's: the CPU's part over the target, fewer rays taken to shorten nothing)
		remember(false);
		return points_;
	}
	if (hold_ > 0) {
		// (Stage 293) a hold is for the load that judged the cut: frames half as long again are another (the zoom's cut
		// judged on its frames, the tubes seen close after it at five times as long), and end it
		double last = frame_ms;
		for (int k = 1; k < 4; ++k) {
			last += recent_ms_[(recent_at_ - k + WINDOW) % WINDOW];
		}
		if (last / 4.0 > HOLD_BROKEN * hold_ms_) {
			hold_ = 0;
		}
	}
	if (hold_ > 0 || points_ <= FLOOR) {
		misses_ = 0; // (held: a cut that bought nothing is not tried again yet; at the floor no cut is left)
		remember(false);
		// (Stage 293) and a miss no cut answers counts toward a probe's raise, judged as a cut is: the tubes' bench seen
		// whole after the close, at the floor, its frames 13 ms the CPU's and the host's whatever the budget, would stay
		// at the floor where only kept frames raise
		calm(true);
		return points_;
	}
	calm_reset();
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
	double lost = 0.0;
	for (int k = 0; k < std::min(losts_, LOST_FRAMES); ++k) {
		lost += lost_[k];
	}
	// (where the CPU's part is over the target refreshes are lost at any budget)
	const bool leaks = rules_.remembers && counted < MISSES && cpu_ms <= target_ms_ && lost >= LOST;
	if (counted < MISSES && !leaks) {
		return points_;
	}
	if (leaks) {
		const double rate = lost / std::min(losts_, LOST_FRAMES);
		if (leak_from_ <= points_) {
			leak_from_ = points_;
			leak_rate_ = rate;
		} else if (points_ <= LEAK_CUT * leak_from_) {
			const bool bought = rate < LEAK_LESS * leak_rate_;
			const double from = leak_from_;
			leak_from_ = 0.0;
			if (!bought) {
				points_ = from;
				hold_ = HOLD;
				hold_ms_ = reach;
				misses_ = 0;
				failed_reset();
				forget();
				return points_;
			}
		}
	}
	miss_ms_ = sum / counted;
	double all = 0.0;
	int frames = 0;
	for (int k = 0; k < WINDOW; ++k) {
		all += recent_ms_[k];
		frames += recent_ms_[k] > 0.0 ? 1 : 0;
	}
	misses_ = 0;
	forget();
	const double cut = leaks ? MOST_CUT : std::clamp(reach / missed_ms, LEAST_CUT, MOST_CUT);
	const double was = points_;
	points_ = std::max(FLOOR, points_ * cut);
	// (Stage 559) a raise that missed: back to the budget before it, which kept (a missed frame is a refresh over on a display
	// whatever it lacked, and a cut by its length halved the budget for a millisecond); a frame longer than two refreshes is
	// another load's
	bool known = false; // (back to a budget that kept: nothing to judge)
	if (rules_.remembers) {
		failed_ = was;
		failed_reach_ = reach;
		since_failed_ = 0;
		if (good_ > 0.0 && good_ < was && since_raise_ <= LOST_FRAMES) {
			failed_wait_ = std::min(2 * failed_wait_, FAILED_WAIT_MOST);
			if (miss_ms_ <= 2.0 * reach * SLACK) {
				points_ = std::max(points_, good_);
				known = points_ <= good_;
			}
		}
	}
	good_ = 0.0;
	if (rules_.judges && points_ < was && !arriving && !known && !leaks) { // (a leak's are judged together, above)
		judging_ = true;
		afters_ = 0;
		before_points_ = was;
		before_ms_ = miss_ms_;
		before_mean_ms_ = all / std::max(frames, 1);
		cut_ = points_ / was;
		reach_ms_ = reach;
		cut_cpu_ms_ = cpu_ms;
	}
	if (rules_.back_off && since_raise_ <= 2 * wait_ && points_ < was) {
		wait_ = std::min(2 * wait_, RAISE_AFTER_MOST); // (the raise was too much: wait longer before the next)
		cut_since_raise_ = true;
	}
	return points_;
}

double Governor::lift() {
	if (target_ms_ > 0.0 && points_ > FLOOR) {
		points_ = FLOOR;
		judging_ = probing_ = cut_since_raise_ = false;
		afters_ = misses_ = kept_ = hold_ = 0;
		wait_ = probe_wait_ = rules_.raise_after;
		calm_reset();
		failed_reset();
		forget();
	}
	return points_;
}

double Governor::lifted(double frame_ms, double cpu_ms, double load, double asked) {
	if (frame_ms > 0.0 && frame_ms <= std::max(target_ms_, cpu_ms) * SLACK) {
		if (load > 0.0) {
			load_ = load;
		}
		if (lowered()) {
			return frame(frame_ms, cpu_ms, load, asked);
		}
	}
	return points_;
}

void Governor::failed_reset() {
	failed_ = good_ = 0.0;
	failed_wait_ = rules_.raise_after;
	since_failed_ = 0;
	leak_from_ = 0.0;
}

void Governor::calm_reset() {
	stuck_ = 0;
	stuck_missed_ = 0;
	stuck_ms_ = stuck_past_ms_ = 0.0;
}

void Governor::forget() {
	for (int k = 0; k < WINDOW; ++k) {
		recent_missed_[k] = false;
		recent_ms_[k] = 0.0;
	}
	recent_at_ = 0;
	losts_ = 0;
}

void Governor::judge() {
	judging_ = false;
	if (probing_) {
		// (Stage 293) a raise tried where no cut answered: taken back where the frames after it are longer by a quarter of
		// what it would cost a frame that is all rays (the cut's measure, turned about), the wait before the next doubled
		probing_ = false;
		double sum = 0.0;
		for (int k = JUDGE_SKIP; k < JUDGE_SKIP + PROBE_FRAMES; ++k) {
			sum += after_[k];
		}
		// (what it would cost a frame that is all rays; a raise buys only a quicker settling, so it is taken back at half
		// the cut's measure)
		const double could = before_ms_ * (points_ / before_points_ - 1.0);
		// (Stage 559: one whose frames all keep the target costs nothing that shows)
		const bool kept = rules_.by_mean && std::none_of(after_late_ + JUDGE_SKIP, after_late_ + JUDGE_SKIP + PROBE_FRAMES, [](bool m) { return m; });
		if (!kept && could > 0.0 && sum / PROBE_FRAMES - before_past_ms_ >= PROBE_FUTILE * could) {
			points_ = before_points_;
			probe_wait_ = std::min(2 * probe_wait_, RAISE_AFTER_MOST); // (its own wait: a kept frame's raise not slowed)
		} else {
			probe_wait_ = std::max(rules_.raise_after, probe_wait_ / 2); // (it held: the load has eased)
		}
		return;
	}
	// (Stage 216) the frames after it that still missed, against those before it that did: a load that misses every
	// other frame is judged by its slow frames, not by a median halfway to its quick ones. None missed: it bought the
	// target.
	double sum = 0.0;
	int missed = 0;
	for (int k = JUDGE_SKIP; k < JUDGE_SKIP + PROBE_FRAMES; ++k) {
		if (rules_.by_refresh ? after_late_[k] : after_[k] > reach_ms_ * SLACK) {
			sum += after_[k];
			++missed;
		}
	}
	if (missed > 0) {
		const double after = sum / missed;
		const double could = before_ms_ * (1.0 - cut_); // (what the cut buys a frame that is all rays)
		// (Stage 559) on a display a missed frame is two refreshes long whatever it lacked: a cut that leaves fewer of them
		// shortens the mean frame, not the missed ones
		double mean = 0.0;
		for (int k = JUDGE_SKIP; k < JUDGE_SKIP + PROBE_FRAMES; ++k) {
			mean += after_[k] / PROBE_FRAMES;
		}
		const bool fewer = rules_.by_mean && before_mean_ms_ - mean >= rules_.futile * before_mean_ms_ * (1.0 - cut_);
		if (could > 0.0 && (before_ms_ - after) < rules_.futile * could && !fewer) {
			points_ = before_points_; // (it bought nothing: taken back, and held)
			hold_ = HOLD;
			hold_ms_ = after;
			probe_wait_ = rules_.raise_after; // (Stage 293: the rays cost little here, a raise is worth trying soon)
			cut_since_raise_ = false;
			return;
		}
	}
	// (Stage 303) frames that fell by all a frame of rays could fall by the cut, and down to their CPU's part: the GPU
	// hides under the CPU now, and whether the cut or the load's own fall brought them there is not told by them (the
	// room's view come to rest: 34, 30, 28, 26, 44 ms, then 13 at a CPU's 10 whatever the budget; the cut, credited with
	// the fall, held the budget at a half to four fifths while its pixels settled). The budget before the cut is tried
	// again at once, as a probe: kept where what frames take past their CPU's part does not grow, taken back where it
	// does. Medians: one slow frame among the eight (the rest's 44 ms) is not the load
	if (!rules_.falls || since_probe_ < probe_wait_) {
		return;
	}
	const double now = median(after_ + JUDGE_SKIP), now_past = median(after_past_ + JUDGE_SKIP);
	const double before_past = before_ms_ - std::min(cut_cpu_ms_, before_ms_);
	if (before_past > 0.0 && before_ms_ - now >= before_ms_ * (1.0 - cut_) && now_past < QUIET * before_past) {
		judging_ = probing_ = true;
		afters_ = 0;
		since_probe_ = 0;
		failed_reset(); // (Stage 559: what failed was the spell's)
		const double cut_to = points_;
		points_ = before_points_;
		before_points_ = cut_to;
		before_ms_ = now;
		before_past_ms_ = now_past;
		cut_since_raise_ = false;
		misses_ = 0;
		kept_ = 0;
		calm_reset(); // (not a raise: the budget before a cut again; a raise's wait is not doubled by the next cut for it)
		forget();
	}
}

std::string check_governor(Governor governor, double base_ms, double per_k, double cpu_ms, int frames, int settle, int period, double light_ms, int heavy, double heavy_ms) {
	// (Stage 293) the target a frame can keep: the CPU's part where that is longer
	const double target = std::max(governor.target_ms(), cpu_ms);
	const double ceiling = governor.ceiling();
	const auto cost = [&](double points) { return std::max(base_ms + per_k * points / 1000.0, cpu_ms); };
	// the most it may spend and keep the target (to its ceiling)
	const double best = per_k > 0.0 ? std::clamp((target * Governor::SLACK - base_ms) * 1000.0 / per_k, Governor::FLOOR, ceiling) : ceiling;
	const bool can = cost(Governor::FLOOR) <= target * Governor::SLACK;
	int kept = 0, counted = 0, fallen = 0;
	double last = 0.0; // (Stage 559: a late frame the one beside it makes up, on a display with a frame in hand, is kept)
	double spent = 0.0, frames_ms = 0.0, after_heavy = 0.0;
	double points = governor.points();
	char why[256];
	for (int i = 0; i < frames; ++i) {
		// (Stage 303: the first `heavy` frames `heavy_ms` whatever the budget, a load that then falls by itself)
		const double ms = i < heavy ? std::max(heavy_ms, cpu_ms) : period > 1 && i % period != 0 ? std::max(light_ms, cpu_ms) : cost(points); // (Stage 216: a light frame)
		if (i >= heavy && i < heavy + FALLEN_FRAMES) {
			after_heavy += points;
			++fallen;
		}
		const double next = governor.frame(ms, cpu_ms);
		if (next < Governor::FLOOR - 1e-9 || next > ceiling + 1e-9) {
			std::snprintf(why, sizeof why, "O34: frame %d: the budget %.0f is outside [%.0f, %.0f]", i, next, Governor::FLOOR, ceiling);
			return why;
		}
		// (Stage 293) a frame its CPU's part explains: the CPU's part over the target and the GPU's under it
		if (cpu_ms >= governor.target_ms() && ms <= cpu_ms && next < points) {
			std::snprintf(why, sizeof why, "O34: frame %d: the budget lowered (%.0f to %.0f) for a frame its CPU's part (%.1f ms) explains", i, points, next, cpu_ms);
			return why;
		}
		if (i >= settle) {
			++counted;
			kept += ms <= target * Governor::SLACK || (ms <= Governor::UNSURE * target * Governor::SLACK && 0.5 * (ms + last) <= target * Governor::SLACK) ? 1 : 0;
			last = ms;
			spent += points;
			frames_ms += ms;
		}
		points = next;
	}
	if (can && kept * 10 < counted * 9) {
		std::snprintf(why, sizeof why, "O34: %d of %d frames kept the target (%.2f ms) on a GPU of %.1f ms + %.3f ms a thousand points", kept, counted, target, base_ms, per_k);
		return why;
	}
	if (counted > 0 && spent / counted < 0.6 * best) {
		std::snprintf(why, sizeof why, "O34: a mean budget of %.0f where %.0f keeps the target (on a GPU of %.1f ms + %.3f ms a thousand points)", spent / counted, best, base_ms, per_k);
		return why;
	}
	// (d, Stage 293) a steady load whose rays cost something and whose ceiling misses: its frames brought down to what
	// the best budget gives (the floor's where none keeps the target), within a quarter
	const double least_ms = std::max(cost(best), target * Governor::SLACK);
	if (period <= 1 && per_k > 0.0 && cost(ceiling) > target * Governor::SLACK && counted > 0 && frames_ms / counted > 1.25 * least_ms) {
		std::snprintf(why, sizeof why, "O34: a mean frame of %.1f ms where %.0f points give %.1f (on a GPU of %.1f ms + %.3f ms a thousand points, a CPU's part of %.1f)", frames_ms / counted, best, least_ms, base_ms, per_k, cpu_ms);
		return why;
	}
	// (e, Stage 303) a heavy spell that ends by itself: the budget over the half second after it is near the most that
	// keeps the load that follows, not held at what the spell was cut to
	if (heavy > 0 && fallen > 0 && after_heavy / fallen < 0.8 * best) {
		std::snprintf(why, sizeof why, "O34: a mean budget of %.0f in the %d frames after %d of %.1f ms, where %.0f keeps the target (on a GPU of %.1f ms + %.3f ms a thousand points)", after_heavy / fallen, fallen, heavy, heavy_ms, best, base_ms, per_k);
		return why;
	}
	return "";
}

// ---- (Stage 559) O34 (h): on a display

Paced paced(Governor governor, double base_ms, double per_k, double cpu_ms, int period, int burst, double light_ms, int frames, int settle) {
	const double refresh = Governor::TARGET_MS;
	// a frame's start, the GPU's end of the last, and when the last IN_HAND + 1 frames are shown (whole refreshes)
	double start = 0.0, gpu = 0.0, began = 0.0;
	double shown[IN_HAND + 1] = {};
	Paced out;
	double points = governor.points(), first = 0.0;
	for (int i = 0; i < frames; ++i) {
		if (i == settle) {
			first = start;
		}
		const double cost = i % period < burst ? base_ms + per_k * points / 1000.0 : light_ms;
		gpu = std::max(gpu, start + std::min(cpu_ms, 1.0)) + cost;
		const double at = std::max(std::ceil(gpu / refresh) * refresh, shown[0] + refresh);
		for (int k = IN_HAND; k > 0; --k) {
			shown[k] = shown[k - 1];
		}
		shown[0] = at;
		began = start;
		// (the next begins once the CPU's part is done and a picture's place is free: the frame IN_HAND before it shown)
		start = std::max(start + cpu_ms, shown[IN_HAND]);
		if (i >= settle) {
			out.points += points / (frames - settle);
		}
		// (the host's clock: one frame in five begins some 3 ms late, and the next makes it up)
		points = governor.frame(start - began + (i % 5 == 0 ? 3.0 : i % 5 == 1 ? -3.0 : 0.0), cpu_ms);
	}
	const double held = (start - first) / refresh;
	out.missed = std::max(held - (frames - settle), 0.0) / held;
	return out;
}

std::string check_paced(Governor governor, double base_ms, double per_k, double cpu_ms, int period, int burst, double light_ms) {
	double best = 0.0;
	for (double points = governor.ceiling(); points >= Governor::FLOOR && best <= 0.0; points *= 0.95) {
		best = paced(Governor(points, 0.0), base_ms, per_k, cpu_ms, period, burst, light_ms).missed <= 0.25 * PACED_MOST ? points : 0.0;
	}
	const Paced p = paced(governor, base_ms, per_k, cpu_ms, period, burst, light_ms);
	char why[256];
	if (best > 0.0 && p.missed > PACED_MOST) {
		std::snprintf(why, sizeof why, "O34: %.2f %% of a display's refreshes missed, where %.0f points miss none (bursts of %d in %d frames, %.1f ms + %.3f ms a thousand points, the rest %.1f)", 100.0 * p.missed, best, burst, period, base_ms,
				per_k, light_ms);
		return why;
	}
	if (best > 0.0 && p.points < 0.5 * best) {
		std::snprintf(why, sizeof why, "O34: a mean budget of %.0f on a display where %.0f misses none (bursts of %d in %d frames, %.1f ms + %.3f ms a thousand points, the rest %.1f)", p.points, best, burst, period, base_ms, per_k, light_ms);
		return why;
	}
	return "";
}

// GAME_SPEC §12.3, Stage 484
RayLimits Detail::limits(int level) {
	RayLimits l;
	if (level >= 1) {
		l.meetings = 16;
		l.turns = 4;
	}
	if (level >= 2) {
		l.legs = 3;
	}
	if (level >= 3) {
		l.wavelengths = 4;
	}
	if (level >= 4) {
		l.one_way = 1;
	}
	return l;
}

Detail::Detail(double target_ms, Rules rules) : target_ms_(target_ms), rules_(rules) {
	std::fill(wait_ms_, wait_ms_ + LEVELS - 1, LIFT_AFTER_MS);
}

void Detail::forget() {
	std::fill(recent_missed_, recent_missed_ + Governor::WINDOW, false);
	std::fill(recent_over_, recent_over_ + Governor::WINDOW, 0.0);
	recent_at_ = 0;
	evens_ = 0;
}

int Detail::frame(double frame_ms, double cpu_ms, bool whole, double load, bool tracing, bool least, bool working) {
	working = working && rules_.by_hand;
	if (target_ms_ <= 0.0 || !(frame_ms > 0.0) || frame_ms > Governor::STALL_MS) {
		return level_; // (off; or a stall: nothing learnt of the pass)
	}
	if (skip_ > 0) {
		--skip_;
		return level_;
	}
	// (Stage 521) a load grown by a quarter since the level was lifted under it (a view come closer; the rays' governor's own
	// GROWN) is at level 0 before its first frame is judged, and lifted again as any: its arrival was traced at the lighter
	// load's level, 32 ms for 16 in its slowest frame
	if (rules_.lowers && level_ > 0 && lift_load_ > 0.0 && load > Governor::GROWN * lift_load_) {
		level_ = 0;
		lifted_to_ = -1;
		settling_ = false;
		kept_ms_ = 0.0;
		forget();
		skip_ = SKIP;
		return level_;
	}
	// (Stage 521) a lift's pixels traced again and asking for their corrections: its frames are not the level's
	bool unsettled = false;
	if (settling_) {
		if (std::abs(load - lift_load_) > MOVED * lift_load_) {
			settling_ = false; // (another load: its frames are judged as any)
		} else if (tracing || !whole) {
			settle_ms_ = tracing ? 0.0 : settle_ms_ + frame_ms;
			unsettled = settle_ms_ > SETTLE_MOST_MS; // (its corrections are more than the frame affords)
			if (!unsettled && (!least || !rules_.answers)) {
				return level_;
			}
		} else {
			settling_ = false;
			since_lift_ms_ = 0.0;
			forget();
		}
	}
	// a load fallen by a quarter since a step failed under it is another: that step is tried as a first
	for (int k = 0; k < LEVELS - 1; ++k) {
		if (fail_load_[k] > 0.0 && load < fail_load_[k] * (1.0 - MOVED)) {
			fail_load_[k] = 0.0;
			wait_ms_[k] = LIFT_AFTER_MS;
		}
	}
	since_lift_ms_ += frame_ms;
	// (as the rays' governor: a frame comes down to its CPU's part at best, and misses past a tenth over that)
	const double reach = std::max(target_ms_, cpu_ms);
	recent_missed_[recent_at_] = frame_ms > reach * Governor::SLACK;
	recent_over_[recent_at_] = frame_ms / reach;
	recent_at_ = (recent_at_ + 1) % Governor::WINDOW;
	even_[evens_++ % MEAN_FRAMES] = std::min(frame_ms / reach, 1.5);
	double even = 0.0;
	for (int k = 0; k < MEAN_FRAMES && evens_ >= MEAN_FRAMES; ++k) {
		even += even_[k] / MEAN_FRAMES;
	}
	// The frames are behind where the last WINDOW took TREND refreshes more than their own: a late frame the next one
	// makes up (a display's pacing: 9.6 then 7.0 ms) is none, a slow frame alone (a host's own, a picture saved: one
	// refresh at the most counted) is under it; two dropped refreshes, or every frame an eighth over, are a trend
	int counted = 0;
	double over = 0.0, behind = 0.0;
	for (int k = 0; k < Governor::WINDOW; ++k) {
		if (recent_over_[k] > 0.0) {
			behind += std::clamp(recent_over_[k] - 1.0, -0.5, 1.0);
		}
		if (recent_missed_[k]) {
			++counted;
			over += recent_over_[k];
		}
	}
	const int was = level_;
	if (unsettled || (behind >= TREND && counted > 0) || even > EVEN) {
		kept_ms_ = 0.0;
		if (level_ == 0 || !rules_.lowers) {
			return level_; // (at level 0 the rays' governor answers)
		}
		// the lift's own frames (under the load it was made under, soon after it): down to where it was made from at the
		// lowest, and that step not tried again soon. Else a load come by itself (a closer view, a pour): down as far as
		// the frames ask. A person's gesture's misses are the gesture's, not the lift's (Stage 580)
		const bool lifts_own = !working && lifted_to_ == level_ && std::abs(load - lift_load_) <= MOVED * lift_load_ && since_lift_ms_ <= std::max(BLAME_MS, 2.0 * wait_ms_[lifted_from_]);
		const int lowest = lifts_own ? lifted_from_ : 0;
		// down by what the frames missed by, each step counted at its usual cost: one level at least; (Stage 580) a person at
		// work, all the way
		double left = working ? 1.0e30 : counted > 0 ? over / counted : 1.0;
		do {
			left /= STEP[level_ - 1];
			--level_;
		} while (level_ > lowest && left > 1.0);
		// every step passed on the way down failed under this load: none is tried in a lift over several; (Stage 580) but a
		// person's gesture's misses are the gesture's, and say nothing of the load once it is done
		for (int k = level_; k < was && !working; ++k) {
			fail_load_[k] = load;
		}
		if (lifts_own && rules_.backs_off) {
			wait_ms_[level_] = std::min(wait_ms_[level_] * WAIT_GROWS, WAIT_MOST_MS);
		} else if (!lifts_own) {
			wait_ms_[level_] = LIFT_AFTER_MS; // (a new load: its first trial is a first)
		}
		// (Stage 521) what its pixels still ask is not the lower level's either: that one is judged once they have it
		settling_ = rules_.settles && (tracing || !whole);
		settle_ms_ = 0.0;
		lifted_to_ = lifts_own && settling_ && level_ > lifted_from_ ? level_ : -1;
		if (!lifts_own) {
			lift_load_ = load;
		}
	} else if (working) {
		kept_ms_ = 0.0; // (Stage 580: no lift while a person works; the wait begins when they stop)
	} else if (!settling_) {
		kept_ms_ += frame_ms; // (a slow frame among them is no frame lost to the wait)
		if (rules_.lifts && whole && level_ < LEVELS - 1 && kept_ms_ >= wait_ms_[level_]) {
			// the next step, and every one after it not known to fail under this load: a light bench is at the picture
			// with none in one lift, its pixels traced again once
			lifted_from_ = level_;
			++level_;
			while (level_ < LEVELS - 1 && fail_load_[level_] <= 0.0) {
				++level_;
			}
			++lifts_;
			lifted_to_ = level_;
			lift_load_ = load;
			since_lift_ms_ = 0.0;
			settling_ = rules_.settles;
			settle_ms_ = 0.0;
		}
	}
	if (level_ != was) {
		// a lift's pixels are traced again (and a settled one asks again); a lowering's stay as they were kept: traced
		// with fewer limits they are the better picture, and cost no more (TDD 484 §3: the bottle lowered at 6x)
		if (level_ > was) {
			++tag_;
		}
		kept_ms_ = 0.0;
		forget();
		skip_ = SKIP;
	}
	return level_;
}

std::string check_detail(Detail detail, double base_ms, double rays_ms, const double mult[Detail::LEVELS], double cpu_ms, bool vsync, int frames, int settle, int change, double rays2_ms, int hitch) {
	const double refresh = detail.target_ms();
	const double target = std::max(refresh, cpu_ms);
	const auto cost = [&](int level, double rays) {
		const double ms = std::max(base_ms + rays * mult[level], cpu_ms);
		return vsync && refresh > 0.0 ? std::ceil(ms / refresh - 1.0e-9) * refresh : ms;
	};
	const double last_rays = change > 0 ? rays2_ms : rays_ms;
	int best = -1;
	for (int k = 0; k < Detail::LEVELS; ++k) {
		if (cost(k, last_rays) <= target * Governor::SLACK) {
			best = k;
		}
	}
	int level = detail.level(), kept = 0, counted = 0, lifts_before = 0;
	double levels = 0.0;
	char why[256];
	for (int i = 0; i < frames; ++i) {
		const double rays = change > 0 && i >= change ? rays2_ms : rays_ms;
		const double ms = cost(level, rays) + (hitch > 0 && i % hitch == hitch - 1 ? (refresh > 0.0 ? refresh : target) : 0.0);
		if (i == change + settle) {
			lifts_before = detail.lifts();
		}
		if (i >= change + settle) {
			++counted;
			kept += ms <= target * Governor::SLACK ? 1 : 0;
			levels += level;
		}
		level = detail.frame(ms, cpu_ms, true, rays);
		if (level < 0 || level >= Detail::LEVELS) {
			std::snprintf(why, sizeof why, "O40: frame %d: the level %d is outside [0, %d)", i, level, Detail::LEVELS);
			return why;
		}
	}
	if (counted == 0) {
		return "";
	}
	if (best >= 0 && kept * 10 < counted * 9) {
		std::snprintf(why, sizeof why, "O40: %d of %d frames kept the target (%.2f ms) on a GPU of %.1f ms + %.1f ms of rays, where level %d keeps it", kept, counted, target, base_ms, last_rays, best);
		return why;
	}
	const double mean = levels / counted;
	if (mean < std::max(best, 0) - 0.5 || mean > std::max(best, 0) + 0.5) {
		std::snprintf(why, sizeof why, "O40: a mean level of %.2f where level %d is the highest that keeps the target (on a GPU of %.1f ms + %.1f ms of rays)", mean, std::max(best, 0), base_ms, last_rays);
		return why;
	}
	if (detail.lifts() - lifts_before > DETAIL_LIFTS_MOST) {
		std::snprintf(why, sizeof why, "O40: %d lifts in %d frames of a steady load (on a GPU of %.1f ms + %.1f ms of rays): a level tried again and again", detail.lifts() - lifts_before, counted, base_ms, last_rays);
		return why;
	}
	return "";
}

std::string check_lifts(Detail detail, Governor governor, double load, double base_ms, double rays_ms, const double mult[Detail::LEVELS], double trace_ms, double asks, double per_k, double cpu_ms, int frames) {
	const double target = std::max(detail.target_ms(), cpu_ms);
	int best = 0, most = 0; // (at the rays' least; with no corrections left)
	for (int k = 0; k < Detail::LEVELS; ++k) {
		most = std::max(base_ms + rays_ms * mult[k], cpu_ms) <= target * Detail::EVEN ? k : most;
		best = std::max(base_ms + mult[k] * (rays_ms + per_k * Governor::FLOOR / 1000.0), cpu_ms) <= target * Detail::EVEN ? k : best;
	}
	LiftTurns turns;
	int level = detail.level(), lifts = detail.lifts(), counted = 0, lifting = 0;
	int run = 0, longest = 0;
	bool kept = true;
	double waiting = 0.0, points = governor.points(), levels = 0.0, lift_ms = 0.0;
	char why[256];
	for (int i = 0; i < frames; ++i) {
		const double before = turns.share(), traced = load * (turns.frame(load, kept) - before);
		const bool tracing = turns.share() < 1.0;
		waiting += traced * asks;
		const double asked = waiting + 8.0 * traced, spent = std::min(waiting, std::max(points - 8.0 * traced, 0.0));
		waiting -= spent;
		const double ms = std::max(base_ms + mult[level] * (rays_ms + trace_ms * traced / 1000.0 + per_k * spent / 1000.0), cpu_ms);
		kept = ms <= target * Governor::SLACK;
		run = ms > target * 1.25 ? run + 1 : 0;
		longest = std::max(longest, run);
		if (traced > 0.0 || waiting > 0.0) {
			lift_ms += ms;
			++lifting;
		}
		if (i >= frames - frames / 4) {
			levels += level;
			++counted;
		}
		// (as the C API runs them: cg_ui_frame_detail, then cg_ui_frame_cost)
		const int was = level;
		level = detail.frame(ms, cpu_ms, !governor.lowered() || governor.unspent(asked), load, tracing, !governor.answered() && (!tracing || turns.slowest()));
		points = detail.settling() || (was == 0 && level == 0) ? governor.frame(ms, cpu_ms, load, asked, tracing) : governor.lifted(ms, cpu_ms, load, asked);
		if (detail.lifts() != lifts) {
			lifts = detail.lifts();
			turns.begin();
			points = governor.lift();
		}
	}
	const double mean_level = counted > 0 ? levels / counted : 0.0;
	if (mean_level < best - 0.5 || mean_level > most + 0.5) {
		std::snprintf(why, sizeof why, "O40: a mean level of %.2f where level %d is the highest that keeps the target at the rays' least, %d once settled (%.1f ms + %.1f ms of rays; %.0f pixels a lift traces again)", mean_level, best, most, base_ms, rays_ms, load);
		return why;
	}
	if (lifting > 0 && lift_ms / lifting > LIFT_FRAMES * target) {
		std::snprintf(why, sizeof why, "O40: the lifts' frames are %.1f ms on the mean (%d of them) where the target is %.1f (%.0f pixels traced again, %.0f points a pixel)", lift_ms / lifting, lifting, target, load, asks);
		return why;
	}
	const bool keeps = std::max(base_ms + mult[0] * (rays_ms + per_k * Governor::FLOOR / 1000.0), cpu_ms) <= target * Detail::EVEN;
	if (keeps && longest > LIFT_MISSES) {
		std::snprintf(why, sizeof why, "O40: %d frames in a row a quarter over the target (%.1f ms + %.1f ms of rays; %.0f pixels traced again, %.0f points a pixel)", longest, base_ms, rays_ms, load, asks);
		return why;
	}
	return "";
}

} // namespace lab
