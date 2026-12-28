// The tables' tab (Stage 1712, GAME_SPEC §13.1; S5 of the screen-information redesign, q1792; the user, 2026-12-27: "It should not be
// part of the help tab, it should be independent. I want it where `details` is today"): a booknote on the screen's right edge under the
// details', its panel the compendium, the periodic table and the reference tables, each a button with its words on it, and under them
// the compendium's body (Stage 1649: the reference body in a rectangle). The panel slides in over the room as the cabinet does and is
// drawn in the screen's own coordinates (no space of its own); the body's rectangle follows it frame by frame (tables_sync).
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

namespace {

constexpr float PAD = 16.0f, TITLE_H = 40.0f, LABEL_H = 18.0f, BUTTON_H = 28.0f, BUTTON_GAP = 8.0f, GROUP_GAP = 8.0f;

struct Group {
	const char *label;
	std::vector<int> pages; // PAGES' indices, in the order the buttons stand
};

// the three groups the user asked for: the compendium, the periodic table, the reference tables
const std::vector<Group> &groups() {
	static const std::vector<Group> g = { { "compendium", { 1, 2 } }, { "periodic table", { 0 } }, { "reference tables", { 3, 4, 5, 6 } } };
	return g;
}

} // namespace

auto Ui::Impl::tables_body() const -> Rect {
	const Rect p = drawn_open(Drawer::Tables);
	float head = TITLE_H;
	for (const Group &g : groups()) {
		const bool any = std::any_of(g.pages.begin(), g.pages.end(), [&](int k) { return ref_given(k); });
		head += any ? LABEL_H + BUTTON_H + GROUP_GAP : 0.0f;
	}
	return Rect{ p.x, p.y + head + 4.0f, p.w, std::max(0.0f, p.h - head - 4.0f) };
}

auto Ui::Impl::tables_rect(std::string_view name, Rect &r) const -> bool {
	const Rect p = drawn_open(Drawer::Tables);
	if (p.w <= 0.0f || name.substr(0, 7) != "tables:") {
		return false;
	}
	float y = p.y + TITLE_H;
	for (const Group &g : groups()) {
		float x = p.x + PAD;
		bool any = false;
		for (const int k : g.pages) {
			if (!ref_given(k)) {
				continue;
			}
			any = true;
			const float w = static_cast<float>(typeset::width(page_word(k), 14.0f)) + 20.0f;
			if (name.substr(7) == page_word(k)) {
				r = Rect{ x, y + LABEL_H, w, BUTTON_H };
				return true;
			}
			x += w + BUTTON_GAP;
		}
		y += any ? LABEL_H + BUTTON_H + GROUP_GAP : 0.0f;
	}
	return false;
}

// the body follows the panel as it is drawn: its rectangle the panel's, open while the panel shows a page the body is (the compendium's
// list, its pages and the periodic table); the tables' own pages are not it
auto Ui::Impl::tables_sync() -> void {
	const bool body = drawn_shown(Drawer::Tables) && reference_page == 1;
	if (body) {
		ref_tab_rect = tables_body();
		ref_tab_open = true;
		tables_hosting = true;
	} else if (tables_hosting) {
		ref_tab_open = false;
		tables_hosting = false;
	}
}

auto Ui::Impl::tables_press(float x, float y) -> bool {
	if (!drawn_shown(Drawer::Tables) || !drawn_open(Drawer::Tables).has(x, y)) {
		return false;
	}
	for (const Group &g : groups()) {
		for (const int k : g.pages) {
			Rect r;
			if (!ref_given(k) || !tables_rect(std::string("tables:") + page_word(k), r) || !r.has(x, y)) {
				continue;
			}
			if (k <= 1) { // (as the notebook's strip: "elements" and "compounds" are the compendium's table and list, one state with its switch)
				const bool table = k == 0, gently = comp_views_shown();
				if (!page_open.empty() && (reference_page == 1 || table)) {
					page_trail.clear();
					page_back_to();
				}
				comp_choose(table, gently);
				reference_page = 1;
			} else {
				reference_page = k;
			}
			comp_focus = false;
			tables_sync();
			return true;
		}
	}
	ref_tab_press(x, y); // (the body's, where it fell on it)
	return true; // (the panel takes what falls on it: nothing goes through to the room)
}

auto Ui::Impl::paint_tables_panel() -> void {
	if (!drawn_shown(Drawer::Tables)) {
		return;
	}
	tables_sync();
	const Rect p = drawn_open(Drawer::Tables);
	floating_card(p);
	bold(p.x + PAD, p.y + 28.0f, "tables", INK, 20);
	float y = p.y + TITLE_H;
	for (const Group &g : groups()) {
		bool any = false;
		for (const int k : g.pages) {
			Rect r;
			if (!ref_given(k) || !tables_rect(std::string("tables:") + page_word(k), r)) {
				continue;
			}
			if (!any) {
				text(p.x + PAD, y + 13.0f, g.label, DIM, 13);
				any = true;
			}
			button(r, page_word(k), ref_chosen(k), 14);
		}
		y += any ? LABEL_H + BUTTON_H + GROUP_GAP : 0.0f;
	}
	if (reference_page != 1) { // (the tables' and the reactions' own pages: hosted in the panel in the stage's next step)
		const Rect b = tables_body();
		text(b.x + PAD, b.y + 28.0f, std::string(page_word(reference_page)) + ": its page opens here next", DIM, 14);
	}
}

} // namespace lab
