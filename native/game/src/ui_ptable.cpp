// The periodic table on the screen (Stage 1411, GAME_SPEC §13.33; docs/roadmap/COMPENDIUM.md row d2, q1211, Screen's
// review of its mock-up): the compendium's other view, chosen by a switch (substances · periodic table) over the
// list's place, the one going fading out as the other fades in (SM1). Its 118 slots in the standard eighteen columns,
// the lanthanides and actinides in two rows below and group 3's place in periods 6 and 7 telling them ("57–71",
// "89–103"). A hidden slot is "?" and its outline; an open one its atomic number, symbol and name, faded in from its "?"
// the first time it is drawn new, its "new" dot until the pointer (or the keys' focus) rests on it, then faded out. A
// rest on an open slot opens its element's card (§13.26: the slot a name of the screen); a press, or Enter, its page.
#include "ui_impl.hpp"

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

constexpr uint32_t TILE_FILL = 0x35596affu, TILE_EDGE = 0x5f8aa3ffu, TILE_NUMBER = 0xc8ced5ffu, TILE_NAME = 0xd5dae0ffu;
constexpr uint32_t HIDDEN_EDGE = 0x4a525cffu, HIDDEN_MARK = 0x6a7480ffu;
constexpr float SWITCH_H = 26.0f, SWITCH_Y = 135.0f;
const char *const SWITCH_WORDS[] = { "substances", "periodic table" };
const char *const SWITCH_NAMES[] = { "compendium:view:substances", "compendium:view:table" };

// the size a word is drawn at to fit `room` px: `size`, or less where it is wider
float fitted(const std::string &s, float size, float room, typeset::Face face = typeset::Face::Regular) {
	const float w = static_cast<float>(typeset::width(s, size, face));
	return w <= room ? size : size * room / w;
}

} // namespace

// ---- the switch

auto Ui::Impl::comp_switch() const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	float right = NOTEBOOK.x + NOTEBOOK.w - 20.0f;
	for (int k = 1; k >= 0; --k) {
		const float w = static_cast<float>(typeset::width(SWITCH_WORDS[k], 13.0f)) + 14.0f;
		right -= w;
		out.emplace(out.begin(), SWITCH_NAMES[k], Rect{ right, NOTEBOOK.y + SWITCH_Y, w, SWITCH_H });
		right -= 2.0f;
	}
	return out;
}

auto Ui::Impl::comp_search() -> Rect {
	// (Stage 1277) the list's search field; (Stage 1411) as far as the views' switch at its right
	float w = 0.0f;
	for (const char *word : SWITCH_WORDS) {
		w += static_cast<float>(typeset::width(word, 13.0f)) + 14.0f + 2.0f;
	}
	return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 132, NOTEBOOK.w - 40 - w - 8.0f, 32 };
}

auto Ui::Impl::comp_view_share() const -> float {
	const float toward = comp_table ? 1.0f : 0.0f;
	const float t = static_cast<float>(std::clamp((a11y_clock - comp_view_since) / FOCUS_FADE_S, 0.0, 1.0));
	return std::clamp(comp_view_from + (toward - comp_view_from) * t, 0.0f, 1.0f);
}

auto Ui::Impl::comp_switch_press(float x, float y) -> bool {
	if (!comp_views_shown()) {
		return false;
	}
	for (const auto &[name, r] : comp_switch()) {
		if (!r.has(x, y)) {
			continue;
		}
		comp_choose(name == SWITCH_NAMES[1], true);
		return true;
	}
	return false;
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
	for (const auto &[name, r] : comp_switch()) {
		const bool table = name == SWITCH_NAMES[1];
		button(r, SWITCH_WORDS[table ? 1 : 0], table == comp_table, 13.0f); // (the chosen as a filter chip is chosen, Stage 1277)
	}
}

// ---- the slots

auto Ui::Impl::pt_cell(int column, int row) -> Rect {
	const float y = PT_Y + static_cast<float>(row) * PT_PITCH_Y + (row >= 7 ? PT_F_GAP : 0.0f);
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

auto Ui::Impl::pt_frame() -> void {
	int z = 0;
	if (ptable_shown()) {
		z = kb_shown && starts(kb_focus, "ptable:") ? std::atoi(kb_focus.c_str() + 7) : pt_at(name_px, name_py);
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
}

auto Ui::Impl::paint_ptable() -> void {
	const std::vector<ptable::Slot> all = pt_slots();
	const float x0 = NOTEBOOK.x + 20;
	const int found = static_cast<int>(std::count_if(all.begin(), all.end(), [](const ptable::Slot &s) { return s.open; }));
	text_in(x0, NOTEBOOK.y + 120, "Compendium: periodic table", INK, 17.0f, typeset::Face::Bold);
	text_in(x0, NOTEBOOK.y + 154, text_of("%.0f", static_cast<double>(found)) + " of 118 found", INK, 14.0f, typeset::Face::Regular);
	text_in(x0, NOTEBOOK.y + 182, "A slot opens when you meet its element and look at it.", DIM, 12.0f, typeset::Face::Regular);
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
		if (open < 1.0f) { // hidden: its "?" and outline, nothing of its element (q1211, 1; PT1)
			outline(r, faded(HIDDEN_EDGE, 1.0f - open), 1.0f);
			const float qw = static_cast<float>(typeset::width("?", 14.0f));
			text_in(r.x + (PT_W - qw) / 2.0f, r.y + PT_H / 2.0f + 5.0f, "?", faded(HIDDEN_MARK, 1.0f - open), 14.0f, typeset::Face::Regular);
		}
		if (open <= 0.0f) {
			continue;
		}
		const ElementFacts &e = *s.element;
		rect_fill(r, faded(TILE_FILL, open));
		outline(r, faded(s.fresh ? cards::ACCENT : TILE_EDGE, open), 1.0f);
		text_in(r.x + 2.0f, r.y + 9.0f, std::to_string(e.z), faded(TILE_NUMBER, open), 7.0f, typeset::Face::Regular);
		const float sw = static_cast<float>(typeset::width(e.symbol, 14.0f, typeset::Face::Bold));
		text_in(r.x + (PT_W - sw) / 2.0f, r.y + 25.0f, e.symbol, faded(INK, open), 14.0f, typeset::Face::Bold);
		const float ns = fitted(e.name, 7.0f, PT_W - 2.0f);
		const float nw = static_cast<float>(typeset::width(e.name, ns));
		text_in(r.x + (PT_W - nw) / 2.0f, r.y + PT_H - 4.0f, e.name, faded(TILE_NAME, open), ns, typeset::Face::Regular);
		if (const float dot = pt_dot(s); dot > 0.0f) {
			circle(r.x + PT_W - 4.5f, r.y + 4.5f, 2.5f, faded(cards::ACCENT, std::min(dot, open)));
		}
		name_spots.push_back(NameSpot{ "element:" + e.symbol, r, 0 }); // (§13.26) a rest on it: its element's card
	}
	// the foot: what the marks mean
	const std::string left = "? not found yet  \xC2\xB7  ", mid = "new, until you rest on it  \xC2\xB7  a press opens its page";
	const float lw = static_cast<float>(typeset::width(left, 12.0f)), mw = static_cast<float>(typeset::width(mid, 12.0f));
	const float fx = NOTEBOOK.x + (NOTEBOOK.w - (lw + 10.0f + mw)) / 2.0f, fy = NOTEBOOK.y + NOTEBOOK.h - 12.0f;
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
		const Rect r = Impl::pt_cell(p.column, p.row);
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
