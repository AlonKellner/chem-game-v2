// Comparisons (Stage 249, GAME_SPEC §13.16, §18 D25): a level played in a journal, read by playing it once.
#include "lab/compare.hpp"

#include "lab/ui.hpp"

#include <chem/world.hpp>

#include <algorithm>
#include <chrono>
#include <cstdlib>

namespace lab {

std::unique_ptr<RunReading> RunReading::open(std::string_view journal, int level, ScreenReplay::Prepare prepare, std::string &why) {
	std::unique_ptr<RunReading> r(new RunReading());
	if (!summarize_journal(journal, r->summary_, why)) {
		return nullptr;
	}
	const ReplaySummary &s = r->summary_;
	if (level >= static_cast<int>(s.levels.size()) || level < -1) {
		why = "the journal has no level " + std::to_string(level + 1);
		return nullptr;
	}
	r->level_ = level;
	if (level >= 0) {
		r->shown_ = s.levels[static_cast<size_t>(level)];
	} else {
		r->shown_.level.title = "the free lab";
		r->shown_.end_frame = s.frames;
		r->shown_.end_seconds = s.seconds;
		r->shown_.chapters_to = s.chapters.size();
	}
	for (size_t k = r->shown_.chapters_from; k < r->shown_.chapters_to && k < s.chapters.size(); ++k) {
		if (!s.chapters[k].level) {
			r->steps_.push_back(s.chapters[k]);
		}
	}
	r->replay_ = ScreenReplay::open(journal, why, std::move(prepare));
	if (!r->replay_) {
		return nullptr;
	}
	return r;
}

std::vector<std::string> RunReading::words() const {
	std::vector<std::string> out;
	for (const ReplayChapter &c : steps_) {
		out.push_back(c.words);
	}
	return out;
}

double RunReading::progress() const {
	if (done_) {
		return 1.0;
	}
	if (!replay_) {
		return 0.0;
	}
	const double span = static_cast<double>(std::max<int64_t>(shown_.end_frame - shown_.frame, 1));
	return std::clamp(static_cast<double>(replay_->frame() - shown_.frame) / span, 0.0, 1.0);
}

void RunReading::keep(int step) {
	Lab &lab = replay_->ui().lab();
	// a step's at the frame a moment of the clock was kept at: the same lab
	std::shared_ptr<const Lab> copied;
	if (!moments_.empty() && moments_.back().frame == replay_->frame()) {
		copied = moments_.back().lab;
	} else {
		copied = std::shared_ptr<const Lab>(lab.copy());
	}
	moments_.push_back(Moment{ replay_->frame(), lab.ticks(), step, std::move(copied) });
	last_kept_ = lab.ticks();
	thin();
}

void RunReading::thin() {
	size_t clock = 0;
	for (const Moment &m : moments_) {
		clock += m.step < 0 ? 1 : 0;
	}
	if (clock <= CLOCK_MOMENTS) {
		return;
	}
	// every other moment of the clock let go (the steps' all kept), and kept half as often from here
	std::vector<Moment> kept;
	size_t n = 0;
	for (Moment &m : moments_) {
		if (m.step >= 0 || (n++ % 2) == 0) {
			kept.push_back(std::move(m));
		}
	}
	moments_ = std::move(kept);
	delta_ *= 2;
}

bool RunReading::work(double seconds) {
	if (done_) {
		return true;
	}
	const auto start = std::chrono::steady_clock::now();
	if (!begun_) {
		begun_ = true;
		if (shown_.frame > 0 && !replay_->seek_by_saves(shown_.frame)) {
			failed_ = replay_->difference();
			done_ = true;
			replay_.reset();
			return true;
		}
		delta_ = static_cast<int64_t>(chem::TICKS_PER_SECOND);
		keep(-1);
	}
	for (;;) {
		const int64_t f = replay_->frame();
		while (next_step_ < steps_.size() && steps_[next_step_].frame <= f) {
			keep(static_cast<int>(next_step_++));
		}
		if (f >= shown_.end_frame || replay_->over()) {
			keep(static_cast<int>(steps_.size()));
			notebook_ = replay_->ui().lab().view().notebook;
			done_ = true;
			replay_.reset();
			return true;
		}
		const bool on = replay_->to_frame(f + 1);
		if (!on || replay_->frame() == f) {
			if (!replay_->difference().empty()) {
				failed_ = replay_->difference();
				keep(static_cast<int>(steps_.size()));
				done_ = true;
				replay_.reset();
				return true;
			}
			continue; // (the journal's end: kept as the level's)
		}
		if (std::llabs(replay_->ui().lab().ticks() - last_kept_) >= delta_) {
			keep(-1);
		}
		if (std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count() >= seconds) {
			return false;
		}
	}
}

auto RunReading::at_ticks(int64_t ticks) const -> const Moment * {
	const Moment *out = moments_.empty() ? nullptr : &moments_.front();
	for (const Moment &m : moments_) {
		if (m.ticks <= ticks) {
			out = &m;
		}
	}
	return out;
}

auto RunReading::at_step(size_t k) const -> const Moment * {
	for (const Moment &m : moments_) {
		if (m.step == static_cast<int>(k)) {
			return &m;
		}
	}
	return nullptr;
}

int64_t RunReading::end_ticks() const {
	return moments_.empty() ? 0 : moments_.back().ticks;
}

bool moments_hold(std::string_view journal, const RunReading &reading, const std::vector<RunReading::Moment> &moments, const ScreenReplay::Prepare &prepare, std::string &why) {
	std::unique_ptr<ScreenReplay> replay = ScreenReplay::open(journal, why, prepare);
	if (!replay) {
		return false;
	}
	int64_t frame = -1;
	for (size_t k = 0; k < moments.size(); ++k) {
		const RunReading::Moment &m = moments[k];
		const std::string at = "moment " + std::to_string(k + 1) + " (frame " + std::to_string(m.frame) + ")";
		if (m.frame < frame) {
			why = at + " is before the one kept before it";
			return false;
		}
		frame = m.frame;
		if (m.step >= 0 && static_cast<size_t>(m.step) < reading.steps().size() && reading.steps()[static_cast<size_t>(m.step)].frame != m.frame) {
			why = at + ": step " + std::to_string(m.step + 1) + " begins at frame " + std::to_string(reading.steps()[static_cast<size_t>(m.step)].frame);
			return false;
		}
		if (!replay->to_frame(m.frame)) {
			why = at + ": the replay stopped: " + replay->difference();
			return false;
		}
		Lab &lab = replay->ui().lab();
		if (!m.lab || m.lab->digest() != lab.digest() || m.ticks != lab.ticks()) {
			why = at + ": its lab is not the one the replay plays to there";
			return false;
		}
	}
	return true;
}

std::vector<std::pair<std::string, Quantity>> compared_labels(const std::vector<NoteEntry> &a, const std::vector<NoteEntry> &b) {
	std::vector<std::pair<std::string, Quantity>> out;
	for (const std::vector<NoteEntry> *book : { &a, &b }) {
		for (const NoteEntry &e : *book) {
			if (std::none_of(out.begin(), out.end(), [&](const auto &l) { return l.first == e.label; })) {
				out.emplace_back(e.label, e.quantity);
			}
		}
	}
	return out;
}

} // namespace lab
