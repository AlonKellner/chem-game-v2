// the experiments' menu, guidance (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"

namespace lab {

auto Ui::Impl::menu_filter() -> void {
	menu_shown.clear();
	std::vector<int> ranks(catalogue.size(), -1);
	for (int k = 0; k < static_cast<int>(catalogue.size()); ++k) {
		ranks[static_cast<size_t>(k)] = lab::search::rank(menu_query, catalogue[static_cast<size_t>(k)].words);
		if (ranks[static_cast<size_t>(k)] >= 0) {
			menu_shown.push_back(k);
		}
	}
	// (Stage 225) the nearest first: a word spelt as a keyword before one that starts it, lies within it or slips from it;
	// the catalogue's order among equals
	std::stable_sort(menu_shown.begin(), menu_shown.end(), [&](int a, int b) { return ranks[static_cast<size_t>(a)] < ranks[static_cast<size_t>(b)]; });
	menu_from = 0;
}

auto Ui::Impl::set_menu(bool open) -> void {
	menu = open;
	menu_replays = catalogue.empty(); // (Stage 200: it opens on the experiments; with none, on the replays)
	menu_query.clear();
	asking_student = -1; // (Stage 214)
	asking_group = false; // (Stage 229)
	menu_scrolling = false;
	menu_pan = 0.0f;
	menu_filter();
	if (open) {
		search_focus = 0; // (the keys are the list's field's while it is open)
		menu_from = std::clamp(shown_k - MENU_ROWS / 2, 0, menu_most_from());
	}
}

auto Ui::Impl::menu_row(int j) const -> std::optional<Rect> {
	const int row = j - std::clamp(menu_from, 0, menu_most_from());
	if (j < 0 || j >= static_cast<int>(menu_shown.size()) || row < 0 || row >= MENU_ROWS) {
		return std::nullopt;
	}
	const Rect r = menu_rect();
	return Rect{ r.x + 16, r.y + MENU_TOP + MENU_ROW * static_cast<float>(row), r.w - 16 - 28, MENU_ROW - 8 };
}

auto Ui::Impl::menu_thumb() const -> Rect {
	const Rect t = menu_track();
	const float share = static_cast<float>(MENU_ROWS) / static_cast<float>(std::max(static_cast<int>(menu_shown.size()), 1));
	const float h = std::fmax(t.h * std::fmin(share, 1.0f), 24.0f);
	const float at = menu_most_from() > 0 ? static_cast<float>(std::clamp(menu_from, 0, menu_most_from())) / static_cast<float>(menu_most_from()) : 0.0f;
	return Rect{ t.x, t.y + (t.h - h) * at, t.w, h };
}

auto Ui::Impl::menu_panned(float dy) -> void {
	menu_pan += dy;
	const int rows = static_cast<int>(menu_pan / MENU_ROW);
	menu_pan -= static_cast<float>(rows) * MENU_ROW;
	menu_scroll(-rows);
}

auto Ui::Impl::type_menu(Ui::Key key, uint32_t codepoint) -> bool {
	if (!menu) {
		return false;
	}
	if (asking_student >= 0) {
		// (Stage 214) the student's id, typed into the list's field: Enter opens the experiment as theirs
		if (key == Ui::KeyText && codepoint > 32 && codepoint < 127) {
			student_typed += student_typed.size() < 40 ? std::string(1, static_cast<char>(codepoint)) : std::string();
		} else if (key == Ui::KeyBackspace) {
			student_typed = student_typed.empty() ? student_typed : student_typed.substr(0, student_typed.size() - 1);
		} else if (key == Ui::KeyEscape) {
			asking_student = -1;
			asking_group = false;
		} else if (key == Ui::KeyEnter && !student_typed.empty()) {
			(asking_group ? group_id : student) = student_typed; // (Stage 229: the group's, then the student's)
			const int k = asking_student;
			asking_student = -1;
			asking_group = false;
			std::string why;
			if (!open_experiment(k, why) && asking_student < 0) { // (Stage 229: or it asks the student's next)
				message = why;
			}
		}
		return true;
	}
	if (menu_replays) {
		if (key == Ui::KeyEscape) {
			set_menu(false);
		}
		return true; // (Stage 200: the replays' list has no field)
	}
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (menu_query.size() < 40) {
			menu_query += static_cast<char>(codepoint);
			menu_filter();
		}
	} else if (key == Ui::KeyBackspace) {
		if (!menu_query.empty()) {
			menu_query.pop_back();
			menu_filter();
		}
	} else if (key == Ui::KeyEscape) {
		if (menu_query.empty()) {
			set_menu(false);
		} else {
			menu_query.clear();
			menu_filter();
		}
	} else if (key == Ui::KeyEnter) {
		if (!menu_shown.empty()) {
			std::string why;
			if (!open_experiment(menu_shown.front(), why) && asking_student < 0) {
				message = why;
			}
		}
	} else {
		return false;
	}
	return true;
}

auto Ui::Impl::open_experiment(int k, std::string &why) -> bool {
	const Experiment &e = catalogue[static_cast<size_t>(k)];
	if (!e.scene.empty()) {
		// a scene of the optics alone (Stage 47): shown in place of the lab, which waits where it was
		if (e.scene == "tubes") { // (Stage 96: glass tubing by the pass alone)
			shown_scene = std::make_unique<BentDemo>();
		} else {
			shown_scene = std::make_unique<PrismDemo>();
		}
		shown_k = k;
		set_menu(false);
		return true;
	}
	{
		// (Stage 214, GAME_SPEC §13.10) a per-student bench asks who first: the list's field becomes the student's;
		// (Stage 229) a per-group one asks the group's id first, then the student's
		Limits own;
		const json doc = json::parse(e.bench, nullptr, false);
		if (!doc.is_discarded() && limits_of(doc, own, why) && ((asks_group(own) && group_id.empty()) || (asks_student(own) && student.empty()))) {
			asking_student = menu ? k : -1;
			asking_group = asks_group(own) && group_id.empty();
			student_typed.clear();
			why = "\"" + e.title + "\" is played as " + (asking_group ? "a group: your group's id first" : "a student: your student id first");
			return false;
		}
	}
	// (Stage 148: on the tables of the lab it follows; Stage 214: as the student; Stage 229: as the group)
	std::unique_ptr<Lab> again = Lab::open(bench_as(e.bench, student, group_id), why, lab->tables());
	if (!again) {
		return false;
	}
	std::unique_ptr<Tutorial> t;
	if (!e.tutorial.empty()) {
		t = Tutorial::open(e.tutorial, again->view(), why);
		if (!t) {
			return false;
		}
	}
	bench = e.bench;
	begin(std::move(again), "choose");
	panel = false;
	pouring = false;
	valve_drag = -1;
	plunging = -1;
	slider_drag = false;
	hover = -1;
	tutorial = std::move(t);
	clear_report(); // (Stage 54: a new tutorial's report)
	tutorial_json = e.tutorial;
	shown_k = k;
	set_menu(false);
	shown_scene.reset();
	follow();
	return true;
}

auto Ui::Impl::shown_now() const -> int {
	if (shown_scene) {
		return shown_k;
	}
	const auto same = [](const std::string &a, const std::string &b) {
		if (a.empty() || b.empty()) {
			return a.empty() && b.empty();
		}
		const json x = json::parse(a, nullptr, false), y = json::parse(b, nullptr, false);
		return !x.is_discarded() && x == y;
	};
	for (int k = 0; k < static_cast<int>(catalogue.size()); ++k) {
		if (same(catalogue[static_cast<size_t>(k)].bench, bench) && same(catalogue[static_cast<size_t>(k)].tutorial, tutorial ? tutorial_json : std::string())) {
			return k;
		}
	}
	return -1;
}

auto Ui::Impl::menu_press(float x, float y) -> bool {
	if ((catalogue.empty() && journals_listed.empty()) || carrying || drag >= 0 || making >= 0) {
		return false; // with something in hand, a press is where it goes (Stage 200: the menu is there with experiments or replays)
	}
	if (menu_button().has(x, y)) {
		set_menu(!menu);
		return true;
	}
	if (!menu) {
		return false;
	}
	if (replays_press(x, y)) {
		return true; // (Stage 200)
	}
	const Rect t = menu_track();
	if (menu_most_from() > 0 && Rect{ t.x - 6, t.y, t.w + 12, t.h }.has(x, y)) {
		menu_scrolling = true; // its bar, held (Stage 78)
		menu_scroll_to(y);
		return true;
	}
	if (asking_student < 0 && author_new_button().has(x, y)) {
		std::string why;
		if (!author_open(empty_bench(), std::string(), why)) {
			message = why; // (Stage 220) a new bench authored
		}
		return true;
	}
	for (int j = 0; j < static_cast<int>(menu_shown.size()); ++j) {
		const std::optional<Rect> row = menu_row(j);
		if (row && !trust_data.simplifications.empty() && trust_button(*row).has(x, y)) {
			trust_asked(menu_shown[static_cast<size_t>(j)]); // (Stage 223)
			return true;
		}
		const Experiment &e = catalogue[static_cast<size_t>(menu_shown[static_cast<size_t>(j)])];
		if (row && e.scene.empty() && author_row_button(*row).has(x, y)) {
			// (Stage 220) its bench authored: the file as the catalogue gives it (an authored one's, kept under its name)
			std::string why;
			const json file = json::parse(e.bench, nullptr, false);
			if (file.is_discarded() || !author_open(file, e.yours ? e.id : std::string(), why, e.yours ? e.tutorial : std::string())) { // (Stage 234: its tutorial too)
				message = file.is_discarded() ? "its bench is not JSON" : why;
			}
			return true;
		}
		if (row && row->has(x, y)) {
			std::string why;
			if (!open_experiment(menu_shown[static_cast<size_t>(j)], why) && asking_student < 0) {
				message = why;
			}
			return true;
		}
	}
	if (!menu_rect().has(x, y)) {
		set_menu(false); // a press elsewhere closes it, and does nothing else
	}
	return true; // (on the panel, its field or between its rows: nothing)
}

// (Stage 223) an experiment's trust page, queued for the host as an export: in each document format the export panel
// has chosen (HTML where none is)
auto Ui::Impl::trust_asked(int k) -> bool {
	const Experiment &e = catalogue[static_cast<size_t>(k)];
	trust::Experiment x{ e.id, e.title, e.summary, e.bench, e.tutorial, e.scene, e.bench_path, e.tutorial_path };
	doc::Document d;
	std::string why;
	if (!trust::page(x, trust_data, lab.held->tables(), d, why)) {
		message = "its trust page: " + why;
		return false;
	}
	std::vector<std::string> formats;
	for (int f = 0; f < EXPORT_FORMAT_COUNT; ++f) {
		const std::string_view name = EXPORT_FORMATS[f];
		if (export_on[static_cast<size_t>(f)] && std::find(std::begin(doc::REPORT_FORMATS), std::end(doc::REPORT_FORMATS), name) != std::end(doc::REPORT_FORMATS)) {
			formats.emplace_back(name);
		}
	}
	if (formats.empty()) {
		formats.emplace_back("html");
	}
	asked_exports.clear();
	for (const std::string &f : formats) {
		asked_exports.push_back(exports::File{ "trust_" + e.id + "." + f, doc::written(d, f) });
	}
	message = "how far to trust \"" + e.title + "\": its page saved as " + std::to_string(asked_exports.size()) + (asked_exports.size() == 1 ? " file" : " files");
	return true;
}

auto Ui::Impl::paint_menu() -> void {
	if (catalogue.empty() && journals_listed.empty()) {
		return;
	}
	button(menu_button(), shown_k >= 0 ? "experiments: " + catalogue[static_cast<size_t>(shown_k)].id : std::string(catalogue.empty() ? "replays" : "experiments"), menu, 15);
	if (!menu) {
		return;
	}
	const Rect r = menu_rect();
	rect_fill(r, PANEL_FILL);
	outline(r, GRID, 1);
	if (!catalogue.empty()) {
		button(replays_button(), menu_replays ? "experiments" : text_of("replays (%.0f)", static_cast<double>(journals_listed.size())), false, 16); // (Stage 200)
	}
	if (menu_replays) {
		paint_replays();
		return;
	}
	text(r.x + 20, r.y + 34, "Experiments: one chosen opens its bench and its steps", INK, 20); // (Stage 220: shorter, for authoring's button)
	button(author_new_button(), "author a new bench", false, 16); // (Stage 220)
	// (Stage 55) progress: each done, and the next; (Stage 78) the next named over the list, wherever it is scrolled
	int lessons = 0, finished = 0;
	for (const Experiment &e : catalogue) {
		lessons += e.tutorial.empty() ? 0 : 1;
		finished += !e.tutorial.empty() && done.count(e.id) != 0 ? 1 : 0;
	}
	const int next = next_lesson();
	text(r.x + 20, r.y + 60,
		text_of("%.0f of %.0f with steps done", finished, lessons) + (next >= 0 ? "; next: " + catalogue[static_cast<size_t>(next)].title : std::string()), DIM, 15);
	// the search field (Stage 78), typed into while the list is open
	const Rect f = menu_field();
	rect_fill(f, BACKGROUND);
	outline(f, GUIDE, 2);
	if (asking_student >= 0) { // (Stage 214) the field is the student's id's
		outline(f, GUIDE, 3);
		const std::string &title = catalogue[static_cast<size_t>(asking_student)].title;
		if (asking_group) { // (Stage 229)
			text(f.x + 10, f.y + 24, "your group's id, then Enter (Escape: not now): " + student_typed + "_", INK, 16);
			text(r.x + 20, f.y - 8, "\"" + title + "\" is played as a group: every member has the same unknowns", GUIDE, 15);
		} else {
			text(f.x + 10, f.y + 24, "your student id, then Enter (Escape: not now): " + student_typed + "_", INK, 16);
			text(r.x + 20, f.y - 8, "\"" + title + "\" is played as you: its unknowns are " + (group_id.empty() ? "your own" : "your group's"), GUIDE, 15);
		}
	} else {
		text(f.x + 10, f.y + 24, menu_query.empty() ? "search: type a title's, a summary's or an id's words" : menu_query + "_", menu_query.empty() ? DIM : INK, 16);
	}
	const std::string count = text_of("%.0f of %.0f", static_cast<double>(menu_shown.size()), static_cast<double>(catalogue.size()));
	text(f.x + f.w - 90, f.y + 24, count, DIM, 15);
	if (menu_shown.empty()) {
		text(r.x + 24, r.y + MENU_TOP + 34, "no experiments match \"" + menu_query + "\" (Escape clears the search)", DIM, 18);
	}
	for (int j = 0; j < static_cast<int>(menu_shown.size()); ++j) {
		const std::optional<Rect> at = menu_row(j);
		if (!at) {
			continue; // (scrolled out of sight)
		}
		const int k = menu_shown[static_cast<size_t>(j)];
		const Experiment &e = catalogue[static_cast<size_t>(k)];
		const Rect row = *at;
		rect_fill(row, k == shown_k ? BUTTON_ON : BUTTON);
		text(row.x + 12, row.y + 26, e.title, INK, 19);
		if (const auto minutes = experiment_minutes.find(e.id); minutes != experiment_minutes.end()) {
			text(row.x + row.w - 470, row.y + 60, text_of("about %.0f min at a person's pace", minutes->second), DIM, 13); // (Stage 229)
		}
		if (!trust_data.simplifications.empty()) {
			button(trust_button(row), "how far to trust it", false, 14); // (Stage 223)
		}
		if (e.scene.empty()) {
			button(author_row_button(row), "author", false, 15); // (Stage 220) its bench authored
		}
		if (e.yours) {
			text(row.x + row.w - 270, row.y + 26, "yours", GUIDE, 16); // (Stage 220) one the player authored
		}
		if (done.count(e.id) != 0) {
			text(row.x + row.w - 64, row.y + 26, "done", GOOD, 16);
		} else if (k == next) {
			outline(row, GUIDE, 2);
			text(row.x + row.w - 64, row.y + 26, "next", GUIDE, 16);
		}
		float y = row.y + 48;
		for (const std::string &l : wrapped(e.summary, 112)) {
			text(row.x + 12, y, l, DIM, 14);
			y += 18;
			if (y > row.y + row.h - 4) {
				break;
			}
		}
	}
	if (menu_most_from() > 0) {
		rect_fill(menu_track(), GRID);
		rect_fill(menu_thumb(), menu_scrolling ? INK : DIM);
	}
}

auto Ui::Impl::asks_click(const std::string &what) const -> bool {
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (!g.drag && (g.what == what || (what.back() == '@' && g.what.rfind(what, 0) == 0))) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::asks_drag(int index) const -> bool {
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (g.drag && g.what == "item:" + id(index)) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::guided_commit(const json &command) -> bool {
	if (!guided() || tutorial->gestures().empty() || tutorial->gestures().back().what != "edit:set") {
		return true;
	}
	std::string why;
	std::unique_ptr<Lab> copy = lab->copy(); // (Stage 148; Stage 188: a copy, not a save's text)
	if (!copy->command(command.dump(), why)) {
		return true; // refused by the lab itself: it says why
	}
	TutorialScreen after = screen_now();
	after.edit = TutorialEdit{}; // set, the editor closes
	std::string missing;
	if (tutorial->would_pass(copy->view(), after, missing)) {
		return true;
	}
	message = "Not that: the tutorial asks for " + missing + ". " + tutorial->view().text;
	return false;
}

auto Ui::Impl::allowed_text(const std::string &text) -> bool {
	if (!guided()) {
		return true;
	}
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (!g.type.empty() && g.type.rfind(text, 0) == 0) {
			return true;
		}
	}
	message = "Not that: the tutorial asks you to type what its step says. " + tutorial->view().text;
	return false;
}

auto Ui::Impl::guided_drop(int index, int target, float x, float y) -> bool {
	if (!guided()) {
		return true;
	}
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (!g.drag || g.what != "item:" + id(index)) {
			continue;
		}
		const std::string &where = g.to;
		if ((where.rfind("item:", 0) == 0 && target >= 0 && id(target) == where.substr(5)) || (where.rfind("square:", 0) == 0 && target < 0 && BENCH.has(x, y)) ||
				(where == "outbox" && OUTBOX.has(x, y)) || (where.rfind("slot:", 0) == 0 && slot_at(x, y) == std::atoi(where.c_str() + 5)) || (where == "cabinet" && CABINET.has(x, y))) {
			return true;
		}
	}
	return not_now();
}

} // namespace lab
