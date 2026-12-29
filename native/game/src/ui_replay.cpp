// The journal's screen layer, and the visual replay (Stage 200, GAME_SPEC §13.9, docs/TDD_200_VISUAL_REPLAY.md; D9)
#include "ui_impl.hpp"

#include "lab/library.hpp"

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
	return !down && drag < 0 && !carrying && !pouring && !(tilt > 0.0) && !(eased > 0.0) && !marquee && !speed_drag && !lights_drag && !menu_scrolling && !menu &&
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

// ---------------------------------------------------------------- the closing question, the replays' list, the bar

void Ui::ask_keep_journal(std::string_view question) {
	impl_->collect();
	impl_->keep_question = question.empty() ? std::string("Keep this session's journal, to replay it later?") : std::string(question);
	impl_->keep_answer.clear();
}

bool Ui::asking_keep() const {
	return !impl_->keep_question.empty();
}

std::string Ui::take_keep_answer() {
	impl_->collect();
	std::string out;
	out.swap(impl_->keep_answer);
	return out;
}

void Ui::set_journals(const std::vector<std::pair<std::string, std::string>> &journals) {
	impl_->collect();
	impl_->journals_listed = journals;
	impl_->sources.clear();
	std::erase_if(impl_->summaries, [&](const auto &kept) { // (Stage 243: a journal no longer listed, forgotten)
		return std::none_of(journals.begin(), journals.end(), [&](const auto &j) { return j.first == kept.first; });
	});
	std::erase_if(impl_->journal_texts, [&](const auto &kept) { // (Stage 245: and its text)
		return std::none_of(journals.begin(), journals.end(), [&](const auto &j) { return j.first == kept.first; });
	});
}

bool Ui::set_journals(std::string_view journals_json, std::string &why) {
	const json j = json::parse(journals_json, nullptr, false);
	std::vector<std::pair<std::string, std::string>> out;
	std::map<std::string, std::string> sources;
	if (j.is_array()) {
		for (const json &e : j) {
			// [name, label], or (Stage 243) [name, label, source]: the folder of others' it is from
			if (!e.is_array() || e.size() < 2 || e.size() > 3 || !e[0].is_string() || !e[1].is_string() || (e.size() == 3 && !e[2].is_string())) {
				out.clear();
				break;
			}
			out.emplace_back(e[0].get<std::string>(), e[1].get<std::string>());
			if (e.size() == 3 && !e[2].get<std::string>().empty()) {
				sources[e[0].get<std::string>()] = e[2].get<std::string>();
			}
		}
		if (out.size() == j.size()) {
			set_journals(out);
			impl_->sources = std::move(sources);
			return true;
		}
	}
	why = "the journals are not a list of [name, label] or [name, label, source]";
	return false;
}

std::string Ui::take_replay_asked() {
	impl_->collect();
	std::string out;
	out.swap(impl_->replay_asked);
	return out;
}

void Ui::set_replay_bar(const ReplayBar &bar) {
	impl_->collect();
	impl_->replay_bar = bar;
}

auto Ui::Impl::replay_control(const char *what) -> Rect {
	const Rect s = replay_strip();
	const std::string_view w(what);
	if (w == "play") {
		return Rect{ s.x + 16, s.y + 10, 110, 40 };
	}
	if (w == "speed") {
		return Rect{ s.x + 136, s.y + 10, 90, 40 };
	}
	if (w == "next") {
		return Rect{ s.x + 236, s.y + 10, 130, 40 }; // (Stage 243)
	}
	if (w == "back") {
		return Rect{ s.x + s.w - 226, s.y + 10, 210, 40 };
	}
	return Rect{ s.x + 390, s.y + 20, s.w - 390 - 470, 20 }; // the track
}

std::string Ui::replay_control_at(float x, float y, double &share) {
	for (const char *w : { "play", "speed", "next", "back" }) {
		if (Impl::replay_control(w).has(x, y)) {
			return w;
		}
	}
	const Rect t = Impl::replay_control("track");
	if (Rect{ t.x, t.y - 12, t.w, t.h + 24 }.has(x, y)) {
		share = std::clamp(static_cast<double>((x - t.x) / t.w), 0.0, 1.0);
		return "track";
	}
	return "";
}

auto Ui::Impl::keep_press(float x, float y, bool pressed) -> bool {
	if (keep_question.empty() && !(keep_release && !pressed)) {
		return false;
	}
	keep_release = false; // (the press that answered it: its release is the question's too)
	if (pressed && !down && !keep_question.empty()) {
		for (const bool keep : { true, false }) {
			if (keep_button(keep).has(x, y)) {
				keep_answer = keep ? "keep" : "discard";
				keep_question.clear();
				keep_release = true;
			}
		}
	}
	down = pressed;
	px = x;
	py = y;
	return true;
}

auto Ui::Impl::replays_press(float x, float y) -> bool {
	if (!catalogue.empty() && replays_button().has(x, y)) {
		menu_replays = !menu_replays;
		menu_settings = false; // (Stage 238)
		menu_packs = false; // (Stage 245)
		menu_models = false; // (Stage 1207)
		library_typing = false;
		return true;
	}
	if (!menu_replays) {
		return false;
	}
	return library_press(x, y); // (Stage 243: the replay library, ui_library.cpp)
}

auto Ui::Impl::paint_replays() -> void {
	paint_library(); // (Stage 243)
}

auto Ui::Impl::paint_keep() -> void {
	if (keep_question.empty()) {
		return;
	}
	rect_fill(Rect{ 0, 0, 1920, 1080 }, rgba(0, 0, 0, 120));
	const Rect c = keep_card();
	rect_fill(c, PANEL_FILL);
	outline(c, GUIDE, 2);
	float y = c.y + 50;
	for (const std::string &l : wrapped(keep_question, 70)) {
		text(c.x + 40, y, l, INK, 22);
		y += 30;
	}
	text(c.x + 40, y + 6, "kept on this machine alone; the replays are in the experiments' list", DIM, 15);
	button(keep_button(true), "Keep", false, 20);
	button(keep_button(false), "Discard", false, 20);
}

// (Stage 197) The host's optical pass compiling for its GPU (minutes, cold: Metal's cache seldom holds a source just
// changed): a card at the top while it does, over everything; the screen works meanwhile
auto Ui::Impl::paint_preparing() -> void {
	if (preparing_ready >= preparing_total) {
		return;
	}
	const Rect c{ 712, 6, 828, 62 }; // (the top bar's free stretch: between the speed's slider and the lights)
	rect_fill(c, PANEL_FILL);
	outline(c, GUIDE, 2);
	text(c.x + 20, c.y + 26, text_of("Preparing the optical pass for this GPU: %.0f", static_cast<double>(preparing_ready)) +
			text_of(" of %.0f passes compiled", static_cast<double>(preparing_total)), INK, 18);
	text(c.x + 20, c.y + 50, "the lab works meanwhile; what is still compiling shows roughly until it is done", DIM, 14);
}

auto Ui::Impl::paint_replay() -> void {
	if (!replaying) {
		return;
	}
	const Ui::ReplayBar &b = replay_bar;
	// the hand: a ring where the pointer was, filled while pressed
	if (b.hand_down) {
		circle(b.hand_x, b.hand_y, 11, GUIDE);
	} else {
		circle(b.hand_x, b.hand_y, 9, INK);
		circle(b.hand_x, b.hand_y, 6, BACKGROUND);
	}
	if (!b.controls) {
		return; // (Stage 250: one of two side by side, on their shared transport)
	}
	const Rect s = replay_strip();
	rect_fill(s, PANEL_FILL);
	outline(s, GRID, 1);
	button(replay_control("play"), b.playing ? "pause" : "play", b.playing, 18);
	button(replay_control("speed"), text_of("%.0fx", b.speed), false, 18);
	button(replay_control("next"), "next step", false, 17);
	button(replay_control("back"), "back to the lab", false, 18);
	const Rect t = replay_control("track");
	rect_fill(t, GRID);
	const float share = b.frames > 0 ? static_cast<float>(b.frame) / static_cast<float>(b.frames) : 0.0f;
	rect_fill(Rect{ t.x, t.y, t.w * share, t.h }, GUIDE);
	for (const int64_t c : b.chapters) { // (Stage 243) each chapter, a short tick
		const float at = b.frames > 0 ? t.x + t.w * static_cast<float>(c) / static_cast<float>(b.frames) : t.x;
		rect_fill(Rect{ at, t.y + t.h - 6, 1, 6 }, DIM);
	}
	for (const int64_t m : b.marks) {
		const float at = b.frames > 0 ? t.x + t.w * static_cast<float>(m) / static_cast<float>(b.frames) : t.x;
		rect_fill(Rect{ at - 1, t.y - 6, 2, t.h + 12 }, INK);
	}
	const auto minutes = [](double seconds) {
		const int whole = static_cast<int>(seconds);
		return text_of("%.0f:", static_cast<double>(whole / 60)) + (whole % 60 < 10 ? "0" : "") + text_of("%.0f", static_cast<double>(whole % 60));
	};
	text(t.x + t.w + 16, s.y + 36, minutes(b.seconds) + " / " + minutes(b.length), INK, 17);
	// (Stage 236, §13.12) the level replayed, and what it is to this game's catalogue
	const LevelView level = level_view();
	const std::string of = level.standing == LevelStanding::Free ? std::string() : " - " + level.title + ": " + level.said();
	if (b.difference.empty() && !b.next.empty()) {
		text(replay_control("next").x, s.y - 10, "next: " + b.next.substr(0, 40), DIM, 13);
	}
	text(t.x, s.y - 10, b.difference.empty() ? "replay: " + b.title + of : "the replay stopped: it differs from its record (" + b.difference.substr(0, 90) + ")", b.difference.empty() ? DIM : rgba(240, 90, 90), 14);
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
	ReplaySummary summary; // (Stage 243) its chapters, for "next step"
	std::string unread;
	if (summarize_journal(journal, summary, unread)) {
		for (const ReplayChapter &c : summary.chapters) {
			out->chapter_frames_.push_back(c.frame);
			out->chapter_words_.push_back(c.words);
		}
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
	from_checkpoint_ = !start;
	if (start) {
		at_ = n; // (its `open` held to the replaying screen's own)
		show_bar();
		return compare();
	}
	ui_->take_journal(); // (from a checkpoint: what follows it is held, not the screen's own beginning)
	at_ = n + 1;
	show_bar();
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
			if (!load_runs()) {
				++at_;
				return true;
			}
		} else {
			if (lab_line_[at_] != 0) {
				recorded_.emplace_back(at_, records_[at_]);
				if (kind == "mark" && !r.contains("by")) {
					ui_->mark_journal(); // (a host's)
				}
			} else if (kind == "in") {
				++inputs_; // (Stage 211)
				if (r.contains("p")) {
					const std::vector<double> p = r.at("p").get<std::vector<double>>();
					hand_x_ = static_cast<float>(p[0]);
					hand_y_ = static_cast<float>(p[1]);
					hand_down_ = p[2] != 0.0;
					ui_->pointer(hand_x_, hand_y_, hand_down_, static_cast<int>(p[3]));
				} else if (r.contains("k")) {
					const std::vector<double> k = r.at("k").get<std::vector<double>>();
					const auto key = static_cast<Ui::Key>(static_cast<int>(k[0]));
					// (Stage 1436) begun at a checkpoint, an undo or a redo that reaches past it: its screen's log does
					// not hold the lab, and the journal's own `open` record of it gives it (its save), as seek_by_saves does
					std::string placed_save;
					if ((key == Ui::KeyUndo || key == Ui::KeyRedo) && from_checkpoint_ && !ui_->can_undo(key == Ui::KeyUndo)) {
						const char *want = key == Ui::KeyUndo ? "undo" : "redo";
						for (size_t j = at_ + 1; j < records_.size() && placed_save.empty(); ++j) {
							const json o = json::parse(records_[j], nullptr, false);
							if (o.is_object() && o.value("r", std::string()) == "open") {
								if (o.value("why", std::string()) == want) {
									placed_save = o.at("save").get<std::string>();
								}
								break; // (the next lab placed is its, or none is)
							}
							if (o.is_object() && o.value("r", std::string()) == "in") {
								break; // (another input first: the undo placed nothing)
							}
						}
					}
					std::string why_not;
					if (placed_save.empty() || !ui_->undo_to(placed_save, key == Ui::KeyUndo, why_not)) {
						ui_->key(key, static_cast<uint32_t>(k[1]));
					}
				} else if (r.contains("z")) {
					const std::vector<double> z = r.at("z").get<std::vector<double>>();
					ui_->zoom(static_cast<float>(z[0]), static_cast<float>(z[1]), static_cast<float>(z[2]));
				} else if (r.contains("v")) {
					const std::vector<double> v = r.at("v").get<std::vector<double>>();
					ui_->pan(static_cast<float>(v[0]), static_cast<float>(v[1]));
				} else if (r.contains("o")) {
					ui_->reset_view();
				} else if (r.contains("w")) {
					ui_->whole_view(); // (Stage 290)
				} else if (r.contains("h")) {
					ui_->hand_rests(r.at("h").get<std::vector<double>>().at(0)); // (Stage 1326; "r" is the record's kind)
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

bool ScreenReplay::load_runs() {
	if (!runs_.empty()) {
		return true;
	}
	if (at_ >= records_.size() || lab_line_[at_] != 0 || records_[at_].find("\"r\":\"f\"") == std::string::npos) {
		return false;
	}
	const json r = json::parse(records_[at_]);
	for (const std::vector<double> s = r.at("s").get<std::vector<double>>(); runs_.size() * 3 + 2 < s.size();) {
		const size_t k = runs_.size() * 3;
		runs_.push_back(Run{ s[k], static_cast<int64_t>(s[k + 1]), static_cast<int64_t>(s[k + 2]) });
	}
	run_ = 0;
	in_run_ = 0;
	return !runs_.empty();
}

void ScreenReplay::show_bar() {
	Ui::ReplayBar b;
	b.frame = frame_;
	b.frames = frames_;
	b.seconds = seconds_;
	b.length = length_;
	b.speed = speed_;
	b.playing = playing_;
	b.marks = seekable_frames_;
	b.chapters = chapter_frames_;
	const auto next = std::upper_bound(chapter_frames_.begin(), chapter_frames_.end(), frame_);
	b.next = next == chapter_frames_.end() ? std::string() : chapter_words_[static_cast<size_t>(next - chapter_frames_.begin())];
	b.hand_x = hand_x_;
	b.hand_y = hand_y_;
	b.hand_down = hand_down_;
	b.title = title_;
	b.difference = difference_;
	b.controls = controls_;
	ui_->set_replay_bar(b);
}

void ScreenReplay::set_controls(bool on) {
	controls_ = on;
	show_bar();
}

void ScreenReplay::set_playing(bool on) {
	playing_ = on && !over() && difference_.empty();
	owed_ = 0.0;
	show_bar();
}

void ScreenReplay::watch(double seconds) {
	if (playing_) {
		// the recorded frames this frame's length holds at the speed (a frame's worth owed at most: a slow machine plays
		// slower, never skips), each record between them played as it comes
		owed_ = std::min(owed_ + seconds * speed_, std::max(seconds * speed_, 0.25));
		for (int n = 0; n < 4096 && !over() && difference_.empty(); ++n) {
			if (!load_runs()) {
				step(); // (not a frame: an input, a lab's record)
				continue;
			}
			if (owed_ < runs_[run_].seconds) {
				break;
			}
			owed_ -= runs_[run_].seconds;
			step();
		}
		if (over() || !difference_.empty()) {
			playing_ = false;
		}
	}
	show_bar();
}

void ScreenReplay::pointer(float x, float y, bool down) {
	const bool press = down && !pressed_;
	const bool release = !down && pressed_;
	pressed_ = down;
	double share = 0.0;
	const std::string what = Ui::replay_control_at(x, y, share);
	if (press && what == "play") {
		set_playing(!playing_);
	} else if (press && what == "speed") {
		speed_ = speed_ >= 32.0 ? 1.0 : speed_ * 2.0; // 1x, 2x, 4x ... 32x
		show_bar();
	} else if (press && what == "next") {
		next_chapter();
	} else if (press && what == "back") {
		back_ = true;
	} else if ((press || release) && what == "track") {
		const bool was = playing_;
		seek(static_cast<int64_t>(share * static_cast<double>(frames_)));
		set_playing(was);
	}
}

bool ScreenReplay::next_chapter() {
	const auto next = std::upper_bound(chapter_frames_.begin(), chapter_frames_.end(), frame_);
	if (next == chapter_frames_.end()) {
		return false;
	}
	const bool was = playing_;
	seek(*next);
	set_playing(was);
	return difference_.empty();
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
