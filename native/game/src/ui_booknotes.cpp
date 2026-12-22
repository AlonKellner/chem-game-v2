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

#include <cmath>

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

auto Ui::Impl::to_panel(float &x, float &y) const -> bool {
	for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) { // (an opened circuit over Storage)
		if (drawer_shown(d) && panel_open(d).has(x, y)) {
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

auto Ui::Impl::under_panel(float x, float y) const -> bool {
	if (booknote_at(x, y)) {
		return true;
	}
	for (const Drawer d : { Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) {
		if (drawer_shown(d) && panel_open(d).has(x, y)) {
			return true;
		}
	}
	return false;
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
		if (!reach.has(x, y) && !tab_of(booknote_rect(side.hover)).has(x, y)) {
			side.hover = Drawer::None;
		}
	}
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

} // namespace lab
