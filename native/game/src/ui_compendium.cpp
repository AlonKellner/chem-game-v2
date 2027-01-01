// The compendium on the screen (Stage 1277, GAME_SPEC §13.27; docs/roadmap/COMPENDIUM.md row c, mock-up C): what the player
// has met (a species on the bench in a vessel they handle, or named on a card they read; an element looked at), and the
// notebook reference tab's list of it (Stage 1581: over substances): its title and count, a search over names, formulas and
// labels, the chips (the state at 25 C, ions, a label), the "periodic table" button, the rows grouped by first letter, each its name in the accent, its scientific name,
// its formula in runs and a phase mark, scrolled by the wheel and the keys from where it is (SM1: no frame's jump), a
// press on a row pinning its substance's card. The rows of what is not met are never made.
#include "ui_impl.hpp"

#include "lab/mixtures.hpp"
#include "lab/name_cards.hpp"
#include "lab/names.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

constexpr float CHIP_H = 26.0f, LABEL_H = 24.0f, CHIP_GAP = 6.0f;
constexpr uint32_t ROW_FILL = 0x2c4a55ffu, SOLID = 0xd8d8d8ffu, LIQUID = 0x64a8f0ffu;

} // namespace

auto Ui::Impl::meet(std::string_view species) -> void {
	const bool shown = compendium_shown();
	if (shown) {
		comp(); // (Stage 1613: the list as it stands BEFORE this species: an earlier species of the frame that changed no row moved the stamp, and the cache is rebuilt here, without this one)
	}
	if (memory.meet(table_of(view.table), species)) {
		bool lays_anew = false; // (Stage 1613, SM1) the list open: whether its rows, or an empty list's lines, really change (an ion with the chip off, an element's simple substance change none: nothing eases, no card is shut)
		if (shown) {
			const std::vector<compendium::Row> after = compendium::compound_rows(table_of(view.table), memory.met, comp_query, comp_filter, comp_label, comp_ions);
			const CompKept &before = comp(); // (the cache: the list before this species, the stamp not yet moved)
			lays_anew = comp_label_keys(memory.met) != before.labels || after.empty() || before.rows.size() != after.size() ||
					!std::equal(after.begin(), after.end(), before.rows.begin(), [](const compendium::Row &a, const compendium::Row &b) { return a.species == b.species; });
		}
		if (lays_anew) {
			comp_changed(false); // (the new rows ease in as a search's change does, the scroll kept)
		} else {
			++memory_stamp;
		}
	}
}

// (§13.27) what a vessel the player handles holds, while it is on the bench (or in the hand), as the readout tells it: no
// wall, no dissolved trace that reads nothing (Stage 63's), and nothing by instruments (what it holds is for the student
// to find out); (Stage 1411, §13.33) a slot of the periodic table rested on: seen
auto Ui::Impl::meet_frame() -> void {
	if (!lab || shown_scene) {
		return;
	}
	pt_frame();
	std::vector<int> handled = group;
	for (const int i : { selected, drag, pair_from(), pair_to() }) {
		handled.push_back(i);
	}
	for (const int i : handled) {
		if (i < 0 || i >= static_cast<int>(view.items.size())) {
			continue;
		}
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if ((v.place != "bench" && i != drag) || (view.instruments && v.kind == "vessel")) {
			continue;
		}
		if (lab_view.secret && lab_view.limits.hides(v.id, "contents")) { // (Stage 1691, §13.10) a secret vessel's contents are told to nobody: not met, so not listed
			continue;
		}
		std::vector<SubstanceView> held; // (the same readout's test, kept for the mixtures' recognizers)
		for (const SubstanceView &s : v.contents) {
			if (!s.wall && !(s.phase == 'a' && s.g < lab::mixtures::TRACE_G)) {
				meet(s.species);
				held.push_back(s);
			}
		}
		for (const mixtures::Mixture *m : compendium::mixtures_in(held, table_of(view.table))) { // (Stage 1704) a blend of a row is met; one of no row adds none
			if (memory.meet_mixture(m->id)) {
				++memory_stamp;
			}
		}
	}
}

// (§13.27) a card opened is read: its substance met, and every name shown in it; the elements of its formula looked at
// (q1211: "hovering or opening a substance whose formula has the element, or hovering the element's name")
auto Ui::Impl::meet_card(const std::string &name) -> void {
	const chem::SpeciesTable &table = table_of(view.table);
	cards::Content content;
	if (!cards::content_of(name, table, content)) {
		return;
	}
	const auto look = [&](std::string_view symbol) {
		if (memory.look(symbol)) {
			++memory_stamp;
		}
	};
	if (name.starts_with("name:")) {
		const std::string species = name.substr(5);
		meet(species);
		if (const chem::SpeciesId id = table.find(species); table.has(id)) {
			for (const std::string &symbol : elements_in(table.species(id).formula)) {
				look(symbol);
			}
		}
	} else if (name.starts_with("element:")) {
		look(name.substr(8));
	}
	for (const std::vector<cards::Line> *lines : { &content.over, &content.under }) {
		for (const cards::Line &l : *lines) {
			for (const typeset::Run &r : l.runs) {
				if (r.hover.starts_with("name:")) {
					meet(r.hover.substr(5));
				}
			}
		}
	}
}

auto Ui::Impl::comp() const -> const CompKept & {
	const chem::SpeciesTable &table = table_of(view.table);
	CompKept &k = comp_kept;
	if (k.stamp == memory_stamp && k.serial == table.serial() && k.door == ptable_door()) {
		return k;
	}
	k.door = ptable_door();
	k.stamp = memory_stamp;
	k.serial = table.serial();
	k.rows = compendium::compound_rows(table, memory.met, comp_query, comp_filter, comp_label, comp_ions); // (Stage 1581: over substances)
	k.entries.clear();
	float y = 0.0f;
	for (size_t r = 0; r < k.rows.size(); ++r) {
		if (r == 0 || k.rows[r].letter != k.rows[r - 1].letter) {
			k.entries.push_back(CompEntry{ true, r, k.rows[r].letter, y, COMP_HEAD });
			y += COMP_HEAD;
		}
		k.entries.push_back(CompEntry{ false, r, k.rows[r].letter, y, COMP_ROW });
		y += COMP_ROW;
	}
	k.height = y;
	// (mend, SM1: the label chips are of every substance met, ions too, whatever the ions chip says, so pressing it changes none of them)
	k.met = compendium::compound_rows(table, memory.met).size(); // (review: compounds alone, so the number does not change with the ions chip)
	k.empty_line.clear();
	k.empty_hint.clear();
	if (k.rows.empty()) { // (review: the line speaks of compounds, and points to the table or the chip where what matches is an element or an ion)
		bool elements = false, ions = false;
		for (const compendium::Row &r : compendium::rows(table, memory.met, comp_query, 0, comp_label)) {
			const compendium::Kind kind = compendium::kind_of(table, r.species);
			elements = elements || kind == compendium::Kind::Element;
			ions = ions || (kind == compendium::Kind::Ion && !comp_ions);
		}
		const bool bare = comp_query.empty() && comp_label.empty() && comp_filter == 0;
		const std::string hint = comp_filter != 0 ? std::string()
												  : std::string(elements && ptable_door() ? "elements: the periodic table" : "") + (elements && ions && ptable_door() ? "; " : "") + (ions ? "ions: the ions chip" : "");
		k.empty_line = bare && !elements && !ions && k.met == 0 ? "nothing met yet: handle a vessel on the bench, or read a name's card" : bare ? "no compound met yet" : "no compound you have met matches";
		k.empty_hint = hint; // (its own line: the longest, 50 characters, is some 330 px of the 490 the list has)
	}
	k.labels = comp_label_keys(memory.met);
	return k;
}

auto Ui::Impl::comp_label_keys(const std::set<std::string> &met) const -> std::vector<std::string> {
	const std::vector<compendium::Row> all = compendium::compound_rows(table_of(view.table), met, {}, 0, {}, true);
	std::vector<std::string> out;
	for (const compendium::LabelRule &rule : compendium::label_rules()) {
		const bool had = std::any_of(all.begin(), all.end(), [&](const compendium::Row &r) { return std::find(r.labels.begin(), r.labels.end(), rule.id) != r.labels.end(); });
		if (had || rule.id == comp_label) {
			out.push_back(rule.id);
		}
	}
	return out;
}

auto Ui::Impl::comp_label_layout(const std::vector<std::string> &labels) -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	const float left = NOTEBOOK.x + 20, right = NOTEBOOK.x + NOTEBOOK.w - 20;
	// the labels' chips under the state chips, in as many rows as they take (two at most: past them, the search finds a label)
	float x = left, y = NOTEBOOK.y + 176 + CHIP_H + 8.0f;
	int line = 0;
	for (const std::string &l : labels) {
		const float w = static_cast<float>(typeset::width(l, 12.0f)) + 12.0f;
		if (x + w > right) {
			if (++line == 2) {
				break;
			}
			x = left;
			y += LABEL_H + 4.0f;
		}
		out.emplace_back("compendium:label:" + l, Rect{ x, y, w, LABEL_H });
		x += w + CHIP_GAP;
	}
	return out;
}

auto Ui::Impl::comp_chip_alpha(const std::string &name) const -> float {
	const float t = comp_swap_t();
	if (t >= 1.0f) {
		return 1.0f;
	}
	const auto was = comp_chip_prev.find(name);
	const float a0 = was == comp_chip_prev.end() ? 0.0f : was->second.a;
	return a0 + (1.0f - a0) * t;
}

auto Ui::Impl::comp_chips() const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	const float left = NOTEBOOK.x + 20;
	float x = left;
	const float y = NOTEBOOK.y + 176;
	for (int k = 0; k <= compendium::STATE_FILTER_COUNT; ++k) { // (Stage 1581: the state at 25 C, then the "ions" chip)
		const char *word = k < compendium::STATE_FILTER_COUNT ? compendium::STATE_FILTERS[k] : "ions";
		const float w = static_cast<float>(typeset::width(word, 13.0f)) + 14.0f;
		out.emplace_back(std::string("compendium:filter:") + word, Rect{ x, y, w, CHIP_H });
		x += w + CHIP_GAP;
	}
	const float t = comp_swap_t();
	for (auto &[name, r] : comp_label_layout(comp().labels)) { // (Stage 1613) a label chip is where it is shown now: eased from where it stood
		if (const auto was = comp_chip_prev.find(name); t < 1.0f && was != comp_chip_prev.end()) {
			r.x += (was->second.r.x - r.x) * (1.0f - t);
			r.y += (was->second.r.y - r.y) * (1.0f - t);
		}
		out.emplace_back(name, r);
	}
	return out;
}

auto Ui::Impl::panel_list_top() const -> float {
	float foot = 176.0f + CHIP_H;
	for (const auto &[name, r] : comp_label_layout(comp().labels)) {
		foot = std::max(foot, r.y + r.h - NOTEBOOK.y);
	}
	const float target = std::min(reflayout::LIST_TOP, foot + 12.0f);
	const auto shown = [&]() {
		const double t = std::clamp((a11y_clock - ptop_since) / FOCUS_FADE_S, 0.0, 1.0), e = t * t * (3.0 - 2.0 * t);
		return ptop_from + (ptop_to - ptop_from) * static_cast<float>(e);
	};
	if (ptop_to < 0.0f) {
		ptop_from = ptop_to = target;
	} else if (target != ptop_to) {
		ptop_from = shown();
		ptop_to = target;
		ptop_since = a11y_clock;
	}
	return shown();
}

auto Ui::Impl::comp_scroll() const -> float {
	return eased_scroll(comp_from, comp_to, comp_since, a11y_clock, comp_most(), COMP_ROW, FOCUS_FADE_S);
}

auto Ui::Impl::comp_scroll_by(float by) -> void {
	const float now = comp_scroll();
	comp_from = now;
	comp_to = scrolled_to(comp_to, by, comp_most());
	comp_since = a11y_clock;
}

auto Ui::Impl::comp_swap_t() const -> float {
	return static_cast<float>(std::clamp((a11y_clock - comp_swap_since) / FOCUS_FADE_S, 0.0, 1.0));
}

auto Ui::Impl::comp_ptable_rect() -> Rect {
	const float w = static_cast<float>(typeset::width("periodic table", 13.0f)) + 14.0f;
	return Rect{ NOTEBOOK.x + NOTEBOOK.w - 20.0f - w, NOTEBOOK.y + 109.0f, w, 20.0f };
}

auto Ui::Impl::comp_changed(bool to_top) -> void {
	// (SM1: the list that was fades out and moves as the new one fades in; a change under way starts from what is shown, its
	// positions and its alphas: a row half faded in goes on from there, one half faded out goes on out, and a line that is shown stays)
	const CompKept &now = comp();
	const float t = comp_swap_t();
	const auto alpha_of = [&](const std::string &key) { // what a row of the list as it is shows now (before the edge's fade)
		const auto was = comp_prev_a.find(key);
		const float a0 = was == comp_prev_a.end() ? 0.0f : was->second;
		return t >= 1.0f ? 1.0f : a0 + (1.0f - a0) * t;
	};
	CompKept kept = now;
	std::map<std::string, float> y, a;
	std::set<std::string> here;
	for (const CompEntry &e : now.entries) {
		const std::string key = comp_key(now, e);
		here.insert(key);
		y[key] = comp_entry_rect(e).y; // (where each is shown now, easing or not)
		a[key] = alpha_of(key);
	}
	if (t < 1.0f) { // (the ones still leaving from the change before stay leaving, from their alpha)
		for (const CompEntry &e : comp_prev.entries) {
			const std::string key = comp_key(comp_prev, e);
			const auto at = comp_prev_a.find(key);
			if (here.count(key) != 0 || at == comp_prev_a.end() || at->second * (1.0f - t) < 0.002f) {
				continue;
			}
			CompEntry ghost = e;
			if (!e.head) {
				kept.rows.push_back(comp_prev.rows[e.row]);
				ghost.row = kept.rows.size() - 1;
			}
			kept.entries.push_back(ghost);
			y[key] = comp_prev_y.at(key);
			a[key] = at->second * (1.0f - t);
		}
	}
	{ // (SM1, mend) the lines the list that was showed, each at the alpha it has now (they ease on, or out, in paint_compendium by what the new list says)
		const auto shown = [&](const std::string &text, int slot) {
			for (const CompLine &l : comp_lines) {
				if (l.text == text && l.slot == slot) {
					return l.a0 + (1.0f - l.a0) * t; // (one that was coming in goes on from there)
				}
			}
			return t; // (no line of it before: it came in from nothing at the change, or stands at full where none is easing: t is 1)
		};
		std::vector<CompLine> lines;
		const auto had = [&](const std::string &text, int slot) {
			return std::any_of(lines.begin(), lines.end(), [&](const CompLine &n) { return n.text == text && n.slot == slot; });
		};
		if (now.rows.empty()) {
			for (const auto &[text, slot] : { std::pair<std::string, int>{ now.empty_line, 0 }, std::pair<std::string, int>{ now.empty_hint, 1 } }) {
				if (!text.empty()) {
					lines.push_back(CompLine{ text, slot, std::min(shown(text, slot), 1.0f) });
				}
			}
		}
		for (const CompLine &l : comp_lines) { // (lines still going out from the change before keep going from where they are)
			if (!had(l.text, l.slot) && l.a0 * (1.0f - t) >= 0.002f && t < 1.0f) {
				lines.push_back(CompLine{ l.text, l.slot, l.a0 * (1.0f - t) });
			}
		}
		comp_lines = std::move(lines);
	}
	{ // (Stage 1613, SM1) the label chips as shown now (the old list's, eased as they are), and the ones still leaving, each at its strength
		std::map<std::string, CompChip> chips;
		for (const auto &[name, r] : comp_chips()) {
			if (name.starts_with("compendium:label:")) {
				chips[name] = CompChip{ r, comp_chip_alpha(name) };
			}
		}
		if (t < 1.0f) {
			for (const auto &[name, c] : comp_chip_prev) {
				if (chips.count(name) == 0 && c.a * (1.0f - t) >= 0.002f) {
					chips[name] = CompChip{ c.r, c.a * (1.0f - t) };
				}
			}
		}
		comp_chip_prev = std::move(chips);
	}
	comp_prev = std::move(kept);
	comp_prev_y = std::move(y);
	comp_prev_a = std::move(a);
	comp_swap_since = a11y_clock;
	++memory_stamp;
	if (to_top) {
		comp_from = comp_to = 0.0f; // (other rows: the list from its top)
		comp_since = a11y_clock;
	}
}

auto Ui::Impl::comp_key(const CompKept &k, const CompEntry &e) -> std::string {
	return e.head ? std::string("#") + e.letter : k.rows[e.row].species;
}

auto Ui::Impl::comp_entry_rect(const CompEntry &e) const -> Rect {
	float y = comp_list().y + e.y - comp_scroll();
	if (const float t = comp_swap_t(); t < 1.0f) { // (Stage 1581, SM1) a row that stood in the list that was eases from where it stood
		if (const auto was = comp_prev_y.find(comp_key(comp(), e)); was != comp_prev_y.end()) {
			y += (was->second - y) * (1.0f - t); // (Stage 1613: from where it is placed now, the scroll in it: a species met keeps the scroll)
		}
	}
	return Rect{ comp_list().x, y, comp_list().w, e.h - (e.head ? 0.0f : 4.0f) };
}

auto Ui::Impl::comp_shown(const Rect &r) const -> float {
	const float out = std::max({ 0.0f, comp_list().y - r.y, r.y + r.h - (comp_list().y + comp_list().h) });
	return std::clamp(1.0f - out / COMP_FADE_PX, 0.0f, 1.0f);
}

auto Ui::Impl::comp_row_rect(std::string_view species, Rect &r) const -> bool {
	if (!compendium_shown()) {
		return false;
	}
	const CompKept &k = comp();
	for (const CompEntry &e : k.entries) {
		if (!e.head && k.rows[e.row].species == species) {
			r = comp_entry_rect(e);
			return r.y >= comp_list().y - 0.5f && r.y + r.h <= comp_list().y + comp_list().h + 0.5f; // (all of it in the list)
		}
	}
	return false;
}

auto Ui::Impl::comp_press(float x, float y) -> bool {
	comp_focus = comp_search().has(x, y);
	if (comp_focus) {
		return true;
	}
	if (ptable_door() && !doors_dropped() && comp_ptable_rect().has(x, y)) { // (Stage 1581) the "periodic table" button: the view the reference's "elements" entry opens, eased as it eases
		comp_choose(true, true);
		return true;
	}
	for (const auto &[name, r] : comp_chips()) {
		if (!r.has(x, y)) {
			continue;
		}
		if (name == "compendium:filter:ions") {
			comp_ions = !comp_ions; // (Stage 1581: pressed again, let go)
		} else if (name.starts_with("compendium:filter:")) {
			const std::string chip = name.substr(18);
			for (int k = 0; k < compendium::STATE_FILTER_COUNT; ++k) {
				comp_filter = chip == compendium::STATE_FILTERS[k] ? k : comp_filter;
			}
			comp_label = comp_filter == 0 ? std::string() : comp_label; // ("all" is all)
		} else {
			const std::string l = name.substr(17);
			comp_label = comp_label == l ? std::string() : l; // (pressed again: let go)
			if (!comp_label.empty() && compendium::compound_rows(table_of(view.table), memory.met, {}, 0, comp_label, false).empty()) {
				comp_ions = true; // (mend: a label only ions have, "cation", turns the ions chip on, as the same chip on an ion's page does)
				if (compendium::compound_rows(table_of(view.table), memory.met, comp_query, comp_filter, comp_label, true).empty()) { // (Stage 1613: the state and the search are let go only where they would leave the list empty: an ion is no solid)
					comp_filter = 0;
					comp_query.clear();
				}
			}
		}
		comp_changed();
		return true;
	}
	const CompKept &k = comp();
	for (const CompEntry &e : k.entries) {
		Rect r;
		if (e.head || !comp_row_rect(k.rows[e.row].species, r) || !r.has(x, y)) {
			continue;
		}
		if (comp_open_rect(r).has(x, y)) { // (Stage 1295, §13.28) its "›": its page
			open_page(k.rows[e.row].species);
			return true;
		}
		// (Stage 1699, the user 2026-12-27: a click on a compound name opens its page, always) a row pressed opens its substance's page
		open_page(k.rows[e.row].species);
		return true;
	}
	return false;
}

auto Ui::Impl::type_compendium(Ui::Key key, uint32_t codepoint) -> bool {
	if (!comp_focus || !compendium_shown()) {
		return false;
	}
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (comp_query.size() < 40) {
			comp_query += static_cast<char>(codepoint);
			comp_changed();
		}
	} else if (key == Ui::KeyBackspace) {
		if (!comp_query.empty()) {
			comp_query.pop_back();
			comp_changed();
		}
	} else if (key == Ui::KeyEscape) {
		if (comp_query.empty()) {
			comp_focus = false;
		} else {
			comp_query.clear();
			comp_changed();
		}
	} else if (key == Ui::KeyEnter) {
		comp_focus = false;
	} else {
		return false;
	}
	return true;
}

auto Ui::Impl::paint_comp_entry(const CompKept &k, const CompEntry &e, const Rect &r, float a, bool spots) -> void {
	{
		if (a <= 0.0f) {
			return;
		}
		if (e.head) {
			text(r.x + 4, r.y + 17, std::string(1, e.letter), faded(DIM, a), 13);
			line(r.x, r.y + 23, r.x + r.w, r.y + 23, faded(GRID, a), 1);
			return;
		}
		const compendium::Row &row = k.rows[e.row];
		if (kb_shown && kb_focus == "compendium:" + row.species) {
			rect_fill(r, faded(ROW_FILL, a));
		}
		// its phase mark: a solid's block, a liquid's drop, a gas's bubbles, a solution's beaker
		const float mx = r.x + 8.0f, my = r.y + 13.0f;
		if (row.phase == 's') {
			rect_fill(Rect{ mx, my - 5.0f, 12.0f, 10.0f }, faded(SOLID, a));
		} else if (row.phase == 'l') {
			circle(mx + 6.0f, my + 1.0f, 5.0f, faded(LIQUID, a));
		} else if (row.phase == 'g') {
			circle(mx + 3.0f, my + 2.0f, 2.5f, faded(DIM, a));
			circle(mx + 9.0f, my - 1.0f, 2.5f, faded(DIM, a));
			circle(mx + 5.0f, my - 5.0f, 2.0f, faded(DIM, a));
		} else if (row.phase == 'a') { // ('n': no state is told, no mark)
			outline(Rect{ mx, my - 6.0f, 12.0f, 12.0f }, faded(DIM, a), 1);
			rect_fill(Rect{ mx + 1.0f, my, 10.0f, 5.0f }, faded(LIQUID, a));
		}
		// its name in the accent, a name of the screen (its card); its scientific name after it; its formula at the right
		const typeset::Run name{ row.first, typeset::Face::Bold, cards::ACCENT, 0, false, "name:" + row.species };
		const float base = r.y + 18.0f;
		const std::vector<typeset::Run> one{ name };
		const std::vector<typeset::Placed> placed = typeset::lay(one, r.x + 30.0f, base, 15.0f);
		text_in(placed[0].x, placed[0].y, name.text, faded(name.color, a), 15.0f, name.face);
		if (a >= 1.0f && spots) {
			name_spots.push_back(NameSpot{ name.hover, hover_box(name, placed[0]), 0 });
		}
		const std::vector<typeset::Run> formula = typeset::formula_runs(row.formula, INK, 0);
		const float fw = static_cast<float>(typeset::width_of(formula, 15.0f));
		const float fx = r.x + r.w - 34.0f - fw; // (Stage 1295: its "›" after it)
		text_in(r.x + r.w - 18.0f, base, "\xE2\x80\xBA", faded(cards::ACCENT, a), 18.0f, typeset::Face::Bold);
		if (!row.scientific.empty()) {
			const float sx0 = placed[0].x + placed[0].w + 10.0f;
			std::string sci = row.scientific;
			if (sx0 + static_cast<float>(typeset::width(sci, 13.0f)) > fx - 12.0f) { // (a long one shortened before the formula)
				while (!sci.empty() && sx0 + static_cast<float>(typeset::width(sci + "...", 13.0f)) > fx - 12.0f) {
					typeset::drop_last(sci);
				}
				sci += "...";
			}
			text_in(sx0, base, sci, faded(DIM, a), 13.0f, typeset::Face::Regular);
		}
		for (const typeset::Placed &q : typeset::lay(formula, fx, base, 15.0f)) {
			text_in(q.x, q.y, formula[q.run].text, faded(formula[q.run].color, a), q.size, formula[q.run].face);
		}
		std::string labels;
		for (const std::string &l : row.labels) {
			labels += (labels.empty() ? "" : " \xC2\xB7 ") + l;
		}
		if (!labels.empty()) {
			text_in(r.x + 30.0f, r.y + 34.0f, labels, faded(DIM, a), 11.0f, typeset::Face::Regular);
		}
	}
}

auto Ui::Impl::paint_compendium() -> void {
	const CompKept &k = comp();
	const float x0 = NOTEBOOK.x + 20;
	text_in(x0, NOTEBOOK.y + 120, text_of("Compounds you have met (%.0f)", static_cast<double>(k.met)), INK, 17.0f, typeset::Face::Bold);
	// the search field, as the notebook's fields are drawn
	const Rect f = comp_search();
	rect_fill(f, rgba(24, 24, 24));
	outline(f, comp_focus ? GUIDE : GRID, comp_focus ? 2.0f : 1.0f);
	text(f.x + 10, f.y + 21, comp_query.empty() && !comp_focus ? "search by name, formula or label" : comp_query + (comp_focus ? "_" : ""), comp_query.empty() ? DIM : INK, 14);
	for (const auto &[name, r] : comp_chips()) {
		const bool filter = name.starts_with("compendium:filter:");
		const std::string label = filter ? name.substr(18) : name.substr(17);
		const bool on = filter ? (label == "ions" ? comp_ions : label == compendium::STATE_FILTERS[comp_filter]) : label == comp_label;
		const size_t c0 = list.commands.size();
		button(r, label, on, filter ? 13.0f : 12.0f);
		if (!filter) {
			fade_commands(c0, comp_chip_alpha(name)); // (Stage 1613, SM1: a new chip comes in, the others hold)
		}
	}
	if (const float t = comp_swap_t(); t < 1.0f) { // the chips that left fade out where they stood
		std::set<std::string> now;
		for (const auto &[name, r] : comp_chips()) {
			now.insert(name);
		}
		for (const auto &[name, c] : comp_chip_prev) {
			if (now.count(name) == 0) {
				const size_t c0 = list.commands.size();
				button(c.r, name.substr(17), false, 12.0f);
				fade_commands(c0, c.a * (1.0f - t));
			}
		}
	}
	if (ptable_door() && !doors_dropped()) {
		button(comp_ptable_rect(), "periodic table", false, 13.0f); // (Stage 1581)
	}
	// the rows, each faded as it leaves the list's edge (never cut, never a jump); (Stage 1581, SM1) a change of rows eases: a row
	// that stays moves from where it stood to where it is now, one that goes fades out where it stood, one that comes fades in
	const float t = comp_swap_t();
	if (t < 1.0f) {
		std::set<std::string> now;
		for (const CompEntry &e : k.entries) {
			now.insert(comp_key(k, e));
		}
		for (const CompEntry &e : comp_prev.entries) {
			const std::string key = comp_key(comp_prev, e);
			if (now.count(key) == 0) {
				const Rect r{ comp_list().x, comp_prev_y.at(key), comp_list().w, e.h - (e.head ? 0.0f : 4.0f) };
				paint_comp_entry(comp_prev, e, r, comp_shown(r) * comp_prev_a.at(key) * (1.0f - t), false);
			}
		}
	}
	for (const CompEntry &e : k.entries) {
		const Rect r = comp_entry_rect(e);
		const std::string key = comp_key(k, e);
		const auto was = comp_prev_a.find(key);
		const float a0 = t >= 1.0f || was == comp_prev_a.end() ? (t >= 1.0f ? 1.0f : 0.0f) : was->second;
		const auto stood = comp_prev_y.find(key); // (Stage 1613: a row that stays in its place keeps its name's spot through a swap, so a card open on it stays)
		const bool stays = t >= 1.0f || (stood != comp_prev_y.end() && std::fabs(stood->second - (comp_list().y + e.y - comp_scroll())) < 0.5f);
		paint_comp_entry(k, e, r, comp_shown(r) * (a0 + (1.0f - a0) * t), stays);
	}
	{ // the empty list's lines (SM1, mend): each by its own words, easing on from the alpha it was shown at, or in from 0; one the list no longer says, out
		const auto put = [&](const std::string &words, int slot, float alpha) {
			if (!words.empty() && alpha > 0.0f) {
				text(NOTEBOOK.x + 20, comp_list().y + (slot == 0 ? 24.0f : 46.0f), words, faded(DIM, alpha), slot == 0 ? 14 : 13);
			}
		};
		const auto was_a = [&](const std::string &words, int slot) { // (its alpha when the rows last changed: -1 where it was not shown)
			for (const CompLine &l : comp_lines) {
				if (l.text == words && l.slot == slot) {
					return l.a0;
				}
			}
			return -1.0f;
		};
		const bool says = k.rows.empty();
		const auto now_says = [&](const std::string &words, int slot) { return says && words == (slot == 0 ? k.empty_line : k.empty_hint); };
		for (const CompLine &l : comp_lines) {
			put(l.text, l.slot, now_says(l.text, l.slot) ? l.a0 + (1.0f - l.a0) * t : (t < 1.0f ? l.a0 * (1.0f - t) : 0.0f));
		}
		if (says) {
			for (const auto &[words, slot] : { std::pair<std::string, int>{ k.empty_line, 0 }, std::pair<std::string, int>{ k.empty_hint, 1 } }) {
				if (was_a(words, slot) < 0.0f) {
					put(words, slot, t); // (a new line comes in from nothing; one the list never changed from stands at full strength: t is 1)
				}
			}
		}
	}
	// the foot: what is below, and that what is not met stays hidden
	int below = 0;
	for (const CompEntry &e : k.entries) {
		below += !e.head && comp_entry_rect(e).y + e.h - 4.0f > comp_list().y + comp_list().h + 0.5f ? 1 : 0;
	}
	const std::string foot = (below > 0 ? text_of("... %.0f more below \xC2\xB7 ", static_cast<double>(below)) : std::string()) + "substances not yet met stay hidden";
	const float w = static_cast<float>(typeset::width(foot, 12.0f));
	text_in(NOTEBOOK.x + (NOTEBOOK.w - w) / 2.0f, NOTEBOOK.y + ref_dh() - 12.0f, foot, DIM, 12.0f, typeset::Face::Regular);
}

std::vector<std::string> Ui::met_mixtures() const {
	impl_->collect();
	std::vector<std::string> out;
	for (const mixtures::Mixture *m : compendium::mixtures_met(impl_->memory)) {
		out.push_back(m->id);
	}
	return out;
}

std::vector<std::string> Ui::met_substances() const {
	impl_->collect();
	return { impl_->memory.met.begin(), impl_->memory.met.end() };
}

std::vector<std::pair<std::string, bool>> Ui::looked_elements() const {
	impl_->collect();
	return { impl_->memory.looked.begin(), impl_->memory.looked.end() };
}

std::vector<std::string> Ui::compendium_rows() const {
	impl_->collect();
	std::vector<std::string> out;
	for (const compendium::Row &r : impl_->comp().rows) {
		out.push_back(r.species);
	}
	return out;
}

} // namespace lab
