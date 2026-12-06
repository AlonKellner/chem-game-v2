// Side-by-side replays (Stage 250, GAME_SPEC §13.17, §18 D26): two runs a comparison read, on one transport.
#include "lab/side_by_side.hpp"

#include "lab/ui.hpp"

#include <chem/world.hpp>

#include <algorithm>
#include <cmath>
#include <limits>

namespace lab {

namespace {

constexpr int64_t ALL_FRAMES = std::numeric_limits<int64_t>::max();

// a run's level where it begins: from the checkpoint before it (§13.9: exact, D2)
bool begin_level(ScreenReplay &r, int64_t from) {
	return from > 0 ? r.seek_by_saves(from) : r.difference().empty();
}

} // namespace

std::unique_ptr<SideBySide> SideBySide::open(std::string_view journal_a, const RunReading &a, std::string_view journal_b, const RunReading &b, ScreenReplay::Prepare prepare, std::string &why) {
	std::unique_ptr<SideBySide> s(new SideBySide());
	const std::string_view journals[2] = { journal_a, journal_b };
	const RunReading *reads[2] = { &a, &b };
	for (int k = 0; k < 2; ++k) {
		Run &r = s->runs_[k];
		r.read = reads[k];
		if (!r.read->done() || r.read->moments().empty()) {
			why = std::string(k == 0 ? "A" : "B") + " is not read yet";
			return nullptr;
		}
		// (Stage 255) each screen's scene at the pass's half the pixels each way, a seek's new screen too
		r.replay = ScreenReplay::open(journals[k], why, [prepare](Ui &ui) {
			if (prepare) {
				prepare(ui);
			}
			ui.set_pass_scale(SIDE_PASS_SCALE);
		});
		if (!r.replay) {
			why = std::string(k == 0 ? "A: " : "B: ") + why;
			return nullptr;
		}
		r.replay->set_controls(false); // (the hand alone: the transport is the two's)
		const ReplayLevel &l = r.read->level();
		r.from = std::max<int64_t>(l.frame, 0);
		r.end = l.end_frame;
		r.frames = { r.from };
		r.seconds = { l.seconds };
		r.first_ticks = r.read->moments().front().ticks;
		r.last_ticks = r.read->end_ticks();
		if (!begin_level(*r.replay, r.from)) {
			why = std::string(k == 0 ? "A" : "B") + " does not replay to where its level begins: " + r.replay->difference();
			return nullptr;
		}
	}
	// the steps begun together: the rows of their alignment that are the same step (§13.16)
	for (const StepRow &row : procedure_alignment(a.words(), b.words())) {
		if (!row.same) {
			continue;
		}
		const ReplayChapter &ca = a.steps()[static_cast<size_t>(row.a)], &cb = b.steps()[static_cast<size_t>(row.b)];
		if (ca.frame < s->runs_[0].frames.back() || cb.frame < s->runs_[1].frames.back()) {
			continue; // (two steps in one frame: one stretch)
		}
		s->runs_[0].frames.push_back(ca.frame);
		s->runs_[0].seconds.push_back(ca.seconds);
		s->runs_[1].frames.push_back(cb.frame);
		s->runs_[1].seconds.push_back(cb.seconds);
	}
	for (int k = 0; k < 2; ++k) {
		s->runs_[k].frames.push_back(std::max(s->runs_[k].end, s->runs_[k].frames.back()));
		s->runs_[k].seconds.push_back(std::max(s->runs_[k].read->level().end_seconds, s->runs_[k].seconds.back()));
	}
	// each stretch the longer run's
	s->starts_ = { 0.0 };
	for (size_t j = 0; j + 1 < s->runs_[0].frames.size(); ++j) {
		const double da = s->runs_[0].seconds[j + 1] - s->runs_[0].seconds[j], db = s->runs_[1].seconds[j + 1] - s->runs_[1].seconds[j];
		s->starts_.push_back(s->starts_.back() + std::max({ da, db, 0.0 }));
	}
	return s;
}

double SideBySide::length() const {
	if (sync_ == Sync::Step) {
		return starts_.back();
	}
	double most = 0.0;
	for (const Run &r : runs_) {
		most = std::max(most, static_cast<double>(r.last_ticks - r.first_ticks) / chem::TICKS_PER_SECOND);
	}
	return most;
}

std::vector<double> SideBySide::together() const {
	return std::vector<double>(starts_.begin() + 1, starts_.end() - 1);
}

int64_t SideBySide::frame_at(int run, double t) const {
	const Run &r = runs_[run];
	size_t j = 0;
	while (j + 2 < starts_.size() && starts_[j + 1] <= t) {
		++j;
	}
	const double d = r.seconds[j + 1] - r.seconds[j];
	const double share = d > 0.0 ? std::clamp((t - starts_[j]) / d, 0.0, 1.0) : 1.0;
	return r.frames[j] + std::llround(share * static_cast<double>(r.frames[j + 1] - r.frames[j]));
}

int64_t SideBySide::ticks_at(int run, double t) const {
	return runs_[run].first_ticks + std::llround(std::max(t, 0.0) * chem::TICKS_PER_SECOND);
}

bool SideBySide::go(int run, double t, int64_t most_frames) {
	Run &r = runs_[run];
	ScreenReplay &p = *r.replay;
	if (sync_ == Sync::Step) {
		const int64_t f = frame_at(run, t);
		const bool ok = f < p.frame() ? p.seek_by_saves(f) : p.to_frame(f - p.frame() > most_frames ? p.frame() + most_frames : f);
		p.watch(0.0); // (its hand shown where it is)
		return ok;
	}
	// by clock: from where the clock last stood below it (a kept moment), on until it reaches it
	const int64_t target = ticks_at(run, t);
	if (p.ui().lab().ticks() > target || p.frame() > r.end) {
		int64_t from = r.from;
		for (const RunReading::Moment &m : r.read->moments()) {
			if (m.ticks >= target) {
				break;
			}
			from = m.frame;
		}
		if (!p.seek_by_saves(from)) {
			return false;
		}
	}
	for (int64_t n = 0; n < most_frames && p.frame() < r.end && p.ui().lab().ticks() < target; ++n) {
		const int64_t was = p.frame();
		if (!p.to_frame(was + 1) || p.frame() == was) {
			break;
		}
	}
	p.watch(0.0);
	return p.difference().empty();
}

bool SideBySide::seek(double t) {
	at_ = std::clamp(t, 0.0, length());
	bool ok = true;
	for (int k = 0; k < 2; ++k) {
		ok = go(k, at_, ALL_FRAMES) && ok;
	}
	return ok;
}

void SideBySide::set_playing(bool on) {
	playing_ = on && at_ < length() && difference().empty();
}

void SideBySide::watch(double seconds) {
	if (!playing_) {
		return;
	}
	// by clock, at the pace the longer run was played at
	double rate = 1.0;
	if (sync_ == Sync::Clock) {
		double screen = 0.0;
		for (const Run &r : runs_) {
			screen = std::max(screen, r.read->level().end_seconds - r.read->level().seconds);
		}
		rate = screen > 0.0 ? length() / screen : 1.0;
	}
	at_ = std::min(at_ + seconds * speed_ * rate, length());
	for (int k = 0; k < 2; ++k) {
		go(k, at_, 4096);
	}
	if (at_ >= length() || !difference().empty()) {
		playing_ = false;
	}
}

void SideBySide::set_sync(Sync sync) {
	if (sync == sync_) {
		return;
	}
	// where the first run stands now, as the other way reads it
	const Run &r = runs_[0];
	double t = 0.0;
	if (sync == Sync::Clock) {
		t = static_cast<double>(r.replay->ui().lab().ticks() - r.first_ticks) / chem::TICKS_PER_SECOND;
	} else {
		const int64_t f = r.replay->frame();
		size_t j = 0;
		while (j + 2 < r.frames.size() && r.frames[j + 1] <= f) {
			++j;
		}
		const int64_t span = r.frames[j + 1] - r.frames[j];
		const double share = span > 0 ? std::clamp(static_cast<double>(f - r.frames[j]) / static_cast<double>(span), 0.0, 1.0) : 0.0;
		t = starts_[j] + share * (r.seconds[j + 1] - r.seconds[j]);
	}
	sync_ = sync;
	const bool was = playing_;
	seek(t);
	set_playing(was);
}

int SideBySide::step_now(int run) const {
	const std::vector<ReplayChapter> &steps = runs_[run].read->steps();
	int now = -1;
	for (size_t k = 0; k < steps.size(); ++k) {
		if (steps[k].frame < runs_[run].replay->frame()) {
			now = static_cast<int>(k);
		}
	}
	return now;
}

std::string SideBySide::step_words(int run) const {
	const int k = step_now(run);
	return k < 0 ? std::string() : runs_[run].read->steps()[static_cast<size_t>(k)].words;
}

std::string SideBySide::difference() const {
	std::string out;
	for (int k = 0; k < 2; ++k) {
		if (!runs_[k].replay->difference().empty()) {
			out += std::string(out.empty() ? "" : "; ") + (k == 0 ? "A: " : "B: ") + runs_[k].replay->difference();
		}
	}
	return out;
}

bool side_holds(std::string_view journal_a, std::string_view journal_b, SideBySide &side, const ScreenReplay::Prepare &prepare, std::string &why) {
	const std::string_view journals[2] = { journal_a, journal_b };
	for (int k = 0; k < 2; ++k) {
		const std::string run = k == 0 ? "A" : "B";
		std::unique_ptr<ScreenReplay> fresh = ScreenReplay::open(journals[k], why, prepare);
		if (!fresh) {
			why = run + ": " + why;
			return false;
		}
		const ReplayLevel &l = side.reading(k).level();
		int64_t expected = 0;
		if (side.sync() == SideBySide::Sync::Step) {
			expected = side.frame_at(k, side.at());
			if (!fresh->seek_by_saves(expected)) {
				why = run + ": a replay sought to frame " + std::to_string(expected) + " stopped: " + fresh->difference();
				return false;
			}
		} else {
			// straight from where its level begins, the first frame its clock reaches the transport's
			const int64_t target = side.ticks_at(k, side.at());
			if (!begin_level(*fresh, std::max<int64_t>(l.frame, 0))) {
				why = run + ": " + fresh->difference();
				return false;
			}
			while (fresh->frame() < l.end_frame && fresh->ui().lab().ticks() < target) {
				const int64_t was = fresh->frame();
				if (!fresh->to_frame(was + 1) || fresh->frame() == was) {
					break;
				}
			}
			expected = fresh->frame();
		}
		if (side.replay(k).frame() != expected) {
			why = run + " stands at frame " + std::to_string(side.replay(k).frame()) + ", the transport's " + std::to_string(side.at()) + " s is frame " + std::to_string(expected);
			return false;
		}
		if (side.replay(k).ui().lab().digest() != fresh->ui().lab().digest()) {
			why = run + "'s lab at frame " + std::to_string(expected) + " is not the one a replay sought there holds";
			return false;
		}
	}
	return true;
}

} // namespace lab
