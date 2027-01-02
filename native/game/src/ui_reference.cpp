// The reference tables as pages of the notebook's reference tab (Stage 1486, GAME_SPEC §13.35; docs/roadmap/
// REFERENCE_TABLES.md stage RT-B; docs/TDD_1486_REFERENCE_PAGES.md): RT-A's tables (lab/reference_tables.hpp) drawn in
// the compendium's look, the pages a bench gives listed in the tab's strip (two rows: what has been met above, the
// tables below). One general page for every table: its title and heading, its columns with their units dim under their
// labels, a row a kind of substance (its name a name of the screen, §13.26), one source marker a row, the list scrolled by
// the one scroller the compendium's list uses. A page change fades (SM1); the metals' "why" is a button that eases open.
// Every word and number drawn is the table's own: the screen types in none.
#include "ui_impl.hpp"

#include "lab/name_cards.hpp"
#include "lab/reference_tables.hpp"
#include "lab/tables.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace lab {

namespace {

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

bool starts(std::string_view s, std::string_view prefix) {
	return s.substr(0, prefix.size()) == prefix;
}

constexpr uint32_t ROW_FILL = 0x2c4a55ffu;
constexpr float CITE_W = 380.0f, EDGE_FADE_PX = 14.0f, STRIP_ROW_H = 24.0f, STRIP_GAP = 8.0f;

// a table's name as it is in the tree's groups and names
std::string table_of_page(int page) {
	return std::string(reftab::TABLE_NAMES[static_cast<size_t>(page - Ui::Impl::FIRST_TABLE_PAGE)]);
}

bool digits(std::string_view s) {
	return !s.empty() && std::all_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

// the size a text is drawn at to be whole in ROOM px: SIZE, or less where it is wider
float fitted(const std::string &s, float size, float room, typeset::Face face = typeset::Face::Regular) {
	const float w = static_cast<float>(typeset::width(s, size, face));
	return w <= room ? size : std::max(8.0f, size * room / w);
}

// a name in at most two lines of ROOM px at SIZE (broken at a space)
std::vector<std::string> name_lines(const std::string &s, float size, float room) {
	if (static_cast<float>(typeset::width(s, size, typeset::Face::Bold)) <= room) {
		return { s };
	}
	std::string first, rest;
	size_t at = 0;
	while (at < s.size()) {
		const size_t space = s.find(' ', at);
		const std::string word = s.substr(at, space == std::string::npos ? std::string::npos : space - at);
		const std::string next = first.empty() ? word : first + " " + word;
		if (rest.empty() && (first.empty() || static_cast<float>(typeset::width(next, size, typeset::Face::Bold)) <= room)) {
			first = next;
		} else {
			rest += (rest.empty() ? "" : " ") + word;
		}
		at = space == std::string::npos ? s.size() : space + 1;
	}
	return rest.empty() ? std::vector<std::string>{ first } : std::vector<std::string>{ first, rest };
}

// a table's columns on the screen: where each sits (words from their left edge, numbers to their right)
struct Cols {
	float name_x = 0.0f, name_w = 0.0f;
	std::vector<float> left, right;
	bool ranked = false;
};

Cols cols_of(const reftab::RefTable &t) {
	const float x0 = NOTEBOOK.x + 20.0f, width = NOTEBOOK.w - 40.0f;
	Cols c;
	c.ranked = !t.ends[0].empty();
	size_t words = 0;
	for (const reftab::Column &col : t.columns) {
		words += col.words ? 1 : 0;
	}
	c.name_x = x0 + (c.ranked ? 28.0f : 8.0f);
	c.name_w = c.ranked ? 120.0f : words > 1 ? 112.0f : 150.0f;
	const float from = c.name_x + c.name_w + 8.0f, to = x0 + width - 30.0f;
	float total = 0.0f;
	for (const reftab::Column &col : t.columns) {
		total += col.words ? 1.9f : words > 0 ? 1.4f : 1.0f;
	}
	float at = from;
	for (const reftab::Column &col : t.columns) {
		const float w = (to - from) * (col.words ? 1.9f : words > 0 ? 1.4f : 1.0f) / std::max(total, 0.1f);
		c.left.push_back(at);
		c.right.push_back(at + w - 4.0f);
		at += w;
	}
	return c;
}

// (Stage 1546) a stacked cell's two swatches: each at least 24 px high so it reads as a colour, the few drops' over the strong's
constexpr float SWATCH = 24.0f;

Rect swatch_rect(const Cols &c, size_t col, bool strong, const Rect &row) {
	return Rect{ c.left[col], row.y + 4.0f + (strong ? SWATCH + 4.0f : 0.0f), SWATCH, SWATCH };
}

} // namespace

// ---- which pages, and where they are in the strip

auto Ui::Impl::ref_pages() const -> std::vector<std::string> {
	const bool in_puzzle = puzzle_shown();
	const std::string now = std::to_string(bench.rev) + "#" + (in_puzzle ? "p" : tutorial ? "t" : "f");
	if (now == ref_pages_key) {
		return ref_pages_kept;
	}
	ref_pages_key = now;
	reactions_back = false; // (Stage 1873: another bench)
	const reftab::Given g = reftab::given(bench, in_puzzle ? reftab::Where::puzzle : tutorial ? reftab::Where::tutorial : reftab::Where::free_lab);
	std::vector<std::string> out;
	if (!in_puzzle) { // (Stage 58's pages: the free lab's and the tutorials'; in a puzzle the compendium alone of them)
		out = { "elements", "compendium", "reactions" };
	} else {
		out = { "compendium" };
	}
	static constexpr reftab::Table ORDER[] = { reftab::Table::densities, reftab::Table::solubility, reftab::Table::dyes, reftab::Table::metals }; // (the strip's order)
	for (const reftab::Table t : ORDER) {
		if (g.table(t) != nullptr) {
			out.emplace_back(reftab::name_of(t));
		}
	}
	ref_pages_kept = out;
	return out;
}

auto Ui::Impl::ref_given(int page) const -> bool {
	if (page < 0 || page >= PAGE_COUNT) {
		return false;
	}
	if (page == MIXTURES_PAGE) {
		return true; // (Stage 1730: as the compendium, always)
	}
	const std::vector<std::string> pages = ref_pages();
	return std::find(pages.begin(), pages.end(), PAGES[page]) != pages.end();
}

// the strip: the pages met (elements, compendium, reactions) in its first row, the tables in its second, each button as
// wide as its word at 13 px and 12, 8 px apart, at least 24 px high
auto Ui::Impl::ref_button(int page, Rect &r) const -> bool {
	if (!ref_given(page) || page == MIXTURES_PAGE) {
		return false;
	}
	const bool table = page >= FIRST_TABLE_PAGE;
	float x = NOTEBOOK.x + 20.0f;
	for (int k = table ? FIRST_TABLE_PAGE : 0; k < page; ++k) {
		if (ref_given(k)) {
			x += static_cast<float>(typeset::width(page_word(k), 13.0f)) + 12.0f + STRIP_GAP;
		}
	}
	r = Rect{ x, NOTEBOOK.y + 50.0f + (table ? STRIP_ROW_H + STRIP_GAP : 0.0f), static_cast<float>(typeset::width(page_word(page), 13.0f)) + 12.0f, STRIP_ROW_H };
	return true;
}

std::vector<std::string> Ui::reference_pages() const {
	impl_->collect();
	return impl_->ref_pages();
}

std::string Ui::reference_page() const {
	impl_->collect();
	const Impl &m = *impl_;
	if (!m.notebook_open || m.notebook_tab != 2 || m.reference_page < 0 || m.reference_page >= Impl::PAGE_COUNT) {
		return {};
	}
	return m.reference_page == 1 && m.comp_table ? std::string("elements") : std::string(Impl::PAGES[m.reference_page]);
}

// ---- the tables, as the bench gives them

auto Ui::Impl::ref_table(int page) const -> const reftab::RefTable * {
	if (page < FIRST_TABLE_PAGE || page >= PAGE_COUNT || page == MIXTURES_PAGE || !ref_given(page)) {
		return nullptr;
	}
	const size_t t = static_cast<size_t>(page - FIRST_TABLE_PAGE);
	// kept by what decides it: the bench, and the data's sources (read beside the catalogue, so after the bench is opened)
	const std::string key = ref_pages_key + "#" + std::to_string(trust_data.sources.size()) + "#" + std::to_string(references_text.size());
	if (key != ref_kept_key) {
		ref_kept_key = key;
		ref_made = {};
		ref_kept = {};
	}
	if (ref_kept[t] == nullptr) {
		const reftab::Table which = static_cast<reftab::Table>(t);
		if (ref_made[t] == nullptr) {
			ref_made[t] = std::make_shared<reftab::RefTable>(reftab::make(which, builtin_tables(), sources_now(), works()));
		}
		const reftab::Given g = reftab::given(bench, puzzle_shown() ? reftab::Where::puzzle : tutorial ? reftab::Where::tutorial : reftab::Where::free_lab);
		const reftab::Given::Named *named = g.table(which);
		reftab::RefTable one = *ref_made[t];
		if (named != nullptr && !named->all) {
			one = reftab::given_rows(std::move(one), named->rows);
		}
		ref_kept[t] = std::make_shared<reftab::RefTable>(std::move(one));
	}
	return ref_kept[t].get();
}

auto Ui::Impl::ref_row_h(const reftab::RefTable &t) -> float {
	return std::any_of(t.rows.begin(), t.rows.end(), [](const reftab::Row &r) { return !r.deep.empty(); }) ? REF_ROW_DEEP : REF_ROW;
}

auto Ui::Impl::ref_row_rect(const reftab::RefTable &t, size_t k, float scroll) const -> Rect {
	const float h = ref_row_h(t);
	return Rect{ ref_list().x, ref_list().y + static_cast<float>(k) * h - scroll, ref_list().w, h - 4.0f };
}

auto Ui::Impl::ref_most() const -> float {
	if (reference_page == 2 && tables_hosting) { // (Stage 1712) the reactions, in the panel: 40 px a reaction
		return std::max(0.0f, reactions_top() + (reactions_back ? 0.0f : static_cast<float>(lab_reactions().size()) * 40.0f) - (ref_dh() - 164.0f) + 6.0f); // (+6: the last line stands in the fade's edge)
	}
	const reftab::RefTable *t = ref_table(reference_page);
	return t == nullptr ? 0.0f : std::max(0.0f, static_cast<float>(t->rows.size()) * ref_row_h(*t) - ref_list().h);
}

auto Ui::Impl::ref_scroll() const -> float {
	return eased_scroll(ref_scroll_from, ref_scroll_to, ref_scroll_since, a11y_clock, ref_most(), REF_ROW, FOCUS_FADE_S);
}

auto Ui::Impl::ref_scroll_by(float by) -> void {
	ref_scroll_from = ref_scroll();
	ref_scroll_to = scrolled_to(ref_scroll_to, by, ref_most());
	ref_scroll_since = a11y_clock;
}

auto Ui::Impl::ref_row_whole(const reftab::RefTable &t, size_t k, Rect &r) const -> bool {
	if (k >= t.rows.size()) {
		return false;
	}
	r = ref_row_rect(t, k, ref_scroll());
	return r.y >= ref_list().y - 0.5f && r.y + r.h <= ref_list().y + ref_list().h + 0.5f;
}

// the keys' focus on a row: the list eased so that the row, the one before it and the one after it are in the list
auto Ui::Impl::ref_keep_in_sight(const std::string &name) -> void {
	const reftab::RefTable *t = ref_table(reference_page);
	if (t == nullptr || !starts(name, "reference:" + table_of_page(reference_page) + ":")) {
		return;
	}
	const std::string_view rest = std::string_view(name).substr(name.rfind(':') + 1);
	if (!digits(rest) || name.find(":cite:") != std::string::npos) {
		return;
	}
	const float k = static_cast<float>(std::atoi(std::string(rest).c_str())), h = ref_row_h(*t);
	const float lo = (k + 2.0f) * h - ref_list().h, hi = std::max(0.0f, (k - 1.0f) * h);
	const float now = std::clamp(ref_scroll_to, 0.0f, ref_most());
	const float want = std::clamp(std::min(std::max(now, lo), std::max(hi, lo)), 0.0f, ref_most());
	if (std::fabs(want - now) > 0.5f) {
		ref_scroll_by(want - now);
	}
}

// ---- a page change fades (SM1): each page's share eased from where it was to 0 or 1

auto Ui::Impl::ref_share(int page) const -> float {
	const float toward = page == ref_target ? 1.0f : 0.0f;
	const float t = static_cast<float>(std::clamp((a11y_clock - ref_since) / cards::FADE_S, 0.0, 1.0));
	return std::clamp(ref_from[static_cast<size_t>(page)] + (toward - ref_from[static_cast<size_t>(page)]) * t, 0.0f, 1.0f);
}

auto Ui::Impl::ref_settle() -> void {
	if (page_leaving && (reference_page == 1 || (ref_target == reference_page && ref_share(1) <= 0.0f))) {
		page_shut(); // (Stage 1730: its fade is over, or the compendium is asked for again)
	}
	const bool continued = a11y_clock - ref_last < 0.25;
	ref_last = a11y_clock;
	const int now = reference_page;
	ref_pages(); // (a new bench: the "why" and the box shut again)
	if (ref_pages_key != ref_bench_seen) {
		ref_bench_seen = ref_pages_key;
		ref_why = false;
		ref_cite_open = false;
	}
	if (!continued) { // (the reference just opened: its page shown, none going)
		ref_from = {};
		ref_from[static_cast<size_t>(now)] = 1.0f;
		ref_target = now;
		ref_since = -1.0e9;
		ref_scroll_from = ref_scroll_to = 0.0f;
		return;
	}
	if (now == ref_target) {
		return;
	}
	const float scroll = ref_scroll(); // (the page going keeps its place while it fades; the page come shows from its top)
	for (int k = 0; k < PAGE_COUNT; ++k) {
		ref_from[static_cast<size_t>(k)] = ref_share(k);
	}
	ref_gone_scroll = scroll;
	ref_target = now;
	ref_since = a11y_clock;
	ref_scroll_from = ref_scroll_to = 0.0f;
	ref_scroll_since = a11y_clock;
	ref_cite_open = false;
}

auto Ui::Impl::ref_why_share() const -> float {
	const float toward = ref_why ? 1.0f : 0.0f;
	const float t = static_cast<float>(std::clamp((a11y_clock - ref_why_since) / cards::FADE_S, 0.0, 1.0));
	return std::clamp(ref_why_from + (toward - ref_why_from) * t, 0.0f, 1.0f);
}

// ---- a row's source box

auto Ui::Impl::ref_marked(const reftab::RefTable &t, size_t k) const -> bool {
	const reftab::Row &row = t.rows[k];
	for (size_t c = 0; c < row.cells.size(); ++c) {
		const bool hidden = t.why && c >= t.why->from && !ref_why;
		if (!hidden && !row.cells[c].value.empty()) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::ref_cite_lines(const reftab::RefTable &t, size_t k) const -> std::vector<std::string> {
	const reftab::Row &row = t.rows[k];
	std::vector<std::pair<std::string, std::string>> groups; // what stands behind it, the cells (their columns) it is behind
	const auto behind = [&](const page::Fact &f, const std::string &label) {
		if (f.value.empty()) {
			return;
		}
		std::string out = f.how.empty() ? std::string() : f.how + ". ";
		std::vector<const chemdata::SourceEntry *> told;
		std::vector<std::string> none;
		for (const page::Source &s : f.sources) {
			if (s.entry != nullptr && std::find(told.begin(), told.end(), s.entry) == told.end()) {
				told.push_back(s.entry);
				out += (told.size() > 1 ? " | " : "") + page::cited(*s.entry, works());
			}
			if (s.entry == nullptr) {
				none.push_back(s.path);
			}
		}
		if (!none.empty()) {
			out += std::string(told.empty() ? "" : " | ") + "with no entry of its own in data/sources.json: data/" + none.front();
		}
		for (auto &[text, labels] : groups) {
			if (text == out) {
				labels += ", " + label;
				return;
			}
		}
		groups.emplace_back(out, label);
	};
	for (size_t c = 0; c < row.cells.size(); ++c) {
		const bool hidden = t.why && c >= t.why->from && !ref_why;
		if (!hidden) {
			behind(row.cells[c], c < t.columns.size() ? t.columns[c].label : row.cells[c].label);
		}
	}
	for (size_t c = 0; c < row.deep.size(); ++c) {
		behind(row.deep[c], row.deep[c].label);
	}
	std::vector<std::string> lines;
	for (const auto &[text, labels] : groups) {
		for (std::string &l : wrapped(labels + ": " + text, 54)) {
			lines.push_back(std::move(l));
		}
	}
	return lines;
}

auto Ui::Impl::ref_cite_rect(const reftab::RefTable &t, size_t k) const -> Rect {
	const Rect row = ref_row_rect(t, k, ref_scroll());
	const float h = 20.0f + 18.0f * static_cast<float>(ref_cite_lines(t, k).size());
	const float below = row.y + row.h + 4.0f;
	const float top = below + h > NOTEBOOK.y + ref_dh() - 24.0f ? row.y - 4.0f - h : below;
	return Rect{ row.x + row.w - CITE_W, top, CITE_W, h };
}

// ---- where a name of the page is

auto Ui::Impl::ref_locate(std::string_view what, Rect &r) const -> bool {
	if (!ref_table_shown()) {
		return false;
	}
	const reftab::RefTable *t = ref_table(reference_page);
	const std::string table = table_of_page(reference_page);
	if (t == nullptr || ref_target != reference_page || !starts(what, "reference:")) {
		return false;
	}
	std::string_view rest = what.substr(10);
	if (rest == "cite") {
		if (ref_cite.empty() || cards::share(ref_cite_from, ref_cite_open, ref_cite_since, a11y_clock) <= 0.0f) {
			return false;
		}
		const size_t k = static_cast<size_t>(std::atoi(ref_cite.c_str()));
		r = k < t->rows.size() ? ref_cite_rect(*t, k) : Rect{};
		return k < t->rows.size();
	}
	if (!starts(rest, table + ":")) {
		return false;
	}
	rest = rest.substr(table.size() + 1);
	if (rest == "why") {
		r = ref_why_button();
		return t->why.has_value();
	}
	if (starts(rest, "swatch:")) { // (Stage 1546) "swatch:<row>:<column>:few|strong": one of a stacked cell's two colours
		const size_t a = rest.find(':', 7), b = a == std::string_view::npos ? a : rest.find(':', a + 1);
		if (b == std::string_view::npos) {
			return false;
		}
		const std::string_view row_s = rest.substr(7, a - 7), col_s = rest.substr(a + 1, b - a - 1), which = rest.substr(b + 1);
		if (!digits(row_s) || !digits(col_s) || (which != "few" && which != "strong")) {
			return false;
		}
		const size_t k = static_cast<size_t>(std::atoi(std::string(row_s).c_str())), col = static_cast<size_t>(std::atoi(std::string(col_s).c_str()));
		Rect row;
		if (!ref_row_whole(*t, k, row) || col >= t->rows[k].deep.size() || col >= t->rows[k].colour.size() || col >= t->columns.size() || t->rows[k].deep[col].value.empty()) {
			return false;
		}
		r = swatch_rect(cols_of(*t), col, which == "strong", row);
		return true;
	}
	const bool cite = starts(rest, "cite:");
	if (cite) {
		rest = rest.substr(5);
	}
	if (!digits(rest)) {
		return false;
	}
	const size_t k = static_cast<size_t>(std::atoi(std::string(rest).c_str()));
	Rect row;
	if (!ref_row_whole(*t, k, row)) {
		return false;
	}
	if (cite) {
		if (!ref_marked(*t, k)) {
			return false;
		}
		r = ref_marker(row);
		return true;
	}
	r = row;
	return true;
}

auto Ui::Impl::ref_names() const -> std::vector<std::string> {
	std::vector<std::string> out;
	if (!ref_table_shown()) {
		return out;
	}
	const reftab::RefTable *t = ref_table(reference_page);
	if (t == nullptr) {
		return out;
	}
	const std::string table = "reference:" + table_of_page(reference_page) + ":";
	for (size_t k = 0; k < t->rows.size(); ++k) {
		out.push_back(table + std::to_string(k));
	}
	for (size_t k = 0; k < t->rows.size(); ++k) {
		if (ref_marked(*t, k)) {
			out.push_back(table + "cite:" + std::to_string(k));
		}
	}
	for (size_t k = 0; k < t->rows.size(); ++k) { // (Stage 1546) a stacked cell's two swatches
		const reftab::Row &row = t->rows[k];
		for (size_t col = 0; col < row.deep.size() && col < row.colour.size() && col < t->columns.size(); ++col) {
			if (!row.deep[col].value.empty()) {
				out.push_back(table + "swatch:" + std::to_string(k) + ":" + std::to_string(col) + ":few");
				out.push_back(table + "swatch:" + std::to_string(k) + ":" + std::to_string(col) + ":strong");
			}
		}
	}
	if (t->why) {
		out.push_back(table + "why");
	}
	out.emplace_back("reference:cite");
	return out;
}

// the tree's words for one: a row's name and its cells, each with its column; a marker's sources; the "why" and its state
auto Ui::Impl::ref_said(std::string_view name, std::string &label, std::string &value, uint32_t &state) const -> void {
	const reftab::RefTable *t = ref_table(reference_page);
	if (t == nullptr) {
		return;
	}
	const std::string table = table_of_page(reference_page);
	const std::string_view rest = name.substr(10);
	if (rest == "cite") {
		label = "source";
		const size_t k = static_cast<size_t>(std::atoi(ref_cite.c_str()));
		for (const std::string &l : k < t->rows.size() ? ref_cite_lines(*t, k) : std::vector<std::string>{}) {
			value += (value.empty() ? "" : " ") + l;
		}
		return;
	}
	if (!starts(rest, table + ":")) {
		return;
	}
	std::string_view tail = rest.substr(table.size() + 1);
	if (tail == "why") {
		label = "why";
		value = ref_why ? "open: the electrons each gives up" : "shut";
		state |= ref_why ? a11y::On : 0u;
		return;
	}
	if (starts(tail, "swatch:")) { // (Stage 1546) its words: the colour's name at that strength
		const size_t a = tail.find(':', 7), b = a == std::string_view::npos ? a : tail.find(':', a + 1);
		if (b == std::string_view::npos || !digits(tail.substr(7, a - 7)) || !digits(tail.substr(a + 1, b - a - 1))) {
			return;
		}
		const size_t k = static_cast<size_t>(std::atoi(std::string(tail.substr(7, a - 7)).c_str())), col = static_cast<size_t>(std::atoi(std::string(tail.substr(a + 1, b - a - 1)).c_str()));
		if (k >= t->rows.size() || col >= t->rows[k].cells.size() || col >= t->rows[k].deep.size()) {
			return;
		}
		const bool strong = tail.substr(b + 1) == "strong";
		label = std::string(strong ? "strong" : "a few drops");
		value = (strong ? t->rows[k].deep[col].value : t->rows[k].cells[col].value);
		return;
	}
	const bool cite = starts(tail, "cite:");
	if (cite) {
		tail = tail.substr(5);
	}
	if (!digits(tail)) {
		return;
	}
	const size_t k = static_cast<size_t>(std::atoi(std::string(tail).c_str()));
	if (k >= t->rows.size()) {
		return;
	}
	const reftab::Row &row = t->rows[k];
	if (cite) {
		label = "source of " + row.name;
		for (const std::string &l : ref_cite_lines(*t, k)) {
			value += (value.empty() ? "" : " ") + l;
		}
		state |= ref_cite_open && ref_cite == std::to_string(k) ? a11y::On : 0u;
		return;
	}
	label = row.name;
	for (size_t c = 0; c < row.cells.size(); ++c) {
		const bool hidden = t->why && c >= t->why->from && !ref_why;
		if (hidden || row.cells[c].value.empty()) {
			continue;
		}
		const std::string col = c < t->columns.size() ? t->columns[c].label : row.cells[c].label;
		const std::string unit = c < t->columns.size() && !t->columns[c].unit.empty() && !t->columns[c].words ? ", " + t->columns[c].unit : std::string();
		value += (value.empty() ? "" : "; ") + col + unit + " " + row.cells[c].value;
		if (c < row.deep.size() && !row.deep[c].value.empty()) {
			value += ", strong " + row.deep[c].value;
		}
	}
	if (value.empty()) {
		value = k == 0 && !t->ends[0].empty() ? t->ends[0] : k + 1 == t->rows.size() && !t->ends[1].empty() ? t->ends[1] : std::string();
	}
}

// ---- pressing

auto Ui::Impl::ref_press(float x, float y) -> bool {
	if (!ref_table_shown() || ref_target != reference_page) {
		return false;
	}
	const reftab::RefTable *t = ref_table(reference_page);
	if (t == nullptr) {
		return false;
	}
	const double now = a11y_clock;
	const auto shut_cite = [&] {
		if (ref_cite_open) {
			ref_cite_from = cards::share(ref_cite_from, true, ref_cite_since, now);
			ref_cite_since = now;
			ref_cite_open = false;
		}
	};
	if (t->why && ref_why_button().has(x, y)) { // the electrons: opened or shut, eased
		shut_cite();
		ref_why_from = ref_why_share();
		ref_why = !ref_why;
		ref_why_since = now;
		return true;
	}
	if (ref_cite_open && !ref_cite.empty()) {
		const size_t open = static_cast<size_t>(std::atoi(ref_cite.c_str()));
		if (open < t->rows.size() && ref_cite_rect(*t, open).has(x, y)) {
			return true; // (its box read: it stays)
		}
	}
	for (size_t k = 0; k < t->rows.size(); ++k) {
		Rect row;
		if (!ref_row_whole(*t, k, row) || !row.has(x, y)) {
			continue;
		}
		if (ref_marked(*t, k) && ref_marker(row).has(x, y)) { // its source: opened, or shut where it was open
			const bool same = ref_cite_open && ref_cite == std::to_string(k);
			shut_cite();
			if (!same) {
				ref_cite = std::to_string(k);
				ref_cite_open = true;
				ref_cite_from = 0.0f;
				ref_cite_since = now;
			}
			return true;
		}
		shut_cite();
		// (Stage 1699, the user 2026-12-27: "a click on a compound name should open the compendium page, always") a row pressed opens its substance's page
		open_page(t->rows[k].species);
		return true;
	}
	shut_cite();
	return false;
}

auto Ui::Impl::type_reference(Ui::Key key) -> bool {
	if (key != Ui::KeyEscape || !ref_table_shown() || !ref_cite_open) {
		return false;
	}
	ref_cite_from = cards::share(ref_cite_from, true, ref_cite_since, a11y_clock);
	ref_cite_since = a11y_clock;
	ref_cite_open = false;
	return true;
}

// ---- the puzzle says what it gives

auto Ui::Impl::ref_given_words() const -> std::string {
	if (!puzzle_shown()) {
		return {};
	}
	const reftab::Given g = reftab::given(bench, reftab::Where::puzzle);
	static constexpr const char *WORDS[] = { "a table of densities", "a table of how much dissolves", "the dyes' colours", "the metals' willingness" };
	std::vector<std::string> told;
	for (size_t k = 0; k < reftab::TABLE_NAMES.size(); ++k) {
		if (g.table(static_cast<reftab::Table>(k)) != nullptr) {
			told.emplace_back(WORDS[k]);
		}
	}
	std::string out;
	for (size_t k = 0; k < told.size(); ++k) {
		out += (k == 0 ? "" : k + 1 == told.size() ? " and " : ", ") + told[k];
	}
	return out.empty() ? out : "given: " + out;
}

auto Ui::Impl::ref_open_given() -> void {
	const std::vector<std::string> pages = ref_pages();
	int page = 1;
	for (int k = FIRST_TABLE_PAGE; k < MIXTURES_PAGE && page == 1; ++k) {
		page = std::find(pages.begin(), pages.end(), PAGES[k]) != pages.end() ? k : page;
	}
	open_tables(page); // (Stage 1712) the tables' tab
}

// ---- painting a table's page

auto Ui::Impl::paint_ref_page(int page) -> void {
	const reftab::RefTable *tp = ref_table(page);
	if (tp == nullptr) {
		return;
	}
	const reftab::RefTable &t = *tp;
	const Cols c = cols_of(t);
	const float x0 = NOTEBOOK.x + 20.0f, w = NOTEBOOK.w - 40.0f;
	const float scroll = page == ref_target ? ref_scroll() : ref_gone_scroll;
	const float why = t.why ? (page == ref_target ? ref_why_share() : 0.0f) : 1.0f; // (the share of the columns the "why" opens)
	const auto hidden = [&](size_t col) { return t.why && col >= t.why->from; };
	text_in(x0, NOTEBOOK.y + 120, t.title, INK, 17.0f, typeset::Face::Bold);
	text_in(x0, NOTEBOOK.y + 142, t.heading, DIM, fitted(t.heading, 13.0f, w), typeset::Face::Regular);
	if (t.why) { // its own line: nothing moves when it opens
		const Rect b = ref_why_button();
		const bool open = page == ref_target && ref_why;
		button(b, open ? t.why->open : t.why->shut, false, 13);
		if (open) {
			outline(b, cards::ACCENT, 2);
		}
	}
	// the columns' heads: a label and its unit dim under it; a grid line under them
	for (size_t k = 0; k < t.columns.size(); ++k) {
		const float a = hidden(k) ? why : 1.0f;
		if (a <= 0.0f) {
			continue;
		}
		const reftab::Column &col = t.columns[k];
		const float size = fitted(col.label, 13.0f, c.right[k] - c.left[k] + 4.0f, typeset::Face::Bold);
		const float lw = static_cast<float>(typeset::width(col.label, size, typeset::Face::Bold));
		text_in(col.words ? c.left[k] : c.right[k] - lw, NOTEBOOK.y + 190.0f, col.label, faded(DIM, a), size, typeset::Face::Bold);
		if (!col.unit.empty()) {
			const float us = fitted(col.unit, 11.0f, c.right[k] - c.left[k] + 4.0f);
			const float uw = static_cast<float>(typeset::width(col.unit, us, typeset::Face::Regular));
			text_in(col.words ? c.left[k] : c.right[k] - uw, NOTEBOOK.y + 203.0f, col.unit, faded(DIM, a), us, typeset::Face::Regular);
		}
	}
	line(x0, NOTEBOOK.y + 208.0f, x0 + w, NOTEBOOK.y + 208.0f, GRID, 1);
	const float h = ref_row_h(t);
	int below = 0;
	for (size_t k = 0; k < t.rows.size(); ++k) {
		const reftab::Row &row = t.rows[k];
		const Rect r = ref_row_rect(t, k, scroll);
		const float out = std::max({ 0.0f, ref_list().y - r.y, r.y + r.h - (ref_list().y + ref_list().h) });
		const float a = std::clamp(1.0f - out / EDGE_FADE_PX, 0.0f, 1.0f);
		below += r.y + r.h > ref_list().y + ref_list().h + 0.5f ? 1 : 0;
		if (a <= 0.0f) {
			continue;
		}
		if (kb_shown && kb_focus == "reference:" + std::string(reftab::name_of(t.which)) + ":" + std::to_string(k)) {
			rect_fill(r, faded(ROW_FILL, a));
		}
		line(r.x, r.y + r.h + 2.0f, r.x + r.w, r.y + r.h + 2.0f, faded(GRID, a), 1);
		if (c.ranked) {
			text_in(x0 + 8.0f, r.y + r.h / 2.0f + 5.0f, std::to_string(k + 1), faded(DIM, a), 13.0f, typeset::Face::Regular);
		}
		// its name in the accent, a name of the screen (its card); two lines where it is long
		{
			const std::vector<std::string> lines = name_lines(row.name, 15.0f, c.name_w);
			const float size = lines.size() > 1 ? 12.5f : 15.0f;
			for (size_t l = 0; l < lines.size(); ++l) {
				const float room = c.name_w;
				const float sz = fitted(lines[l], size, room, typeset::Face::Bold);
				const typeset::Run name{ lines[l], typeset::Face::Bold, cards::ACCENT, 0, false, "name:" + row.species };
				const float base = lines.size() > 1 ? r.y + r.h / 2.0f - 2.0f + 13.0f * static_cast<float>(l) : r.y + r.h / 2.0f + 5.0f;
				const std::vector<typeset::Run> one{ name };
				const std::vector<typeset::Placed> placed = typeset::lay(one, c.name_x, base, sz);
				text_in(placed[0].x, placed[0].y, name.text, faded(name.color, a), sz, name.face);
				if (a >= 1.0f) {
					name_spots.push_back(NameSpot{ name.hover, hover_box(name, placed[0]), 0 });
				}
			}
		}
		// its cells: numbers to their column's right edge, words from its left; the second reading of a words cell under the first
		for (size_t col = 0; col < row.cells.size() && col < t.columns.size(); ++col) {
			const float ca = a * (hidden(col) ? why : 1.0f);
			if (ca <= 0.0f) {
				continue;
			}
			const page::Fact &cell = row.cells[col];
			const reftab::Column &column = t.columns[col];
			const bool stacked = col < row.deep.size() && !row.deep[col].value.empty();
			if (cell.value.empty()) {
				text_in(column.words ? c.left[col] : c.right[col] - 8.0f, r.y + r.h / 2.0f + 5.0f, "\xE2\x80\x93", faded(DIM, ca), 14.0f, typeset::Face::Regular);
				continue;
			}
			const auto word = [&](const std::string &s, uint32_t colour, bool has_swatch, float base) {
				const float left = c.left[col] + (has_swatch ? 18.0f : 0.0f);
				const float size = fitted(s, 12.0f, c.right[col] - left + 2.0f);
				text_in(left, base, s, faded(INK, ca), size, typeset::Face::Regular);
				if (has_swatch) {
					const Rect box{ c.left[col], base - 11.0f, 12.0f, 12.0f };
					if (colour == 0) { // (colourless: an outlined box)
						outline(box, faded(DIM, ca), 1);
					} else {
						rect_fill(box, faded(colour, ca));
					}
				}
			};
			// (Stage 1546) a stacked cell: each strength a swatch 24 px high with its name beside it and, under that, which strength it is
			const auto stack = [&](const std::string &s, uint32_t colour, bool has_swatch, bool strong, const char *which) {
				const Rect box = swatch_rect(c, col, strong, r);
				const float left = box.x + (has_swatch ? SWATCH + 6.0f : 0.0f);
				if (has_swatch) {
					if (colour == 0) {
						outline(box, faded(DIM, ca), 1);
					} else {
						rect_fill(box, faded(colour, ca));
					}
				}
				text_in(left, box.y + 11.0f, s, faded(INK, ca), fitted(s, 12.0f, c.right[col] - left + 2.0f), typeset::Face::Regular);
				text_in(left, box.y + 22.0f, which, faded(DIM, ca), fitted(which, 10.0f, c.right[col] - left + 2.0f), typeset::Face::Regular);
			};
			if (column.words) {
				const bool swatch = col < row.colour.size();
				if (stacked) {
					stack(cell.value, swatch ? row.colour[col] : 0, swatch, false, "a few drops");
					stack(row.deep[col].value, col < row.colour_deep.size() ? row.colour_deep[col] : 0, swatch, true, "strong");
				} else {
					word(cell.value, swatch ? row.colour[col] : 0, swatch, r.y + r.h / 2.0f + 5.0f);
				}
			} else {
				const std::vector<typeset::Run> runs = value_runs(cell.value, faded(INK, ca));
				const float size = 14.0f;
				const float run_w = static_cast<float>(typeset::width_of(runs, size));
				for (const typeset::Placed &q : typeset::lay(runs, c.right[col] - run_w, r.y + r.h / 2.0f + 5.0f, size)) {
					if (!runs[q.run].text.empty()) {
						text_in(q.x, q.y, runs[q.run].text, runs[q.run].color, q.size, runs[q.run].face);
					}
				}
			}
		}
		// an ordered table's ends, in plain words, while its "why" is shut
		if (t.why && (k == 0 || k + 1 == t.rows.size())) {
			const std::string &said = t.ends[k == 0 ? 0 : 1];
			if (!said.empty() && why < 1.0f) {
				text_in(c.left[0], r.y + r.h / 2.0f + 5.0f, said, faded(DIM, a * (1.0f - why)), fitted(said, 12.0f, w - 120.0f), typeset::Face::Regular);
			}
		}
		// its source marker: a circled i
		if (ref_marked(t, k)) {
			const bool on = ref_cite_open && page == ref_target && ref_cite == std::to_string(k);
			const Rect m = ref_marker(r);
			const float ma = a * (t.why && !(why >= 1.0f) ? why : 1.0f);
			outline(Rect{ m.cx() - 6.0f, m.cy() - 6.0f, 12.0f, 12.0f }, faded(on ? cards::ACCENT : DIM, ma), 1);
			text_in(m.cx() - 2.0f, m.cy() + 4.0f, "i", faded(on ? cards::ACCENT : DIM, ma), 11.0f, typeset::Face::Regular);
		}
	}
	(void)h;
	// a line under the rows: the table's own (the dyes' two strengths), or the "why"'s while it is open
	if (!t.note.empty()) {
		text_in(x0, NOTEBOOK.y + ref_dh() - 34.0f, t.note, DIM, fitted(t.note, 12.0f, w), typeset::Face::Regular);
	}
	if (t.why && why > 0.0f) {
		float y = NOTEBOOK.y + ref_dh() - 50.0f;
		for (const std::string &l : wrapped(t.why->note, 80)) {
			text_in(x0, y, l, faded(DIM, why), 12.0f, typeset::Face::Regular);
			y += 16.0f;
		}
	}
	// the foot: what is below, and where a number's source is
	const std::string foot = (below > 0 ? text_of("... %.0f more below \xC2\xB7 ", static_cast<double>(below)) : std::string()) + "each number's source: its i";
	const float fw = static_cast<float>(typeset::width(foot, 12.0f));
	text_in(NOTEBOOK.x + (NOTEBOOK.w - fw) / 2.0f, NOTEBOOK.y + ref_dh() - 12.0f, foot, DIM, 12.0f, typeset::Face::Regular);
	// the open source's box, over the rows, faded as a card is (SM1)
	if (page == ref_target && !ref_cite.empty()) {
		const float share = cards::share(ref_cite_from, ref_cite_open, ref_cite_since, a11y_clock);
		const size_t k = static_cast<size_t>(std::atoi(ref_cite.c_str()));
		if (share > 0.0f && k < t.rows.size()) {
			const Rect box = ref_cite_rect(t, k);
			floating_card(box, share);
			float y = box.y + 22.0f;
			for (const std::string &l : ref_cite_lines(t, k)) {
				text_in(box.x + 10.0f, y, l, faded(INK, share), 12.0f, typeset::Face::Regular);
				y += 18.0f;
			}
		}
	}
}

} // namespace lab
