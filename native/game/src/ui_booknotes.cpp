// The booknotes (GAME_SPEC §13.1, Stage 679; docs/TDD_679_SCREEN_UX.md; the user, 2026-12-21: "The supply cabinet and
// outbox should be hidden by default, with a small booknote indication of their positions, when the cursor is over the
// booknotes, they should pop up and be available for interaction. When the cursor leaves them, they hide again. Same
// should be true for all panels on screen."): a small tab on the screen's edge for each panel, beside where it opens. The
// panel opens beside its tab while the pointer is over its booknote or over it, and shuts once the pointer has left
// both; a press on a booknote pins its panel open, or lets it go; the debug view keeps the details open.
//
// Each panel is laid out, pressed and named in a space of its own past the screen's right edge (PANEL_SPACE apart), as
// the cabinet and the outbox lay beyond the view before (Stage 290): nothing of the room's view is ever taken for a
// panel's. Where it is open it is shown that far to the left: a point of the screen over it moved into its space
// (to_panel), a point of its space onto the screen (from_panel), the draw list's commands on their way to the host
// (onto_screen)
#include "ui_impl.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

auto Ui::Impl::booknotes(bool left) -> std::vector<Drawer> {
	if (left) {
		return { Drawer::Supplies, Drawer::Storage };
	}
	return { Drawer::Details };
}

auto Ui::Impl::drawer_shown(Drawer d) const -> bool {
	if (d == Drawer::None) {
		return false;
	}
	if (d == Drawer::Details && debug_open) {
		return true; // (the debug view: the details in full, kept open)
	}
	if (d == Drawer::Circuit) {
		return !opened.empty() && circuit_panel().x >= 4 * PANEL_SPACE; // (opened beside the cabinet, to work inside)
	}
	const Side &side = side_of(d);
	return side.hover == d || (side.hover == Drawer::None && side.pinned == d);
}

auto Ui::Impl::space_of(Drawer d) -> float {
	switch (d) {
	case Drawer::Supplies:
		return PANEL_SPACE;
	case Drawer::Storage:
		return 2 * PANEL_SPACE;
	case Drawer::Details:
		return 3 * PANEL_SPACE;
	case Drawer::Circuit:
		return 4 * PANEL_SPACE;
	case Drawer::None:
		break;
	}
	return 0.0f;
}

auto Ui::Impl::drawer_in(float x) -> Drawer {
	if (!std::isfinite(x)) {
		return Drawer::None;
	}
	switch (static_cast<int>(std::floor((x + PANEL_SPACE / 2) / PANEL_SPACE))) {
	case 1:
		return Drawer::Supplies;
	case 2:
		return Drawer::Storage;
	case 3:
		return Drawer::Details;
	case 4:
		return Drawer::Circuit;
	default:
		break;
	}
	return Drawer::None;
}

auto Ui::Impl::panel_open(Drawer d) const -> Rect {
	Rect r{};
	switch (d) {
	case Drawer::Circuit:
		r = circuit_panel();
		break;
	case Drawer::Supplies:
		r = CABINET;
		break;
	case Drawer::Storage:
		r = OUTBOX;
		break;
	case Drawer::Details:
		r = READOUT;
		break;
	case Drawer::None:
		return r;
	}
	r.x -= space_of(d);
	return r;
}

auto Ui::Impl::to_panel(float &x, float &y, bool through_right) const -> bool {
	for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) { // (an opened circuit over Storage)
		// (Stage 1191) `through_right`: the details the right button opened, not yet gone to, passed (what lies under them)
		if (drawer_shown(d) && panel_open(d).has(x, y) && !(through_right && under_details_by_right(d))) {
			x += space_of(d);
			return true;
		}
	}
	return false;
}

auto Ui::Impl::from_panel(float &x, float &y) const -> bool {
	(void)y;
	const Drawer d = drawer_in(x);
	if (d == Drawer::None) {
		return true;
	}
	if (!drawer_shown(d)) {
		return false;
	}
	x -= space_of(d);
	return true;
}

namespace {

// a booknote's tab on the screen's edge: the note with a margin about it (what the pointer may cross it by)
Rect tab_of(Rect note) {
	return Rect{ note.x, note.y - 8.0f, note.w, note.h + 16.0f };
}

} // namespace

// (the user, 2026-12-21: "a small booknote indication of their positions") each beside where its panel opens: Supplies
// and the details level with the room's middle, Storage low, by the outbox; the way from a note to its panel never
// leaves the panel's reach (a straight move from a note far from its panel crossed the bench and shut it)
auto Ui::Impl::booknote_rect(Drawer d) -> Rect {
	const bool left = on_left(d);
	for (const Drawer n : booknotes(left)) {
		if (n == d) {
			const float top = d == Drawer::Storage ? OUTBOX.y + 8.0f : BOOKNOTE_TOP + 8.0f;
			return Rect{ left ? 0.0f : 1920.0f - BOOKNOTE_W, top, BOOKNOTE_W, BOOKNOTE_H };
		}
	}
	return Rect{};
}

auto Ui::Impl::booknote_name(Drawer d) -> const char * {
	switch (d) {
	case Drawer::Supplies:
		return "supplies";
	case Drawer::Storage:
		return "storage";
	case Drawer::Details:
		return "details";
	case Drawer::Circuit:
	case Drawer::None:
		break;
	}
	return "";
}

auto Ui::Impl::booknote_label(Drawer d) const -> std::string {
	if (d == Drawer::Details && tutorial) {
		// (its card heads the details' panel while one runs) its step on the booknote: a step passed is seen with the
		// panel shut (Dev, 2026-12-21: what the text player says, a player by the pointer sees)
		const TutorialView &t = tutorial->view();
		if (t.steps <= 0) return "tutorial";
		if (t.state == TutorialView::Complete) return "done";
		return text_of("step %.0f/%.0f", t.step < t.steps ? t.step + 1 : t.steps, t.steps);
	}
	return booknote_name(d);
}

auto Ui::Impl::booknote_at(float x, float y) -> bool {
	for (const bool left : { true, false }) {
		for (const Drawer d : booknotes(left)) {
			if (tab_of(booknote_rect(d)).has(x, y)) {
				return true;
			}
		}
	}
	return false;
}

auto Ui::Impl::under_details_by_right(Drawer d) const -> bool {
	return d == Drawer::Details && details_by_right && right_notes.pinned != Drawer::Details;
}

auto Ui::Impl::at_right_press(float x, float y) const -> bool {
	return under_details_by_right(Drawer::Details) && std::fabs(x - right_x) <= 4.0f && std::fabs(y - right_y) <= 4.0f;
}

auto Ui::Impl::right_holds(float x, float y) const -> bool {
	if (!drawer_shown(Drawer::Details) || !panel_open(Drawer::Details).has(x, y)) {
		return false;
	}
	if (!name_through(x, y, {}, false).empty()) {
		return true;
	}
	// (Stage 1191, its own gate: the author's inspector, its fields and buttons pressed where they are but not named by
	// name_at) what the inspector shows there, as its press takes it
	float ix = x, iy = y;
	to_panel(ix, iy);
	for (const InspectWidget &w : inspector_layout()) {
		if (!w.name.empty() && w.r.has(ix, iy)) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::under_panel(float x, float y, bool held) const -> bool {
	return booknote_at(x, y) || help_at(x, y) || panel_over(x, y, held) != Drawer::None; // (Stage 1171: and the help's card)
}

auto Ui::Impl::panel_over(float x, float y, bool held) const -> Drawer {
	for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) {
		// (Stage 1028) the details the right button opened, `held` false: what lies under them is found there, as a press on
		// it shuts them
		if (drawer_shown(d) && panel_open(d).has(x, y) && (held || !under_details_by_right(d))) {
			return d;
		}
	}
	return Drawer::None;
}

auto Ui::Impl::booknotes_hover(float x, float y) -> void {
	if (const Drawer d = drawer_in(x); d != Drawer::None) {
		if (d != Drawer::Circuit) {
			side_of(d).hover = d; // (a point of a panel's own space, as the keys press there: it stays open)
		}
		return;
	}
	for (const bool left : { true, false }) {
		Side &side = left ? left_notes : right_notes;
		Drawer over = Drawer::None;
		for (const Drawer d : booknotes(left)) {
			if (booknote_rect(d).has(x, y)) {
				over = d;
			}
		}
		if (over != Drawer::None) {
			side.hover = over;
			continue;
		}
		if (side.hover == Drawer::None) {
			continue;
		}
		// kept while the pointer is over the open panel, its tab, or the gap between them at the panel's height: the hand
		// gone off it toward the bench, with what it took or with nothing, it shuts, the bench it covered seen again
		// (pinned, it stays)
		const Rect open = panel_open(side.hover);
		const Rect reach = left ? Rect{ 0.0f, open.y, open.x + open.w, open.h } : Rect{ open.x, open.y, 1920.0f - open.x, open.h };
		if (!left && side.hover == Drawer::Details && details_by_right) { // (Stage 1028) opened by the right button
			// (held while the pointer goes to them; once on what they hold, as any hovered panel. Stage 1191: over what lies under
			// them where they hold nothing, still held, so a press there is its own and shuts them (press); and at the point the
			// right button opened them, within a press's own wobble: its release there the item's, as its press was)
			details_by_right = !reach.has(x, y) || at_right_press(x, y) || !right_holds(x, y);
			continue;
		}
		if (!reach.has(x, y) && !tab_of(booknote_rect(side.hover)).has(x, y) && !name_holds(side.hover, x, y)) {
			side.hover = Drawer::None; // (Stage 1254: kept while a card of a name in it holds the pointer, or is pinned)
		}
	}
}

std::array<int, 4> Ui::booknotes_open() const {
	const Impl &m = *impl_;
	return { static_cast<int>(m.left_notes.hover), static_cast<int>(m.left_notes.pinned), static_cast<int>(m.right_notes.hover), static_cast<int>(m.right_notes.pinned) };
}

void Ui::set_booknotes_open(const std::array<int, 4> &open) {
	Impl &m = *impl_;
	m.collect();
	m.left_notes = { static_cast<Impl::Drawer>(open[0]), static_cast<Impl::Drawer>(open[1]) };
	m.right_notes = { static_cast<Impl::Drawer>(open[2]), static_cast<Impl::Drawer>(open[3]) };
}

auto Ui::Impl::booknote_press(float x, float y) -> bool {
	for (const bool left : { true, false }) {
		for (const Drawer d : booknotes(left)) {
			if (booknote_rect(d).has(x, y)) {
				Side &side = side_of(d);
				side.pinned = side.pinned == d ? Drawer::None : d;
				side.hover = d;
				return true;
			}
		}
	}
	return false;
}

auto Ui::Impl::paint_booknotes() -> void {
	for (const bool left : { true, false }) {
		const std::vector<Drawer> notes = booknotes(left);
		for (const Drawer d : notes) {
			const Rect r = booknote_rect(d);
			rect_fill(tab_of(r), PANEL_FILL);
			if (drawer_shown(d)) {
				rect_fill(r, BUTTON_ON); // (the tree reads it so: on)
			}
			const std::string label = booknote_label(d);
			text(r.cx() - 4.2f * static_cast<float>(label.size()), r.y + 30.0f, label, INK, 15);
			if (side_of(d).pinned == d) {
				circle(left ? r.x + r.w - 14.0f : r.x + 14.0f, r.y + 10.0f, 3.0f, INK); // (pinned open)
			}
		}
	}
}

auto Ui::Impl::onto_screen(const DrawList &painted) -> const DrawList & {
	DrawList &out = shown_list;
	out.commands.clear();
	out.points = painted.points;
	out.text = painted.text;
	out.images = painted.images;
	out.above = -1;
	// where a point of a shut panel's space is drawn from the screen: its booknote's middle
	const auto noted = [&](Drawer d, float &x, float &y) {
		const Rect b = booknote_rect(d);
		x = b.cx();
		y = b.cy();
	};
	for (size_t k = 0; k < painted.commands.size(); ++k) {
		if (out.above < 0 && static_cast<int32_t>(k) >= painted.above) {
			out.above = static_cast<int32_t>(out.commands.size());
		}
		DrawCommand c = painted.commands[k];
		if (c.type == DrawCommand::Line) {
			const Drawer a = drawer_in(c.x), b = drawer_in(c.w);
			if (a != Drawer::None && b != Drawer::None && !drawer_shown(a) && !drawer_shown(b)) {
				continue; // (all of it within shut panels)
			}
			if (a != Drawer::None) {
				if (drawer_shown(a)) {
					c.x -= space_of(a);
				} else {
					noted(a, c.x, c.y);
				}
			}
			if (b != Drawer::None) {
				if (drawer_shown(b)) {
					c.w -= space_of(b);
				} else {
					noted(b, c.w, c.h);
				}
			}
			out.commands.push_back(c);
			continue;
		}
		const float anchor = c.type == DrawCommand::Polygon && c.count > 0 ? painted.points[2 * static_cast<size_t>(c.first)] : c.x;
		const Drawer d = drawer_in(anchor);
		if (d == Drawer::None) {
			out.commands.push_back(c);
			continue;
		}
		if (!drawer_shown(d)) {
			continue;
		}
		const float dx = space_of(d);
		if (c.type == DrawCommand::Polygon) {
			for (int32_t p = 0; p < c.count; ++p) {
				out.points[2 * static_cast<size_t>(c.first + p)] -= dx;
			}
		} else {
			c.x -= dx;
		}
		out.commands.push_back(c);
	}
	if (out.above < 0) {
		out.above = static_cast<int32_t>(out.commands.size());
	}
	return out;
}

// (Stage 679, GAME_SPEC §13.1 "In focus"; the user, 2026-12-21: "instead of a box border, and actual thick white outline
// of the selected element complex, to signify it's in focus. The outline should be of the actual vessel, and the attached
// instruments and elements, not its bounding box"; the inbox's question 167: a thin dark edge outside the white, and
// "attached" what stands in or on it and moves with it) An item and what moves with it: what is on its mouth, what
// stands in it, what it holds in its places, and theirs in turn
std::vector<int> Ui::Impl::complex_of(int index) const {
	std::vector<int> out;
	const int n = static_cast<int>(view.items.size());
	if (index < 0 || index >= n) {
		return out;
	}
	out.push_back(index);
	for (size_t k = 0; k < out.size(); ++k) {
		const int at = out[k];
		const ItemView &a = view.items[static_cast<size_t>(at)];
		for (int j = 0; j < n; ++j) {
			const ItemView &b = view.items[static_cast<size_t>(j)];
			const bool rides = b.on == at || a.holds == j || (!b.stands_in.empty() && b.stands_in == a.id) || b.held_by == at;
			if (rides && visible(j) && std::find(out.begin(), out.end(), j) == out.end()) {
				out.push_back(j);
			}
		}
	}
	return out;
}

// what is joined to a complex only by a line of its own: a tubing's other end, an electrode's lead's meter, a part rigged
// to one of its controls, a monitor or a notice part watching it, a viewer's probe on it
std::vector<int> Ui::Impl::joined_to(const std::vector<int> &complex) const {
	std::vector<int> out;
	const auto in = [&](int i) { return std::find(complex.begin(), complex.end(), i) != complex.end(); };
	const auto add = [&](int i) {
		if (i >= 0 && !in(i) && visible(i) && std::find(out.begin(), out.end(), i) == out.end()) {
			out.push_back(i);
		}
	};
	const auto index_of = [&](std::string_view id) {
		id = id.substr(0, id.find('.')); // ("meter.com": the meter)
		for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
			if (view.items[static_cast<size_t>(i)].id == id) {
				return i;
			}
		}
		return -1;
	};
	for (const TubingView &t : view.tubings) {
		if (t.a.item >= 0 && in(t.a.item)) {
			add(t.b.item);
		}
		if (t.b.item >= 0 && in(t.b.item)) {
			add(t.a.item);
		}
	}
	for (const auto &[x, y] : view.leads) {
		const int a = index_of(x), b = index_of(y);
		if (a >= 0 && in(a)) {
			add(b);
		}
		if (b >= 0 && in(b)) {
			add(a);
		}
	}
	for (const int c : complex) {
		const std::string &id = view.items[static_cast<size_t>(c)].id;
		for (const Rig &r : view.rigs) {
			if (r.item == id) {
				add(index_of(r.from));
			}
		}
		for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
			const ItemView &v = view.items[static_cast<size_t>(i)];
			if ((v.part.watching && v.part.quantity.item == id) || (!v.probe_on.empty() && v.probe_on == id)) {
				add(i);
			}
		}
	}
	return out;
}

std::string Ui::Impl::focus_ring_key(const std::vector<int> &parts, float width) const {
	std::string key = text_of("%.2f", width);
	for (const int j : parts) {
		const ItemView &v = view.items[static_cast<size_t>(j)];
		const Rect r = on_screen(drawn(j));
		char at[160];
		std::snprintf(at, sizeof at, "|%d %.2f %.2f %.2f %.2f %.4f %d", j, r.x, r.y, r.w, r.h, v.tilt, v.inverted ? 1 : 0);
		key += at;
	}
	return key;
}

// The ring about parts drawn together: their shapes filled on a mask of the screen's pixels about them (a vessel of
// glassware by its outside's profile, row by row, upright; anything else by its drawn rectangle), each pixel's distance
// from them (a chamfer of 3 and 4, a pixel 3), and the pixels FOCUS_GAP to FOCUS_GAP + width away white, the next
// FOCUS_EDGE dark; as spans a row, a span the same in the next rows one span
auto Ui::Impl::focus_ring(const std::vector<int> &parts, float width) const -> FocusRing {
	FocusRing ring;
	if (parts.empty()) {
		return ring;
	}
	const float reach = FOCUS_GAP + width + FOCUS_EDGE + 2.0f;
	float l = 1.0e9f, t = 1.0e9f, r = -1.0e9f, b = -1.0e9f;
	for (const int j : parts) {
		const Rect d = on_screen(drawn(j)); // (the screen's pixels: the ring as thick at any zoom)
		l = std::min(l, d.x), t = std::min(t, d.y), r = std::max(r, d.x + d.w), b = std::max(b, d.y + d.h);
	}
	// (within the view's part of the screen: what the view puts past it is not seen)
	const int x0 = static_cast<int>(std::floor(std::max(l - reach, VIEWED.x))), y0 = static_cast<int>(std::floor(std::max(t - reach, VIEWED.y)));
	const int x1 = static_cast<int>(std::ceil(std::min(r + reach, VIEWED.x + VIEWED.w))), y1 = static_cast<int>(std::ceil(std::min(b + reach, VIEWED.y + VIEWED.h)));
	const int w = x1 - x0, h = y1 - y0;
	if (w <= 0 || h <= 0) {
		return ring;
	}
	constexpr int FAR = 1 << 20;
	std::vector<int> d(static_cast<size_t>(w) * static_cast<size_t>(h), FAR);
	for (const int j : parts) {
		const ItemView &v = view.items[static_cast<size_t>(j)];
		const Rect at = on_screen(drawn(j));
		const glass::Vessel *g = glass_of(v);
		const bool shaped = g != nullptr && g->height > 0.0 && at.h > 0.0f && v.tilt == 0.0 && !v.inverted;
		const int ya = std::max(0, static_cast<int>(std::floor(at.y)) - y0), yb = std::min(h, static_cast<int>(std::ceil(at.y + at.h)) - y0);
		for (int y = ya; y < yb; ++y) {
			const float mid = static_cast<float>(y + y0) + 0.5f;
			float xa = at.x, xb = at.x + at.w;
			if (shaped) {
				const double cm = static_cast<double>(at.y + at.h - mid) * g->height / static_cast<double>(at.h);
				const float half = static_cast<float>(g->radius_outside(cm) * static_cast<double>(at.h) / g->height);
				xa = at.cx() - half;
				xb = at.cx() + half;
			}
			for (int x = std::max(0, static_cast<int>(std::ceil(xa - 0.5f)) - x0); x < w && static_cast<float>(x + x0) + 0.5f < xb; ++x) {
				d[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)] = 0;
			}
		}
	}
	const auto at = [&](int x, int y) -> int & { return d[static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)]; };
	for (int y = 0; y < h; ++y) {
		for (int x = 0; x < w; ++x) {
			int &c = at(x, y);
			if (x > 0) c = std::min(c, at(x - 1, y) + 3);
			if (y > 0) {
				c = std::min(c, at(x, y - 1) + 3);
				if (x > 0) c = std::min(c, at(x - 1, y - 1) + 4);
				if (x + 1 < w) c = std::min(c, at(x + 1, y - 1) + 4);
			}
		}
	}
	for (int y = h - 1; y >= 0; --y) {
		for (int x = w - 1; x >= 0; --x) {
			int &c = at(x, y);
			if (x + 1 < w) c = std::min(c, at(x + 1, y) + 3);
			if (y + 1 < h) {
				c = std::min(c, at(x, y + 1) + 3);
				if (x + 1 < w) c = std::min(c, at(x + 1, y + 1) + 4);
				if (x > 0) c = std::min(c, at(x - 1, y + 1) + 4);
			}
		}
	}
	const float white_in = 3.0f * FOCUS_GAP, white_out = 3.0f * (FOCUS_GAP + width), dark_out = 3.0f * (FOCUS_GAP + width + FOCUS_EDGE);
	// each row's spans of a kind; one the same as the row before's lengthens that row's
	const auto spans = [&](float lo, float hi, std::vector<std::array<float, 4>> &out) {
		std::vector<size_t> open; // the spans of the row before, by their index in `out`
		for (int y = 0; y < h; ++y) {
			std::vector<size_t> now;
			for (int x = 0; x < w;) {
				const float c = static_cast<float>(at(x, y));
				if (!(c > lo && c <= hi)) {
					++x;
					continue;
				}
				int e = x;
				while (e < w && static_cast<float>(at(e, y)) > lo && static_cast<float>(at(e, y)) <= hi) {
					++e;
				}
				const float sx = static_cast<float>(x + x0), sw = static_cast<float>(e - x);
				size_t same = out.size();
				for (const size_t o : open) {
					if (out[o][0] == sx && out[o][2] == sw) {
						same = o;
						break;
					}
				}
				if (same < out.size()) {
					out[same][3] += 1.0f;
				} else {
					out.push_back({ sx, static_cast<float>(y + y0), sw, 1.0f });
				}
				now.push_back(same < out.size() ? same : out.size() - 1);
				x = e;
			}
			open = std::move(now);
		}
	};
	spans(white_in, white_out, ring.white);
	spans(white_out, dark_out, ring.dark);
	return ring;
}

// (Stage 679) the chosen's outlines, faded in over FOCUS_FADE_S of the screen's own time as the choice changes, the last
// choice's faded out as long (SM1: nothing on the screen comes in one frame); the joined's thin line under the pointer
std::vector<int> Ui::Impl::focus_chosen() const {
	std::vector<int> now;
	for (const int i : group) {
		if (i != drag && !(alongside.on && i == alongside.drag) && visible(i)) {
			now.push_back(i);
		}
	}
	if (const LabelRing *ring = open_ring()) { // (Stage 1246) a focused label's vessel
		for (const HudLabel &l : hud_labels) {
			if (l.name == ring->label) {
				const int i = item_index(l.item);
				if (i >= 0 && i != drag && std::find(now.begin(), now.end(), i) == now.end()) {
					now.push_back(i);
				}
			}
		}
	}
	return now;
}

void Ui::Impl::focus_follow() {
	if (std::vector<int> now = focus_chosen(); now != focus_now) {
		focus_before = std::move(focus_now);
		focus_now = std::move(now);
		focus_changed_at = a11y_clock;
	}
}

void Ui::Impl::paint_focus_outline() {
	focus_follow(); // (a choice painted before a frame has passed: from now)
	const float share = static_cast<float>(std::clamp((a11y_clock - focus_changed_at) / static_cast<double>(FOCUS_FADE_S), 0.0, 1.0));
	if (focus_rings.size() > 64) {
		focus_rings.clear();
	}
	const auto paint_ring = [&](const std::vector<int> &parts, float width, float alpha) {
		if (alpha <= 0.0f || parts.empty()) {
			return;
		}
		const std::string key = focus_ring_key(parts, width);
		auto found = focus_rings.find(key);
		if (found == focus_rings.end()) {
			found = focus_rings.emplace(key, focus_ring(parts, width)).first;
		}
		const int a = static_cast<int>(std::lround(255.0f * alpha));
		const int was = room_paint;
		room_paint = 0; // (the ring's spans are the screen's pixels already)
		for (const auto &s : found->second.dark) {
			rect_fill(Rect{ s[0], s[1], s[2], s[3] }, rgba(20, 24, 30, a));
		}
		for (const auto &s : found->second.white) {
			rect_fill(Rect{ s[0], s[1], s[2], s[3] }, rgba(255, 255, 255, a));
		}
		room_paint = was;
	};
	const auto still = [&](int i) { return i >= 0 && i < static_cast<int>(view.items.size()) && visible(i) && i != drag; };
	for (const int i : focus_before) {
		if (share < 1.0f && still(i) && std::find(focus_now.begin(), focus_now.end(), i) == focus_now.end()) {
			paint_ring(complex_of(i), FOCUS_WIDTH, 1.0f - share);
		}
	}
	for (const int i : focus_now) {
		const std::vector<int> parts = complex_of(i);
		paint_ring(parts, FOCUS_WIDTH, share);
		if (std::find(parts.begin(), parts.end(), hover) != parts.end()) {
			for (const int j : joined_to(parts)) {
				paint_ring(complex_of(j), JOINED_WIDTH, share);
			}
		}
	}
}

} // namespace lab
