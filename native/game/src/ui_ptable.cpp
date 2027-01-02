// The periodic table on the screen (Stage 1411, GAME_SPEC §13.33; docs/roadmap/COMPENDIUM.md row d2, q1211, Screen's
// review of its mock-up): the compendium's other view, chosen by a switch (substances · periodic table) over the
// list's place, the one going fading out as the other fades in (SM1). Its 118 slots in the standard eighteen columns,
// the lanthanides and actinides in two rows below and group 3's place in periods 6 and 7 telling them ("57–71",
// "89–103"). A hidden slot is "?" and its outline; an open one its atomic number, symbol and name, faded in from its "?"
// the first time it is drawn new, its "new" dot until the pointer (or the keys' focus) rests on it, then faded out. A
// rest on an open slot opens its element's card (§13.26: the slot a name of the screen); a press, or Enter, its page.
#include "ui_impl.hpp"

#include "lab/look_b.hpp"
#include "lab/name_cards.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace lab {

namespace {

uint32_t faded(uint32_t colour, float share) {
	const float a = static_cast<float>(colour & 0xffu) * std::clamp(share, 0.0f, 1.0f);
	return (colour & 0xffffff00u) | static_cast<uint32_t>(std::lround(a));
}

bool starts(std::string_view s, std::string_view prefix) {
	return s.substr(0, prefix.size()) == prefix;
}

// (Stage 1944) a tile is a family's pale tint in every look, its words look B's dark ink; an open one has the darker edge
constexpr uint32_t TILE_EDGE = 0x6f7b86ffu, HIDDEN_EDGE = 0xcfd6dcffu, TREND_FILL = 0x8fc3eaffu, TILE_PLAIN = 0xffffffffu;
constexpr float UNLIT = 0.62f; // how far the tint of what is not pointed at fades toward the card while a head is

uint32_t mixed(uint32_t a, uint32_t b, float t) {
	uint32_t out = a & 0xffu;
	for (int s = 8; s < 32; s += 8) {
		const float x = static_cast<float>((a >> s) & 0xffu), y = static_cast<float>((b >> s) & 0xffu);
		out |= static_cast<uint32_t>(std::lround(x + (y - x) * std::clamp(t, 0.0f, 1.0f))) << s;
	}
	return out;
}

// the size a word is drawn at to fit `room` px: `size`, or less where it is wider
float fitted(const std::string &s, float size, float room, typeset::Face face = typeset::Face::Regular) {
	const float w = static_cast<float>(typeset::width(s, size, face));
	return w <= room ? size : size * room / w;
}

} // namespace

// ---- the views (Stage 1487: the reference's entries "compendium" and "elements" choose the list or the table; no switch)

auto Ui::Impl::comp_search() -> Rect {
	return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 132, NOTEBOOK.w - 40, 32 };
}

auto Ui::Impl::pt_back_rect() -> Rect {
	const float w = static_cast<float>(typeset::width("compounds", 13.0f)) + 14.0f;
	return Rect{ NOTEBOOK.x + NOTEBOOK.w - 20.0f - w, NOTEBOOK.y + 109.0f, w, 20.0f };
}

auto Ui::Impl::comp_view_share() const -> float {
	const float toward = comp_table ? 1.0f : 0.0f;
	const float t = static_cast<float>(std::clamp((a11y_clock - comp_view_since) / FOCUS_FADE_S, 0.0, 1.0));
	return std::clamp(comp_view_from + (toward - comp_view_from) * t, 0.0f, 1.0f);
}

auto Ui::Impl::comp_choose(bool table, bool gently) -> void {
	if (table == comp_table) {
		return;
	}
	if (gently) { // (turned while it eases: from where it is, SM1)
		comp_view_from = comp_view_share();
		comp_view_since = a11y_clock;
	} else { // (Stage 1487: from another page or a page over the views, at once, as the reference's pages swap)
		comp_view_from = table ? 1.0f : 0.0f;
		comp_view_since = -1.0e9;
	}
	comp_table = table;
	comp_focus = false;
}

auto Ui::Impl::fade_commands(size_t first, float share) -> void {
	for (size_t k = first; k < list.commands.size(); ++k) {
		list.commands[k].color = faded(list.commands[k].color, share);
	}
}

auto Ui::Impl::paint_comp_views() -> void {
	const float v = comp_view_share();
	// each view painted while any of it shows, faded as a whole; the names of the one going are no names of the screen
	if (v < 1.0f) {
		const size_t c0 = list.commands.size(), s0 = name_spots.size();
		paint_compendium();
		fade_commands(c0, 1.0f - v);
		if (comp_table) {
			name_spots.resize(s0);
		}
	}
	if (v > 0.0f) {
		const size_t c0 = list.commands.size(), s0 = name_spots.size();
		paint_ptable();
		fade_commands(c0, v);
		if (!comp_table) {
			name_spots.resize(s0);
		}
	}
}

// ---- the slots

auto Ui::Impl::pt_cell(int column, int row) const -> Rect {
	const float y = pt_y() + static_cast<float>(row) * PT_PITCH_Y + (row >= 7 ? PT_F_GAP : 0.0f);
	return Rect{ PT_X + static_cast<float>(column - 1) * PT_PITCH_X, y, PT_W, PT_H };
}

auto Ui::Impl::pt_slots() const -> std::vector<ptable::Slot> {
	return ptable::slots(memory, sources_now(), works());
}

auto Ui::Impl::pt_at(float x, float y) const -> int {
	if (!ptable_shown()) {
		return 0;
	}
	for (int z = 1; z <= ptable::SLOTS; ++z) {
		const ptable::Place p = ptable::place_of(z);
		if (pt_cell(p.column, p.row).has(x, y)) {
			return z;
		}
	}
	return 0;
}

auto Ui::Impl::pt_at_screen(float x, float y) const -> int {
	for (const RefMap &host : ref_hosts()) {
		if (!host.host.has(x, y)) {
			continue;
		}
		const RefScope scope(*this, &host);
		if (const int z = pt_at(host.ux(x), host.uy(y)); z != 0) {
			return z;
		}
	}
	return 0;
}

auto Ui::Impl::pt_share(const ptable::Slot &s) const -> float {
	if (!s.open) {
		return 0.0f;
	}
	const auto at = pt_open_since.find(s.z);
	if (at == pt_open_since.end()) {
		return s.fresh ? 0.0f : 1.0f; // (new and not yet drawn: its fade is to come; seen before: open)
	}
	return static_cast<float>(std::clamp((a11y_clock - at->second) / ptable::OPEN_FADE_S, 0.0, 1.0));
}

auto Ui::Impl::pt_dot(const ptable::Slot &s) const -> float {
	if (!s.open) {
		return 0.0f;
	}
	if (s.fresh) {
		return 1.0f;
	}
	const auto at = pt_dot_since.find(s.z);
	return at == pt_dot_since.end() ? 0.0f : static_cast<float>(1.0 - std::clamp((a11y_clock - at->second) / FOCUS_FADE_S, 0.0, 1.0));
}

// ---- (Stage 1944) its structure: the heads, and the trend

auto Ui::Impl::pt_head_rect(int head) const -> Rect {
	if (head > ptable::COLUMNS) { // a period's number, left of its row
		const Rect r = pt_cell(1, head - ptable::COLUMNS - 1);
		return Rect{ NOTEBOOK.x + 3.0f, r.y, PT_X - NOTEBOOK.x - 4.0f, PT_H };
	}
	const float x = pt_cell(head, 0).x, foot = pt_y() - 6.0f;
	const bool named = head < 3 || head > 12; // (groups 3 to 12 share one name over their numbers)
	const float h = named ? reflayout::PT_HEAD_H : reflayout::PT_HEAD_NUMBER;
	return Rect{ x, foot - h, PT_W, h };
}

auto Ui::Impl::pt_trend_rect(bool weight) -> Rect {
	const float y = NOTEBOOK.y + 134.0f;
	return weight ? Rect{ NOTEBOOK.x + 104.0f, y, 118.0f, 22.0f } : Rect{ NOTEBOOK.x + 20.0f, y, 78.0f, 22.0f };
}

auto Ui::Impl::pt_head_name(int head) -> std::string {
	return head <= ptable::COLUMNS ? "ptable:group:" + std::to_string(head) : "ptable:period:" + std::to_string(head - ptable::COLUMNS);
}

auto Ui::Impl::pt_head_of(std::string_view name) -> int {
	for (int h = 1; h <= PT_HEADS; ++h) {
		if (name == pt_head_name(h)) {
			return h;
		}
	}
	return 0;
}

auto Ui::Impl::pt_head_at(float x, float y) const -> int {
	for (const RefMap &host : ref_hosts()) {
		if (!host.host.has(x, y)) {
			continue;
		}
		const RefScope scope(*this, &host);
		if (!ptable_shown() || !pt_headed()) {
			continue;
		}
		for (int h = 1; h <= PT_HEADS; ++h) {
			if (pt_head_rect(h).has(host.ux(x), host.uy(y))) {
				return h;
			}
		}
	}
	return 0;
}

// the charges of each element's own ions in water, as the bench's table has them
auto Ui::Impl::pt_charges() const -> ptable::Charges {
	ptable::Charges out;
	const chem::SpeciesTable &table = table_of(view.table);
	for (const chem::SpeciesDef &s : table.all_species()) {
		if (s.charge == 0 || s.phase != chem::Phase::Aqueous) {
			continue;
		}
		const std::vector<std::string> in = elements_in(s.formula);
		const size_t letters = static_cast<size_t>(std::count_if(s.formula.begin(), s.formula.end(), [](char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0; }));
		if (in.size() == 1 && letters == in.front().size() && (s.formula.size() == letters || s.formula[letters] == '+' || s.formula[letters] == '-')) { // (one atom: "Na+1", not "Cr2O7-2")
			out[in.front()].push_back(s.charge);
		}
	}
	for (auto &[symbol, charges] : out) {
		std::sort(charges.begin(), charges.end());
	}
	return out;
}

auto Ui::Impl::pt_head_told(int head, std::span<const ptable::Slot> slots) const -> ptable::Told {
	return head <= ptable::COLUMNS ? ptable::column_told(head, slots, pt_charges()) : ptable::period_told(head - ptable::COLUMNS, slots);
}

auto Ui::Impl::pt_moving() const -> bool {
	if (pt_trend_share != (pt_trend ? 1.0f : 0.0f)) {
		return true;
	}
	for (int h = 1; h <= PT_HEADS; ++h) {
		if (pt_lit[static_cast<size_t>(h)] != (h == pt_pointed ? 1.0f : 0.0f)) {
			return true;
		}
	}
	for (int z = 1; z <= ptable::SLOTS; ++z) {
		if (pt_hint_lit[static_cast<size_t>(z)] != (z == pt_hint_z ? 1.0f : 0.0f)) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::pt_tile_told(int z, std::span<const ptable::Slot> slots) const -> ptable::Told {
	if (pt_reached.empty()) {
		pt_reached = ptable::reachable(table_of(view.table));
	}
	return slots[static_cast<size_t>(z - 1)].open ? ptable::order_told(z, slots) : ptable::hint(z, slots, pt_charges(), pt_reached);
}

auto Ui::Impl::pt_frame() -> void {
	// (Stage 1944) the head pointed at, or focused, lights over 0.2 s as the last one goes
	pt_pointed = !ptable_shown() ? 0 : kb_shown && starts(kb_focus, "ptable:") ? pt_head_of(kb_focus) : pt_head_at(name_px, name_py);
	const float step = static_cast<float>(std::clamp(a11y_clock - pt_frame_at, 0.0, 0.05)) / 0.2f;
	pt_frame_at = a11y_clock;
	const auto ease = [step](float &share, bool on) { share = on ? std::min(1.0f, share + step) : std::max(0.0f, share - step); };
	for (int h = 1; h <= PT_HEADS; ++h) {
		ease(pt_lit[static_cast<size_t>(h)], h == pt_pointed);
	}
	ease(pt_trend_share, pt_trend);
	int z = 0;
	if (ptable_shown()) {
		if (kb_shown && starts(kb_focus, "ptable:")) {
			z = std::atoi(kb_focus.c_str() + 7);
		} else {
			z = pt_at_screen(name_px, name_py); // (Stage 1649) the slot under the pointer in the notebook's table or the tab's
		}
	}
	pt_hint_z = z > 0 && z <= ptable::SLOTS && !pt_tile_told(z, pt_slots()).title.empty() ? z : 0; // (Stage 1964) what the card has to say of it
	for (int k = 1; k <= ptable::SLOTS; ++k) {
		ease(pt_hint_lit[static_cast<size_t>(k)], k == pt_hint_z);
	}
	if (z != pt_rest_z) {
		pt_rest_z = z;
		pt_rest_since = a11y_clock;
		return;
	}
	if (z <= 0 || a11y_clock - pt_rest_since < cards::REST_S - 1e-9) {
		return;
	}
	const std::vector<ptable::Slot> all = pt_slots();
	const ptable::Slot &s = all[static_cast<size_t>(z - 1)];
	if (s.open && s.fresh && memory.seen(s.element->symbol)) { // (q1211, 3: new until it is seen; Screen: once rested on)
		pt_dot_since[z] = a11y_clock;
		++memory_stamp;
	}
}

auto Ui::Impl::pt_open(int z) -> void {
	const std::vector<ptable::Slot> all = pt_slots();
	const ptable::Slot &s = all[static_cast<size_t>(z - 1)];
	if (!s.open) {
		return;
	}
	if (memory.seen(s.element->symbol)) {
		pt_dot_since[z] = a11y_clock;
		++memory_stamp;
	}
	open_page("element:" + s.element->symbol); // (§13.28: back comes to the table, the switch as it was left)
}

auto Ui::Impl::pt_press(float x, float y) -> bool {
	if (ptable_shown() && !ref_has_strip() && !doors_dropped() && pt_back_rect().has(x, y)) { // (Stage 1649) a host without the strip: back to the list, eased as the strip's "compounds" eases it
		comp_choose(false, true);
		return true;
	}
	for (const bool weight : { false, true }) { // (Stage 1944)
		if (ptable_shown() && pt_headed() && pt_trend_rect(weight).has(x, y)) {
			pt_trend = weight;
			return true;
		}
	}
	const int z = pt_at(x, y);
	if (z > 0) {
		pt_open(z); // (a hidden slot: nothing)
	}
	return z > 0;
}

auto Ui::Impl::pt_locate(std::string_view what, Rect &r) const -> bool {
	if (!ptable_shown() || !starts(what, "ptable:")) {
		return false;
	}
	const std::string_view rest = what.substr(7);
	if (rest == "compounds") { // (Stage 1649) a host without the strip: its way back to the list
		r = pt_back_rect();
		return !ref_has_strip() && !doors_dropped();
	}
	if (const int head = pt_head_of(what); head > 0) { // (Stage 1944)
		r = pt_head_rect(head);
		return pt_headed();
	}
	if (rest == "show:families" || rest == "show:weight") {
		r = pt_trend_rect(rest == "show:weight");
		return pt_headed();
	}
	for (const ptable::Block &b : ptable::BLOCKS) {
		if (rest == b.name) {
			r = pt_cell(3, b.row);
			return true;
		}
	}
	if (rest.empty() || rest.find_first_not_of("0123456789") != std::string_view::npos) {
		return false;
	}
	const int z = std::atoi(std::string(rest).c_str());
	if (z < 1 || z > ptable::SLOTS) {
		return false;
	}
	const ptable::Place p = ptable::place_of(z);
	r = pt_cell(p.column, p.row);
	return true;
}

auto Ui::Impl::pt_said(std::string_view name, std::string &label, std::string &value) const -> void {
	const std::string_view rest = name.substr(7);
	if (const int head = pt_head_of(name); head > 0) { // (Stage 1944) what the card says of it
		const ptable::Told told = pt_head_told(head, pt_slots());
		label = told.title;
		value.clear();
		for (const std::string &l : told.lines) {
			value += (value.empty() ? "" : " ") + l;
		}
		return;
	}
	if (rest == "show:families" || rest == "show:weight") {
		label = rest == "show:weight" ? "atomic weight" : "families";
		value = rest == "show:weight" ? "each found element's tile filled by its weight, a full tile 300" : "the tiles in their families' colours";
		return;
	}
	for (const ptable::Block &b : ptable::BLOCKS) {
		if (rest == b.name) { // (Screen's review) group 3's place in periods 6 and 7
			label = std::string(b.name) + ", " + std::to_string(b.first) + " to " + std::to_string(b.last) + ": the rows below";
			value.clear();
			return;
		}
	}
	const int z = std::atoi(std::string(rest).c_str());
	if (z < 1 || z > ptable::SLOTS) {
		return;
	}
	const std::vector<ptable::Slot> all = pt_slots();
	label = ptable::label_of(all[static_cast<size_t>(z - 1)]);
	value = ptable::said(all[static_cast<size_t>(z - 1)]);
	for (const std::string &l : pt_tile_told(z, all).lines) { // (Stage 1964) what the card says of it
		value += "; " + l;
	}
}

// the columns' names and numbers, the periods' numbers: what is lit has an edge, the rest's tints fade
auto Ui::Impl::paint_pt_heads(std::span<const ptable::Slot> all, float most_lit) -> void {
	const uint32_t ink = look_b::INK;
	const auto fade = [&](int h) { return 1.0f - UNLIT * (most_lit - pt_lit[static_cast<size_t>(h)]); };
	for (int h = 1; h <= ptable::COLUMNS; ++h) {
		const Rect r = pt_head_rect(h);
		const float keep = fade(h);
		rect_fill(r, mixed(TILE_PLAIN, ptable::tint_of(ptable::family_of({ h, 3 })), keep));
		if (const float lit = pt_lit[static_cast<size_t>(h)]; lit > 0.0f) {
			outline(r, faded(ink, lit), 2.0f);
		}
		const std::string n = std::to_string(h);
		const float nw = static_cast<float>(typeset::width(n, 12.0f, typeset::Face::Bold));
		text_in(r.cx() - nw / 2.0f, r.y + r.h - 6.0f, n, ink, 12.0f, typeset::Face::Bold);
		if (h < 3 || h > 12) {
			const std::string name = ptable::group_name(h, all);
			const float size = fitted(name, 11.5f, r.h - reflayout::PT_HEAD_NUMBER - 7.0f, typeset::Face::Bold); // (a long name set smaller, to stay in its head)
			bold(r.cx() + 4.5f, r.y + r.h - reflayout::PT_HEAD_NUMBER - 2.0f, name, ink, size, true);
		}
	}
	// groups 3 to 12: one name over their numbers
	float band = 0.0f;
	for (int h = 3; h <= 12; ++h) {
		band = std::max(band, fade(h));
	}
	const Rect a = pt_head_rect(3), z = pt_head_rect(12);
	const Rect over{ a.x, a.y - 22.0f, z.x + z.w - a.x, 20.0f };
	rect_fill(over, mixed(TILE_PLAIN, ptable::tint_of(ptable::Family::Transition), band));
	const std::string words = "transition elements";
	text_in(over.cx() - static_cast<float>(typeset::width(words, 12.0f, typeset::Face::Bold)) / 2.0f, over.y + 14.5f, words, ink, 12.0f, typeset::Face::Bold);
	for (int h = ptable::COLUMNS + 1; h <= PT_HEADS; ++h) {
		const Rect r = pt_head_rect(h);
		const std::string n = std::to_string(h - ptable::COLUMNS);
		const float nw = static_cast<float>(typeset::width(n, 12.0f, typeset::Face::Bold));
		text_in(r.cx() - nw / 2.0f, r.cy() + 4.5f, n, INK, 12.0f, typeset::Face::Bold);
		if (const float lit = pt_lit[static_cast<size_t>(h)]; lit > 0.0f) {
			outline(r, faded(INK, lit), 2.0f);
		}
	}
}

// the card under the table: what is pointed at, told; at rest, how to ask
auto Ui::Impl::paint_pt_card(std::span<const ptable::Slot> all) -> void {
	const Rect last = pt_cell(1, ptable::ROWS - 1);
	const Rect r{ NOTEBOOK.x + 20.0f, last.y + PT_H + reflayout::PT_CARD_GAP, NOTEBOOK.w - 40.0f, reflayout::PT_CARD_H };
	outline(r, GRID, 1.0f);
	const auto told = [&](const ptable::Told &t, float share) {
		if (share <= 0.0f) {
			return;
		}
		text_in(r.x + 10.0f, r.y + 20.0f, t.title, faded(INK, share), 15.0f, typeset::Face::Bold);
		float y = r.y + 40.0f;
		for (const std::string &l : t.lines) { // (each broken at a word where it is wider than the card)
			std::string row;
			size_t begin = 0;
			while (begin < l.size()) {
				const size_t space = std::min(l.find(' ', begin), l.size());
				const std::string word = l.substr(begin, space - begin), next = row.empty() ? word : row + " " + word;
				if (!row.empty() && typeset::width(next, 12.5f) > static_cast<double>(r.w - 20.0f)) {
					text_in(r.x + 10.0f, y, row, faded(INK, share), 12.5f, typeset::Face::Regular);
					y += 15.0f;
					row = word;
				} else {
					row = next;
				}
				begin = space + 1;
			}
			text_in(r.x + 10.0f, y, row, faded(INK, share), 12.5f, typeset::Face::Regular);
			y += 15.0f;
		}
	};
	float lit = 0.0f;
	for (int h = 1; h <= PT_HEADS; ++h) {
		const float s = pt_lit[static_cast<size_t>(h)];
		lit = std::max(lit, s);
		if (s > 0.0f) {
			told(pt_head_told(h, all), h == pt_pointed ? s : std::max(0.0f, 2.0f * s - 1.0f)); // (the one going is gone by half way)
		}
	}
	for (int z = 1; z <= ptable::SLOTS; ++z) { // (Stage 1964) the tile's under the pointer: a hidden one's hints
		const float s = pt_hint_lit[static_cast<size_t>(z)];
		lit = std::max(lit, s);
		if (s > 0.0f) {
			told(pt_tile_told(z, all), z == pt_hint_z ? s : std::max(0.0f, 2.0f * s - 1.0f));
		}
	}
	const float rest = std::max(0.0f, 1.0f - 2.0f * lit);
	told({ "How to read it", { "Point at a column's or a row's number to hear of it.", "A column is a group: its elements are alike. A row is a period: along it the atomic number grows by one.", "A slot opens when you meet its element and look at it." } }, rest * (1.0f - pt_trend_share));
	told({ "Atomic weight", { "The fuller a tile, the heavier its atom; a full tile would be 300.", "Only what you have found is filled." } }, rest * pt_trend_share);
}

auto Ui::Impl::paint_ptable() -> void {
	const std::vector<ptable::Slot> all = pt_slots();
	const float x0 = NOTEBOOK.x + 20;
	const int found = static_cast<int>(std::count_if(all.begin(), all.end(), [](const ptable::Slot &s) { return s.open; }));
	text_in(x0, NOTEBOOK.y + 120, "Compendium: periodic table", INK, 17.0f, typeset::Face::Bold);
	const bool headed = pt_headed();
	text_in(headed ? NOTEBOOK.x + 236.0f : x0, NOTEBOOK.y + (headed ? 150.0f : 154.0f), text_of("%.0f", static_cast<double>(found)) + " of 118 found", INK, 14.0f, typeset::Face::Regular);
	const float most_lit = headed ? *std::max_element(pt_lit.begin(), pt_lit.end()) : 0.0f, trend = headed ? pt_trend_share : 0.0f;
	if (headed) { // (Stage 1944; a body with no room for them: the table alone, in its colours)
		button(pt_trend_rect(false), "families", !pt_trend, 13.0f);
		button(pt_trend_rect(true), "atomic weight", pt_trend, 13.0f);
		paint_pt_heads(all, most_lit);
		paint_pt_card(all);
	}
	if (!ref_has_strip() && !doors_dropped()) {
		button(pt_back_rect(), "compounds", false, 13.0f); // (Stage 1649) a host without the strip: its way back to the list
	}
	// the f-block's two rows: their names at the left; group 3's place above them, its numbers only
	for (const ptable::Block &b : ptable::BLOCKS) {
		const Rect row = pt_cell(1, b.row + 2);
		const std::string name(b.name);
		text_in(row.x, row.y + PT_H / 2.0f + 4.0f, name, DIM, fitted(name, 10.0f, 2.0f * PT_PITCH_X - 4.0f), typeset::Face::Regular);
		const Rect at = pt_cell(3, b.row);
		const std::string span = std::to_string(b.first) + "\xE2\x80\x93" + std::to_string(b.last);
		const float size = fitted(span, 8.0f, PT_W - 2.0f);
		text_in(at.x + (PT_W - static_cast<float>(typeset::width(span, size))) / 2.0f, at.y + PT_H / 2.0f + 3.0f, span, DIM, size, typeset::Face::Regular);
	}
	const double now = a11y_clock;
	for (const ptable::Slot &s : all) {
		const ptable::Place p = ptable::place_of(s.z);
		const Rect r = pt_cell(p.column, p.row);
		if (s.open && s.fresh && pt_open_since.count(s.z) == 0) {
			pt_open_since[s.z] = now; // (first drawn new: it fades open from here, SM1)
		}
		const float open = pt_share(s);
		// (Stage 1944) its family's tint, hidden or open (its place's alone: PT1), to white as the trend comes or another head is lit
		const size_t period = static_cast<size_t>(ptable::COLUMNS + 1 + (p.row >= 7 ? p.row - 2 : p.row));
		const float lit = std::max(p.row < 7 ? pt_lit[static_cast<size_t>(p.column)] : 0.0f, pt_lit[period]), keep = 1.0f - UNLIT * (most_lit - lit);
		rect_fill(r, mixed(TILE_PLAIN, ptable::tint_of(ptable::family_of(p)), keep * (1.0f - trend)));
		constexpr uint32_t ink = look_b::INK; // (the words keep their ink while another head is lit: only the tints go)
		if (open < 1.0f) { // hidden: its "?" and outline, nothing of its element (q1211, 1; PT1)
			outline(r, faded(HIDDEN_EDGE, 1.0f - open), 1.0f);
			const float qw = static_cast<float>(typeset::width("?", 14.0f));
			text_in(r.x + (PT_W - qw) / 2.0f, r.y + PT_H / 2.0f + 5.0f, "?", faded(ink, 1.0f - open), 14.0f, typeset::Face::Regular);
		}
		if (open <= 0.0f) {
			continue;
		}
		const ElementFacts &e = *s.element;
		if (trend > 0.0f) {
			const float h = (PT_H - 2.0f) * static_cast<float>(ptable::weight_share(e)) * trend;
			rect_fill(Rect{ r.x + 1.0f, r.y + PT_H - 1.0f - h, PT_W - 2.0f, h }, faded(mixed(TILE_PLAIN, TREND_FILL, keep), open));
		}
		outline(r, faded(s.fresh ? cards::ACCENT : mixed(TILE_PLAIN, TILE_EDGE, keep), open), 1.0f);
		text_in(r.x + 2.0f, r.y + 9.0f, std::to_string(e.z), faded(ink, open), 7.0f, typeset::Face::Regular);
		const float sw = static_cast<float>(typeset::width(e.symbol, 14.0f, typeset::Face::Bold));
		text_in(r.x + (PT_W - sw) / 2.0f, r.y + 25.0f, e.symbol, faded(ink, open), 14.0f, typeset::Face::Bold);
		const float ns = fitted(e.name, 7.0f, PT_W - 2.0f);
		const float nw = static_cast<float>(typeset::width(e.name, ns));
		text_in(r.x + (PT_W - nw) / 2.0f, r.y + PT_H - 4.0f, e.name, faded(ink, open), ns, typeset::Face::Regular);
		if (const float dot = pt_dot(s); dot > 0.0f) {
			circle(r.x + PT_W - 4.5f, r.y + 4.5f, 2.5f, faded(cards::ACCENT, std::min(dot, open)));
		}
		name_spots.push_back(NameSpot{ "element:" + e.symbol, r, 0 }); // (§13.26) a rest on it: its element's card
	}
	// the foot: what the marks mean
	const std::string left = "? not found yet  \xC2\xB7  ", mid = "new, until you rest on it  \xC2\xB7  a press opens its page";
	const float lw = static_cast<float>(typeset::width(left, 12.0f)), mw = static_cast<float>(typeset::width(mid, 12.0f));
	const float fx = NOTEBOOK.x + (NOTEBOOK.w - (lw + 10.0f + mw)) / 2.0f, fy = NOTEBOOK.y + ref_dh() - 12.0f;
	text_in(fx, fy, left, DIM, 12.0f, typeset::Face::Regular);
	circle(fx + lw + 3.0f, fy - 4.0f, 2.5f, cards::ACCENT);
	text_in(fx + lw + 10.0f, fy, mid, DIM, 12.0f, typeset::Face::Regular);
}

// ---- the screen's API

std::string Ui::compendium_view() const {
	impl_->collect();
	return impl_->comp_table ? "periodic table" : "substances";
}

std::vector<Ui::PtableSlotView> Ui::periodic_table() const {
	impl_->collect();
	std::vector<PtableSlotView> out;
	for (const ptable::Slot &s : impl_->pt_slots()) {
		const ptable::Place p = ptable::place_of(s.z);
		const Rect r = impl_->pt_cell(p.column, p.row);
		PtableSlotView v;
		v.z = s.z;
		v.symbol = s.open ? s.element->symbol : std::string();
		v.open = s.open;
		v.fresh = s.fresh;
		v.x = r.x;
		v.y = r.y;
		v.w = r.w;
		v.h = r.h;
		v.share = impl_->pt_share(s);
		v.dot = impl_->pt_dot(s);
		out.push_back(std::move(v));
	}
	return out;
}

} // namespace lab
