// the experiments' menu, guidance (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"

#include "lab/look_b.hpp"
#include "lab/name_cards.hpp"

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
	const int top = std::clamp(menu_from, 0, menu_most_from()), row = j - top;
	if (j < 0 || j >= static_cast<int>(menu_shown.size()) || row < 0 || static_cast<float>(row) * menu_row_h() >= MENU_ROW * MENU_ROWS) {
		return std::nullopt;
	}
	const Rect r = menu_rect();
	float y = static_cast<float>(row) * menu_row_h() + (menu_headed() ? SECTION_H : 0.0f); // (Stage 1865: the first in sight has its section's heading over it)
	for (int k = top + 1; k <= j; ++k) {
		y += menu_heads(k) ? SECTION_H : 0.0f;
	}
	if (y + menu_row_h() > MENU_ROW * MENU_ROWS) {
		return std::nullopt;
	}
	return Rect{ r.x, r.y + MENU_TOP + y, r.w - 28, menu_puzzles ? PUZZLE_ROW : MENU_ROW - 1 };
}

auto Ui::Impl::menu_heads(int j) const -> bool {
	const auto section = [&](int k) -> const std::string & { return catalogue[static_cast<size_t>(menu_shown[static_cast<size_t>(k)])].section; };
	return menu_headed() && j > 0 && j < static_cast<int>(menu_shown.size()) && section(j) != section(j - 1);
}

auto Ui::Impl::menu_most_from() const -> int {
	float h = menu_headed() ? SECTION_H : 0.0f;
	for (int j = static_cast<int>(menu_shown.size()) - 1; j >= 0; --j) {
		h += menu_row_h();
		if (h > MENU_ROW * MENU_ROWS) {
			return j + 1;
		}
		h += menu_heads(j) ? SECTION_H : 0.0f;
	}
	return 0;
}

auto Ui::Impl::menu_thumb() const -> Rect {
	const Rect t = menu_track();
	const float all = static_cast<float>(std::max(static_cast<int>(menu_shown.size()), 1));
	const float share = (all - static_cast<float>(menu_most_from())) / all;
	const float h = std::fmax(t.h * std::fmin(share, 1.0f), 24.0f);
	const float at = menu_most_from() > 0 ? static_cast<float>(std::clamp(menu_from, 0, menu_most_from())) / static_cast<float>(menu_most_from()) : 0.0f;
	return Rect{ t.x, t.y + (t.h - h) * at, t.w, h };
}

auto Ui::Impl::menu_panned(float dy) -> void {
	menu_pan += dy;
	const int rows = static_cast<int>(menu_pan / menu_row_h());
	menu_pan -= static_cast<float>(rows) * menu_row_h();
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
	for (const bool to_puzzles : { true, false }) { // (Stage 1865) the two lists' tabs, from any panel of it
		if (to_puzzles ? !puzzles.empty() && puzzles_button().has(x, y) : !catalogue.empty() && list_button().has(x, y)) {
			menu_to_list(to_puzzles);
			return true;
		}
	}
	// (Stage 1865) and its panels' tabs, before the open panel, which takes every other press: one opens, the others shut; its own again: the list
	const std::pair<Rect, bool *> tabs[] = { { packs_button(), &menu_packs }, { models_button(), &menu_models }, { settings_button(), &menu_settings }, { catalogue.empty() ? Rect{} : replays_button(), &menu_replays } };
	for (const auto &[at, open] : tabs) {
		if (at.has(x, y)) {
			const bool opens = !*open;
			menu_replays = menu_settings = menu_packs = menu_models = false;
			settings_naming = pack_naming = library_typing = false;
			*open = opens;
			return true;
		}
	}
	if (author_new_button().has(x, y)) {
		std::string why;
		if (!author_open(empty_bench(), std::string(), why)) {
			message = why; // (Stage 220) a new bench authored
		}
		return true;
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

// (Stage 1865) a list shown: the puzzles' or the experiments'; the one that is open already stays as it is
auto Ui::Impl::menu_to_list(bool puzzles_too) -> void {
	const bool was = menu_list_on() && menu_puzzles == puzzles_too;
	menu_replays = menu_settings = menu_packs = menu_models = false;
	settings_naming = pack_naming = library_typing = false;
	if (!was) {
		menu_puzzles = puzzles_too;
		menu_query.clear();
		menu_filter();
	}
}

auto Ui::Impl::paint_menu_tabs() -> void {
	rect_fill(menu_tab(0, menu_rect().w), look_b::TAB_REST);
	const auto tab = [&](const Rect &r, const std::string &label, bool on) {
		const bool pointed = r.has(pointer_screen_x, pointer_screen_y);
		rect_fill(r, on ? look_b::HEADING : pointed ? look_b::ROW_POINTED : look_b::TAB_REST);
		if (!on) {
			rect_fill(Rect{ r.x + r.w, r.y, 1, r.h }, look_b::CARD);
		}
		const float w = static_cast<float>(typeset::width(label, 16, typeset::Face::Bold));
		bold(r.x + (r.w - w) / 2, r.y + 28, label, on ? look_b::HEADING_INK : look_b::LINK, 16);
	};
	const bool listing = menu_list_on();
	if (!puzzles.empty()) {
		tab(puzzles_button(), text_of("puzzles (%.0f)", static_cast<double>(puzzles.size())), listing && menu_puzzles);
	}
	if (!catalogue.empty()) {
		tab(list_button(), "experiments", listing && !menu_puzzles);
	}
	tab(packs_button(), text_of("packs (%.0f)", static_cast<double>(packed.size())), menu_packs);
	tab(replays_button(), text_of("replays (%.0f)", static_cast<double>(journals_listed.size())), menu_replays);
	tab(models_button(), "models", menu_models);
	tab(author_new_button(), "new bench", false);
	tab(settings_button(), "settings", menu_settings);
}

// (Stage 1865) The list's other panels (settings, packs, models, replays; Stage 1875: the tables' panel) are painted with the dark look's colours; on the white card
// each is turned to look B's: what fills by its part, what is written by what it stands on. A colour of its own (a picture's) stays.
// (Stage 1918) ONLY, where given: what starts in it alone (the clock's menu, whose buttons several painters draw).
auto Ui::Impl::look_b_from(size_t at, const Rect *only) -> void {
	namespace b = look_b;
	const auto turned = [](uint32_t c, std::initializer_list<std::pair<uint32_t, uint32_t>> pairs) {
		for (const auto &[was, into] : pairs) {
			if ((c >> 8) == (was >> 8)) {
				return (into & 0xffffff00u) | (c & 0xffu);
			}
		}
		return c;
	};
	const auto light = [](uint32_t c) { return 299 * (c >> 24) + 587 * ((c >> 16) & 0xffu) + 114 * ((c >> 8) & 0xffu) >= 140000; };
	constexpr uint32_t PAGE_ROW = 0x2c4a55ffu, PAGE_FIELD = 0x181818ffu, TILE = 0x35596affu, TILE_EDGE = 0x5f8aa3ffu, TILE_SHUT = 0x4a525cffu, TILE_MARK = 0x6a7480ffu, SOLID_MARK = 0xd8d8d8ffu; // the compendium's and the periodic table's own
	std::vector<std::pair<Rect, bool>> grounds; // what is filled, in its order: whether it is dark (the open tab's blue, a picture's)
	const auto on_dark = [&](float x, float y) {
		for (auto g = grounds.rbegin(); g != grounds.rend(); ++g) {
			if (g->first.has(x, y)) {
				return g->second;
			}
		}
		return false;
	};
	for (size_t k = at; k < list.commands.size(); ++k) {
		DrawCommand &c = list.commands[k];
		if (only != nullptr && !only->has(c.x, c.y)) {
			continue;
		}
		if (c.type == DrawCommand::Text) {
			const bool dark = on_dark(c.x, c.y - c.h * 0.3f);
			const uint32_t own = c.color;
			c.color = dark ? turned(c.color, { { INK, b::HEADING_INK }, { DIM, b::HEADING_INK }, { GUIDE, b::HEADING_INK } })
						   : turned(c.color, { { INK, b::INK }, { DIM, b::INK_QUIET }, { GUIDE, b::NEXT_INK }, { WARN, b::NEXT_INK }, { GOOD, b::GOOD_INK }, { BAD, b::BAD_INK }, { cards::INK, b::INK }, { cards::DIM, b::INK_QUIET }, { cards::ACCENT, b::LINK }, { cards::FORMULA, b::INK_QUIET }, { cards::UNMET, b::INK_QUIET }, { TILE_MARK, b::INK_QUIET } });
			if (!dark && c.color == own && light(own)) {
				c.color = (b::INK & 0xffffff00u) | (own & 0xffu); // (no light word is left on a light ground)
			}
			continue;
		}
		if ((c.type == DrawCommand::Line || c.type == DrawCommand::Polygon) && (c.color >> 8) == (INK >> 8)) { // (a structure's bonds, an equation's arrow: ink by what it stands on, as the letters beside it)
			const size_t p = static_cast<size_t>(c.first) * 2;
			const bool dark = c.type == DrawCommand::Line ? on_dark((c.x + c.w) / 2.0f, (c.y + c.h) / 2.0f) : on_dark(list.points[p], list.points[p + 1]);
			if (!dark) {
				c.color = (b::INK & 0xffffff00u) | (c.color & 0xffu);
			}
			continue;
		}
		c.color = turned(c.color, { { PANEL_FILL, b::CARD }, { BACKGROUND, b::CARD }, { CARD_SURFACE, b::CARD }, { CARD_BORDER, b::LINE }, { INSET_FILL, b::TAB_REST }, { INSET_EDGE, b::SECTION }, { BUTTON, b::TAB_REST }, { BUTTON_ON, b::HEADING }, { GRID, b::LINE }, { GUIDE, b::HEADING }, { INK, b::LINK }, { DIM, b::INK_QUIET }, { GOOD, b::GOOD_INK },
									  { PAGE_ROW, b::ROW_POINTED }, { PAGE_FIELD, b::icon_tint(b::Property::Mass) }, { TILE, b::TAB_REST }, { TILE_EDGE, b::SECTION }, { TILE_SHUT, b::LINE }, { SOLID_MARK, b::INK_QUIET }, { cards::ACCENT, b::LINK } });
		if (c.type == DrawCommand::Outline && c.count > 0) {
			c.count = static_cast<int32_t>(b::corner_of(c.h));
		}
		if (c.type == DrawCommand::Rect) {
			if (c.width > 0.0f) {
				c.width = b::corner_of(c.h);
			}
			if ((c.color & 0xffu) >= 0x80u) {
				grounds.emplace_back(Rect{ c.x, c.y, c.w, c.h }, !light(c.color));
			}
		}
	}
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
	namespace b = look_b;
	const Rect r = menu_rect();
	card(r, b::CARD, b::corner_of(r.h), 6);
	outline(r, b::LINE, 1);
	const size_t painted_from = list.commands.size();
	paint_menu_tabs();
	if (!menu_list_on()) {
		if (menu_models) {
			paint_models();
		} else if (menu_packs) {
			paint_packs();
		} else if (menu_settings) {
			paint_settings();
		} else {
			paint_replays();
		}
		look_b_from(painted_from);
		return;
	}
	// (Stage 55) progress: each done, and the next; (Stage 78) the next named over the list, wherever it is scrolled
	int lessons = 0, finished = 0;
	for (const Experiment &e : catalogue) {
		const bool lesson = menu_puzzles ? e.puzzle : !e.puzzle && !e.tutorial.empty(); // (Stage 1171: the puzzles are counted apart)
		lessons += lesson ? 1 : 0;
		finished += lesson && done.count(e.id) != 0 ? 1 : 0;
	}
	const int next = menu_puzzles ? next_puzzle() : next_lesson();
	const Rect f = menu_field();
	const float told_x = f.x + f.w + 16, told_w = (menu_puzzles ? order_button().x - 14 : r.x + r.w - 16) - told_x;
	text(told_x, r.y + 84,
			cut_to((menu_puzzles ? text_of("Puzzles: %.0f of %.0f solved", finished, lessons) : text_of("%.0f of %.0f with steps done", finished, lessons)) +
							(next >= 0 ? "; next: " + catalogue[static_cast<size_t>(next)].title : std::string()),
					told_w, 13),
			b::INK_QUIET, 13);
	rect_fill(Rect{ told_x, r.y + 94, told_w, 6 }, b::LINE);
	rect_fill(Rect{ told_x, r.y + 94, told_w * static_cast<float>(finished) / static_cast<float>(std::max(lessons, 1)), 6 }, b::GOOD_INK);
	if (menu_puzzles) { // (Stage 1435) a box, ticked while they are in order
		const Rect o = order_button(), box{ o.x + 4, o.y + 10, 18, 18 };
		rect_fill(o, o.has(pointer_screen_x, pointer_screen_y) ? b::ROW_POINTED : b::CARD);
		rect_fill(box, puzzles_in_order ? b::HEADING : b::CARD);
		outline(box, b::HEADING, 1.5f);
		if (puzzles_in_order) {
			line(box.x + 4, box.y + 9, box.x + 8, box.y + 13, b::HEADING_INK, 2);
			line(box.x + 8, box.y + 13, box.x + 14, box.y + 5, b::HEADING_INK, 2);
		}
		text(box.x + 26, o.y + 24, "in order", b::INK, 15);
	}
	// the search field (Stage 78), typed into while the list is open
	rect_fill(f, b::CARD);
	outline(f, b::HEADING, 2);
	const auto listed = static_cast<double>(menu_puzzles ? puzzles.size() : catalogue.size() - puzzles.size()); // (Stage 1180: its own list's)
	const std::string count = text_of("%.0f of %.0f", static_cast<double>(menu_shown.size()), listed);
	const float count_w = static_cast<float>(typeset::width(count, 14));
	const std::string asks = menu_puzzles ? "search: a title, or what is on the bench" : "search: a title, a summary or an id";
	text(f.x + 10, f.y + 25, cut_to(menu_query.empty() ? asks : menu_query + "_", f.w - count_w - 34, 16), menu_query.empty() ? b::INK_QUIET : b::INK, 16);
	text(f.x + f.w - count_w - 10, f.y + 25, count, b::INK_QUIET, 14);
	if (menu_shown.empty()) {
		text(r.x + 24, r.y + MENU_TOP + 34, (menu_puzzles ? "no puzzle has \"" : "no experiments match \"") + menu_query + "\" (Escape clears the search)", b::INK_QUIET, 18);
	}
	bool first = true;
	for (int j = 0; j < static_cast<int>(menu_shown.size()); ++j) {
		const std::optional<Rect> at = menu_row(j);
		if (!at) {
			continue; // (scrolled out of sight)
		}
		const int k = menu_shown[static_cast<size_t>(j)];
		const Experiment &e = catalogue[static_cast<size_t>(k)];
		const Rect row = *at;
		const SectionView *section = e.puzzle ? section_of(e.section) : nullptr;
		const std::optional<Rect> summary = summary_row_button(j);
		if (section != nullptr && menu_headed() && (first || menu_heads(j))) { // its section's heading, over its first row in sight
			const Rect head{ row.x, row.y - SECTION_H, row.w, SECTION_H };
			rect_fill(head, b::SECTION);
			int of = 0, met = 0;
			for (const Experiment &p : puzzles) {
				of += p.section == e.section ? 1 : 0;
				met += p.section == e.section && done.count(p.id) != 0 ? 1 : 0;
			}
			bold(head.x + 16, head.y + 20, section->title, b::SECTION_INK, 15);
			const std::string told = text_of("%.0f of %.0f", met, of);
			text((summary ? summary->x - 12 : head.x + head.w - 16) - static_cast<float>(typeset::width(told, 13)), head.y + 19, told, b::SECTION_INK, 13);
		}
		first = false;
		// (the row under the pointer, or under the keys: its two links with it)
		const bool keyed = kb_shown && (kb_focus == "experiment:" + e.id || kb_focus == "trust:" + e.id || kb_focus == "menu:author:" + e.id);
		const bool pointed = row.has(pointer_screen_x, pointer_screen_y) || keyed;
		card(row, pointed || k == shown_k ? b::ROW_POINTED : b::CARD, b::corner_of(row.h));
		rect_fill(Rect{ row.x, row.y + row.h - 1, row.w, 1 }, b::LINE);
		const bool is_done = done.count(e.id) != 0, locked = e.puzzle && !puzzle_lock(k).empty();
		if (k == next || k == shown_k) {
			rect_fill(Rect{ row.x, row.y, 4, row.h }, k == next ? b::ROW_NEXT : b::HEADING);
		}
		const auto link = [&](const Rect &at_link, const std::string &words) {
			const float w = static_cast<float>(typeset::width(words, 13));
			const float x = at_link.x + (at_link.w - w) / 2, y = at_link.cy() + 4.5f;
			text(x, y, words, b::LINK, 13);
			rect_fill(Rect{ x, y + 3, w, 1 }, b::LINK);
		};
		const auto right = [&](float y, const std::string &words, uint32_t colour, bool heavy) {
			const float w = static_cast<float>(typeset::width(words, 13, heavy ? typeset::Face::Bold : typeset::Face::Regular));
			if (heavy) {
				bold(row.x + row.w - 16 - w, y, words, colour, 13);
			} else {
				text(row.x + row.w - 16 - w, y, words, colour, 13);
			}
		};
		const std::string state = is_done ? (e.puzzle ? "solved" : "done") : locked ? "locked" : k == next ? "next" : "";
		const uint32_t state_ink = is_done ? b::GOOD_INK : k == next && !locked ? b::NEXT_INK : b::INK_QUIET;
		const bool trust = !trust_data.simplifications.empty(), edit = e.scene.empty();
		const float left = row.x + 16;
		if (e.puzzle) { // (Stage 1180) its kind; what it asks, one line; its links while it is pointed at
			static const std::map<std::string, std::string> KIND{ { "I", "introduction" }, { "R", "riddle" }, { "T", "test" }, { "S", "show-off" } };
			const auto kind = KIND.find(e.kind);
			right(row.y + 22, kind == KIND.end() ? e.kind : kind->second, b::INK_QUIET, false);
			right(row.y + 43, state, state_ink, true);
			text(left, row.y + 24, cut_to(e.title, (summary && !menu_headed() ? summary->x : trust_button(row).x) - 12 - left, 18), pointed ? b::LINK : b::INK, 18);
			text(left, row.y + 44, cut_to(e.summary, row.w - 84 - 12 - 16, 14), b::INK_QUIET, 14);
			if (pointed && trust) {
				link(trust_button(row), "how far to trust it"); // (Stage 223)
			}
			if (pointed && edit) {
				link(author_row_button(row), e.yours ? "edit" : "edit a copy"); // (Stages 220, 236)
			}
		} else { // (Stage 1855) its title and its links on the first line, its summary on two, its minutes at the second's end
			const float edge = row.x + row.w - 16;
			text(left, row.y + 26, cut_to(e.title, trust_button(row).x - 12 - left, 18), pointed ? b::LINK : b::INK, 18);
			float upto = edge;
			if (const auto minutes = experiment_minutes.find(e.id); minutes != experiment_minutes.end()) { // (Stage 229: told next after the title)
				const std::string note = text_of("about %.0f min at a person's pace", minutes->second);
				upto -= static_cast<float>(typeset::width(note, 13));
				text(upto, row.y + 70, note, b::INK_QUIET, 13);
				upto -= 24;
			}
			if (trust) {
				link(trust_button(row), "how far to trust it");
			}
			if (edit) {
				link(author_row_button(row), e.yours ? "edit" : "edit a copy");
			}
			if (e.yours) {
				text(row.x + row.w - 270, row.y + 26, "yours", b::NEXT_INK, 14);
			} else if (!e.pack.empty()) {
				text(row.x + row.w - 270, row.y + 26, cut_to("pack: " + e.pack, 92, 13), b::NEXT_INK, 13); // (Stage 245)
			}
			right(row.y + 26, state, state_ink, true);
			size_t at_word = 0;
			text(left, row.y + 51, cut_to(line_of(e.summary, at_word, edge - left, 14), edge - left, 14), b::INK_QUIET, 14);
			if (at_word < e.summary.size()) {
				text(left, row.y + 70, cut_to(e.summary.substr(at_word), upto - left, 14), b::INK_QUIET, 14);
			}
		}
		if (summary) {
			link(*summary, "summary"); // (Stage 1171)
		}
	}
	if (menu_most_from() > 0) {
		rect_fill(menu_track(), b::LINE);
		rect_fill(menu_thumb(), menu_scrolling ? b::LINK : b::SECTION);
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
				(where == "outbox" && OUTBOX.has(x, y)) || (where.rfind("slot:", 0) == 0 && slot_at(x, y) == std::atoi(where.c_str() + 5)) || (where == "cabinet" && CABINET.has(x, y)) || (where == "trash" && TRASH.has(x, y))) { // (Stage 1913: thrown out)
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
