// Undo and redo (Stage 1436, GAME_SPEC §13.1 "Undo", docs/TDD_1436_UNDO_REDO.md; the user, 2026-12-25: "ctrl-z jump to
// last action, which goes back in the action sequence, not really time"). The log of the lab as it stood before each
// action (Lab::copy, Stage 188), placed again by Ctrl+Z and the action's own lab by Ctrl+Shift+Z; a new action drops what
// could be redone. Restored by copy, journaled by its save (Journal::opened, why "undo" or "redo": D2 and D9 keep the
// lab's replay exact). Chem-progress (`done`) and the screen's own notes are never touched: a solve is kept.
#include "ui_impl.hpp"

#include <algorithm>
#include <map>

namespace lab {

auto Ui::Impl::undo_now(std::string what) const -> UndoEntry {
	UndoEntry e;
	e.lab = lab->copy();
	e.speed = speed;
	e.paused = paused;
	if (journal) {
		e.procedure = journal->procedure(); // (Stage 205: the report's procedure then)
	}
	e.what = std::move(what);
	return e;
}

auto Ui::Impl::undo_push(UndoEntry entry) -> void {
	undo_log.push_back(std::move(entry));
	if (undo_log.size() > UNDO_MOST) {
		undo_log.erase(undo_log.begin()); // (one more: the oldest goes)
	}
	gesture_logged = gesture_n;
	entry_gesture = gesture_n;
	redo_parked = std::move(redo_log); // a new action: what could be redone goes (kept until the gesture stands)
	redo_log.clear();
}

auto Ui::Impl::undo_opens() const -> bool {
	return gesture_n != 0 && gesture_logged != gesture_n;
}

auto Ui::Impl::undo_mark(const std::string &what) -> void {
	if (undo_opens()) {
		undo_push(undo_now(what));
	}
}

auto Ui::Impl::undo_named(const json &command) -> void {
	if (undo_log.empty() || entry_gesture != gesture_n) {
		return;
	}
	UndoEntry &e = undo_log.back();
	if (e.what.empty()) {
		e.what = undo_words(command);
	}
	for (const char *key : { "item", "from", "vessel" }) {
		if (command.contains(key) && command.at(key).is_string()) {
			const std::string named = command.at(key).get<std::string>();
			if (std::find(e.items.begin(), e.items.end(), named) == e.items.end()) {
				e.items.push_back(named);
			}
		}
	}
}

auto Ui::Impl::undo_rolled_back() -> void {
	if (undo_log.empty() || entry_gesture != gesture_n) {
		return;
	}
	undo_log.pop_back(); // (Stage 188's rollback: the gesture changed nothing, no action)
	redo_log = std::move(redo_parked);
	redo_parked.clear();
	entry_gesture = 0;
}

auto Ui::Impl::undo_clear() -> void {
	undo_log.clear();
	redo_log.clear();
	redo_parked.clear();
	gesture_logged = gesture_n; // (the gesture that opened the bench opens no entry of it)
	entry_gesture = 0;
}

// What an action was, in the player's words: its first command's verb and the items it names, each as it is said
// ("the pour of acid into cup a"); a secret vessel is named by its id, as its label shows it
auto Ui::Impl::undo_words(const json &command) const -> std::string {
	const auto named = [&](const char *key) -> std::string {
		if (!command.contains(key) || !command.at(key).is_string()) {
			return {};
		}
		const std::string id_of = command.at(key).get<std::string>();
		const int at = item_index(id_of);
		if (at >= 0) {
			return plain_name(at);
		}
		std::string said = id_of;
		std::replace(said.begin(), said.end(), '_', ' ');
		return said;
	};
	const std::string verb = command.value("do", std::string());
	std::string words = "the " + (verb.empty() ? std::string("action") : verb);
	for (const char *key : { "item", "from", "vessel", "supply" }) {
		if (const std::string n = named(key); !n.empty()) {
			words += " of " + n;
			break;
		}
	}
	if (const std::string n = named("to"); !n.empty()) {
		words += " into " + n;
	}
	std::replace(words.begin(), words.end(), '_', ' ');
	return words;
}

namespace {

// (Stage 1436, SM1) the screen's eases of a vessel, rebased by the lab's clock going back `back_by` ticks: an undo places
// the same bench (the same ids), so what each vessel gains or loses at once is drawn by the eases it already has (liquid
// by Stage 764's arrival, solids by Stage 720's tip, colour by Stage 764's tint), not a run begun again (note_flows)
template <class Flows> void rebase_flows(Flows &flows, int64_t back_by) {
	const double back_s = seconds_of_ticks(back_by);
	for (auto &[name, f] : flows) {
		f.ticks = f.ticks >= 0 ? f.ticks - back_by : f.ticks;
		for (auto &c : f.changes) {
			c.at.ticks -= back_by;
		}
		f.tint.at.ticks -= back_by;
		for (auto &h : f.heaped) {
			h.at.ticks -= back_by;
		}
		for (auto &p : f.plumes) {
			p.at -= back_s;
		}
		f.across_since = f.across_since >= 0.0 ? f.across_since - back_s : f.across_since;
	}
}

} // namespace

auto Ui::Impl::undo_step(bool back) -> void {
	gesture_logged = gesture_n; // (what the frames after it command is no action of the player's)
	entry_gesture = 0;
	redo_parked.clear();
	if (guided()) {
		not_now(); // (as Stage 34's undo: a strict tutorial's step asks for neither)
		return;
	}
	std::vector<UndoEntry> &off = back ? undo_log : redo_log;
	std::vector<UndoEntry> &onto = back ? redo_log : undo_log;
	if (off.empty()) {
		message = back ? "Nothing to undo." : "Nothing to redo.";
		return;
	}
	// a hand at work first does what Escape does: what is in hand goes back, a pour stops (nothing refused)
	stop_pouring(false);
	carrying = putting_down = hand_held = panel = false;
	drag = draining = -1;
	UndoEntry e = std::move(off.back());
	off.pop_back();
	UndoEntry now = undo_now(e.what); // the lab as it stands: the way back
	now.items = e.items;
	onto.push_back(std::move(now));
	if (onto.size() > UNDO_MOST) {
		onto.erase(onto.begin());
	}
	// (SM1) where each item on the bench is drawn now: one that stands elsewhere after it glides there from here, by the
	// way a put-down settles (landings, as an instrument moved under what is on it does: Stage 557)
	std::map<std::string, Rect> drawn_was;
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const std::string &place = view.items[static_cast<size_t>(i)].place;
		if (place == "bench" || place == "on" || place == "under" || place == "in") {
			drawn_was[id(i)] = landed(i, rect(i));
		}
	}
	const int64_t back_by = lab->ticks() - e.lab->ticks(); // (a redo's goes forward: under nought)
	rebase_flows(flowing, back_by);
	rebase_flows(other_face.flowing, back_by);
	lab.place(e.lab->copy(), back ? "undo" : "redo"); // (the journal writes its save: the lab's replay loads it)
	if (journal) {
		journal->set_procedure(std::move(e.procedure)); // (the report's procedure leaves out what was undone)
	}
	speed = e.speed; // (the clock wound back with the lab, its settings as they were: q1555)
	paused = e.paused;
	owed = 0.0;
	refresh();
	for (int i = 0; i < supply_base && i < static_cast<int>(view.items.size()); ++i) {
		const auto was = drawn_was.find(id(i));
		const std::string &place = view.items[static_cast<size_t>(i)].place;
		const bool stands = place == "bench" || place == "on" || place == "under" || place == "in";
		if (was != drawn_was.end() && stands && (was->second.x != rect(i).x || was->second.y != rect(i).y)) {
			landings[id(i)] = Landing{ was->second, clock, 0.0, false, {} };
		}
	}
	int chosen = -1; // the action's items chosen, as Stage 34's undo chose what came back
	for (const std::string &one : e.items) {
		if (const int at = item_index(one); at >= 0 && chosen < 0) {
			chosen = at;
		}
	}
	choose_only(chosen);
	message = (back ? "Undone: " : "Redone: ") + (e.what.empty() ? std::string("the last action") : e.what) + ".";
}

// (Stage 1436) a screen placed where another stood (SmoothScreen) keeps its log: the labs are shared, never changed
struct Ui::UndoKept {
	std::vector<Impl::UndoEntry> undo, redo;
	uint64_t gesture_n = 0, gesture_logged = 0, entry_gesture = 0;
};

std::shared_ptr<const Ui::UndoKept> Ui::undo_kept() const {
	impl_->collect();
	auto kept = std::make_shared<UndoKept>();
	kept->undo = impl_->undo_log;
	kept->redo = impl_->redo_log;
	kept->gesture_n = impl_->gesture_n;
	kept->gesture_logged = impl_->gesture_logged;
	kept->entry_gesture = impl_->entry_gesture;
	return kept;
}

void Ui::set_undo_kept(const UndoKept *kept) {
	impl_->collect();
	Impl &m = *impl_;
	m.undo_clear();
	if (kept != nullptr) {
		m.undo_log = kept->undo;
		m.redo_log = kept->redo;
		m.gesture_n = kept->gesture_n;
		m.gesture_logged = kept->gesture_logged;
		m.entry_gesture = kept->entry_gesture;
	}
}

bool Ui::can_undo(bool back) const {
	impl_->collect();
	return !(back ? impl_->undo_log : impl_->redo_log).empty();
}

bool Ui::undo_to(std::string_view save, bool back, std::string &why) {
	Impl &m = *impl_;
	m.collect();
	std::shared_ptr<const Lab> placed = Lab::load(std::string(save), why, m.lab->tables());
	if (!placed) {
		return false;
	}
	m.recorded("k", { static_cast<double>(back ? KeyUndo : KeyRedo), 0.0 }); // (as the key: a replay of this replay does it again)
	Impl::UndoEntry e;
	e.lab = std::move(placed);
	e.speed = m.speed;
	e.paused = m.paused;
	if (m.journal) {
		e.procedure = m.journal->procedure();
	}
	e.what = "the last action";
	(back ? m.undo_log : m.redo_log).push_back(std::move(e));
	m.undo_step(back);
	m.follow();
	return true;
}

// (Stage 1436, §18 UD1) an undo followed by a redo gives the lab as it was before the undo: its digest and its save
std::string check_u1(const Lab &before_undo, const Lab &after_redo) {
	if (before_undo.digest() != after_redo.digest()) {
		return "UD1: an undo and its redo gave another digest (" + after_redo.digest() + ", where it was " + before_undo.digest() + ")";
	}
	if (before_undo.save() != after_redo.save()) {
		return "UD1: an undo and its redo gave another save";
	}
	return {};
}

} // namespace lab
