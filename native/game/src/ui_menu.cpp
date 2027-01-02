// the experiments' menu, guidance (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"

namespace lab {

namespace {

// (Stage 1855, §13.7) a text of the list cut to `width` pixels as the font measures it, "…" where anything of it is left out
std::string cut_to(const std::string &s, float width, float size) {
	if (typeset::width(s, size) <= width) {
		return s;
	}
	std::string cut = s;
	while (!cut.empty() && typeset::width(cut + "…", size) > width) {
		typeset::drop_last(cut);
	}
	while (!cut.empty() && (cut.back() == ' ' || cut.back() == ',')) {
		cut.pop_back();
	}
	return cut + "…";
}

// (Stage 1855) as many of s's words, from byte `at` on, as `width` pixels hold (one word at least); `at` is moved past them
std::string line_of(const std::string &s, size_t &at, float width, float size) {
	std::string line;
	while (at < s.size()) {
		const size_t end = std::min(s.find(' ', at), s.size());
		const std::string longer = (line.empty() ? std::string() : line + " ") + s.substr(at, end - at);
		if (!line.empty() && typeset::width(longer, size) > width) {
			break;
		}
		line = longer;
		at = std::min(end + 1, s.size());
	}
	return line;
}

} // namespace

auto Ui::Impl::menu_filter() -> void {
	menu_shown.clear();
	std::vector<std::pair<int, int>> ranks(catalogue.size(), { -1, 0 });
	for (int k = 0; k < static_cast<int>(catalogue.size()); ++k) {
		if (catalogue[static_cast<size_t>(k)].puzzle != menu_puzzles) {
			continue; // (Stage 1180) the puzzles in their own list, the experiments in theirs
		}
		const Experiment &e = catalogue[static_cast<size_t>(k)];
		std::vector<std::string> all = e.words; // (Stage 1860) "pipette chalk": each word of the query by its title's or its bench's
		all.insert(all.end(), e.holds.begin(), e.holds.end());
		// as near, one that says it itself goes before one that has it on its bench
		ranks[static_cast<size_t>(k)] = { lab::search::rank(menu_query, all), lab::search::rank(menu_query, e.words) >= 0 ? 0 : 1 };
		if (ranks[static_cast<size_t>(k)].first >= 0) {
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
	menu_settings = false; // (Stage 238)
	settings_naming = false;
	menu_packs = false; // (Stage 245)
	pack_naming = false;
	menu_models = false; // (Stage 1207)
	menu_query.clear();
	menu_scrolling = false;
	menu_pan = 0.0f;
	// (Stage 1180) it opens on the list of what is shown: a puzzle's, the puzzles'
	menu_puzzles = shown_k >= 0 && shown_k < static_cast<int>(catalogue.size()) && catalogue[static_cast<size_t>(shown_k)].puzzle;
	menu_filter();
	if (open) {
		search_focus = 0; // (the keys are the list's field's while it is open)
		const auto at = std::find(menu_shown.begin(), menu_shown.end(), shown_k); // (Stage 1180: its row in its own list)
		menu_from = std::clamp((at == menu_shown.end() ? 0 : static_cast<int>(at - menu_shown.begin())) - MENU_ROWS / 2, 0, menu_most_from());
	}
}

// (Stage 1180, GAME_SPEC §13.7 Puzzles) the next puzzle: the first in the journey's order not solved (all open: it is
// marked, not the only one)
auto Ui::Impl::next_puzzle() const -> int {
	for (size_t k = 0; k < catalogue.size(); ++k) {
		if (catalogue[k].puzzle && done.count(catalogue[k].id) == 0) {
			return static_cast<int>(k);
		}
	}
	return -1;
}

// (Stage 1435, §13.7 "In sequence") the puzzle before or after k in the journey's order
auto Ui::Impl::puzzle_beside(int k, int step) const -> int {
	for (int j = k + step; j >= 0 && j < static_cast<int>(catalogue.size()); j += step) {
		if (catalogue[static_cast<size_t>(j)].puzzle) {
			return j;
		}
	}
	return -1;
}

// open: out of sequence, solved, the first, after a solved one, or no later than the one the player was let in up to
auto Ui::Impl::puzzle_lock(int k) const -> std::string {
	if (!puzzles_in_order || k < 0 || k >= static_cast<int>(catalogue.size()) || !catalogue[static_cast<size_t>(k)].puzzle || done.count(catalogue[static_cast<size_t>(k)].id) != 0) {
		return {};
	}
	const int before = puzzle_beside(k, -1);
	if (before < 0 || done.count(catalogue[static_cast<size_t>(before)].id) != 0) {
		return {};
	}
	for (int j = k; j >= 0 && !sequence_reached.empty(); j = puzzle_beside(j, 1)) {
		if (catalogue[static_cast<size_t>(j)].id == sequence_reached) {
			return {};
		}
	}
	return "locked: solve " + catalogue[static_cast<size_t>(before)].title + " first";
}

auto Ui::Impl::open_in_order(int k, std::string &why) -> bool {
	if (const std::string lock = puzzle_lock(k); !lock.empty()) {
		why = catalogue[static_cast<size_t>(k)].title + " is " + lock;
		return false;
	}
	if (!open_experiment(k, why)) {
		return false;
	}
	if (puzzles_in_order && catalogue[static_cast<size_t>(k)].puzzle) {
		speak_puzzle(k); // (Stage 1435) said once, as it opens
	}
	return true;
}

auto Ui::Impl::section_of(const std::string &id) const -> const SectionView * {
	const auto s = std::find_if(sections.begin(), sections.end(), [&](const SectionView &v) { return v.id == id; });
	return s == sections.end() ? nullptr : &*s;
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
	if (menu_models) { // (Stage 1207: the models' panel has no field)
		if (key == Ui::KeyEscape) {
			menu_models = false;
		}
		return true;
	}
	if (type_packs(key, codepoint)) {
		return true; // (Stage 245)
	}
	if (type_settings(key, codepoint)) {
		return true; // (Stage 238)
	}
	if (type_library(key, codepoint)) {
		return true; // (Stage 243: the library's filter)
	}
	if (menu_replays) {
		if (key == Ui::KeyEscape) {
			set_menu(false);
		}
		return true; // (Stage 200: the replays' list has no field)
	}
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (kb_shown) {
			kb_focus = "experiments:search"; // (Stage 1860) the keys' focus goes where the letters do: on a tab or a row, the next space pressed it
		}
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
			if (!open_experiment(menu_shown.front(), why)) {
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
	// (Stage 148: on the tables of the lab it follows)
	std::unique_ptr<Lab> again = Lab::open(e.bench, why, lab->tables());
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
	pressing_button = -1; // (Stage 608)
	slider_drag = false;
	wiring = sensing = draining = -1; // (Stage 278: a line in hand too)
	line_in_hand = false;
	hover = -1;
	tutorial = std::move(t);
	clear_report(); // (Stage 54: a new tutorial's report)
	tutorial_json = e.tutorial;
	shown_k = k;
	summary_of.clear(); // (Stage 1171) another bench: the card let go, a question not answered forgotten
	for (auto &[puzzle, walk] : walk_seen) {
		walk = walk == Walk::Asked ? Walk::Shut : walk;
	}
	set_menu(false);
	shown_scene.reset();
	follow();
	// (Stage 1225, MODELS.md §6) a level made with another model: said on the top bar as a model chosen is, and it opens
	if (const std::string said = level_model_warning(e.bench, model_of(lab->tables())); !said.empty()) {
		model_said = said;
		model_said_at = a11y_clock;
	}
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
	if (models_press(x, y)) {
		return true; // (Stage 1207)
	}
	if (packs_press(x, y)) {
		return true; // (Stage 245)
	}
	if (settings_press(x, y)) {
		menu_packs = false;
		menu_models = false; // (Stage 1207)
		return true; // (Stage 238)
	}
	if (replays_press(x, y)) {
		return true; // (Stage 200)
	}
	if (!puzzles.empty() && !menu_models && puzzles_button().has(x, y)) { // (Stage 1207: not under the models' panel)
		menu_puzzles = !menu_puzzles; // (Stage 1180) the puzzles' own list, or the experiments'
		menu_query.clear();
		menu_filter();
		return true;
	}
	if (menu_puzzles && !menu_models && !menu_packs && !menu_settings && !menu_replays && order_button().has(x, y)) {
		puzzles_in_order = !puzzles_in_order; // (Stage 1435) the puzzles in sequence, or all open
		return true;
	}
	const Rect t = menu_track();
	if (menu_most_from() > 0 && Rect{ t.x - 6, t.y, t.w + 12, t.h }.has(x, y)) {
		menu_scrolling = true; // its bar, held (Stage 78)
		menu_scroll_to(y);
		return true;
	}
	if (author_new_button().has(x, y)) {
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
		if (const std::optional<Rect> b = summary_row_button(j); b && b->has(x, y)) {
			summary_of = e.section; // (Stage 1171) its section's summary again
			summary_more = false;
			set_menu(false);
			return true;
		}
		if (row && e.scene.empty() && author_row_button(*row).has(x, y)) {
			// (Stage 220) its bench authored: the file as the catalogue gives it (an authored one's, kept under its name)
			std::string why;
			const json file = json::parse(e.bench, nullptr, false);
			if (file.is_discarded() || !author_open(file, e.yours ? e.id : std::string(), why, e.tutorial)) { // (Stage 234: its tutorial too; Stage 236: a published level's, its copy's)
				message = file.is_discarded() ? "its bench is not JSON" : why;
			} else {
				author.from = author_from(e); // (Stage 236)
			}
			return true;
		}
		if (row && row->has(x, y)) {
			std::string why;
			if (!open_in_order(menu_shown[static_cast<size_t>(j)], why)) { // (Stage 1435: a locked puzzle says why)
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
	button(menu_button(), shown_k >= 0 ? "experiments: " + catalogue[static_cast<size_t>(shown_k)].id : std::string(catalogue.empty() ? "replays" : "experiments"), menu,
			shown_k >= 0 && catalogue[static_cast<size_t>(shown_k)].id.size() > 18 ? 12.0f : 15.0f); // (Stage 546: a long id smaller, within its button)
	paint_model_named(); // (Stage 1207)
	if (!menu) {
		return;
	}
	const Rect r = menu_rect();
	rect_fill(r, PANEL_FILL);
	outline(r, GRID, 1);
	if (!catalogue.empty()) {
		button(replays_button(), menu_replays ? "experiments" : text_of("replays (%.0f)", static_cast<double>(journals_listed.size())), false, 16); // (Stage 200)
	}
	button(settings_button(), menu_settings ? "back to the list" : "settings", menu_settings, 16); // (Stage 238)
	button(packs_button(), menu_packs ? "the list" : text_of("packs (%.0f)", static_cast<double>(packed.size())), menu_packs, 16); // (Stage 245)
	button(models_button(), menu_models ? "list" : "models", menu_models, 14); // (Stage 1207)
	if (menu_models) {
		paint_models();
		return;
	}
	if (menu_packs) {
		paint_packs();
		return;
	}
	if (menu_settings) {
		paint_settings();
		return;
	}
	if (menu_replays) {
		paint_replays();
		return;
	}
	if (puzzles.empty()) {
		text(r.x + 20, r.y + 34, "Experiments", INK, 20); // (Stage 220: shorter, for authoring's button; Stage 238: for the settings')
	} else {
		// (Stage 1180) where the title was: the puzzles' own list, or back to the experiments'
		button(puzzles_button(), menu_puzzles ? "experiments" : text_of("puzzles (%.0f)", static_cast<double>(puzzles.size())), menu_puzzles, 16);
	}
	button(author_new_button(), "author a new bench", false, 16); // (Stage 220)
	// (Stage 55) progress: each done, and the next; (Stage 78) the next named over the list, wherever it is scrolled
	int lessons = 0, finished = 0;
	for (const Experiment &e : catalogue) {
		const bool lesson = !e.puzzle && !e.tutorial.empty(); // (Stage 1171: the puzzles are counted apart)
		lessons += lesson ? 1 : 0;
		finished += lesson && done.count(e.id) != 0 ? 1 : 0;
	}
	const int next = menu_puzzles ? next_puzzle() : next_lesson();
	if (menu_puzzles) { // (Stage 1180) the puzzles solved, and the next
		const int solved = static_cast<int>(std::count_if(puzzles.begin(), puzzles.end(), [&](const Experiment &e) { return done.count(e.id) != 0; }));
		text(r.x + 20, r.y + 70,
			text_of("Puzzles: %.0f of %.0f solved", solved, static_cast<double>(puzzles.size())) + (next >= 0 ? "; next: " + catalogue[static_cast<size_t>(next)].title : std::string()), DIM, 15);
		button(order_button(), puzzles_in_order ? "in order: on" : "in order: off", puzzles_in_order, 15); // (Stage 1435)
	} else {
		text(r.x + 20, r.y + 70,
			text_of("%.0f of %.0f with steps done", finished, lessons) + (next >= 0 ? "; next: " + catalogue[static_cast<size_t>(next)].title : std::string()), DIM, 15);
	}
	// the search field (Stage 78), typed into while the list is open
	const Rect f = menu_field();
	rect_fill(f, BACKGROUND);
	outline(f, GUIDE, 2);
	text(f.x + 10, f.y + 22, menu_query.empty() ? (menu_puzzles ? "search: a title, or what is on the bench: a pipette, saltpetre, a balance" : "search: type a title's, a summary's or an id's words") : menu_query + "_", menu_query.empty() ? DIM : INK, 16);
	const auto listed = static_cast<double>(menu_puzzles ? puzzles.size() : catalogue.size() - puzzles.size()); // (Stage 1180: its own list's)
	const std::string count = text_of("%.0f of %.0f", static_cast<double>(menu_shown.size()), listed);
	text(f.x + f.w - 90, f.y + 22, count, DIM, 15);
	if (menu_shown.empty()) {
		text(r.x + 24, r.y + MENU_TOP + 34, (menu_puzzles ? "no puzzle has \"" : "no experiments match \"") + menu_query + "\" (Escape clears the search)", DIM, 18);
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
		// (Stage 1855) its title on the first line, left of its buttons; under them the summary's first line, the row wide; on the
		// second the summary goes on, left of the row's note (its minutes, or its section)
		text(row.x + 12, row.y + 26, cut_to(e.title, row.w - 470 - 24, 19), INK, 19);
		const float left = row.x + 12;
		const std::optional<Rect> more = summary_row_button(j);
		float right = more ? more->x - 12 : row.x + row.w - 12;
		const auto noted = [&](const std::string &s) { // (the row's note at its right end; what is left of the line is the summary's)
			const std::string note = cut_to(s, (right - left) / 2, 13);
			right -= static_cast<float>(typeset::width(note, 13));
			text(right, row.y + 69, note, DIM, 13);
			right -= 24;
		};
		const float whole = right;
		if (const auto minutes = experiment_minutes.find(e.id); minutes != experiment_minutes.end()) {
			noted(text_of("about %.0f min at a person's pace", minutes->second)); // (Stage 229: told next after the title)
		}
		if (!trust_data.simplifications.empty()) {
			button(trust_button(row), "how far to trust it", false, 14); // (Stage 223)
		}
		if (e.scene.empty()) {
			// (Stage 220) its bench authored; (Stage 236, §13.12) a published level's as a copy, another challenge
			button(author_row_button(row), e.yours ? "edit" : "edit a copy", false, e.yours ? 15 : 13);
		}
		if (e.yours) {
			text(row.x + row.w - 270, row.y + 26, "yours", GUIDE, 16); // (Stage 220) one the player authored
		} else if (!e.pack.empty()) {
			text(row.x + row.w - 270, row.y + 26, cut_to("pack: " + e.pack, 92, 14), GUIDE, 14); // (Stage 245)
		}
		if (e.puzzle) {
			// (Stage 1180) its kind, and its section's title (its lesson)
			static const std::map<std::string, std::string> KIND{ { "I", "introduction" }, { "R", "riddle" }, { "T", "test" }, { "S", "show-off" } };
			const auto kind = KIND.find(e.kind);
			text(row.x + row.w - 270, row.y + 26, kind == KIND.end() ? e.kind : kind->second, GUIDE, 15); // (where "yours" is)
			const SectionView *s = section_of(e.section);
			if (s && experiment_minutes.count(e.id) == 0) { // (where its minutes are)
				noted(s->title);
			}
		}
		if (e.puzzle && done.count(e.id) != 0) {
			text(row.x + row.w - 72, row.y + 26, "solved", DIM, 15); // (Stage 1180) a quiet mark: open still
		} else if (e.puzzle && !puzzle_lock(k).empty()) {
			text(row.x + row.w - 72, row.y + 26, "locked", DIM, 15); // (Stage 1435) in sequence: not yet
		} else if (done.count(e.id) != 0) {
			text(row.x + row.w - 64, row.y + 26, "done", GOOD, 16);
		} else if (k == next) {
			outline(row, GUIDE, 2);
			text(row.x + row.w - 64, row.y + 26, "next", GUIDE, 16);
		}
		if (more) {
			button(*more, "summary", false, 14); // (Stage 1171)
		}
		size_t at_word = 0;
		text(left, row.y + 51, cut_to(line_of(e.summary, at_word, whole - left, 14), whole - left, 14), DIM, 14);
		if (at_word < e.summary.size()) {
			text(left, row.y + 69, cut_to(e.summary.substr(at_word), right - left, 14), DIM, 14);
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
	message = "Not that: the tutorial asks for " + missing + ". " + tutorial->view().left; // (Stage 1363) what is left of it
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
	message = "Not that: the tutorial asks you to type what its step says. " + tutorial->view().left;
	return false;
}

auto Ui::Impl::guided_drop(int index, int target, float x, float y) -> bool {
	if (!guided()) {
		return true;
	}
	if (shaking.asked && target < 0 && BENCH.has(x, y)) {
		return true; // (Stage 560) what a step asked to be shaken by hand, put down again
	}
	// (Stage 1803) what the hand HOLDS lands where the step itself asked it to, even once that step's check has fallen
	// due. Lifting the dish out of the oven is the case: "out of the oven" is done the moment the hand takes it, which
	// leaves the step waiting for the lab and drops its gestures -- and the release was answered "Not now: wait for the
	// lab", a hand frozen over the bench holding a hot dish (yield, step 22, and six other experiments). The step's own
	// gestures are still its own while it waits (step_gestures, Stage 560); a gesture the step never asked for is
	// refused exactly as before (Stage 689).
	const bool in_hand = index >= 0 && index < static_cast<int>(view.items.size()) && view.items[static_cast<size_t>(index)].in_hand;
	for (const TutorialGesture &g : in_hand ? tutorial->step_gestures() : tutorial->gestures()) {
		if (!g.drag || g.what != "item:" + id(index)) {
			continue;
		}
		const std::string &where = g.to;
		if ((where.rfind("item:", 0) == 0 && target >= 0 && id(target) == where.substr(5)) || (target >= 0 && where.rfind("depth:" + id(target) + ":", 0) == 0) || (where.rfind("square:", 0) == 0 && target < 0 && BENCH.has(x, y)) ||
				(where == "outbox" && OUTBOX.has(x, y)) || (where.rfind("slot:", 0) == 0 && slot_at(x, y) == std::atoi(where.c_str() + 5)) || (where == "cabinet" && CABINET.has(x, y))) {
			return true;
		}
	}
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (g.drag && g.what == "item:" + id(index) && g.to.rfind("square:", 0) == 0 && target >= 0) {
			return not_free(target);
		}
	}
	return (target < 0 && BENCH.has(x, y) && may_clear()) || not_now(); // (Stage 689: set aside, where it was in the way)
}

// ---- what is in the way (Stage 689, GAME_SPEC §13.2)

bool Ui::Impl::frees(const std::string &what) {
	const std::string_view w(what);
	if (w.starts_with("tubing:")) {
		return w.ends_with(":off");
	}
	for (const std::string_view hand : { "lid:", "unload:", "spin:", "screw:", "valve:", "cap:", "snuff:", "lock:", "free:", "stir:", "divider:" }) {
		if (w.starts_with(hand)) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::may_clear() -> bool {
	std::erase_if(in_the_way, [&](const InTheWay &w) { return w.step != tutorial->view().step; });
	clearing = !in_the_way.empty();
	return clearing;
}

auto Ui::Impl::clears(const std::string &command) -> bool {
	// why the commands are refused on l (a copy, let go after), none where they are taken; one that runs the lab's time
	// (a pour) is taken once it runs, and is left at its first step: this is asked at a click
	struct Runs {};
	const auto refused = [](Lab &l, const std::vector<std::string> &commands) -> std::optional<Reason> {
		std::string why;
		try {
			for (const std::string &c : commands) {
				if (!l.command(c, why, [](const Lab &) { throw Runs{}; })) {
					return l.refusal();
				}
			}
		} catch (const Runs &) {
		}
		return std::nullopt;
	};
	const std::unique_ptr<Lab> after = lab->copy();
	std::string why;
	if (!after->command(command, why)) {
		// the lab refuses it too: it says why, where it is of a thing the lab named (its own way cleared in turn)
		return std::any_of(in_the_way.begin(), in_the_way.end(), [&](const InTheWay &w) {
			return std::any_of(w.reason.values.begin(), w.reason.values.end(), [&](const auto &v) { return command.find(json(v.second).dump()) != std::string::npos; });
		});
	}
	for (const InTheWay &w : in_the_way) {
		if (refused(*lab->copy(), w.commands) == w.reason && refused(*after->copy(), w.commands) != w.reason) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::keep_refusal(const json &command) -> void {
	const std::optional<Reason> why = lab->refusal();
	if (!guided() || cleared || !why) {
		return;
	}
	const std::string text = command.dump(), taken = lab->last_taken();
	InTheWay w{ {}, *why, tutorial->view().step };
	if (!last_take.empty() && !taken.empty() && text.find(json(taken).dump()) != std::string::npos) {
		w.commands.push_back(last_take);
	}
	w.commands.push_back(text);
	if (!clearing) {
		in_the_way.clear();
	}
	if (in_the_way.size() < MOST_IN_THE_WAY) {
		in_the_way.push_back(std::move(w));
	}
}

} // namespace lab
