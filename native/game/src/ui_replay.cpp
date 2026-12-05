// The journal's screen layer, and the visual replay (Stage 200, GAME_SPEC §13.9, docs/TDD_200_VISUAL_REPLAY.md; D8)
#include "ui_impl.hpp"

#include "lab/screen_replay.hpp"

namespace lab {

auto Ui::Impl::recorded(const char *kind, const std::vector<double> &values) -> void {
	if (journal) {
		journal->input(kind, values);
	}
}

auto Ui::Impl::framed(double seconds, int64_t cut) -> void {
	if (journal) {
		journal->framed(seconds, cut);
	}
}

// no gesture in progress: nothing pressed, in hand or poured, no rectangle drawn, no slider held, no field typed into
auto Ui::Impl::quiet() const -> bool {
	// (nor a menu, the pour panel, the debug panel or a field of the screen's own open: what the screen's work does not keep)
	return !down && drag < 0 && !carrying && !pouring && !(tilt > 0.0) && !(eased > 0.0) && !marquee && !speed_drag && !menu_scrolling && !menu &&
			!panel && !debug_open && !cabinet_scrolling && !storage_scrolling && draft.edit == Draft::None && focus < 0 && pick_row < 0 &&
			search_focus == 0 && note_focus == 0 && calc_focus < 0 && report_focus < 0 && guess_focus < 0 && plan_focus.empty();
}

auto Ui::Impl::frame_debt() const -> json {
	return json{ { "clock", clock }, { "checkpointed", checkpointed }, { "every", checkpoint_seconds }, { "owed", owed }, { "owed_speed", owed_speed } };
}

auto Ui::Impl::set_frame_debt(const json &f) -> void {
	clock = f.at("clock").get<double>();
	checkpointed = f.at("checkpointed").get<double>();
	checkpoint_seconds = f.at("every").get<double>();
	owed = f.at("owed").get<double>();
	owed_speed = f.at("owed_speed").get<double>();
}

void Ui::replay_frame(double seconds, int64_t cut) {
	impl_->collect();
	impl_->replay_cut = cut;
	frame(seconds);
	impl_->replay_cut = -1;
}

std::string Ui::frame_debt() const {
	impl_->collect();
	return impl_->frame_debt().dump();
}

bool Ui::set_frame_debt(std::string_view text, std::string &why) {
	impl_->collect();
	const json f = json::parse(text, nullptr, false);
	if (!f.is_object() || !f.contains("clock") || !f.contains("checkpointed") || !f.contains("every") || !f.contains("owed") || !f.contains("owed_speed")) {
		why = "not a screen's frame: its clock, checkpointed, every, owed and owed_speed";
		return false;
	}
	impl_->set_frame_debt(f);
	return true;
}

void Ui::set_replaying(bool on) {
	Impl &m = *impl_;
	m.collect();
	m.replaying = on;
	if (on) {
		m.threaded = false; // (a replay's steps on the screen's own thread, its frames' ticks whole: no budget)
		m.budget_ms = 0.0;
		m.clock_ms = [&m] { return m.clock * 1000.0; };
	}
}

bool Ui::replaying() const {
	return impl_->replaying;
}

std::unique_ptr<Lab> Ui::take_checkpoint_copy() {
	impl_->collect();
	return std::move(impl_->checkpoint_copy);
}

bool Ui::resume(std::unique_ptr<Lab> lab, std::string_view screen_json, std::string &why) {
	impl_->collect();
	const json w = json::parse(screen_json, nullptr, false);
	if (!w.is_object() || !lab) {
		why = "the screen's work is not JSON, or no lab";
		return false;
	}
	return impl_->set_screen_work(w, std::move(lab), why);
}

void Ui::set_checkpoint_every(double seconds) {
	impl_->collect();
	impl_->checkpoint_seconds = seconds > 0.0 ? seconds : Impl::CHECKPOINT_SECONDS;
}

// ---------------------------------------------------------------- the visual replay (lab/screen_replay.hpp)

namespace {

bool lab_kind(const std::string &kind) {
	return kind != "in" && kind != "f" && kind != "screen";
}

std::string kind_of(const std::string &line) {
	const json r = json::parse(line, nullptr, false);
	return r.is_object() ? r.value("r", "") : std::string();
}

std::string shortened(const std::string &line) {
	return line.size() > 200 ? line.substr(0, 200) + "..." : line;
}

} // namespace

std::unique_ptr<ScreenReplay> ScreenReplay::open(std::string_view journal, std::string &why, Prepare prepare) {
	auto out = std::unique_ptr<ScreenReplay>(new ScreenReplay());
	out->prepare_ = std::move(prepare);
	bool header = true;
	for (size_t at = 0; at < journal.size();) {
		size_t end = journal.find('\n', at);
		end = end == std::string_view::npos ? journal.size() : end;
		const std::string line(journal.substr(at, end - at));
		at = end + 1;
		if (line.empty()) {
			continue;
		}
		const json r = json::parse(line, nullptr, false);
		if (header) {
			if (!r.is_object() || r.value("format", "") != "chem-journal/1") {
				why = "not a journal (chem-journal/1)";
				return nullptr;
			}
			header = false;
			continue;
		}
		if (!r.is_object() || !r.contains("r")) {
			why = "line " + std::to_string(out->records_.size() + 2) + ": not a journal's record";
			return nullptr;
		}
		const std::string kind = r.at("r").get<std::string>();
		out->frames_before_.push_back(out->frames_);
		out->seconds_before_.push_back(out->length_);
		out->lab_line_.push_back(lab_kind(kind) ? 1 : 0);
		if (kind == "f") {
			const std::vector<double> s = r.at("s").get<std::vector<double>>();
			for (size_t k = 0; k + 2 < s.size(); k += 3) {
				out->frames_ += static_cast<int64_t>(s[k + 1]);
				out->length_ += s[k] * s[k + 1];
			}
		}
		// where a replay can begin: the first lab placed with the screen's work after it; a checkpoint with the screen's
		if (kind == "screen" && out->seekable_.empty() && !out->records_.empty() && kind_of(out->records_.back()) == "open") {
			out->seekable_.push_back(out->records_.size() - 1);
		} else if (kind == "checkpoint" && r.contains("screen") && r.contains("frame") && !out->seekable_.empty()) {
			out->seekable_.push_back(out->records_.size());
		}
		out->records_.push_back(line);
	}
	if (header) {
		why = "not a journal (chem-journal/1): empty";
		return nullptr;
	}
	if (out->seekable_.empty()) {
		why = "no screen recorded it (no lab placed with the screen's work after it): its lab replays headless alone (chem_tool replay)";
		return nullptr;
	}
	for (const size_t s : out->seekable_) {
		out->seekable_frames_.push_back(out->frames_before_[s]);
	}
	if (!out->begin_at(out->seekable_.front(), why)) {
		return nullptr;
	}
	return out;
}

// the screen opened as it stood at the start (the lab placed and the screen's work after it) or at a checkpoint
bool ScreenReplay::begin_at(size_t n, std::string &why, bool by_save) {
	const json r = json::parse(records_[n]);
	const bool start = r.at("r") == "open";
	const json screen = start ? json::parse(records_[n + 1]) : r;
	const json point{ { "format", "chem-resume/1" }, { "save", r.at("save") }, { "screen", screen.at("screen") } };
	std::unique_ptr<Ui> ui = Ui::open(point.dump(), why);
	if (!ui) {
		why = "the journal's screen at record " + std::to_string(n) + " does not open: " + why;
		return false;
	}
	// a checkpoint played past: its lab as it was, copied (a copy carries what a step reads of the last one)
	if (const auto copied = copies_.find(n); !start && !by_save && copied != copies_.end()) {
		if (!ui->resume(copied->second->copy(), screen.at("screen").dump(), why)) {
			return false;
		}
	}
	if (prepare_) {
		prepare_(*ui);
	}
	ui->set_replaying(true);
	if (screen.contains("frame") && !ui->set_frame_debt(screen.at("frame").dump(), why)) {
		return false;
	}
	ui->record("replay");
	ui_ = std::move(ui);
	recorded_.clear();
	written_.clear();
	pending_copy_.reset();
	difference_.clear();
	runs_.clear();
	run_ = 0;
	in_run_ = 0;
	frame_ = frames_before_[n];
	seconds_ = seconds_before_[n];
	hand_down_ = false;
	if (start) {
		at_ = n; // (its `open` held to the replaying screen's own)
		return compare();
	}
	ui_->take_journal(); // (from a checkpoint: what follows it is held, not the screen's own beginning)
	at_ = n + 1;
	return true;
}

bool ScreenReplay::differs(size_t n, std::string what) {
	difference_ = std::move(what);
	differs_at_ = n;
	return false;
}

bool ScreenReplay::compare() {
	const std::string text = ui_->take_journal();
	bool header = true;
	for (size_t at = 0; at < text.size();) {
		size_t end = text.find('\n', at);
		end = end == std::string::npos ? text.size() : end;
		std::string line = text.substr(at, end - at);
		at = end + 1;
		if (line.empty()) {
			continue;
		}
		if (header && line.rfind("{\"arch\"", 0) == 0) { // (the replaying screen's own header)
			header = false;
			continue;
		}
		header = false;
		if (lab_kind(kind_of(line))) {
			written_.push_back(std::move(line));
		}
	}
	while (!recorded_.empty() && !written_.empty()) {
		const auto [n, line] = recorded_.front();
		if (line != written_.front()) {
			return differs(n, "recorded " + shortened(line) + "; replayed " + shortened(written_.front()));
		}
		if (pending_copy_ && kind_of(line) == "checkpoint") {
			copies_[n] = std::move(pending_copy_); // (where a seek back to it begins)
		}
		last_agreed_ = n;
		recorded_.pop_front();
		written_.pop_front();
	}
	return true;
}

bool ScreenReplay::step() {
	if (!difference_.empty() || at_ >= records_.size()) {
		return false;
	}
	if (runs_.empty()) {
		const json r = json::parse(records_[at_]);
		const std::string kind = r.at("r").get<std::string>();
		if (kind == "f") {
			for (const std::vector<double> s = r.at("s").get<std::vector<double>>(); runs_.size() * 3 + 2 < s.size();) {
				const size_t k = runs_.size() * 3;
				runs_.push_back(Run{ s[k], static_cast<int64_t>(s[k + 1]), static_cast<int64_t>(s[k + 2]) });
			}
			run_ = 0;
			in_run_ = 0;
			if (runs_.empty()) {
				++at_;
				return true;
			}
		} else {
			if (lab_line_[at_] != 0) {
				recorded_.emplace_back(at_, records_[at_]);
				if (kind == "mark") {
					ui_->mark_journal();
				}
			} else if (kind == "in") {
				if (r.contains("p")) {
					const std::vector<double> p = r.at("p").get<std::vector<double>>();
					hand_x_ = static_cast<float>(p[0]);
					hand_y_ = static_cast<float>(p[1]);
					hand_down_ = p[2] != 0.0;
					ui_->pointer(hand_x_, hand_y_, hand_down_, static_cast<int>(p[3]));
				} else if (r.contains("k")) {
					const std::vector<double> k = r.at("k").get<std::vector<double>>();
					ui_->key(static_cast<Ui::Key>(static_cast<int>(k[0])), static_cast<uint32_t>(k[1]));
				} else if (r.contains("z")) {
					const std::vector<double> z = r.at("z").get<std::vector<double>>();
					ui_->zoom(static_cast<float>(z[0]), static_cast<float>(z[1]), static_cast<float>(z[2]));
				} else if (r.contains("v")) {
					const std::vector<double> v = r.at("v").get<std::vector<double>>();
					ui_->pan(static_cast<float>(v[0]), static_cast<float>(v[1]));
				} else if (r.contains("o")) {
					ui_->reset_view();
				}
			}
			++at_;
			return compare();
		}
	}
	// a frame of the record's runs
	const Run &run = runs_[run_];
	ui_->replay_frame(run.seconds, run.cut);
	if (std::unique_ptr<Lab> copied = ui_->take_checkpoint_copy()) {
		pending_copy_ = std::move(copied);
	}
	++frame_;
	furthest_ = std::max(furthest_, frame_);
	seconds_ += run.seconds;
	if (++in_run_ >= run.count) {
		in_run_ = 0;
		if (++run_ >= runs_.size()) {
			runs_.clear();
			++at_;
		}
	}
	return compare();
}

bool ScreenReplay::to_frame(int64_t target) {
	while (frame_ < target && step()) {
	}
	return difference_.empty();
}

bool ScreenReplay::seek(int64_t target) {
	if (target >= frame_ && difference_.empty()) {
		return to_frame(target); // (ahead: on from here)
	}
	// behind: the last checkpoint played past at or before it, or the start
	size_t from = seekable_.front();
	for (const size_t s : seekable_) {
		if (frames_before_[s] <= target && copies_.count(s) != 0) {
			from = s;
		}
	}
	std::string why;
	if (!begin_at(from, why)) {
		return differs(from, why);
	}
	return to_frame(target);
}

bool ScreenReplay::seek_by_saves(int64_t target) {
	size_t k = 0;
	while (k + 1 < seekable_.size() && seekable_frames_[k + 1] <= target) {
		++k;
	}
	std::string why;
	if (!begin_at(seekable_[k], why, true)) {
		return differs(seekable_[k], why);
	}
	return to_frame(target);
}

bool ScreenReplay::verify() {
	while (step()) {
	}
	if (!difference_.empty()) {
		return false;
	}
	compare();
	if (!recorded_.empty()) {
		return differs(recorded_.front().first, "recorded " + shortened(recorded_.front().second) + "; the replaying screen wrote nothing for it");
	}
	if (!written_.empty()) {
		return differs(records_.size(), "the replaying screen wrote more than was recorded: " + shortened(written_.front()));
	}
	return true;
}

} // namespace lab
