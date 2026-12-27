// The compendium's body in a rectangle (Stage 1649, GAME_SPEC §13.27 the list, §13.28 a page, §13.33 the periodic table;
// docs/TDD_1649_REFERENCE_BODY_IN_A_RECT.md; S5 of the screen-information redesign, q1792). One body (a page, else the list or
// the table) laid out in the notebook's own coordinates and shown, by a uniform scale (RefMap, ui_impl.hpp), in any rectangle
// the screen gives: the notebook's reference page (the identity: nothing of it moves) or Screen's right-edge reference tab.
// The state is one: the page open and its trail, the list's query, chips and scroll, the table's door; only the host differs.
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>

namespace lab {

auto Ui::Impl::ref_dh() const -> float {
	if (ref_cur != nullptr) {
		return ref_cur->dh;
	}
	if (!nb_body() && tab_live()) { // (the tab alone shows the body: its design's height is the one in hand)
		return ref_map_of(ref_tab_rect).dh;
	}
	return NOTEBOOK.h;
}

auto Ui::Impl::ref_hosts() const -> std::vector<RefMap> {
	std::vector<RefMap> out;
	if (nb_body()) {
		out.push_back(ref_map_of(REF_DESIGN));
	}
	if (tab_live()) {
		out.push_back(ref_map_of(ref_tab_rect));
	}
	return out;
}

auto Ui::Impl::ref_host_at(float x, float y, RefMap &out) const -> const RefMap * {
	for (const RefMap &h : ref_hosts()) {
		if (h.host.has(x, y)) {
			out = h;
			return &out;
		}
	}
	return nullptr;
}

auto Ui::Impl::ref_panel_at(float x, float y) const -> Rect {
	if (notebook_open && NOTEBOOK.has(x, y)) {
		return NOTEBOOK;
	}
	if (tab_live() && ref_tab_rect.has(x, y)) {
		return ref_tab_rect;
	}
	return Rect{};
}

auto Ui::Impl::paint_ref_body() -> void {
	if (page_shown()) {
		paint_page(); // (Stage 1295, §13.28) a substance's or an element's page, in the list's place
	} else {
		paint_comp_views(); // (Stage 1277, §13.27) the substances met, in place of the species' table; (Stage 1411, §13.33) or the periodic table
	}
}

namespace {

// a command painted in the notebook's design, put where the host shows it (the scale on a stroke's width, a corner's radius, a shadow's reach)
void put_command(DrawList &list, DrawCommand &c, const RefMap &m) {
	const float s = m.s;
	switch (c.type) {
	case DrawCommand::Rect:
		c = DrawCommand{ c.type, c.color, c.width >= 2.0f ? std::max(2.0f, c.width * s) : c.width, c.first, static_cast<int32_t>(std::lround(static_cast<float>(c.count) * s)), m.fx(c.x), m.fy(c.y), c.w * s, c.h * s };
		break;
	case DrawCommand::Outline:
		c = DrawCommand{ c.type, c.color, c.width * s, c.first, c.count > 0 ? std::max(1, static_cast<int32_t>(std::lround(static_cast<float>(c.count) * s))) : 0, m.fx(c.x), m.fy(c.y), c.w * s, c.h * s };
		break;
	case DrawCommand::Line:
		c = DrawCommand{ c.type, c.color, c.width * s, c.first, c.count, m.fx(c.x), m.fy(c.y), m.fx(c.w), m.fy(c.h) };
		break;
	case DrawCommand::Circle:
		c = DrawCommand{ c.type, c.color, c.width, c.first, c.count, m.fx(c.x), m.fy(c.y), c.w * s, c.h };
		break;
	case DrawCommand::Text: // (x, y its baseline's start, h its size; w is its face, width its style: neither is a length)
		c = DrawCommand{ c.type, c.color, c.width, c.first, c.count, m.fx(c.x), m.fy(c.y), c.w, c.h * s };
		break;
	case DrawCommand::Image:
		c = DrawCommand{ c.type, c.color, c.width, c.first, c.count, m.fx(c.x), m.fy(c.y), c.w * s, c.h * s };
		break;
	case DrawCommand::Polygon:
		for (int32_t k = 0; k < c.count; ++k) {
			float &px = list.points[static_cast<size_t>(2 * (c.first + k))], &py = list.points[static_cast<size_t>(2 * (c.first + k) + 1)];
			px = m.fx(px);
			py = m.fy(py);
		}
		break;
	default:
		break;
	}
}

} // namespace

auto Ui::Impl::paint_reference_body(const Rect &host) -> void {
	const RefMap m = ref_map_of(host);
	if (!m.usable) { // (too small: say so where it is; no hit of it answers a press, none is found)
		if (host.w >= 70.0f && host.h >= 20.0f) {
			text_in(host.x + 4.0f, host.y + 14.0f, "too small", DIM, 12.0f, typeset::Face::Regular);
		}
		return;
	}
	const size_t c0 = list.commands.size(), s0 = name_spots.size();
	const float foot = details_foot; // (the body's buttons are no part of the details' column)
	{
		const RefScope scope(*this, &m);
		paint_ref_body();
	}
	if (!m.identity()) {
		for (size_t k = c0; k < list.commands.size(); ++k) {
			put_command(list, list.commands[k], m);
		}
		for (size_t k = s0; k < name_spots.size(); ++k) {
			name_spots[k].box = m.to_host(name_spots[k].box);
		}
		details_foot = foot;
	}
}

auto Ui::Impl::press_reference_body(const Rect &host, float x, float y) -> bool {
	const RefMap m = ref_map_of(host);
	if (!m.usable || !host.has(x, y)) {
		return false;
	}
	const RefScope scope(*this, &m);
	const float dx = m.ux(x), dy = m.uy(y);
	if (page_shown()) {
		page_press(dx, dy); // (Stage 1295, §13.28) a page's parts
	} else if (compendium_shown()) {
		comp_press(dx, dy); // (Stage 1277, §13.27) its search, its chips, a row
	} else if (ptable_shown()) {
		pt_press(dx, dy); // (Stage 1411) a slot: an open one's page
	}
	return true; // (the body takes what falls on it)
}

// (Stage 1649) typing has one place. The compendium's search, a page's calculator field and the "with ..." search are the body's; the note,
// the calculator and the planner fields are the notebook's. A press outside the body (anywhere else, the notebook's own fields too) gives
// the body's up (the "with" search shut, faded as a press elsewhere on the page shuts it); a press on the body in the tab gives the
// notebook's up. The press itself then sets what it sets: the letters go to the field pressed last.
auto Ui::Impl::ref_focus_press(float x, float y) -> void {
	RefMap host;
	if (ref_host_at(x, y, host) == nullptr) {
		comp_focus = false;
		page_focus.clear();
		if (pred_picking) {
			pred_picking = false;
			pred_pick_from = cards::share(pred_pick_from, true, pred_pick_since, a11y_clock);
			pred_pick_since = a11y_clock;
		}
	} else if (!host.identity()) {
		note_focus = 0;
		calc_focus = -1;
		plan_focus.clear();
	}
}

auto Ui::Impl::ref_tab_press(float x, float y) -> bool {
	return ref_tab_open && press_reference_body(ref_tab_rect, x, y);
}

auto Ui::Impl::paint_reference_tab() -> void {
	if (ref_tab_open) {
		paint_reference_body(ref_tab_rect);
	}
}

auto Ui::Impl::body_locate(std::string_view what, Rect &r) const -> bool {
	if (what.starts_with("ptable:")) { // (Stage 1411) a slot of the periodic table, while it is shown
		return pt_locate(what, r);
	}
	if (what.starts_with("compendium:")) { // (Stage 1277, §13.27) the compendium's, while its page is shown: a row all in its list
		if (!compendium_shown()) {
			return false;
		}
		const std::string_view rest = what.substr(11);
		if (rest == "search") {
			r = comp_search();
			return true;
		}
		if (rest == "ptable") { // (Stage 1581; the strip's "elements" entry's door: not in a puzzle)
			r = comp_ptable_rect();
			return ptable_door();
		}
		for (const auto &[name, chip] : comp_chips()) {
			if (name == what) {
				r = chip;
				return true;
			}
		}
		if (rest.starts_with("open:")) { // (Stage 1295) a row's "›", at its right end
			Rect row;
			if (!comp_row_rect(rest.substr(5), row)) {
				return false;
			}
			r = comp_open_rect(row);
			return true;
		}
		return rest.find(':') == std::string_view::npos && comp_row_rect(rest, r);
	}
	if (what.starts_with("page:")) { // (Stage 1295) a page's part, all within its view; the page itself
		return page_locate(what, r);
	}
	return false;
}

void Ui::set_reference_tab(float x, float y, float w, float h, bool open) {
	impl_->ref_tab_rect = Rect{ x, y, w, h };
	impl_->ref_tab_open = open && std::isfinite(x) && std::isfinite(y) && std::isfinite(w) && std::isfinite(h);
}

void Ui::reference_least(float width, float &least_w, float &least_h) {
	least_w = std::max(width, REF_MIN_S * REF_DESIGN_W);
	least_h = REF_MIN_H * std::min(1.0f, least_w / REF_DESIGN_W);
}

} // namespace lab
