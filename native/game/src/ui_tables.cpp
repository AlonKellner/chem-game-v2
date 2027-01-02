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

// the two rows: the compendium (the user's views: elements, compounds, mixtures, reactions) and the reference tables
const std::vector<Group> &groups() {
	static const std::vector<Group> g = { { "compendium", { 0, 1, 7, 2 } }, { "reference tables", { 3, 4, 5, 6 } } };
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

// the body follows the panel as it is drawn: its rectangle the panel's, open while the panel is shown, whatever its page (the compendium's
// list, its pages and the periodic table when reference_page is 1; the reactions or a table: painted by paint_tables_pages in the same rectangle)
auto Ui::Impl::tables_sync() -> void {
	const bool body = drawn_shown(Drawer::Tables);
	if (body) {
		ref_tab_rect = tables_body();
		ref_tab_open = true;
		tables_hosting = true;
	} else if (tables_hosting) {
		ref_tab_open = false;
		tables_hosting = false;
	}
}

auto Ui::Impl::on_tables(float x, float y) const -> bool {
	return hit_open(Drawer::Tables).has(x, y);
}

auto Ui::Impl::card_room(float edge) const -> float {
	const Rect p = hit_open(Drawer::Tables);
	return p.w > 0.0f ? std::min(edge, p.x - 8.0f) : edge;
}

// (Stage 1712) in front wins: whether something pressable that is painted AFTER the panel lies at a point of the screen. What the pointer meets
// before press() (the names' cards, the experiments' list, "next puzzle", the questions) is not asked here: the TDD's table says where each is
// handled, and test_tables_front.cpp counts the paint calls after paint_tables_panel, so one added is put here or there
auto Ui::Impl::over_tables(float x, float y) const -> bool {
	Rect r;
	return hit_open(Drawer::Menu).has(x, y) || (debug_shown() && DEBUG.has(x, y)) || (chips_shown() && chip_at(x, y)) || (labels_take() && label_at(x, y)) ||
			(!relabel_at.empty() && !relabel_of.empty() && relabel_rect(selected, r) && r.has(x, y)) || (draft.edit != Draft::None && EDITOR.has(x, y)) || help_at(x, y) ||
			next_at(x, y) || (!(mods & Ui::ModRight) && stand_bar_at(x, y));
}

// (Stage 1712) a press elsewhere lets a field go: every field typed into that is not the panel's own, as a press outside it ends it. The bench's
// name being authored too: type() asks it before the panel's search. (The report's and the predictions' come after the panel's in type(): as before)
auto Ui::Impl::leave_fields() -> void {
	search_focus = 0;
	relabel_of.clear();
	note_focus = 0;
	calc_focus = -1;
	plan_focus.clear();
	author.naming = false;
	author.inspect.field.clear();
	author.inspect.typed.clear();
}

auto Ui::Impl::tables_press(float x, float y) -> bool {
	if (!hit_open(Drawer::Tables).has(x, y)) { // (as the other sliding panels: sliding shut, nothing of it is pressed)
		return false;
	}
	leave_fields();
	for (const Group &g : groups()) {
		for (const int k : g.pages) {
			Rect r;
			if (!ref_given(k) || !tables_rect(std::string("tables:") + page_word(k), r) || !r.has(x, y)) {
				continue;
			}
			if (k <= 1) { // (as the notebook's strip: "elements" and "compounds" are the compendium's table and list, one state with its switch)
				const bool table = k == 0, gently = comp_views_shown();
				if (reference_page == 1 || table || from_mixture()) { // (else a compounds' page kept behind another of the panel's: "compounds" comes back to it)
					page_shut();
				}
				comp_choose(table, gently);
				reference_page = 1;
			} else if (k == MIXTURES_PAGE) {
				to_mixtures(); // (Stage 1730: from a mixture's page too, its list)
			} else {
				reference_page = k;
			}
			comp_focus = false;
			tables_sync();
			return true;
		}
	}
	if (tab_live() && reference_page >= 2) { // (a table's or the reactions' page: its press in the host's design)
		const RefMap host = ref_map_of(ref_tab_rect);
		const RefScope scope(*this, &host);
		if (reference_page == MIXTURES_PAGE) {
			mixtures_press(host.ux(x), host.uy(y)); // (Stage 1730)
		} else {
			ref_press(host.ux(x), host.uy(y));
		}
		return true;
	}
	ref_tab_press(x, y); // (the body's, where it fell on it)
	return true; // (the panel takes what falls on it: nothing goes through to the room)
}

// What is open that Escape takes before the tables' panel, innermost first: ONE ordered list, data (Stage 1712 review 2; the Judge's rule).
// Each is what type()'s chain (or the a11y keys) lets Escape end; the panel is the list's last. A taker added to type() is added here, and the
// test (test_tables_round3.cpp) goes through this whole list by itself and counts the places that take Escape in the sources.
std::vector<std::pair<std::string, bool>> Ui::Impl::escape_takers() {
	const bool editing = draft.edit != Draft::None;
	return {
		{ "relabel field", !relabel_of.empty() },
		{ "ring", open_ring() != nullptr },
		{ "tutorial author's field", author.on && author.tutoring && (!author.picking.target.empty() || author.inspect.field.rfind("tutor:", 0) == 0) },
		{ "inspector field", !author.inspect.field.empty() && author.inspect.field.rfind("tutor:", 0) != 0 },
		{ "author's name", author.on && author.naming },
		{ "experiments' list", menu },
		{ "tubing being laid", laying },
		{ "supplies or storage search", search_focus != 0 },
		{ "page", page_shown() },
		{ "compendium search", comp_focus && compendium_shown() },
		{ "source box", ref_table_shown() && ref_cite_open },
		{ "prediction field", predict_shown() && guess_focus >= 0 && !(guess_focus < static_cast<int>(predictions.size()) && predictions[static_cast<size_t>(guess_focus)]) }, // (as type_predict: once made, no longer typed)
		{ "report field", report_active() && report_focus >= 0 },
		{ "planner field", notebook_open && notebook_tab == 3 && !plan_focus.empty() },
		{ "calculator field", notebook_open && notebook_tab == 1 && calc_focus >= 0 },
		{ "note field", notebook_open && note_focus != 0 },
		{ "pour held by keys", kb_pouring && pouring }, // (Stage 1930: over a sink, kb_let_go_pour)
		{ "pour menu", panel },
		{ "part or goal editor", editing },
		{ "brush", brushing },
		{ "line in hand", line_in_hand },
		{ "probe in hand", probing >= 0 },
		{ "camera frame in hand", framing >= 0 },
		{ "part in hand", making >= 0 },
		{ "chips", hovering_chips() },
		{ "vessel in hand", carrying },
	};
}

bool Ui::Impl::tables_escape() {
	const bool mine = drawer_shown(Drawer::Tables) && (right_notes.pinned == Drawer::Tables || (right_notes.hover == Drawer::Tables && (kb_focus == "booknote:tables" || kb_focus.rfind("tables:", 0) == 0))); // (shown: a pin hidden under the details is not Escape's to drop)
	if (!mine) {
		return false;
	}
	for (const auto &taker : escape_takers()) {
		if (taker.second) {
			return false; // it takes Escape first (type(): the list's order)
		}
	}
	right_event(right_panel::Event::Escape);
	if (kb_shown) { // (Stage 1714: the keyboard's focus goes to the handle where it was in use; a hand on the mouse is shown none, so its next Enter or Space is not the handle's)
		kb_focus = "booknote:tables";
		kb_still_px = note_px; // (the pointer unmoved since the key)
		kb_still_py = note_py;
	} else if (kb_focus == "booknote:tables" || kb_focus.rfind("tables:", 0) == 0) {
		kb_focus.clear();
	}
	return true;
}

// the ONE place that writes which panel the right holds on the place the notices and the tables share (lab/right_panel.hpp): every press that
// asks for one comes here, and nothing else writes the tables' pin or the notices' flag
void Ui::Impl::right_event(right_panel::Event e) {
	const bool pinned = right_notes.pinned == Drawer::Tables, shown = drawer_shown(Drawer::Tables);
	const right_panel::State was{ pinned || shown, pinned && !shown, notices_open }, now = right_panel::next(was, e);
	notices_open = now.notices;
	if (now.shown()) {
		right_notes.pinned = right_notes.hover = Drawer::Tables;
	} else if (!now.tables) {
		right_notes.pinned = right_notes.pinned == Drawer::Tables ? Drawer::None : right_notes.pinned;
		right_notes.hover = right_notes.hover == Drawer::Tables ? Drawer::None : right_notes.hover;
	} // (pinned and covered, and asked for nothing: left as it is, under the details)
}

auto Ui::Impl::paint_tables_panel() -> void {
	list.panel_first = list.panel_end = static_cast<int32_t>(list.commands.size());
	if (!drawn_shown(Drawer::Tables)) {
		return;
	}
	tables_sync();
	const Rect p = drawn_open(Drawer::Tables);
	std::erase_if(name_spots, [&](const NameSpot &s) { // (a lesson's word the panel is painted over, the details kept open by the debug view: no longer in sight)
		float x = s.box.cx(), y = s.box.cy();
		return from_panel(x, y) && p.has(x, y);
	});
	const size_t painted_from = list.commands.size();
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
	paint_tables_pages();
	look_b_from(painted_from); // (Stage 1875) the panel, its buttons and its pages
	list.panel_end = static_cast<int32_t>(list.commands.size());
}

// the reactions' and the tables' pages in the body's rectangle: each painted in the notebook's design under the host's scale while any of it
// shows, faded as a whole by its share (a page change fades, SM1); the compendium's body (page 1) among them
auto Ui::Impl::paint_tables_pages() -> void {
	if (!tab_live()) {
		return;
	}
	if (!ref_given(reference_page)) {
		reference_page = 1;
	}
	ref_settle();
	for (int k = 1; k < PAGE_COUNT; ++k) { // (Stage 1712 review: the compendium's body, page 1, fades by its share as every page does: a page change is no frame's jump, SM1)
		const float share = ref_share(k);
		if (share <= 0.0f || !ref_given(k)) {
			continue;
		}
		const size_t c0 = list.commands.size(), s0 = name_spots.size();
		paint_page_one = k == 1;
		paint_reference_body(ref_tab_rect, k);
		paint_page_one = false;
		fade_commands(c0, share);
		if (share < 1.0f) {
			name_spots.resize(std::min(name_spots.size(), s0));
		}
	}
}

// where every press that opens a page lands (the name cards' "open the page", a calculator's link, an element's name, the puzzle's given
// table): the panel shut or open, now open and pinned at `page`, eased in as its handle's is
auto Ui::Impl::open_tables(int page) -> void {
	debug_open = false; // (the old open_page closed the debug view: its details, kept open, are under this panel)
	right_event(right_panel::Event::PageOpened);
	reference_page = page;
	comp_focus = false;
	leave_fields();
	tables_sync();
}

} // namespace lab
