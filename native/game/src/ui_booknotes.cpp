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
#include "lab/drawable.hpp"
#include "lab/names.hpp"
#include "lab/mixtures.hpp"
#include "lab/text_metrics.hpp"
#include "ui_impl.hpp"

#include "lab/look_b.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace lab {

auto Ui::Impl::booknotes(bool left) -> std::vector<Drawer> {
	if (left) {
		return { Drawer::Supplies, Drawer::Storage };
	}
	return { Drawer::Menu, Drawer::Details, Drawer::Tables }; // (Stage 1712: the tables' below the details')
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
	case Drawer::Menu:
		return 5 * PANEL_SPACE;
	case Drawer::Tables:
		return 0.0f; // (Stage 1712: on the screen itself)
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
	case 5:
		return Drawer::Menu;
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
	case Drawer::Menu:
		r = MENU_CARD;
		break;
	case Drawer::Tables:
		r = TABLES;
		break;
	case Drawer::None:
		return r;
	}
	r.x -= space_of(d);
	return r;
}

auto Ui::Impl::drawn_shown(Drawer d) const -> bool {
	return slides(d) ? drawn_share[static_cast<size_t>(d)] > 0.0 : drawer_shown(d);
}

auto Ui::Impl::drawn_shift(Drawer d) const -> float {
	if (!slides(d)) {
		return space_of(d);
	}
	// (eased: smooth at both ends; the left's past the screen's left edge, the details' past its right, at 0)
	const double t = std::clamp(drawn_share[static_cast<size_t>(d)], 0.0, 1.0), e = t * t * (3.0 - 2.0 * t);
	const Rect open = panel_open(d);
	const float away = on_left(d) ? open.x + open.w : open.x - 1920.0f;
	return space_of(d) + static_cast<float>(1.0 - e) * away;
}

auto Ui::Impl::drawn_open(Drawer d) const -> Rect {
	if (!drawn_shown(d)) {
		return Rect{};
	}
	Rect r = panel_open(d);
	r.x -= drawn_shift(d) - space_of(d);
	return r;
}

// (sliding shut it is shut: nothing of it pressed or named, as a shut panel's; it is only drawn going)
auto Ui::Impl::hit_open(Drawer d) const -> Rect {
	return !drawer_shown(d) ? Rect{} : sliding(d) ? drawn_open(d) : panel_open(d);
}

auto Ui::Impl::hit_shift(Drawer d) const -> float {
	return drawer_shown(d) && sliding(d) ? drawn_shift(d) : space_of(d);
}

auto Ui::Impl::to_panel(float &x, float &y, bool through_right) const -> bool {
	if (hit_open(Drawer::Tables).has(x, y) && !hit_open(Drawer::Menu).has(x, y)) {
		return false; // (Stage 1712) the tables' panel is the screen's own, painted over the details the debug view keeps open: a point of it is its own
	}
	for (const Drawer d : { Drawer::Menu, Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) { // (an opened circuit over Storage)
		// (Stage 1191) `through_right`: the details the right button opened, not yet gone to, passed (what lies under them)
		// (Stage 1326) sliding in, it passes over the booknotes at its edge: they stay theirs (on_booknote), so a press on the
		// tab the hand went to pins its panel at once, as it does a frame before the rest opens it or once it has settled
		if (hit_open(d).has(x, y) && !(through_right && under_details_by_right(d)) && !(sliding(d) && on_booknote(x, y))) { // (as drawn, sliding)
			x += hit_shift(d);
			return true;
		}
	}
	return false;
}

auto Ui::Impl::on_booknote(float x, float y) -> bool {
	for (const bool left : { true, false }) {
		for (const Drawer d : booknotes(left)) {
			if (booknote_rect(d).has(x, y)) { // (where booknote_press takes a press)
				return true;
			}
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
	if (!(hit_open(d).w > 0.0f)) {
		return false;
	}
	x -= hit_shift(d); // (Stage 1326: as drawn, sliding)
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
			if (d == Drawer::Menu) {
				return CLOCK_PILL; // (Stage 779: the clock's pill, its menu under it)
			}
			const float top = d == Drawer::Storage ? OUTBOX.y + 8.0f : d == Drawer::Tables ? BOOKNOTE_TOP + 8.0f + BOOKNOTE_H + BOOKNOTE_GAP : BOOKNOTE_TOP + 8.0f; // (Stage 1712: the tables' under the details')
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
	case Drawer::Menu:
		return "clock";
	case Drawer::Tables:
		return "tables";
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
	return booknote_at(x, y) || help_at(x, y) || (next_at(x, y) && !hand_busy()) || panel_over(x, y, held) != Drawer::None; // (Stage 1171: and the help's card) (Stage 1670: and the next button, while the hand is empty and the pointer up: otherwise the point is the room's, where the thing goes)
}

auto Ui::Impl::panel_over(float x, float y, bool held) const -> Drawer {
	for (const Drawer d : { Drawer::Menu, Drawer::Tables, Drawer::Circuit, Drawer::Supplies, Drawer::Storage, Drawer::Details }) { // (Stage 1712: the tables' over the details, under the clock's menu)
		// (Stage 1028) the details the right button opened, `held` false: what lies under them is found there, as a press on
		// it shuts them
		if (hit_open(d).has(x, y) && (held || !under_details_by_right(d)) && !(sliding(d) && on_booknote(x, y))) { // (Stage 1326: as drawn, sliding)
			return d;
		}
	}
	return Drawer::None;
}

auto Ui::Impl::booknotes_hover(float x, float y) -> void {
	note_px = x;
	note_py = y;
	help_follow(x, y); // (Stage 1382) the puzzle's help card, folded to its tab
	if (const Drawer d = drawer_in(x); d != Drawer::None) {
		if (kb_pressing && right_notes.hover == Drawer::Tables && !on_left(d)) {
			return; // (Stage 1712) a press by the keys on a name in the details opened the tables' panel: its release, at the same point of the details' space, shuts nothing
		}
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
		// (Stage 1326) over a booknote its panel opens once the pointer has rested there (booknotes_rest): one brushed on the
		// way elsewhere opens nothing (the supplies' opened and shut in 70 ms at a tutorial step's start, a person's hand
		// crossing its tab); while it rests, what is open on its side is kept
		if (over != Drawer::None) {
			if (over == side.hover) {
				side.resting = Drawer::None;
			} else if (side.resting != over) {
				side.resting = over;
				side.rest_since = notes_clock;
			}
			continue;
		}
		side.resting = Drawer::None;
		if (side.hover == Drawer::None) {
			continue;
		}
		// kept while the pointer is over the open panel, its tab, or the gap between them at the panel's height: the hand
		// gone off it toward the bench, with what it took or with nothing, it shuts, the bench it covered seen again
		// (pinned, it stays). (Stage 779) And over the gap between its tab and the panel whichever way it opens: the clock's
		// menu, under its pill, shut as a hand went down from the pill into it, over the few pixels between them
		const Rect open = panel_open(side.hover), tab = tab_of(booknote_rect(side.hover));
		const Rect reach = left ? Rect{ 0.0f, open.y, open.x + open.w, open.h } : Rect{ open.x, open.y, 1920.0f - open.x, open.h };
		if (!left && side.hover == Drawer::Details && details_by_right) { // (Stage 1028) opened by the right button
			// (held while the pointer goes to them; once on what they hold, as any hovered panel. Stage 1191: over what lies under
			// them where they hold nothing, still held, so a press there is its own and shuts them (press); and at the point the
			// right button opened them, within a press's own wobble: its release there the item's, as its press was)
			details_by_right = !reach.has(x, y) || at_right_press(x, y) || !right_holds(x, y);
			continue;
		}
		if (!fold_keeps(tab, open, reach, x, y) && !name_holds(side.hover, x, y)) { // (Stage 1382: the rule the help's card keeps too)
			side.hover = Drawer::None; // (Stage 1254: kept while a card of a name in it holds the pointer, or is pinned)
		}
	}
}

auto Ui::Impl::booknotes_rest(double seconds) -> void {
	notes_clock += seconds > 0.0 ? seconds : 0.0;
	for (Side *side : { &left_notes, &right_notes }) {
		if (side->resting == Drawer::None) {
			continue;
		}
		if (!booknote_rect(side->resting).has(note_px, note_py) || side->resting == Drawer::Tables) {
			side->resting = Drawer::None; // (the tables' panel opens by a press, never by a rest: Stage 1712)
		} else if (kb_shown && note_px == kb_still_px && note_py == kb_still_py) {
			side->rest_since = notes_clock; // (Stage 1712) the keys have the focus and the pointer has not moved since: its rest opens nothing
		} else if (notes_clock - side->rest_since >= BOOKNOTE_REST_S - 1e-9) {
			side->hover = side->resting;
			side->resting = Drawer::None;
		}
	}
	help_rest(); // (Stage 1382) the help card's tab by the same rest
	panels_slide(seconds);
}

auto Ui::Impl::panels_slide(double seconds) -> void {
	for (const Drawer d : { Drawer::Supplies, Drawer::Storage, Drawer::Tables }) {
		double &in = drawn_share[static_cast<size_t>(d)];
		const double aim = drawer_shown(d) ? 1.0 : 0.0, step = seconds > 0.0 ? seconds / PANEL_SLIDE_S : 0.0;
		in = aim > in ? std::min(aim, in + step) : std::max(aim, in - step);
	}
	tables_sync(); // (Stage 1712) the tables' body follows its panel
}

std::vector<std::pair<std::string, bool>> Ui::escape_takers() const { return impl_->escape_takers(); }

std::array<int, 4> Ui::booknotes_open() const { return booknotes_state().open; }

void Ui::set_booknotes_open(const std::array<int, 4> &open) { // (Stage 1326) settled where it stands, no rest begun
	Booknotes notes = booknotes_state();
	notes.open = open;
	notes.resting = {};
	notes.rested_s = {};
	set_booknotes_state(notes);
}

Ui::Booknotes Ui::booknotes_state() const {
	const Impl &m = *impl_;
	Booknotes out;
	out.open = { static_cast<int>(m.left_notes.hover), static_cast<int>(m.left_notes.pinned), static_cast<int>(m.right_notes.hover), static_cast<int>(m.right_notes.pinned) };
	out.drawn = { m.drawn_share[static_cast<size_t>(Impl::Drawer::Supplies)], m.drawn_share[static_cast<size_t>(Impl::Drawer::Storage)], m.drawn_share[static_cast<size_t>(Impl::Drawer::Tables)] };
	out.resting = { static_cast<int>(m.left_notes.resting), static_cast<int>(m.right_notes.resting) };
	out.rested_s = { m.notes_clock - m.left_notes.rest_since, m.notes_clock - m.right_notes.rest_since };
	return out;
}

void Ui::set_booknotes_state(const Booknotes &notes) {
	Impl &m = *impl_;
	m.collect();
	m.left_notes = { static_cast<Impl::Drawer>(notes.open[0]), static_cast<Impl::Drawer>(notes.open[1]) };
	m.right_notes = { static_cast<Impl::Drawer>(notes.open[2]), static_cast<Impl::Drawer>(notes.open[3]) };
	// (Stage 1326) and where they stand in their slide, and a rest on a booknote begun: a walk's screen placed mid-slide
	// draws the panel where the one it stands for drew it, and opens it when that one would
	m.drawn_share[static_cast<size_t>(Impl::Drawer::Supplies)] = notes.drawn[0];
	m.drawn_share[static_cast<size_t>(Impl::Drawer::Storage)] = notes.drawn[1];
	m.drawn_share[static_cast<size_t>(Impl::Drawer::Tables)] = notes.drawn[2];
	m.left_notes.resting = static_cast<Impl::Drawer>(notes.resting[0]);
	m.right_notes.resting = static_cast<Impl::Drawer>(notes.resting[1]);
	m.left_notes.rest_since = m.notes_clock - notes.rested_s[0];
	m.right_notes.rest_since = m.notes_clock - notes.rested_s[1];
}

auto Ui::Impl::booknote_press(float x, float y) -> bool {
	for (const bool left : { true, false }) {
		for (const Drawer d : booknotes(left)) {
			if (booknote_rect(d).has(x, y)) {
				Side &side = side_of(d);
				if (d == Drawer::Tables) {
					right_event(right_panel::Event::HandlePressed); // (the tables' pin is the one function's)
				} else {
					side.pinned = side.pinned == d ? Drawer::None : d;
					side.hover = d;
				}
				panels_slide(d == Drawer::Tables ? 0.0 : 1e300); // (the tables' panel eases in and out as a press asks, SM1: Stage 1712) (Stage 1326) a press is no brush: where it leaves the panels, at once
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
			if (d == Drawer::Menu) {
				paint_clock_pill();
				continue;
			}
			// (Stage 1875, look B) a white tab from the edge, blue while its panel is open (the tree reads it so: on); its name upright, bold
			const bool on = drawer_shown(d);
			card(r, on ? look_b::HEADING : look_b::CARD, look_b::corner_of(r.h), 6);
			const uint32_t ink = on ? look_b::HEADING_INK : look_b::LINK;
			const std::string label = booknote_label(d);
			bold(r.cx() + 6.0f, r.cy() + 4.3f * static_cast<float>(label.size()), label, ink, 16, true);
			if (side_of(d).pinned == d) {
				circle(left ? r.x + r.w - 14.0f : r.x + 14.0f, r.y + 10.0f, 3.0f, ink); // (pinned open)
			}
		}
	}
}

// (Stage 779, the mockup; inbox q335) the clock's pill: running or paused, the lab's time, its speed; the menu's booknote
auto Ui::Impl::paint_clock_pill() -> void {
	const Rect r = CLOCK_PILL;
	const bool on = drawer_shown(Drawer::Menu); // (the tree reads it so: on)
	card(r, on ? look_b::HEADING : look_b::CARD, look_b::corner_of(r.h), 8); // (Stage 1918, look B: as a side tab)
	const uint32_t ink = on ? look_b::HEADING_INK : look_b::INK;
	const float cy = r.cy();
	if (paused) {
		rect_fill(Rect{ r.x + 18, cy - 8, 4, 16 }, ink);
		rect_fill(Rect{ r.x + 26, cy - 8, 4, 16 }, ink);
	} else {
		polygon({ r.x + 18, cy - 9, r.x + 18, cy + 9, r.x + 32, cy }, on ? look_b::HEADING_INK : look_b::GOOD_INK);
	}
	bold(r.x + 44, cy + 7, clock_shown(seconds_of_ticks(view.ticks), speed), ink, 19);
	text(r.x + r.w - 64, cy + 6, speed_text(speed_now()), on ? look_b::HEADING_INK : look_b::INK_QUIET, 16);
	if (right_notes.pinned == Drawer::Menu) {
		circle(r.x + r.w - 12, r.y + 10, 3.0f, ink); // (pinned open)
	}
}

// (Stage 779, the mockup) a knob: its track a ring, the share turned an arc of it in green, its pointer, its name and share
auto Ui::Impl::paint_knob(float cx, float cy, double share, const std::string &name, bool lit) -> void {
	constexpr double PI = 3.14159265358979323846;
	circle(cx, cy, 30.0f, BUTTON);
	circle(cx, cy, 26.0f, rgba(150, 152, 156));
	const auto at = [&](double s, float r, float &x, float &y) {
		const double a = (225.0 - 270.0 * s) * PI / 180.0;
		x = cx + r * static_cast<float>(chem::portable::cos(a));
		y = cy - r * static_cast<float>(chem::portable::sin(a));
	};
	float ax = 0.0f, ay = 0.0f;
	at(0.0, 36.0f, ax, ay);
	for (int k = 1; k <= 36; ++k) {
		float x = 0.0f, y = 0.0f;
		at(static_cast<double>(k) / 36.0, 36.0f, x, y);
		line(ax, ay, x, y, static_cast<double>(k) / 36.0 <= share + 1e-9 ? (lit ? GOOD : DIM) : GRID, 5.0f);
		ax = x, ay = y;
	}
	float x = 0.0f, y = 0.0f;
	at(share, 20.0f, x, y);
	line(cx, cy, x, y, BACKGROUND, 4.0f);
	bold(cx - 4.6f * static_cast<float>(name.size()) - 20.0f, cy + 62.0f, name, INK, 16);
	text(cx - 4.6f * static_cast<float>(name.size()) - 14.0f + 9.2f * static_cast<float>(name.size()), cy + 62.0f, text_of("%.0f %%", 100.0 * share), DIM, 15);
}

// (Stage 779, inbox request 587, the user: "hovering an element opens its HUD even when it is not in focus") the items whose
// card is drawn: the one the pointer (or the keys) is over, or over its card
auto Ui::Impl::card_slid(int key, const Rect &of, Rect place) const -> Rect {
	constexpr float AT_ONCE_PX = 40.0f; // (a place changed by more than this in a frame is another place, not the thing's own motion)
	const double now = a11y_clock;
	const float rx = place.x - of.x, ry = place.y - of.y;
	const auto left = [&](const CardSlide &s) { // (how much of the way is still to go)
		const float t = static_cast<float>(std::clamp((now - s.since) / PANEL_SLIDE_S, 0.0, 1.0));
		return 1.0f - t * t * (3.0f - 2.0f * t);
	};
	CardSlide &s = card_slides[key];
	if (now - s.last > 0.25) { // (not drawn a moment ago: it comes where it stands)
		s = CardSlide{};
	} else if (std::fabs(rx - s.rx) > AT_ONCE_PX || std::fabs(ry - s.ry) > AT_ONCE_PX) {
		const float k = left(s);
		s.dx = s.rx + s.dx * k - rx;
		s.dy = s.ry + s.dy * k - ry;
		s.since = now;
	}
	s.rx = rx;
	s.ry = ry;
	s.last = now;
	const float k = left(s);
	place.x += s.dx * k;
	place.y += s.dy * k;
	return place;
}

auto Ui::Impl::cards_sliding() const -> bool {
	return std::any_of(card_slides.begin(), card_slides.end(), [&](const auto &s) { return a11y_clock - s.second.last < 0.25 && a11y_clock - s.second.since < PANEL_SLIDE_S; });
}

auto Ui::Impl::hud_items() const -> std::vector<int> {
	std::vector<int> out;
	if (debug_open || drawer_shown(Drawer::Details) || drag >= 0 || author.on) {
		return out; // (the details open tell it in full)
	}
	// (Stage 1714) a thing that lies under the tables' open panel shows no card out from behind it: the one hovered while any of it stands in sight (the pointer rests on what is seen of it: hud_hover_follow)
	const auto hidden = [&](int i, float in_sight) {
		const Rect e = on_screen(drawn(i));
		return on_tables(e.cx(), e.cy()) && hit_open(Drawer::Tables).x - e.x < in_sight;
	};
	// (Stage 1749, the user 12-29: "the info card only while the pointer is over the vessel") the card of the hovered vessel alone;
	// a vessel chosen and not hovered has none; with the keys the vessel they are on counts as hovered
	if (const int at = hovered_item(); at >= 0 && !hidden(at, 1.0f)) {
		out.push_back(at);
	}
	return out;
}

// (Stage 779) the item the pointer is over, kept while it is over that item's cards (to reach a knob on one)
// (Stage 779, inbox request 673, the user: "the burner controls still can't be used"; the details "can stay up and
// flicker while the cursor is above the vessel") a hand on its way crosses other things: the card shown changes only
// once the pointer has stayed with another thing (or with nothing) HOVER_SWITCH_S, so a card is never lost on the way
// to it, nor another's flashed up on the way; the layer told is the last one pointed at (on the bar or in the glass),
// kept while its card is
auto Ui::Impl::hud_hover_follow(float x, float y, float lx, float ly) -> void {
	// (Stage 1764) the pointer on a burner's card or within reach of one of its knobs (the dials reach out of the card)
	const auto on_burner_card = [&](const BurnerCard &c, float reach) {
		const auto near = [&](float kx) { return (x - kx) * (x - kx) + (y - c.knob_y) * (y - c.knob_y) <= reach * reach; };
		return near(c.gas_x) || (view.items[static_cast<size_t>(c.burner)].gas && near(c.air_x)); // (the dials only: the card's body gives way to a neighbour)
	};
	int want = hud_hover, layer = -1; // (what the pointer is with now, and the layer it points at there)
	bool found = false;
	const bool on_panel = on_tables(x, y); // (Stage 1714: what lies under the tables' open panel, a card or a thing, is not under the pointer)
	// (Stage 773) what was drawn last counts only while its item still has a card: a screen not painted since (a text
	// player's, a person's play) else holds a card gone since, a burner's over the balance a vessel was set on
	if (hud_hover < 0 && hud_pending < 0) { // (Stage 1764: the keys' card, the pointer moving onto it: its own, at once, to reach its knob)
		BurnerCard kc;
		if (const int ki = keys_item(); ki >= 0 && burner_card(ki, kc) && on_burner_card(kc, KNOB_REACH)) {
			hud_hover = ki;
		}
	}
	const std::vector<int> shown = hud_items();
	const auto showing_card = [&](int k) { return std::find(shown.begin(), shown.end(), k) != shown.end(); };
	// (Stage 1764: a thing under the pointer is asked before any card: where a card covers a neighbour, the neighbour wins the pointer)
	// (Stage 1880, F41) the parts card lies over its own vessel: the pointer on it is with that vessel (its hover bar and its title stay), not with what lies beneath
	const bool on_parts = parts_card.open && parts_card.item >= 0 && parts_card.at.has(x, y);
	const int under = on_parts ? parts_card.item : on_panel ? -1 : item_at(lx, ly);
	bool object_now = false; // (the pointer is on a thing itself, not on a card)
	// (a card's own controls, a bar's layers and a burner's knobs, are reached through whatever lies under them: the card's body gives way)
	bool on_control = knob_turning && valve_drag >= 0;
	for (const auto &[k, bar] : hud_bars) {
		on_control = on_control || (showing_card(k) && Rect{ bar.left - 28.0f, bar.top(), bar.full() + 34.0f, bar.px }.has(x, y)); // (a reach to the bar over what lies beside it)
	}
	for (const int k : shown) {
		if (BurnerCard c; burner_card(k, c) && on_burner_card(c, KNOB_REACH)) {
			on_control = true;
		}
	}
	if (slot_card.open && slot_card.item == hud_hover && showing_card(slot_card.item) && (slot_card.at.has(x, y) || slot_card.way.has(x, y))) {
		on_control = true; // (Stage 1773) the second card's rows are controls: a neighbour under it does not take the pointer
	}
	if (!on_control && under >= 0 && under < supply_base && under != hud_hover) {
		want = under;
		found = true;
		object_now = true;
	}
	for (const auto &[k, bar] : hud_bars) { // (on a card's bar: the layer at its height)
		if (!found && !on_panel && showing_card(k) && Rect{ bar.left - 6.0f, bar.top(), bar.full() + 12.0f, bar.px }.has(x, y) && k < static_cast<int>(view.items.size())) {
			want = k;
			const ItemView &iv = view.items[static_cast<size_t>(k)];
			// (Stage 1665) the layers' column: its slot's layer, the bed's slot the bottom layer's, the air's none
			layer = x >= bar.left + bar.w() + 0.5f * BAR_SIDE_GAP ? layer_at_slot(k, bar, y) : layer_at_ml(iv, bar.ml_at(y));
			found = true;
			break;
		}
	}
	// (on a card shown, or within reach of it: the card's own item kept, never what stands behind the card; a burner's card
	// where it stands now, painted or not)
	std::vector<std::pair<int, Rect>> cards;
	std::copy_if(hud_cards.begin(), hud_cards.end(), std::back_inserter(cards), [&](const std::pair<int, Rect> &c) { return showing_card(c.first); });
	for (const int k : shown) {
		if (BurnerCard c; burner_card(k, c)) {
			cards.emplace_back(k, c.card);
		}
	}
	if (slot_card.open && slot_card.item == hud_hover && showing_card(slot_card.item)) {
		cards.emplace_back(slot_card.item, slot_card.at);
		cards.emplace_back(slot_card.item, slot_card.way);
	}
	for (size_t n = 0; !on_panel && !found && n < cards.size(); ++n) {
		const auto &[k, r] = cards[n];
		if (Rect{ r.x - 12.0f, r.y - 12.0f, r.w + 24.0f, r.h + 24.0f }.has(x, y)) {
			want = k; // (Stage 1749: a card is the hovered item's alone, so the pointer on it hovers that item, chosen or not: a knob press finds it)
			found = true;
		}
	}
	if (const int at = (found && !object_now) || on_panel ? -1 : under; at >= 0 && at < supply_base) {
		object_now = true;
		want = at;
		found = true;
		// (in the vessel itself, upright: the layer at the pointer's height in its glass; over what it holds, the last kept)
		const ItemView &v = view.items[static_cast<size_t>(at)];
		const glass::Vessel *g = v.kind == "vessel" ? glass_of(v) : nullptr;
		const Rect e = on_screen(drawn(at));
		if (g != nullptr && std::fabs(v.tilt) < 0.05 && e.h > 0.0f && g->height > 0.0) {
			const double up = std::clamp(static_cast<double>((e.y + e.h - y) / e.h), 0.0, 1.0) * g->height;
			layer = layer_at_ml(v, g->volume_below(up));
		}
	}
	if (!found) {
		const bool on_its_card = !on_panel && hud_hover >= 0 && std::any_of(cards.begin(), cards.end(), [&](const std::pair<int, Rect> &c) { return c.first == hud_hover && Rect{ c.second.x - 48.0f, c.second.y - 12.0f, c.second.w + 96.0f, c.second.h + 24.0f }.has(x, y); });
		want = on_its_card || (knob_turning && valve_drag >= 0) ? hud_hover : -1;
	}
	outline_over = want; // (Stage 1764: the outline follows the pointer at once; only the card waits)
	if (want == hud_hover) {
		hud_pending = HUD_NONE;
		if (layer >= 0 && want >= 0) {
			hud_layer_of = want;
			hud_layer = layer;
		}
	} else {
		if (hud_pending != want) {
			hud_pending = want;
			hud_pending_since = clock;
			hud_rest_x = x;
			hud_rest_y = y;
			if (object_now && hud_hover >= 0) { // (Stage 1764: another thing under the pointer: the old card goes that frame)
				hud_hover = -1;
				hud_layer_of = hud_layer = -1;
			}
		} else if (want >= 0 && (x - hud_rest_x) * (x - hud_rest_x) + (y - hud_rest_y) * (y - hud_rest_y) > CARD_STRAY_PX * CARD_STRAY_PX) { // (strayed from where it rested: the wait begins again)
			hud_pending_since = clock;
			hud_rest_x = x;
			hud_rest_y = y;
		}
		hud_pending_layer = layer;
	}
	hud_hover_settle();
	slot_card_follow(x, y);
}

// (Stage 779) the thing the pointer has rested on CARD_REST_S (nothing: HOVER_SWITCH_S) becomes the one whose card is shown
auto Ui::Impl::hud_hover_settle() -> void {
	if (hud_pending == HUD_NONE || clock - hud_pending_since < (hud_pending >= 0 ? CARD_REST_S : HOVER_SWITCH_S)) {
		return;
	}
	hud_hover = hud_pending;
	hud_pending = HUD_NONE;
	hud_layer_of = hud_pending_layer >= 0 && hud_hover >= 0 ? hud_hover : -1;
	hud_layer = hud_layer_of >= 0 ? hud_pending_layer : -1;
}

// (Stage 1773, S3) the second card. The pointer on a slot of the hovered card's layers' column: the slot's layer is pending; rested on it
// SLOT_REST_S (the same from slot to slot) its card opens beside it. It stays while the pointer is on the card or on the way from the slot to it
void Ui::Impl::slot_card_follow(float x, float y) {
	const auto bar_it = std::find_if(hud_bars.begin(), hud_bars.end(), [&](const std::pair<int, Bar> &b) { return hud_hover >= 0 && b.first == hud_hover; });
	int layer = -1;
	float slot_y = 0.0f;
	if (bar_it != hud_bars.end()) {
		const Bar &bar = bar_it->second;
		const auto held = slot_layers.find(hud_hover);
		const ItemView &hv = view.items[static_cast<size_t>(hud_hover)];
		const bool kept = view.secret && view.limits.hides(hv.id, "contents");
		if (kept) {
			// (Judge, the user's 12-27 word) a vessel whose contents the bench keeps: any slot drawn with something in it (not the air's) is one
			// slot (layer 0), whose card says "hidden" and no more; the slots are as painted, of one height (slot_layers)
			const bool in_column = held != slot_layers.end() && !held->second.empty() && bar.px > 0.0f && x >= bar.left + bar.w() + 0.5f * BAR_SIDE_GAP && x <= bar.left + bar.full() + 6.0f && y >= bar.top() && y <= bar.foot;
			if (in_column) {
				const float slot_px = bar.px / static_cast<float>(held->second.size());
				const long s = std::clamp(static_cast<long>(std::floor((bar.foot - y) / slot_px)), 0L, static_cast<long>(held->second.size()) - 1);
				if (held->second[static_cast<size_t>(s)] >= 0) {
					layer = 0;
					slot_y = bar.foot - (static_cast<float>(s) + 0.5f) * slot_px;
				}
			}
		} else if (held != slot_layers.end() && !held->second.empty() && bar.px > 0.0f && x >= bar.left + bar.w() + 0.5f * BAR_SIDE_GAP && x <= bar.left + bar.full() + 6.0f && y >= bar.top() && y <= bar.foot) {
			const float slot_px = bar.px / static_cast<float>(held->second.size());
			const long s = std::clamp(static_cast<long>(std::floor((bar.foot - y) / slot_px)), 0L, static_cast<long>(held->second.size()) - 1);
			layer = held->second[static_cast<size_t>(s)];
			slot_y = bar.foot - (static_cast<float>(s) + 0.5f) * slot_px;
		}
	}
	if (layer >= 0) {
		if (slot_card.open && slot_card.item == hud_hover && slot_card.layer == layer) {
			slot_pend_item = -1; // (on its own slot: nothing to wait for)
			return;
		}
		if (slot_pend_item != hud_hover || slot_pend_layer != layer) {
			slot_pend_item = hud_hover;
			slot_pend_layer = layer;
			slot_pend_y = slot_y;
			slot_pend_since = clock;
			slot_rest_x = x;
			slot_rest_y = y;
		} else if ((x - slot_rest_x) * (x - slot_rest_x) + (y - slot_rest_y) * (y - slot_rest_y) > CARD_STRAY_PX * CARD_STRAY_PX) {
			slot_pend_since = clock;
			slot_rest_x = x;
			slot_rest_y = y;
		}
		return;
	}
	slot_pend_item = -1;
	if (slot_card.open && (slot_card.item != hud_hover || !(slot_card.at.has(x, y) || slot_card.way.has(x, y)))) {
		slot_card.open = false;
		slot_card.rows.clear();
	}
}

auto Ui::Impl::slot_card_settle() -> void {
	if (slot_pend_item < 0) {
		return;
	}
	if (slot_pend_item != hud_hover) {
		slot_pend_item = -1;
		return;
	}
	if (clock - slot_pend_since >= SLOT_REST_S) {
		slot_card.open = true;
		slot_card.item = slot_pend_item;
		slot_card.layer = slot_pend_layer;
		slot_card.slot_y = slot_pend_y;
		slot_pend_item = -1;
	}
}

auto Ui::Impl::slot_card_press(float x, float y) -> bool {
	if (!slot_card.open || !slot_card.at.has(x, y)) {
		return false;
	}
	// (the review) what is drawn over the cards takes its own presses, as knob_press has it; the left button only
	if ((mods & Ui::ModRight) || under_panel(x, y) || notebook_button().has(x, y) || (notebook_open && NOTEBOOK.has(x, y)) || tab_covers(x, y) || (notices_open && NOTICES.has(x, y)) || (debug_open && DEBUG.has(x, y))) {
		return false;
	}
	for (const auto &[species, r] : slot_card.rows) {
		if (r.has(x, y)) {
			open_page(species); // (a compound's page at once, in the sidebar)
			return true;
		}
	}
	return true; // (on the card, between its rows: taken, so nothing under it is pressed)
}

// (Stage 1787) a contents title (a vessel's, a layer's): "" where nothing is in it, "hidden" where the bench withholds the contents
Ui::Impl::Title Ui::Impl::vessel_title(const ItemView &v, bool hint) const {
	if (view.instruments || (view.secret && view.limits.hides(v.id, "contents"))) {
		return Title{ std::string(), "hidden", std::string(), std::string() };
	}
	std::vector<SubstanceView> in;
	for (const SubstanceView &s : v.contents) {
		if (!s.wall && s.phase != 'g') { // (a solid under the water is part of the vessel's whole)
			in.push_back(s);
		}
	}
	std::stable_sort(in.begin(), in.end(), [](const SubstanceView &a, const SubstanceView &b) { return a.g > b.g; });
	int others = 0;
	Title t = contents_title(v, in, view.secret && view.limits.hides(v.id, "mass"), &others);
	// (Stage 1798, the Judge) over 99.9 % the "+N" is no hint worth its room: hover still tells it
	const bool nearly_pure = !t.share.empty() && (t.share[0] == '>' || std::atof(t.share.c_str()) >= 99.9);
	if (hint && others > 0 && !nearly_pure) {
		t.more = "+" + std::to_string(others);
	}
	return t;
}

std::string Ui::Impl::share_words(double share) {
	const double pct = share * 100.0;
	char buf[32];
	if (pct >= 99.999) {
		return ">99.99 %"; // (never 100: that is said only of what is exactly pure)
	}
	if (pct >= 99.99) {
		std::snprintf(buf, sizeof buf, "%.2f %%", std::floor(pct * 100.0) / 100.0);
	} else if (pct >= 99.0) {
		std::snprintf(buf, sizeof buf, "%.1f %%", std::floor(pct * 10.0) / 10.0);
	} else {
		std::snprintf(buf, sizeof buf, "%.0f %%", std::min(std::round(pct), 98.0));
	}
	return buf;
}

Ui::Impl::Title Ui::Impl::contents_title(const ItemView &v, const std::vector<SubstanceView> &in, bool strength_hidden, int *others, std::vector<TitlePart> *parts) const {
	// (Stage 1787, the user's 12-31 rule) one rule for a vessel and a layer: the species with the most mass, its share of the mass of
	// everything in (a solid too), its everyday name, its formula small beside it. "100 %" is said only where nothing else is in it at all
	// but the air's dissolved gases and the water's own ions; anything else, however little, is under: 99.9 %, 99.99 %, >99.99 %.
	const auto bare = [](std::string sp) { // (the air's gases dissolved are named "oxygen_aq" and so on)
		if (sp.size() > 3 && sp.compare(sp.size() - 3, 3, "_aq") == 0) {
			sp.resize(sp.size() - 3);
		}
		return sp;
	};
	// (what the room's air puts in water, and water's own ions: not another substance. Carbon dioxide with its bicarbonate and carbonate
	// ions is the air's only up to 1e-4 mol per kg of water, main's limit; above it, fizzy water, it is a substance)
	double co2_mol = 0.0, water_g = 0.0;
	for (const SubstanceView &s : in) {
		const std::string sp = bare(s.species);
		co2_mol += sp == "carbon_dioxide" || sp == "bicarbonate_ion" || sp == "carbonate_ion" ? std::max(0.0, s.mol) : 0.0;
		water_g += sp == "water" ? std::max(0.0, s.g) : 0.0;
	}
	const bool co2_air = co2_mol <= 1e-4 * std::max(water_g, 1e-9) / 1000.0;
	const auto air_own = [&](const std::string &sp) {
		if (sp == "carbon_dioxide" || sp == "bicarbonate_ion" || sp == "carbonate_ion") {
			return co2_air;
		}
		return sp == "nitrogen" || sp == "oxygen" || sp == "argon" || sp == "hydrogen_ion" || sp == "hydroxide_ion";
	};
	// the entries that weigh: each undissolved species on its own, water on its own, and what is dissolved in it (a salt's ions together)
	// as the one unit made_label names, where it does; else each species of it alone
	struct Entry {
		double g = 0.0;
		std::string name, formula;
		const SubstanceView *one = nullptr;
		std::string species; // (the page a row of it opens)
	};
	std::vector<Entry> entries;
	std::vector<SubstanceView> dissolved;
	bool pure = true;
	const SubstanceView *biggest = nullptr;
	for (const SubstanceView &s : in) {
		if (s.mol <= 0.0 && s.g <= 0.0) {
			continue;
		}
		biggest = biggest == nullptr || s.g > biggest->g ? &s : biggest;
		if (s.phase == 'a' && bare(s.species) != "water" && !air_own(bare(s.species))) {
			dissolved.push_back(s);
		} else if (!(air_own(bare(s.species)))) {
			entries.push_back(Entry{ s.g, std::string(), s.formula, &s, std::string() });
		}
	}
	const auto name_of = [&](const std::string &species) {
		cards::Content of;
		return cards::content_of("name:" + bare(species), lab_table(), of) ? of.label : bare(species);
	};
	for (Entry &e : entries) {
		e.name = name_of(e.one->species);
	}
	if (!dissolved.empty()) {
		bool grouped = false;
		ItemView t = v; // (its kind and table: made_label asks both)
		t.label.clear();
		t.contents = dissolved;
		for (const SubstanceView &s : in) { // (made_label names "X in water": the water stands in it)
			if (bare(s.species) == "water") {
				t.contents.push_back(s);
			}
		}
		const std::string made = made_label(t);
		const size_t at_in = made.rfind(" in water");
		const size_t open = made.rfind(" (", at_in);
		if (at_in != std::string::npos && at_in + 9 == made.size() && open != std::string::npos && made[at_in - 1] == ')') {
			std::string inside = made.substr(open + 2, at_in - open - 3);
			if (const size_t comma = inside.rfind(", "); comma != std::string::npos) {
				inside = inside.substr(comma + 2);
			}
			double g = 0.0;
			for (const SubstanceView &d : dissolved) {
				g += d.g;
			}
			const SubstanceView *most_of = &dissolved.front();
			for (const SubstanceView &d : dissolved) {
				most_of = d.g > most_of->g ? &d : most_of;
			}
			entries.push_back(Entry{ g, made.substr(0, open), inside, nullptr, most_of->species });
			grouped = true;
		}
		if (!grouped) {
			for (const SubstanceView &d : dissolved) {
				entries.push_back(Entry{ d.g, name_of(d.species), d.formula, &d, std::string() });
			}
		}
	}
	const Entry *top = nullptr;
	for (const Entry &e : entries) {
		top = top == nullptr || e.g > top->g ? &e : top;
	}
	if (top == nullptr) { // (only the air's own: what weighs most of it)
		if (biggest == nullptr) {
			return Title{};
		}
		if (parts != nullptr) {
			parts->push_back(TitlePart{ biggest->species, name_of(biggest->species), biggest->formula, biggest->g });
		}
		return Title{ strength_hidden ? std::string("? %") : std::string("100 %"), name_of(biggest->species), biggest->formula, std::string() };
	}
	for (const Entry &e : entries) {
		pure = pure && (&e == top);
	}
	double total_g = 0.0; // (what weighs: not the air's gases dissolved, nor water's own ions, which "pure" lets stand)
	for (const Entry &e : entries) {
		total_g += e.g;
	}
	if (others != nullptr) {
		*others = static_cast<int>(entries.size()) - 1; // (Stage 1792: what the title leaves out)
	}
	if (parts != nullptr) {
		for (const Entry &e : entries) {
			parts->push_back(TitlePart{ e.one != nullptr ? e.one->species : e.species, e.name, e.formula, e.g });
		}
	}
	Title t;
	t.name = top->name;
	t.formula = top->formula;
	t.share = strength_hidden ? std::string("? %") : pure ? std::string("100 %") : share_words(top->g / total_g);
	return t;
}

float Ui::Impl::title_width(const Title &t, float size) const {
	float w = static_cast<float>(lab::typeset::width(t.share.empty() ? t.name : t.share + " " + t.name, size, lab::typeset::Face::Bold));
	if (!t.formula.empty()) {
		w += 4.0f + static_cast<float>(lab::typeset::width(t.formula, size * 0.72f, lab::typeset::Face::Regular));
	}
	if (!t.more.empty()) {
		w += 5.0f + static_cast<float>(lab::typeset::width(t.more, size * 0.72f, lab::typeset::Face::Bold));
	}
	return w;
}

void Ui::Impl::paint_title(float x, float baseline, const Title &t, uint32_t colour, float size) {
	const std::string lead = t.share.empty() ? t.name : t.share + " " + t.name;
	bold(x, baseline, lead, colour, size);
	if (!t.formula.empty()) { // (small, and low: the formula as a subscript beside the name)
		const float w = static_cast<float>(lab::typeset::width(lead, size, lab::typeset::Face::Bold));
		text(x + w + 4.0f, baseline + size * 0.22f, t.formula, DIM, size * 0.72f);
	}
	if (!t.more.empty()) { // (the hint that there is more: hover tells)
		const float lead_w = static_cast<float>(lab::typeset::width(lead, size, lab::typeset::Face::Bold));
		const float form_w = t.formula.empty() ? 0.0f : 4.0f + static_cast<float>(lab::typeset::width(t.formula, size * 0.72f, lab::typeset::Face::Regular));
		bold(x + lead_w + form_w + 5.0f, baseline - size * 0.18f, t.more, GUIDE, size * 0.72f);
	}
}

// (Stage 1880, F43) a title that must stand in `w` px: whole at 15, else smaller down to 10, else on two lines of 10 (the name broken at a space,
// the formula on the second line where it fits); never cut with a dot, never out of its box
void Ui::Impl::paint_title_in(float x, float baseline, float w, const Title &t, uint32_t colour) {
	constexpr float BIG = 15.0f, LEAST = 10.0f;
	const float whole = title_width(t, BIG);
	if (whole <= w) {
		paint_title(x, baseline, t, colour, BIG);
		return;
	}
	const float size = std::max(LEAST, BIG * w / whole);
	if (title_width(t, size) <= w) {
		paint_title(x, baseline, t, colour, size);
		return;
	}
	const std::string lead = t.share.empty() ? t.name : t.share + " " + t.name;
	const auto wide = [&](const std::string &a, float at) { return static_cast<float>(lab::typeset::width(a, at, lab::typeset::Face::Bold)); };
	// the first line: the longest head of `lead` that fits, at a space where there is one, else by whole characters (TX2)
	std::string first = lead;
	while (!first.empty() && wide(first, LEAST) > w) {
		const size_t sp = first.rfind(' ');
		if (sp != std::string::npos && sp > 0) {
			first.resize(sp);
		} else {
			lab::typeset::drop_last(first);
		}
	}
	std::string rest = lead.substr(first.size());
	rest.erase(0, rest.find_first_not_of(' ') == std::string::npos ? rest.size() : rest.find_first_not_of(' '));
	bold(x, baseline - 7.0f, first, colour, LEAST);
	// the second line: smaller to fit the box, not below 7 px; what is still wider is cut by whole characters
	const bool form_fits = wide(rest, LEAST) + 4.0f + static_cast<float>(lab::typeset::width(t.formula, LEAST * 0.72f, lab::typeset::Face::Regular)) <= w;
	Title second{ std::string(), rest, form_fits ? t.formula : std::string(), std::string() };
	float low = LEAST;
	if (title_width(second, low) > w) {
		low = std::max(7.0f, LEAST * w / title_width(second, LEAST));
	}
	while (title_width(second, low) > w && !second.formula.empty()) {
		second.formula.clear();
	}
	while (title_width(second, low) > w && !second.name.empty()) {
		lab::typeset::drop_last(second.name);
	}
	paint_title(x, baseline + 4.0f, second, colour, low);
}

auto Ui::Impl::layer_title_of(const ItemView &v, int layer, int phases) const -> Title {
	const bool one = v.layers.size() <= 1;
	const LayerView *l = !v.layers.empty() ? &v.layers[static_cast<size_t>(std::clamp<int>(layer, 0, static_cast<int>(v.layers.size()) - 1))] : nullptr;
	const bool hidden = view.secret && view.limits.hides(v.id, "contents");
	if (hidden || view.instruments) {
		return Title{ std::string(), "hidden", std::string(), std::string() };
	}
	std::vector<SubstanceView> in;
	for (const SubstanceView &c : l != nullptr && !l->contents.empty() ? l->contents : v.contents) {
		if (!c.wall && c.phase != 'g' && !(c.phase == 'a' && c.g < lab::mixtures::TRACE_G) && (phases == 0 || (phases == 2) == (c.phase == 's'))) {
			in.push_back(c);
		}
	}
	std::stable_sort(in.begin(), in.end(), [](const SubstanceView &a, const SubstanceView &b) { return a.g > b.g; });
	const Title named = contents_title(v, in, view.secret && view.limits.hides(v.id, "mass"));
	return !named.empty() ? named : Title{ std::string(), one ? std::string("its liquid") : text_of("layer %.0f", static_cast<double>(layer + 1)), std::string(), std::string() };
}

// (Stage 1812) the rows of a list of parts: each "share  everyday name  formula", largest first (`in` is sorted so), at most `most`;
// a trace is "< 0.1 %", a mass the bench hides "? %"; the shares are of the whole of `in`
auto Ui::Impl::share_rows(const ItemView &v, const std::vector<SubstanceView> &in, bool mass_hidden, size_t most, size_t *counted) const -> std::vector<std::pair<std::string, std::string>> {
	// (Stage 1880, F42) the parts as the title counts them (a salt's ions one unit, the air's own gases none), so the first row is what the title names
	std::vector<TitlePart> parts;
	contents_title(v, in, false, nullptr, &parts);
	if (counted != nullptr) {
		*counted = parts.size();
	}
	double total_g = 0.0;
	for (const TitlePart &c : parts) {
		total_g += c.g;
	}
	std::vector<std::pair<std::string, std::string>> rows;
	if (mass_hidden) { // (Stage 1812) where the mass is hidden, the order would tell it: by name then
		std::stable_sort(parts.begin(), parts.end(), [](const TitlePart &a, const TitlePart &b) { return a.species < b.species; });
	} else {
		std::stable_sort(parts.begin(), parts.end(), [](const TitlePart &a, const TitlePart &b) { return a.g > b.g; });
	}
	for (const TitlePart &c : parts) {
		if (rows.size() == most) {
			break;
		}
		std::string share;
		const double pct = total_g > 0.0 ? 100.0 * c.g / total_g : 0.0;
		if (mass_hidden) {
			share = "? %";
		} else if (pct < 0.1) {
			share = "< 0.1 %";
		} else if (pct >= 10.0) {
			// (Stage 1880, F39) "100 %" is said only of what is exactly pure; with others listed, 99.5 % is not 100 (share_words)
			share = parts.size() == 1 ? std::string("100 %") : share_words(c.g / total_g);
		} else {
			char buf[32];
			std::snprintf(buf, sizeof buf, "%.1f %%", pct);
			share = buf;
		}
		rows.emplace_back(c.species, share + "  " + c.name + "  " + c.formula);
	}
	return rows;
}

auto Ui::Impl::paint_slot_card(int i, const Rect &first) -> void {
	slot_card.rows.clear();
	slot_card.row_words.clear();
	slot_card.words.clear();
	if (!slot_card.open || slot_card.item != i || hud_hover != i) {
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	const auto bar_it = std::find_if(hud_bars.begin(), hud_bars.end(), [&](const std::pair<int, Bar> &b) { return b.first == i; });
	if (bar_it == hud_bars.end()) {
		return;
	}
	const Bar &bar = bar_it->second;
	const bool one = v.layers.size() <= 1;
	const LayerView *l = !v.layers.empty() ? &v.layers[static_cast<size_t>(std::clamp<int>(slot_card.layer, 0, static_cast<int>(v.layers.size()) - 1))] : nullptr;
	std::vector<SubstanceView> in;
	if (!view.instruments) {
		for (const SubstanceView &c : l != nullptr && !l->contents.empty() ? l->contents : v.contents) {
			if (!c.wall && c.phase != 'g' && !(c.phase == 'a' && c.g < lab::mixtures::TRACE_G)) {
				in.push_back(c);
			}
		}
	}
	std::stable_sort(in.begin(), in.end(), [](const SubstanceView &a, const SubstanceView &b) { return a.g > b.g; });
	// (Stage 1773, Judge's look 5 and HIDDEN) the layer's contents title first, then which layer it is, smaller; where the bench hides this
	// vessel's contents (a secret bench's rules, Limits::hides): no compound, no title and no link, the one word "hidden"
	const bool hidden = view.secret && view.limits.hides(v.id, "contents");
	if (hidden) {
		in.clear();
	}
	const std::string which = hidden ? std::string() : one ? std::string() : text_of("layer %.0f", static_cast<double>(slot_card.layer + 1)) + text_of(" of %.0f", static_cast<double>(v.layers.size())) + (slot_card.layer == 0 ? ", the top" : slot_card.layer + 1 == static_cast<int>(v.layers.size()) ? ", the bottom" : "");
	// (Stage 1787) a layer's title is its own, by the one rule; the instruments' bench withholds it too, as "hidden"
	const bool withheld = hidden || view.instruments;
	const Title named = withheld ? Title{ std::string(), "hidden", std::string(), std::string() } : contents_title(v, in, view.secret && view.limits.hides(v.id, "mass"));
	const Title title = !named.empty() ? named : Title{ std::string(), one ? std::string("its liquid") : which, std::string(), std::string() };
	const std::string sub = !named.empty() && !which.empty() ? which : std::string();
	constexpr size_t MOST_ROWS = 8;
	constexpr float ROW_H = 24.0f, PAD = 14.0f, SUB_H = 20.0f;
	std::vector<std::pair<std::string, std::string>> rows; // species, words
	// (Stage 1812) each row leads with its share of the layer's mass, largest first: the whole decomposition the title only names the top of
	size_t parts_n = 0;
	rows = share_rows(v, in, view.secret && view.limits.hides(v.id, "mass"), MOST_ROWS, &parts_n);
	// (the words' real widths, as the screen sets them: the same margin at the right as at the left, Judge's look 3)
	const auto wide = [](const std::string &t, float size, lab::typeset::Face f) { return static_cast<float>(lab::typeset::width(t, size, f)); };
	float widest = title_width(title, 15.0f);
	widest = std::max(widest, wide(sub, 13.0f, lab::typeset::Face::Regular));
	for (const auto &r : rows) {
		widest = std::max(widest, wide(r.second, 15.0f, lab::typeset::Face::Regular));
	}
	const std::string more = parts_n > rows.size() ? text_of("%.0f more not listed", static_cast<double>(parts_n - rows.size())) : std::string(); // (the review: drawn, not only told)
	widest = std::max(widest, wide(more, 13.0f, lab::typeset::Face::Regular));
	const float w = std::min(2.0f * PAD + widest, 420.0f);
	const float h = 2.0f * PAD + ROW_H + (sub.empty() ? 0.0f : SUB_H) + ROW_H * static_cast<float>(rows.size()) + (more.empty() ? 0.0f : SUB_H);
	const float room = card_room(1880.0f);
	const bool right = first.x + first.w + 4.0f + w <= room;
	const float x = right ? first.x + first.w + 4.0f : std::max(48.0f, first.x - 4.0f - w);
	const float y = std::clamp(slot_card.slot_y - h / 2.0f, 72.0f, 1064.0f - h);
	slot_card.at = Rect{ x, y, w, h };
	slot_card.words = title.words() + (sub.empty() ? std::string() : "; " + sub) + (parts_n > rows.size() ? text_of("; %.0f more not listed", static_cast<double>(parts_n - rows.size())) : std::string());
	const float col_l = bar.left + bar.w(), col_r = bar.left + bar.full() + 6.0f;
	const float way_l = std::min(col_l, x), way_r = std::max(col_r, x + w), reach = 14.0f;
	const float way_t = std::min(slot_card.slot_y - reach, y), way_b = std::max(slot_card.slot_y + reach, y + h);
	slot_card.way = Rect{ way_l, way_t, way_r - way_l, way_b - way_t }; // (the box about the slot and the card: a hand crosses it on any line)
	floating_card(slot_card.at);
	const auto fit = [&](const std::string &t, float size, lab::typeset::Face f) { // (cut to the card's width, by the real widths)
		std::string r = t;
		while (r.size() > 1 && wide(r, size, f) > w - 2.0f * PAD) {
			typeset::drop_last(r);
		}
		return r.size() < t.size() ? r + "." : r;
	};
	paint_title(x + PAD, y + PAD + 17.0f, title, INK, 15.0f);
	float ty = y + PAD + ROW_H;
	if (!sub.empty()) {
		text(x + PAD, y + PAD + ROW_H + 9.0f, fit(sub, 13.0f, lab::typeset::Face::Regular), DIM, 13);
		ty += SUB_H;
	}
	for (const auto &[species, words] : rows) {
		const Rect r{ x + 4.0f, ty, w - 8.0f, ROW_H };
		if (r.has(screen_px, screen_py)) {
			rect_fill(r, rgba(60, 62, 66));
		}
		text(x + PAD, ty + 17.0f, fit(words, 15.0f, lab::typeset::Face::Regular), cards::ACCENT, 15);
		slot_card.rows.emplace_back(species, r);
		slot_card.row_words.push_back(words);
		ty += ROW_H;
	}
	if (!more.empty()) {
		text(x + PAD, ty + 14.0f, fit(more, 13.0f, lab::typeset::Face::Regular), DIM, 13);
	}
}

// (Stage 1665) the layer in the slot at height y of a bar's layers' column, as `paint_bar` last drew its slots (the bed's, each
// layer's with liquid, the air's, all of one height; it gives the one list both read): -1 in the air or when it was not painted
auto Ui::Impl::layer_at_slot(int item, const Bar &bar, float y) const -> int {
	const auto it = slot_layers.find(item);
	if (it == slot_layers.end() || it->second.empty() || !(bar.px > 0.0f)) {
		return -1;
	}
	const std::vector<int> &held = it->second;
	const float slot_px = bar.px / static_cast<float>(held.size());
	const long s = std::clamp(static_cast<long>(std::floor((bar.foot - y) / slot_px)), 0L, static_cast<long>(held.size()) - 1);
	return held[static_cast<size_t>(s)];
}

// (Stage 779) the layer at `ml` up a vessel's column (its liquid's layers from the bottom, each its solution and its solids,
// the whole as tall as what it holds): its index in the view's layers, from the top; 0 a vessel of one liquid; -1 over it
auto Ui::Impl::layer_at_ml(const ItemView &v, double ml) const -> int {
	const double held = v.held_ml();
	if (!(held > 0.0) || ml < 0.0 || ml > held) {
		return -1;
	}
	if (v.layers.size() <= 1) {
		return 0;
	}
	double whole = 0.0;
	for (const LayerView &l : v.layers) {
		whole += std::max(l.solution_ml(), 0.0) + std::max(l.solid_ml, 0.0);
	}
	if (!(whole > 0.0)) {
		return 0;
	}
	double under = 0.0;
	for (size_t k = v.layers.size(); k-- > 0;) {
		const LayerView &l = v.layers[k];
		under += (std::max(l.solution_ml(), 0.0) + std::max(l.solid_ml, 0.0)) * held / whole;
		if (ml <= under) {
			return static_cast<int>(k);
		}
	}
	return 0;
}

auto Ui::Impl::paint_focus_card() -> void {
	hud_hover_settle(); // (a pointer at rest: what it has stayed with, shown once it has stayed long enough)
	slot_card_settle();
	hud_cards.clear();
	hand_settings = Rect{};
	hand_settings_of = -1;
	hand_plate = Rect{};
	bar_told.clear();
	hud_bars_last = std::move(hud_bars);
	hud_bars.clear();
	focus_cards_from = list.commands.size();
	paint_vessel_tags(); // (Stage 1792) the title and readings stand over every vessel, hovered or not
	for (const int i : hud_items()) {
		paint_item_card(i);
	}
	if (hud_hover >= 0 && hud_hover < supply_base && hud_hover < static_cast<int>(view.items.size())) {
		paint_hand_words(hud_hover);
	} else {
		hand_keep_of = -1;
	}
	focus_cards_to = list.commands.size();
}

namespace {
// (Stage 1798) whether two rectangles meet
bool rects_meet(const Rect &a, const Rect &b) {
	return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}
} // namespace

// (Stage 1808 A, the user's 12-29 mouse outline) at rest on a thing with an empty hand: one mouse outline, its left button saying
// what the left click does at its left, its right button what the right does at its right, and "settings" as a line below it
void Ui::Impl::paint_hand_words(int i) {
	hand_settings = Rect{};
	hand_settings_of = -1;
	if (!puzzle_shown() || carrying || drag >= 0 || pouring || panel || !visible(i)) {
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	const std::string right_raw = right_action(i);
	if (v.clamped && right_raw.empty()) {
		return;
	}
	const std::string right = right_raw == "snuff" ? "put out" : right_raw == "stop stirring" ? "stop stir" : right_raw;
	const std::string left = "take";
	constexpr float CH = 8.7f, MOUSE_W = 28.0f, MOUSE_H = 40.0f, PAD = 10.0f, GAP = 10.0f, SETTINGS_H = 22.0f;
	const float side = CH * static_cast<float>(std::max(left.size(), right.size()));
	const float w = 2.0f * (PAD + side + GAP) + MOUSE_W, h = PAD + MOUSE_H + 8.0f + SETTINGS_H + 8.0f;
	const Rect e = on_screen(drawn(i));
	// its place: clear of every label, bar and vessel of the screen, near the thing: beside it on the side its bar does not take,
	// else beside it on the other, else under the labels with a gap, else over it
	std::vector<Rect> avoid = label_keep_clear();
	for (const HudLabel &l : hud_labels) {
		if (!l.gone) {
			avoid.push_back(l.rect());
		}
	}
	for (const auto &[k, t] : title_rects) { // (a vessel's title, and its readings' chips over it)
		avoid.push_back(Rect{ t.x - 4.0f, t.y - 54.0f, t.w + 8.0f, t.h + 54.0f });
	}
	for (const Tags::Zone &z : tags.hazards) { // (Stage 1888) the lines that say it is hot, or corrosive
		avoid.push_back(Rect{ z.x - 4.0f, z.y, z.w + 8.0f, z.h });
	}
	int bar_side = 0;
	for (const auto *bars : { &hud_bars, &hud_bars_last }) {
		for (const auto &[item, b] : *bars) {
			avoid.push_back(b.zone());
			if (item == i) {
				bar_side = b.out;
			}
		}
	}
	for (int k = 0; k < static_cast<int>(view.items.size()); ++k) {
		if (k != i && visible(k) && !hidden(k) && view.items[static_cast<size_t>(k)].kind != "mark") {
			avoid.push_back(on_screen(drawn(k)));
		}
	}
	const auto clear = [&](const Rect &r) {
		if (r.x < 4.0f || r.y < 4.0f || r.x + r.w > 1916.0f || r.y + r.h > 1076.0f) {
			return false;
		}
		if (rects_meet(Rect{ r.x + 1.0f, r.y + 1.0f, r.w - 2.0f, r.h - 2.0f }, e)) { // (the thing itself: touched at its edge, not lain on)
			return false;
		}
		for (const Rect &o : avoid) {
			if (rects_meet(Rect{ r.x - 4.0f, r.y - 4.0f, r.w + 8.0f, r.h + 8.0f }, o)) {
				return false;
			}
		}
		return true;
	};
	// the nearest place to the thing that lies clear (a grid of places about it, the side its bar takes costing more), where none is
	// clear the one that meets the least
	const float tx = e.x + e.w * 0.5f, ty = e.y + e.h * 0.5f;
	Rect r{ std::clamp(tx - w * 0.5f, 4.0f, 1916.0f - w), std::clamp(e.y + e.h + 10.0f, 4.0f, 1076.0f - h), w, h };
	float best = 1e30f;
	// (the place stands while it is for one thing and still clear: a bar easing in must not move it under the hand going to "settings")
	const bool kept = hand_keep_of == i && hand_keep.w == w && hand_keep.h == h && clear(hand_keep);
	if (kept) {
		r = hand_keep;
		best = -1.0f;
	}
	for (float dy = -520.0f; dy <= 520.0f && !kept; dy += 12.0f) {
		for (float dx = -700.0f; dx <= 700.0f; dx += 12.0f) {
			const Rect t{ tx + dx - w * 0.5f, ty + dy - h * 0.5f, w, h };
			if (!clear(t)) {
				continue;
			}
			// (the distance from the thing's edge, not its middle: a plate hugging the thing is near)
			const float gx = std::max({ e.x - (t.x + t.w), t.x - (e.x + e.w), 0.0f }), gy = std::max({ e.y - (t.y + t.h), t.y - (e.y + e.h), 0.0f });
			float cost = gx * gx + gy * gy;
			if (bar_side != 0 && ((t.x + t.w * 0.5f > tx) == (bar_side > 0))) {
				cost += 60.0f * 60.0f; // (on its bar's side)
			}
			if (cost < best) {
				best = cost;
				r = t;
			}
		}
	}
	hand_keep = r;
	hand_keep_of = i;
	card(r, rgba(255, 255, 255, 245), 8.0f, 2);
	rounded_outline(r, rgba(200, 212, 224), 8.0f, 1.0f);
	const uint32_t ink = rgba(34, 48, 60), blue = rgba(42, 127, 192), deep = rgba(23, 70, 107);
	const float mx = r.x + r.w * 0.5f - MOUSE_W * 0.5f, my = r.y + PAD, mcx = mx + 14.0f, mcy = my + 14.0f;
	// the two buttons, each in its own blue (the left a light, the right a deep one; an action of none leaves its button bare)
	polygon({ mx, my + 16.0f, mx, mcy, mcx - 12.93f, mcy - 5.36f, mcx - 9.9f, mcy - 9.9f, mcx - 5.36f, mcy - 12.93f, mcx, my, mcx, my + 16.0f }, blue);
	if (!right.empty()) {
		polygon({ mcx, my + 16.0f, mcx, my, mcx + 5.36f, mcy - 12.93f, mcx + 9.9f, mcy - 9.9f, mcx + 12.93f, mcy - 5.36f, mx + MOUSE_W, mcy, mx + MOUSE_W, my + 16.0f }, deep);
	}
	rounded_outline(Rect{ mx, my, MOUSE_W, MOUSE_H }, ink, 14.0f, 2.0f);
	line(mx, my + 16.0f, mx + MOUSE_W, my + 16.0f, ink, 2.0f);
	line(mcx, my, mcx, my + 16.0f, ink, 2.0f);
	text(mx - GAP - CH * static_cast<float>(left.size()), my + 14.0f, left, blue, 15);
	if (!right.empty()) {
		text(mx + MOUSE_W + GAP, my + 14.0f, right, deep, 15);
	}
	const float sw = CH * 8.0f + 20.0f;
	const Rect sr{ r.x + r.w * 0.5f - sw * 0.5f, my + MOUSE_H + 8.0f, sw, SETTINGS_H };
	card(sr, blue, 5.0f);
	text(sr.x + (sw - 8.0f * 0.58f * 14.0f) * 0.5f, sr.y + 16.0f, "settings", rgba(255, 255, 255), 14);
	hud_cards.emplace_back(i, r); // (the pointer may go onto the plate: its card stays)
	hand_settings = sr;
	hand_plate = r;
	hand_settings_of = i;
}

auto Ui::Impl::paint_item_card(int i) -> void {
	const ItemView &v = view.items[static_cast<size_t>(i)];
	const Rect e = on_screen(seen_now(i)); // (Stage 1832, owed from 1812: the bar stands at the vessel SEEN, on its way back too)
	std::vector<Told> told;
	if (told_of(i, told) && !told.empty()) {
		// the card, as the mockup's: its name; the first reading large (the temperature, as told), the rest of that line under
		// it; then what is in it, beside an accent, its lines as told; a vessel's level a gauge in its contents' colour
		const glass::Vessel *g = v.kind == "vessel" ? glass_of(v) : nullptr;
		const std::optional<uint32_t> tint = g != nullptr ? contents_rgb(lab_table(), v) : std::nullopt;
		// (Stage 779, inbox request 583) what is in it before what is over it: its gases (their volume told whole above) after
		// its liquid's and its solids' species, and what does not fit said to be there, so a beaker of acid never reads as
		// pure water (its ions cut off under the air's)
		std::vector<const Told *> rest, gases;
		for (size_t k = 1; k < told.size(); ++k) {
			if (!told[k].spectrum && !told[k].text.empty()) {
				(told[k].text.find("(g)  ") != std::string::npos ? gases : rest).push_back(&told[k]);
			}
		}
		rest.insert(rest.end(), gases.begin(), gases.end());
		// (Stage 779, inbox request 587, the user: "details by level") a vessel's card tells it at its own level: what it holds
		// whole (its liquid, its solids, its gas, its mass), not each species; the layer the pointer is over tells its own
		// (its volume, its temperature, what is in it); the details panel tells all
		std::vector<Told> level;
		if (g != nullptr) {
			const auto species = [](const std::string &t) {
				return t.find(")  ") != std::string::npos && (t.find(" g") != std::string::npos);
			};
			std::vector<const Told *> kept;
			for (const Told *t : rest) {
				if (!species(t->text) && t->text.find("mL gas, ") == std::string::npos) {
					kept.push_back(t);
				}
			}
			// (Stage 1776) what a secret bench keeps of this vessel (contents, mass, volume) the level rows do not tell, until it is solved
			const auto keeps = [&](const char *what) { return lab_view.secret && lab_view.limits.hides(v.id, what); };
			const bool kc = keeps("contents"), km = keeps("mass"), kv = keeps("volume");
			const bool measured = view.instruments;
			if (hud_layer_of == i && hud_layer >= 0) {
				const bool one = v.layers.size() <= 1;
				const LayerView *l = !v.layers.empty() ? &v.layers[static_cast<size_t>(std::min<int>(hud_layer, static_cast<int>(v.layers.size()) - 1))] : nullptr;
				level.push_back(Told{ one ? std::string("its liquid") : text_of("layer %.0f", static_cast<double>(hud_layer + 1)) + text_of(" of %.0f", static_cast<double>(v.layers.size())) + (hud_layer == 0 ? ", the top" : hud_layer + 1 == static_cast<int>(v.layers.size()) ? ", the bottom" : ""), INK, 15, false });
				if (l != nullptr && !measured) {
					level.push_back(Told{ (kv ? std::string() : text_of("%.1f mL, ", l->solution_ml())) + text_of("%.1f C", l->celsius) + (l->solid_ml > 0.0 && !kv && !kc ? text_of(", %.2f mL solids", l->solid_ml) : std::string()), DIM, 15, false });
				}
				std::vector<SubstanceView> in;
				if (!measured && !kc) { // (what it holds, by species, is what a bench keeps under "contents")
					for (const SubstanceView &c : l != nullptr && !l->contents.empty() ? l->contents : v.contents) {
						if (!c.wall && c.phase != 'g' && !(c.phase == 'a' && c.g < lab::mixtures::TRACE_G)) {
							in.push_back(c);
						}
					}
				}
				std::stable_sort(in.begin(), in.end(), [](const SubstanceView &a, const SubstanceView &b) { return a.g > b.g; });
				for (const SubstanceView &c : in) {
					level.push_back(Told{ c.formula + "(" + (c.phase == 'a' ? std::string("aq") : std::string(1, c.phase)) + ")" + (km ? std::string() : text_of("  %.4f g", c.g)), DIM, 15, false });
				}
			} else if (!measured) {
				double liquid_g = 0.0, solid_g = 0.0, gas_g = 0.0;
				for (const SubstanceView &c : v.contents) {
					(c.phase == 'g' ? gas_g : c.phase == 's' ? solid_g : liquid_g) += c.wall ? 0.0 : c.g;
				}
				if (v.liquid_ml > 0.0 && !(kc && kv)) {
					level.push_back(Told{ (kv ? std::string("liquid") : text_of("liquid %.1f mL", v.liquid_ml)) + (km || kc ? std::string() : text_of(kv ? " %.2f g" : ", %.2f g", liquid_g)) + (v.layers.size() > 1 ? text_of(" in %.0f layers", static_cast<double>(v.layers.size())) : std::string()), INK, 15, false });
				}
				if (solid_g > 0.0 && !kc) {
					level.push_back(Told{ (kv ? std::string("solids") : text_of("solids %.2f mL", v.solid_ml)) + (km ? std::string() : text_of(kv ? " %.3f g" : ", %.3f g", solid_g)), DIM, 15, false });
				}
				if (!kc) level.push_back(Told{ (kv ? std::string("gas") : text_of("gas %.1f mL", v.gas_ml)) + (km ? std::string() : text_of(kv ? " %.4f g" : ", %.4f g", gas_g)), DIM, 15, false });
				if (!km && !kc) level.push_back(Told{ text_of("mass %.2f g", liquid_g + solid_g + gas_g) + (v.liquid_ml > 0.0 ? std::string(": point at a layer for what is in it") : std::string()), DIM, 15, false });
			}
			rest.clear();
			for (const Told &t : level) {
				rest.push_back(&t);
			}
			if (hud_layer_of != i || hud_layer < 0 || kc) { // (kept: told_of's own lines, its weight and its colour, at every level)
				rest.insert(rest.end(), kept.begin(), kept.end());
			}
		}
		Told more;
		if (rest.size() > CARD_LINES) {
			more = Told{ text_of("and %.0f more: the details tell all", static_cast<double>(rest.size() - (CARD_LINES - 1))), DIM, 15, false };
			rest.resize(CARD_LINES - 1);
			rest.push_back(&more);
		}
		const std::string &first = told.front().text;
		const size_t comma = first.find(", ");
		const std::string big = first.substr(0, comma), under = comma == std::string::npos ? std::string() : first.substr(comma + 2);
		size_t widest = std::max(v.id.size(), under.size());
		for (const Told *t : rest) {
			widest = std::max(widest, t->text.size());
		}
		const float left = g != nullptr ? 22.0f + BAR_WRITE + BAR_FULL + 16.0f : 22.0f; // (right of its two columns; Stage 1665: the bar's writing is on its left, so the card is wider there)
		// (Stage 779, inbox request 673, the user: "the details change height and content as the cursor moves onto them") a
		// vessel's card one size, whatever level it tells: as large as its most lines, so it never moves under the pointer
		// (its bar with it) as what it tells changes
		const bool bar_only = g != nullptr && !card_facts; // (Stage 1773) the layers bar alone: no name, reading or rows
		// (Stage 1773, Judge's look 1) the bar alone: one even margin about what is drawn (its writing's real width on the left, the
		// pair's right edge, its top and its foot); the writing is as the bar sets it (13 px, 0.58 of its size a character)
		const float write_room = g != nullptr ? BAR_LABELS + 0.58f * 13.0f * static_cast<float>(std::max(text_of("max %g mL", g->nominal_ml).size(), text_of("%.0f mL", v.held_ml() * (v.print_scale > 0.0 ? v.print_scale : 1.0)).size())) + 4.0f : 0.0f;
		// (Stage 1798, the user, 2026-12-31) the bar alone has no card behind it: its tags stand over its liquid, each layer's title right of its slot
		constexpr float TITLES_GAP = 8.0f, TITLES_MOST = 240.0f;
		float titles_w = 0.0f;
		std::vector<Title> layer_titles;
		if (bar_only && g != nullptr) {
			for (size_t k = 0; k < std::max<size_t>(v.layers.size(), 1); ++k) {
				layer_titles.push_back(layer_title_of(v, static_cast<int>(k)));
				titles_w = std::max(titles_w, std::min(TITLES_MOST, title_width(layer_titles.back(), 15.0f) + 20.0f));
			}
		}
		(void)write_room;
		const float bar_pad = bar_only ? CARD_PAD : 22.0f, bar_write = bar_only ? 0.0f : BAR_WRITE; // (Stage 1798: no words left of the hover bar: it stands right beside its vessel's icons)
		const float w = bar_only ? bar_pad + bar_write + BAR_FULL + (bar_only ? 2.0f * BAR_WIDE : 0.0f) + bar_pad : // (Stage 1798: the card's place is the bar's; the titles stand beyond it, as the chips' ring must stay clear of the hover)
			 g != nullptr ? left + 350.0f : std::clamp(left + 7.4f * static_cast<float>(std::min<size_t>(widest, 52)) + 40.0f, 280.0f, 520.0f);
		const float h_old = g != nullptr ? 118.0f + 22.0f * static_cast<float>(CARD_LINES) + 10.0f : std::max(118.0f + 22.0f * static_cast<float>(rest.size()) + (rest.empty() ? 0.0f : 10.0f), 150.0f);
		const float h = bar_only ? h_old - 40.0f + 2.0f * CARD_PAD : h_old; // (the bar's own height: its 40 px of the old margins made 2 x CARD_PAD)
		// (Stage 1714) on the thing's right where the card has its room, else on its left; where neither side has (a view zoomed in), at the screen's left edge
		// or the room's right (the tables' panel's, open), whichever hides the less of the thing: the card is always whole
		constexpr float CARD_LEAST_X = 48.0f; // (clear of the handles on the left edge)
		const float room = card_room(1880.0f), icons = 48.0f, to_right = e.x + e.w + icons, to_left = e.x - icons - w; // (Stage 1773, Judge's look 2: a vessel's control icons stand out to 80 px of it (the card begins 48 px past it, the icons' reach), on either side)
		const float titles_room = bar_only ? TITLES_GAP + titles_w : 0.0f; // (Stage 1798: the bar and its titles whole on the screen: else all of it opens on the vessel's left, mirrored in place)
		const bool right_fits = to_right + w + titles_room <= room, left_fits = to_left >= CARD_LEAST_X + titles_room;
		const bool right = right_fits || (!left_fits && e.x + e.w - (room - w) < CARD_LEAST_X + w - e.x);
		const Rect at = card_slid(i, e, Rect{ right ? std::min(to_right, room - w) : std::clamp(to_left, CARD_LEAST_X, room - w), std::clamp(e.y + e.h / 2.0f - h / 2.0f, 72.0f, 1064.0f - h), w, h });
		const float x = at.x, y = at.y;
		const bool on_right = x + 0.5f * w >= e.cx();
		if (!bar_only) {
			line(on_right ? e.x + e.w + 8.0f : e.x - 8.0f, e.y + e.h / 2.0f, on_right ? x : x + w, y + h / 2.0f, rgba(60, 62, 66), 2.0f); // (its leader; Stage 1798: the bar alone has none)
		}
		floating_card(Rect{ x, y, w, h }, bar_only ? 0.0f : 1.0f); // (Stage 1798: the bar alone has no card seen; its place stays drawn, unseen, as its room)
		if (!bar_only || !chips_shown()) { // (Stage 1798: the bar's hover, while a carried vessel's chips ring it, holds no pointer: the chips' press is theirs)
			hud_cards.emplace_back(i, Rect{ x, y, w, h });
		}
		if (g != nullptr && g->capacity() > 0.0) {
			// (Stage 779, inbox request 587, the user: "the focus HUD's bars ... must have the same look and features" as the
			// pouring bar) the pour's bar: its layers in their colours as the pass has them, its bed, its marks, what it holds
			Bar bar;
			bar.item = i;
			bar.g = g;
			bar.capacity = g->capacity();
			bar.scale = v.print_scale > 0.0 ? v.print_scale : 1.0;
			bar.out = 1;
			bar.wide = bar_only ? BAR_WIDE : 0.0f;
			bar.titles_left = bar_only && !on_right;
			bar.left = x + bar_pad + bar_write;
			bar.px = h - 2.0f * (bar_only ? CARD_PAD : 20.0f);
			bar.foot = y + h - (bar_only ? CARD_PAD : 20.0f);
			const auto c = card_colours.find(v.id);
			const std::vector<uint32_t> colours = c != card_colours.end() ? c->second.first : std::vector<uint32_t>{ tint.value_or(0xc8dcf0ffu) };
			const double held = v.held_ml();
			// (Stage 1773, HIDDEN) a bench that hides this vessel's volume: the bar tells the word, no mL number (Stage 1776's bar_hides_mL); the layer
			// outlined is the one the second card tells while it is open (the hand may have gone to its rows)
			const bool ml_hidden = lab_view.secret && lab_view.limits.hides(v.id, "volume");
			const bool kept_here = lab_view.secret && lab_view.limits.hides(v.id, "contents"); // (a kept vessel's slot outlines no layer: which it is stays hidden)
			BarOpts hover_opts;
			hover_opts.hides_mL = ml_hidden;
			hover_opts.tagged = bar_only;
			const int lit = kept_here ? -1 : slot_card.open && slot_card.item == i ? slot_card.layer : hud_layer_of == i ? hud_layer : -1;
			paint_bar(bar, std::min(held, bar.capacity), ml_hidden ? std::string("hidden") : text_of("%.0f mL", held * bar.scale), BAR_WRITING, GUIDE, colours, c != card_colours.end() ? c->second.second : BED_COLOUR, lit, false, nullptr, hover_opts);
			float reach = 0.0f;
			if (bar_only) { // (Stage 1798) each layer's title right of its slot, the slots evenly spaced as the bar draws them
				const std::vector<int> &held_by = slot_layers[i];
				const float slot_h = bar.px / static_cast<float>(std::max<size_t>(held_by.size(), 1));
				for (size_t s = 0; s < held_by.size(); ++s) {
					if (held_by[s] < 0 || static_cast<size_t>(held_by[s]) >= layer_titles.size()) {
						continue;
					}
					// (the bed's slot is the lowest layer's solids, the liquid over it that layer's liquid: each its own)
					const double solid_here = v.layers.empty() ? v.solid_ml : v.layers[std::min<size_t>(static_cast<size_t>(held_by[s]), v.layers.size() - 1)].solid_ml;
					const LayerView *lv = v.layers.empty() ? nullptr : &v.layers[static_cast<size_t>(std::min<size_t>(static_cast<size_t>(held_by[s]), v.layers.size() - 1))];
					const double total_here = lv != nullptr ? lv->liquid_ml + lv->solid_ml : held, bed_here = std::min(v.bed_ml(), total_here); // (the bed's slot spans the bed, pores and all; the liquid's what is over it)
					const bool bed_on = slot_bed[i] && std::count(held_by.begin(), held_by.end(), held_by[0]) > 1 && held_by[0] == held_by[s] && solid_here > 0.0, solid_slot = bed_on && s == 0, liquid_slot = bed_on && s > 0;
					const Title &t0 = layer_titles[static_cast<size_t>(held_by[s])];
					const Title own = (solid_slot || liquid_slot) && !view.instruments && !(view.secret && view.limits.hides(v.id, "contents")) ? layer_title_of(v, held_by[s], solid_slot ? 2 : 1) : t0;
					const Title &t = own.empty() ? t0 : own;
					const float cy = bar.foot - (static_cast<float>(s) + 0.5f) * slot_h, tw = std::min(TITLES_MOST, title_width(t, 15.0f) + 20.0f);
					// (the user, 2026-12-31: "each title should have its own tags") its volume and temperature above it
					const bool hides_c = view.limits.withholds("celsius");
					const double tag_ml = (solid_slot ? bed_here : liquid_slot ? std::max(total_here - bed_here, 0.0) : total_here) * bar.scale;
					// (Stage 1798) the resting tags' digits: a layer that is drawn never reads nought
					std::string tag = ml_hidden ? std::string() : tag_ml > 0.0 && tag_ml < 0.001 ? std::string("<0.001 mL") : text_of(tag_ml >= 10.0 ? "%.0f mL" : tag_ml >= 0.1 || tag_ml <= 0.0 ? "%.1f mL" : tag_ml >= 0.01 ? "%.2f mL" : "%.3f mL", tag_ml);
					if (!hides_c && !view.instruments) {
						const double tc = lv != nullptr ? lv->celsius : v.celsius;
						tag += (tag.empty() ? "" : "  ") + text_of("%.0f \xC2\xB0" "C", std::fabs(tc) < 0.5 ? 0.0 : tc);
					}
					if (!tag.empty()) {
						const float gw = static_cast<float>(lab::typeset::width(tag, 12.0f, lab::typeset::Face::Bold)) + 12.0f;
						reach = std::max(reach, gw);
						const float gx = bar.titles_left ? bar.left - TITLES_GAP - gw : bar.left + bar.full() + TITLES_GAP;
						const Rect gb{ gx, cy - 34.0f, gw, 20.0f };
						if (!slot_card.open || slot_card.at.w <= 0.0f || !rects_meet(slot_card.at, gb)) { // (Stage 1798: what the open second card covers in part goes wholly)
							inset_box(gb);
							bold(gx + 6.0f, cy - 19.0f, tag, INK, 12);
							bar_told[i] += (bar_told[i].empty() ? "" : "; ") + tag;
						}
					}
					reach = std::max(reach, tw);
					const float tx = bar.titles_left ? bar.left - TITLES_GAP - tw : bar.left + bar.full() + TITLES_GAP;
					const Rect tb{ tx, cy - 10.0f, tw, 26.0f };
					if (!slot_card.open || slot_card.at.w <= 0.0f || !rects_meet(slot_card.at, tb)) {
						floating_card(tb);
						paint_title_in(tx + 10.0f, cy + 8.5f, tw - 20.0f, t, INK);
						bar_told[i] += (bar_told[i].empty() ? "" : "; ") + t.words();
					}
				}
			}
			hud_bars.emplace_back(i, bar).second.titles_w = reach;
			paint_slot_card(i, Rect{ x, y, w, h });
		}
		const auto fit = [](const std::string &t, size_t most) { return most > 0 && t.size() > most ? typeset::start_of(t, most - 1) + "." : t; };
		const size_t most = static_cast<size_t>(std::max(0.0f, (w - left - 20.0f) / 7.4f)); // (Stage 1798: a bar alone is narrower than its margins: never a negative to size_t)
		if (!bar_only) {
			text(x + left, y + 30.0f, fit(v.id, most), DIM, 15);
			bold(x + left, y + 64.0f, fit(big, most / 2), INK, 30);
			text(x + left, y + 90.0f, fit(under, most), DIM, 15);
		}
		if (!rest.empty() && !bar_only) {
			const float top = y + 104.0f;
			rect_fill(Rect{ x + left, top, 3.0f, 22.0f * static_cast<float>(rest.size()) + 4.0f }, GOOD);
			float ty = top + 17.0f;
			for (size_t k = 0; k < rest.size(); ++k) {
				const Told &t = *rest[k];
				if (k == 0) {
					bold(x + left + 14.0f, ty, fit(t.text, most - 2), INK, 15);
				} else {
					text(x + left + 14.0f, ty, fit(t.text, most - 2), t.color != 0 && t.color != INK ? t.color : DIM, 15);
				}
				ty += 22.0f;
			}
		}
	}
	// a burner chosen, or under what is chosen: its gas and air, two knobs on a card beside it
	if (BurnerCard c; burner_card(i, c)) {
		const ItemView &b = view.items[static_cast<size_t>(c.burner)];
		const Rect r = on_screen(drawn(c.burner));
		line(c.left ? r.x - 6.0f : r.x + r.w + 6.0f, r.y + r.h / 2.0f, c.left ? c.card.x + c.card.w : c.card.x, c.card.y + c.card.h / 2.0f, rgba(60, 62, 66), 2.0f);
		floating_card(c.card);
		hud_cards.emplace_back(i, c.card);
		paint_knob(c.gas_x, c.knob_y, b.valve, "gas", b.valve > 0.0);
		if (b.gas) {
			paint_knob(c.air_x, c.knob_y, b.air, "air", b.collared || b.valve > 0.0);
		}
	}
}

// (Stage 779, the user: "I can't control burners at all") the burner card's place: the burner chosen, or under what is
// chosen, and its knobs' centres; none while the card is not drawn
auto Ui::Impl::burner_card(int i, BurnerCard &out) const -> bool {
	if (i < 0 || i >= static_cast<int>(view.items.size())) {
		return false;
	}
	const Rect e = on_screen(drawn(i));
	for (size_t j = 0; j < view.items.size() && static_cast<int>(j) < supply_base; ++j) {
		const ItemView &b = view.items[j];
		if (b.kind != "burner" || b.spirit || !b.lamp.empty()) {
			continue;
		}
		const Rect r = on_screen(drawn(static_cast<int>(j)));
		const bool under = static_cast<int>(j) == i || (r.x < e.x + e.w && r.x + r.w > e.x && r.y >= e.y + e.h * 0.5f);
		if (!under) {
			continue;
		}
		const float w = b.gas ? 250.0f : 130.0f, h = 140.0f;
		out.burner = static_cast<int>(j);
		// (Stage 779: verify's boiling_point, the solution's stand under the card) beside it where it covers nothing on the
		// bench: its left, its right, then each a card's height higher; none clear, its left as before
		const auto covers_any = [&](const Rect &q) {
			for (int u = 0; u <= 16; ++u) { // (every 16 px or so: a stand's rod is not missed)
				for (int v = 0; v <= 9; ++v) {
					// (the card is the screen's; what stands on the bench, the room's layout's)
					float qx = q.x + q.w * static_cast<float>(u) / 16.0f, qy = q.y + q.h * static_cast<float>(v) / 9.0f;
					if (zoomed() && room_at(qx, qy)) {
						const float sx = qx;
						qx = layout_x(vw, VIEW_ROOM, sx);
						qy = layout_y(vw, VIEW_ROOM, qy);
					}
					const int at = item_at(qx, qy);
					if (at >= 0 && at != static_cast<int>(j)) {
						return true;
					}
				}
			}
			return false;
		};
		const float mid = std::clamp(r.y + r.h / 2.0f - h / 2.0f, 72.0f, 1064.0f - h);
		struct Place {
			bool left;
			float y;
		};
		const Place places[] = { { true, mid }, { false, mid }, { true, std::max(mid - h - 20.0f, 72.0f) }, { false, std::max(mid - h - 20.0f, 72.0f) } };
		const auto rect_at = [&](const Place &at) { // (Stage 1714: where neither side has its room, moved in from the right's edge or the panel's: never cut)
			return Rect{ at.left ? r.x - 40.0f - w : std::min(r.x + r.w + 40.0f, card_room(1860.0f) - w), at.y, w, h };
		};
		const auto fits = [&](const Place &at) { return at.left ? r.x - 40.0f - w >= 60.0f : r.x + r.w + 40.0f + w <= card_room(1860.0f); };
		const Place *chosen_place = nullptr;
		for (const Place &each : places) {
			if (fits(each) && !covers_any(rect_at(each))) {
				chosen_place = &each;
				break;
			}
		}
		const Place fallback{ r.x - 40.0f - w >= 60.0f, mid };
		const Place &place = chosen_place != nullptr ? *chosen_place : fallback;
		out.card = card_slid(-1 - i, r, rect_at(place));
		out.left = out.card.x + 0.5f * w < r.cx();
		out.gas_x = out.card.x + 65.0f;
		out.air_x = out.card.x + 185.0f;
		out.knob_y = out.card.y + 56.0f;
		return true;
	}
	return false;
}

// (Stage 779) a knob's share at a place about its centre: its arc runs from 225 degrees (none) clockwise through 270 to
// -45 (all), as paint_knob draws it; a place in the gap under it goes to the nearer end
auto Ui::Impl::knob_share(float cx, float cy, float x, float y) -> double {
	const double a = chem::portable::atan2(static_cast<double>(cy - y), static_cast<double>(x - cx)) * 180.0 / STREAM_PI;
	double d = 225.0 - a;
	d = d - 360.0 * std::floor(d / 360.0);
	return d <= 270.0 ? d / 270.0 : d < 315.0 ? 1.0 : 0.0;
}

// (Stage 779) a press on a burner card's knob takes it, and the knob follows the pointer about its centre till it is let go
auto Ui::Impl::knob_press(float x, float y) -> bool {
	if (mods & Ui::ModRight) {
		return false; // (a knob is turned by the left button: the right one is the menu of what lies under the card)
	}
	// (Stage 779: entropy's step 7, its "+ T" under a burner's card) what is drawn over the cards takes its own presses:
	// an open panel, a booknote, the notebook, the notices, the debug view
	if (under_panel(x, y) || notebook_button().has(x, y) || (notebook_open && NOTEBOOK.has(x, y)) || tab_covers(x, y) || (notices_open && NOTICES.has(x, y)) || (debug_open && DEBUG.has(x, y))) {
		return false;
	}
	BurnerCard c;
	int card_of = -1; // (the item whose card holds the knob: a vessel over the burner may own it)
	const std::vector<int> cards = hud_items();
	if (!std::any_of(cards.begin(), cards.end(), [&](int i) {
		    BurnerCard k;
		    if (!burner_card(i, k)) {
			    return false;
		    }
		    const bool near = k.card.has(x, y) || chem::portable::hypot(x - k.gas_x, y - k.knob_y) <= KNOB_REACH || chem::portable::hypot(x - k.air_x, y - k.knob_y) <= KNOB_REACH;
		    c = near ? k : c;
		    card_of = near ? i : card_of;
		    return near;
	    })) {
		return false;
	}
	const bool gas = chem::portable::hypot(x - c.gas_x, y - c.knob_y) <= KNOB_REACH;
	const bool air = view.items[static_cast<size_t>(c.burner)].gas && chem::portable::hypot(x - c.air_x, y - c.knob_y) <= KNOB_REACH;
	if (!gas && !air) {
		return false; // (off its knobs a press goes on to what is under the card, as before it had knobs)
	}
	if (!allowed_click((gas ? "valve:" : "collar:") + id(c.burner) + "@")) {
		return true;
	}
	valve_drag = c.burner;
	collar_drag = air && !gas;
	knob_turning = true;
	hud_hover = card_of; // (Stage 1764: a knob pressed is the card's whatever the rest: the card stays while it turns)
	hud_pending = HUD_NONE;
	turn_knob(x, y);
	return true;
}

auto Ui::Impl::turn_knob(float x, float y) -> void {
	BurnerCard c;
	if (!burner_card(valve_drag, c) || c.burner != valve_drag) {
		return;
	}
	const double share = knob_share(collar_drag ? c.air_x : c.gas_x, c.knob_y, x, y);
	act({ { "do", collar_drag ? "collar" : "valve" }, { "burner", id(valve_drag) }, { "to", share } });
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
		if (static_cast<int32_t>(k) >= painted.panel_first && static_cast<int32_t>(k) < painted.panel_end) { // (Stage 1714) the tables' panel sliding in stands partly past the screen's right edge: that is no other panel's space
			out.commands.push_back(c);
			continue;
		}
		if (c.type == DrawCommand::Line) {
			const Drawer a = drawer_in(c.x), b = drawer_in(c.w);
			if (a != Drawer::None && b != Drawer::None && !drawn_shown(a) && !drawn_shown(b)) {
				continue; // (all of it within shut panels)
			}
			if (a != Drawer::None) { // (Stage 1326: where it is drawn, sliding)
				if (drawn_shown(a)) {
					c.x -= drawn_shift(a);
				} else {
					noted(a, c.x, c.y);
				}
			}
			if (b != Drawer::None) {
				if (drawn_shown(b)) {
					c.w -= drawn_shift(b);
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
		if (!drawn_shown(d)) {
			continue;
		}
		if (c.type == DrawCommand::Text && !drawer_shown(d)) {
			continue; // (Stage 1326) sliding shut it is shut: its words go at once, as its names leave the tree (D28)
		}
		const float dx = drawn_shift(d); // (Stage 1326: where it is drawn, sliding)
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

// (Stage 1749, review) where the glass is drawn, not where `drawn` leaves it: `seen` (on its way, risen), turned about its lip
// by `turn_drawn` as the painter turns it, or upside down over a vessel it pours into
Ui::Impl::FocusPart Ui::Impl::focus_part(int j) const {
	FocusPart p;
	const ItemView &v = view.items[static_cast<size_t>(j)];
	// (the pour panel's source, while its command runs beside the frames, is painted where the panel holds it: the painter's rule)
	const bool held_by_panel = alongside.on && j == alongside.drag && v.pours_into < 0 && alongside.over.w > 0.0f;
	const Rect room = held_by_panel ? landed(j, alongside.over) : seen(j);
	p.at = on_screen(room);
	p.flipped = v.inverted && v.pours_into >= 0;
	float lip_x = 0.0f, lip_y = 0.0f;
	int side = 1;
	if (!p.flipped && turn_drawn(j, room, p.angle, lip_x, lip_y, side) && std::fabs(p.angle) > 1.0e-4f) {
		const Rect q = on_screen(Rect{ lip_x, lip_y, 0.0f, 0.0f });
		p.pivot_x = q.x;
		p.pivot_y = q.y;
	} else {
		p.angle = 0.0f;
	}
	return p;
}

std::string Ui::Impl::focus_ring_key(const std::vector<int> &parts, const std::vector<FocusPart> &placed, float width, float skip) const {
	std::string key = text_of("%.2f", width) + (skip > 0.0f ? text_of(" from %.2f", skip) : std::string());
	for (size_t n = 0; n < parts.size(); ++n) {
		const int j = parts[n];
		const FocusPart &f = placed[n];
		char at[200];
		std::snprintf(at, sizeof at, "|%d %.2f %.2f %.2f %.2f %.4f %.2f %.2f %d", j, f.at.x, f.at.y, f.at.w, f.at.h, f.angle, f.pivot_x, f.pivot_y, f.flipped ? 1 : 0);
		key += at;
	}
	return key;
}

// The ring about parts drawn together: their shapes filled on a mask of the screen's pixels about them (a vessel of
// glassware by its outside's profile, row by row, upright; anything else by its drawn rectangle), each pixel's distance
// from them (a chamfer of 3 and 4, a pixel 3), and the pixels FOCUS_GAP to FOCUS_GAP + width away white, the next
// FOCUS_EDGE dark; as spans a row, a span the same in the next rows one span
auto Ui::Impl::focus_ring(const std::vector<int> &parts, const std::vector<FocusPart> &placed, float width, bool relative, float skip) const -> FocusRing {
	FocusRing ring;
	if (parts.empty()) {
		return ring;
	}
	const float reach = FOCUS_GAP + width + FOCUS_EDGE + 2.0f;
	float l = 1.0e9f, t = 1.0e9f, r = -1.0e9f, b = -1.0e9f;
	for (size_t n = 0; n < parts.size(); ++n) {
		const FocusPart &f = placed[n]; // (the screen's pixels: the ring as thick at any zoom)
		const float c = static_cast<float>(chem::portable::cos(f.angle)), sn = static_cast<float>(chem::portable::sin(f.angle));
		for (const std::array<float, 2> k : { std::array<float, 2>{ f.at.x, f.at.y }, { f.at.x + f.at.w, f.at.y }, { f.at.x, f.at.y + f.at.h }, { f.at.x + f.at.w, f.at.y + f.at.h } }) {
			const float x = f.angle == 0.0f ? k[0] : f.pivot_x + (k[0] - f.pivot_x) * c - (k[1] - f.pivot_y) * sn;
			const float y = f.angle == 0.0f ? k[1] : f.pivot_y + (k[0] - f.pivot_x) * sn + (k[1] - f.pivot_y) * c;
			l = std::min(l, x), t = std::min(t, y), r = std::max(r, x), b = std::max(b, y);
		}
	}
	// (within the view's part of the screen: what the view puts past it is not seen)
	// (a ring made relative, the first part's corner at the origin, is not cut here: one wholly in the view needs none, and one that reaches past it is cut as drawn, in paint_focus_outline)
	const float vl = relative ? -1.0e9f : VIEWED.x, vt = relative ? -1.0e9f : VIEWED.y, vr = relative ? 1.0e9f : VIEWED.x + VIEWED.w, vb = relative ? 1.0e9f : VIEWED.y + VIEWED.h;
	const int x0 = static_cast<int>(std::floor(std::max(l - reach, vl))), y0 = static_cast<int>(std::floor(std::max(t - reach, vt)));
	const int x1 = static_cast<int>(std::ceil(std::min(r + reach, vr))), y1 = static_cast<int>(std::ceil(std::min(b + reach, vb)));
	const int w = x1 - x0, h = y1 - y0;
	if (w <= 0 || h <= 0) {
		return ring;
	}
	focus_mask_cells = std::max(focus_mask_cells, static_cast<size_t>(w) * static_cast<size_t>(h)); // (a count the tests hold)
	constexpr int FAR = 1 << 20;
	std::vector<int> d(static_cast<size_t>(w) * static_cast<size_t>(h), FAR);
	for (size_t n = 0; n < parts.size(); ++n) {
		const int j = parts[n];
		const ItemView &v = view.items[static_cast<size_t>(j)];
		const FocusPart &f = placed[n];
		const Rect &at = f.at;
		const glass::Vessel *g = glass_of(v);
		const bool shaped = g != nullptr && g->height > 0.0 && at.h > 0.0f;
		const float c = static_cast<float>(chem::portable::cos(-f.angle)), sn = static_cast<float>(chem::portable::sin(-f.angle));
		for (int y = 0; y < h; ++y) {
			for (int x = 0; x < w; ++x) {
				float sx = static_cast<float>(x + x0) + 0.5f, sy = static_cast<float>(y + y0) + 0.5f;
				if (f.angle != 0.0f) { // (turned back to where the glass stands upright)
					const float dx = sx - f.pivot_x, dy = sy - f.pivot_y;
					sx = f.pivot_x + dx * c - dy * sn;
					sy = f.pivot_y + dx * sn + dy * c;
				}
				if (f.flipped) {
					sy = 2.0f * at.cy() - sy;
				}
				if (sy < at.y || sy >= at.y + at.h || sx < at.x || sx >= at.x + at.w) {
					continue;
				}
				if (shaped) {
					const double cm = static_cast<double>(at.y + at.h - sy) * g->height / static_cast<double>(at.h);
					if (std::fabs(sx - at.cx()) >= static_cast<float>(g->radius_outside(cm) * static_cast<double>(at.h) / g->height)) {
						continue;
					}
				}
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
	const float white_in = 3.0f * (FOCUS_GAP + skip), white_out = 3.0f * (FOCUS_GAP + width), dark_out = 3.0f * (FOCUS_GAP + width + FOCUS_EDGE);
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
// (review round 7, B1) the parts of a ring whose box (turned as it is drawn, with the ring's reach) touches the room's view, each one's place beside it:
// a centrifuge's tube in the hand's place, at (-10000, -10000), draws no ring, and would make the whole ring's box, and its mask, as large as the view
std::vector<int> Ui::Impl::focus_parts_in_sight(const std::vector<int> &all, std::vector<FocusPart> &placed, float width) const {
	std::vector<int> parts;
	const float reach = FOCUS_GAP + width + FOCUS_EDGE + 2.0f;
	for (const int j : all) {
		const FocusPart f = focus_part(j);
		const float fc = static_cast<float>(chem::portable::cos(f.angle)), fs = static_cast<float>(chem::portable::sin(f.angle));
		float l = 1.0e9f, t = 1.0e9f, r = -1.0e9f, b = -1.0e9f;
		for (const std::array<float, 2> k : { std::array<float, 2>{ f.at.x, f.at.y }, { f.at.x + f.at.w, f.at.y }, { f.at.x, f.at.y + f.at.h }, { f.at.x + f.at.w, f.at.y + f.at.h } }) {
			const float x = f.angle == 0.0f ? k[0] : f.pivot_x + (k[0] - f.pivot_x) * fc - (k[1] - f.pivot_y) * fs;
			const float y = f.angle == 0.0f ? k[1] : f.pivot_y + (k[0] - f.pivot_x) * fs + (k[1] - f.pivot_y) * fc;
			l = std::min(l, x), t = std::min(t, y), r = std::max(r, x), b = std::max(b, y);
		}
		if (r + reach < VIEWED.x || l - reach > VIEWED.x + VIEWED.w || b + reach < VIEWED.y || t - reach > VIEWED.y + VIEWED.h) {
			continue;
		}
		parts.push_back(j);
		placed.push_back(f);
	}
	return parts;
}

// (Stage 1749, review round 7) the cells a build of this vessel's ring would hold: its box about the parts drawn together, cut to the view
// unless the ring is made once (within the view, or past it and small), as paint_focus_outline makes it
std::size_t Ui::Impl::focus_cells(int item, float width) const {
	std::vector<FocusPart> placed;
	const std::vector<int> parts = focus_parts_in_sight(complex_of(item), placed, width);
	if (parts.empty()) {
		return 0;
	}
	const float reach = FOCUS_GAP + width + FOCUS_EDGE + 2.0f;
	float l = 1.0e9f, t = 1.0e9f, r = -1.0e9f, b = -1.0e9f;
	bool together = true;
	for (const FocusPart &f : placed) {
		together = together && std::fabs(f.angle - placed.front().angle) < 1.0e-5f && std::fabs(f.pivot_x - placed.front().pivot_x) < 0.01f && std::fabs(f.pivot_y - placed.front().pivot_y) < 0.01f;
		const float fc = static_cast<float>(chem::portable::cos(f.angle)), fs = static_cast<float>(chem::portable::sin(f.angle));
		for (const std::array<float, 2> k : { std::array<float, 2>{ f.at.x, f.at.y }, { f.at.x + f.at.w, f.at.y }, { f.at.x, f.at.y + f.at.h }, { f.at.x + f.at.w, f.at.y + f.at.h } }) {
			const float x = f.angle == 0.0f ? k[0] : f.pivot_x + (k[0] - f.pivot_x) * fc - (k[1] - f.pivot_y) * fs;
			const float y = f.angle == 0.0f ? k[1] : f.pivot_y + (k[0] - f.pivot_x) * fs + (k[1] - f.pivot_y) * fc;
			l = std::min(l, x), t = std::min(t, y), r = std::max(r, x), b = std::max(b, y);
		}
	}
	const double whole = static_cast<double>(r - l + 2.0f * reach) * static_cast<double>(b - t + 2.0f * reach);
	const bool within = l - reach >= VIEWED.x && t - reach >= VIEWED.y && r + reach <= VIEWED.x + VIEWED.w && b + reach <= VIEWED.y + VIEWED.h;
	if (together && (within || whole <= static_cast<double>(FOCUS_RELATIVE_CELLS))) {
		return static_cast<std::size_t>(whole);
	}
	const double cw = std::max(0.0f, std::min(r + reach, VIEWED.x + VIEWED.w) - std::max(l - reach, VIEWED.x));
	const double ch = std::max(0.0f, std::min(b + reach, VIEWED.y + VIEWED.h) - std::max(t - reach, VIEWED.y));
	return static_cast<std::size_t>(cw * ch);
}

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

// (Stage 1749, the user 12-27 and 12-29: "the vessel's outline in every direct interaction") the hovered vessel: one state,
// read by the outline and the card (the action arc, a later stage, will read it too). The pointer's (the one a press would take, once it has stayed
// HOVER_SWITCH_S); with no pointer on one, the vessel the keys are on (kb_shown: a pointer's press hides it)
int Ui::Impl::hovered_item() const {
	// (Stage 1749, review: whichever moved last decides) a key that moved the focus takes the outline and the card at once, the pointer
	// back as soon as it really moves (kb_still_px: the pointer where the keys last put it; Stage 1712 reads it the same way for the notes)
	const int keys = keys_item();
	const bool pointer_rests = note_px == kb_still_px && note_py == kb_still_py;
	if (keys >= 0 && pointer_rests) {
		return keys;
	}
	if (hud_hover >= 0 && hud_hover < supply_base && hud_hover < static_cast<int>(view.items.size()) && visible(hud_hover)) {
		return hud_hover;
	}
	return -1; // (the pointer moved after the keys: what it is on decides, even nothing)
}

// (Stage 1764) the vessel the keys are on and shown, or -1
int Ui::Impl::keys_item() const {
	int keys = -1;
	if (kb_shown && !kb_focus.empty()) {
		if (kb_focus.rfind("item:", 0) == 0) {
			keys = item_index(kb_focus.substr(5));
		} else if (kb_focus.rfind("square:", 0) == 0) {
			float x = 0.0f, y = 0.0f;
			kb_square_point(kb_focus, x, y, keys);
		}
		keys = keys >= 0 && keys < supply_base && keys < static_cast<int>(view.items.size()) && visible(keys) ? keys : -1;
	}
	return keys;
}

// (Stage 1764) the vessel the hover outline is on: the pointer's thing at once, the keys' as hovered_item() reads them
int Ui::Impl::outlined_item() const {
	const int settled = hovered_item();
	if (settled >= 0 && !(hud_hover >= 0 && settled == hud_hover)) {
		return settled; // (the keys')
	}
	if (outline_over >= 0 && outline_over < supply_base && outline_over < static_cast<int>(view.items.size()) && visible(outline_over)) {
		return outline_over;
	}
	return -1;
}

void Ui::Impl::focus_targets(std::map<int, float> &out) const {
	const auto put = [&](int i, float level) {
		if (i >= 0 && i < static_cast<int>(view.items.size()) && visible(i)) {
			out[i] = std::max(out.count(i) != 0 ? out[i] : 0.0f, level);
		}
	};
	// (review round 7) a hovered or held vessel whose ring would be dear to build has none: its level is the less the dearer, from full at 0.3 of FOCUS_BUILD_CELLS to 0 at it (a zoom of 8 per cent a frame takes 8 frames over that, the ease keeping up),
	// so zooming in eases it away and out brings it back; a chosen vessel's ring is main's, whatever it costs
	const auto cheap = [&](int i, float level) {
		if (i >= 0 && i < static_cast<int>(view.items.size()) && visible(i)) {
			const double cells = static_cast<double>(focus_cells(i, FOCUS_WIDTH));
			put(i, level * static_cast<float>(std::clamp((FOCUS_BUILD_CELLS - cells) / (0.7 * FOCUS_BUILD_CELLS), 0.0, 1.0)));
		}
	};
	for (const int i : focus_chosen()) {
		put(i, 1.0f);
	}
	// held: in the hand, a pour's source too, tilted (the ring turns with it: focus_part); a pour's target
	if (drag >= 0) {
		cheap(drag, 1.0f);
	}
	if (alongside.on && alongside.drag >= 0) { // (the same, while the command runs beside the frames: the pour panel's source)
		cheap(alongside.drag, 1.0f);
	}
	// (Stage 1844) poured into a tap's sink, the tap's head is not what takes it: no ring on it
	const int sink = pouring && pour_over >= 0 && view.items[static_cast<size_t>(pour_over)].kind == "water_tap" ? pour_over : -1;
	if (pouring && pour_over >= 0 && sink < 0) {
		cheap(pour_over, 1.0f);
	}
	if (panel || (alongside.on && alongside.panel)) { // (the pour panel's target, while the command runs beside the frames too)
		cheap(to, 1.0f);
	}
	for (std::size_t i = 0; i < view.items.size(); ++i) {
		if (view.items[i].stirred && static_cast<int>(i) < supply_base) {
			cheap(static_cast<int>(i), 1.0f);
		}
	}
	if (const int over = outlined_item(); over != sink || sink < 0) {
		cheap(over, HOVER_LEVEL);
	}
}

// (Stage 1749, review: SM1) the outlines ease with the frame's own seconds, every frame, a frame that keeps the batch's too
// (Ui::frame, before the branches); the first call stands them at once (a bench loaded with something chosen)
void Ui::Impl::focus_follow(double seconds) {
	const double dt = focus_at < -1.0e8 ? 1.0e9 : std::clamp(seconds, 0.0, 1.0);
	focus_at = 0.0;
	if (dt <= 0.0) {
		return;
	}
	std::map<int, float> want;
	focus_targets(want);
	const float step = static_cast<float>(dt / static_cast<double>(FOCUS_FADE_S));
	for (auto &[i, level] : focus_level) { // (what is no longer asked for fades out, a level at a time)
		if (want.count(i) == 0) {
			level = std::max(0.0f, level - step);
		}
	}
	for (const auto &[i, target] : want) { // (SM1: from one vessel to the next crosses over, never switches)
		float &level = focus_level[i];
		level = level < target ? std::min(target, level + step) : std::max(target, level - step);
	}
	for (auto it = focus_level.begin(); it != focus_level.end();) {
		it = it->second <= 0.0f ? focus_level.erase(it) : std::next(it);
	}
	std::map<int, float> danger_want;
	danger_targets(danger_want);
	for (auto &[i, level] : danger_level) {
		if (danger_want.count(i) == 0) {
			level = std::max(0.0f, level - step);
		}
	}
	for (const auto &[i, target] : danger_want) {
		float &level = danger_level[i];
		level = level < target ? std::min(target, level + step) : std::max(target, level - step);
	}
	for (auto it = danger_level.begin(); it != danger_level.end();) {
		it = it->second <= 0.0f ? danger_level.erase(it) : std::next(it);
	}
	// (review of e8519e662, SM1) the thin line of what is joined has a level of its own, from 0 up to 1 while its vessel is chosen
	// and the pointer on it, down to 0 when not: it never takes its vessel's ring level in one frame
	std::map<int, float> joined_want;
	joined_targets(joined_want);
	for (auto &[i, level] : joined_level) {
		if (joined_want.count(i) == 0) {
			level = std::max(0.0f, level - step);
		}
	}
	for (const auto &[i, target] : joined_want) {
		float &level = joined_level[i];
		level = level < target ? std::min(target, level + step) : std::max(target, level - step);
	}
	for (auto it = joined_level.begin(); it != joined_level.end();) {
		it = it->second <= 0.0f ? joined_level.erase(it) : std::next(it);
	}
}

// (Stage 1952) what would lower a bar if it were carried as the person is dressed; a ring too dear to build eases away, as a hovered one's does
void Ui::Impl::danger_targets(std::map<int, float> &want) const {
	for (std::size_t k = 0; k < view.items.size() && static_cast<int>(k) < supply_base; ++k) {
		const ItemView &v = view.items[k];
		const int i = static_cast<int>(k);
		if ((v.burns_bare || v.corrodes_bare) && on_the_bench(v) && visible(i)) {
			const double cells = static_cast<double>(focus_cells(i, DANGER_SKIP + DANGER_WIDTH));
			want[i] = static_cast<float>(std::clamp((FOCUS_BUILD_CELLS - cells) / (0.7 * FOCUS_BUILD_CELLS), 0.0, 1.0));
		}
	}
}

// (the joined line's wants) each chosen vessel the pointer is on, a level of 1
void Ui::Impl::joined_targets(std::map<int, float> &want) const {
	for (const int i : focus_chosen()) {
		if (i < 0 || i >= static_cast<int>(view.items.size())) {
			continue;
		}
		const std::vector<int> parts = complex_of(i);
		if (std::find(parts.begin(), parts.end(), hover) != parts.end()) {
			want[i] = 1.0f;
		}
	}
}

// (at_rest) an outline still on its way to its level
bool Ui::Impl::focus_moving() const {
	std::map<int, float> danger_want;
	danger_targets(danger_want);
	if (danger_want != danger_level) { // (each at its target, and no other: one at 0 is dropped)
		for (const auto &[i, target] : danger_want) {
			const auto it = danger_level.find(i);
			if ((it == danger_level.end() ? 0.0f : it->second) != target) {
				return true;
			}
		}
		for (const auto &[i, level] : danger_level) {
			if (danger_want.count(i) == 0 && level > 0.0f) {
				return true;
			}
		}
	}
	std::map<int, float> joined_want;
	joined_targets(joined_want);
	for (const auto &[i, level] : joined_level) {
		const auto it = joined_want.find(i);
		if (level != (it == joined_want.end() ? 0.0f : it->second)) {
			return true;
		}
	}
	for (const auto &[i, target] : joined_want) {
		if (joined_level.count(i) == 0 && target > 0.0f) {
			return true;
		}
	}
	std::map<int, float> want;
	focus_targets(want);
	for (const auto &[i, level] : focus_level) {
		const auto it = want.find(i);
		if (level != (it == want.end() ? 0.0f : it->second)) {
			return true;
		}
	}
	return std::any_of(want.begin(), want.end(), [&](const auto &w) { return focus_level.count(w.first) == 0 && w.second > 0.0f; });
}

void Ui::Impl::paint_focus_outline() {
	focus_follow(0.0); // (a choice painted before any frame: stands as it is)
	if (focus_rings.size() > 64) {
		focus_rings.clear();
	}
	const auto paint_ring = [&](const std::vector<int> &all_parts, float width, float alpha, float skip = 0.0f, uint32_t ink = 0xffffff00u, uint32_t edge = 0x14181e00u) {
		if (alpha <= 0.0f || all_parts.empty()) {
			return;
		}
		std::vector<FocusPart> placed; // (each part's place, taken once: a part's place is dear at a near zoom)
		const std::vector<int> parts = focus_parts_in_sight(all_parts, placed, width);
		if (parts.empty()) {
			return;
		}
		const FocusPart first = placed.front();
		// (Stage 1749) parts that move and turn together about one lip (a bottle in a pour: its place and angle change every frame):
		// the ring is made once, upright, the first part's corner at the origin, kept, and each span moved and turned as it is drawn
		bool together = true, cut_at_draw = false;
		for (const FocusPart &f : placed) {
			together = together && std::fabs(f.angle - first.angle) < 1.0e-5f && std::fabs(f.pivot_x - first.pivot_x) < 0.01f && std::fabs(f.pivot_y - first.pivot_y) < 0.01f;
		}
		// (a ring wholly in the view is made once, relative, moved and turned as drawn; one that reaches past it, up to FOCUS_RELATIVE_CELLS,
		// is made once too and cut as drawn; a larger one is made where it is drawn, its mask the view's at most, as main did)
		if (together) {
			float l = 1.0e9f, t = 1.0e9f, r = -1.0e9f, b = -1.0e9f;
			const float reach = FOCUS_GAP + width + FOCUS_EDGE + 2.0f;
			for (const FocusPart &f : placed) {
				const float fc = static_cast<float>(chem::portable::cos(f.angle)), fs = static_cast<float>(chem::portable::sin(f.angle));
				for (const std::array<float, 2> k : { std::array<float, 2>{ f.at.x, f.at.y }, { f.at.x + f.at.w, f.at.y }, { f.at.x, f.at.y + f.at.h }, { f.at.x + f.at.w, f.at.y + f.at.h } }) {
					const float x = f.angle == 0.0f ? k[0] : f.pivot_x + (k[0] - f.pivot_x) * fc - (k[1] - f.pivot_y) * fs;
					const float y = f.angle == 0.0f ? k[1] : f.pivot_y + (k[0] - f.pivot_x) * fs + (k[1] - f.pivot_y) * fc;
					l = std::min(l, x), t = std::min(t, y), r = std::max(r, x), b = std::max(b, y);
				}
			}
			// (within the view: nothing to cut; past it but small: made once, each piece cut to the view as it is drawn; large: made where
			// it is drawn, cut to the view, a mask the view's at most)
			const bool within = l - reach >= VIEWED.x && t - reach >= VIEWED.y && r + reach <= VIEWED.x + VIEWED.w && b + reach <= VIEWED.y + VIEWED.h;
			cut_at_draw = !within;
			together = within || (r - l + 2.0f * reach) * (b - t + 2.0f * reach) <= FOCUS_RELATIVE_CELLS;
		}
		const bool turned = together && std::fabs(first.angle) > 1.0e-4f;
		const float ox = together ? first.at.x : 0.0f, oy = together ? first.at.y : 0.0f;
		std::vector<FocusPart> made = placed; // (as it is made: relative to the first's corner and upright, or as drawn)
		if (together) {
			for (FocusPart &f : made) {
				f.at.x -= ox, f.at.y -= oy, f.angle = 0.0f, f.pivot_x = 0.0f, f.pivot_y = 0.0f;
			}
		}
		const std::string key = focus_ring_key(parts, made, width, skip) + (together ? "|relative" : "");
		auto found = focus_rings.find(key);
		if (found == focus_rings.end()) {
			found = focus_rings.emplace(key, focus_ring(parts, made, width, together, skip)).first;
			++focus_rings_made;
		}
		const int a = static_cast<int>(std::lround(255.0f * alpha));
		const int was = room_paint;
		room_paint = 0; // (the ring's spans are the screen's pixels already)
		const float c = static_cast<float>(chem::portable::cos(first.angle)), sn = static_cast<float>(chem::portable::sin(first.angle));
		const auto fill = [&](const std::array<float, 4> &s, uint32_t colour) {
			if (!turned) {
				Rect q{ s[0] + ox, s[1] + oy, s[2], s[3] };
				if (cut_at_draw) { // (main cut every ring to the view; this one is cut as it is drawn)
					const float x0 = std::max(q.x, VIEWED.x), y0 = std::max(q.y, VIEWED.y), x1 = std::min(q.x + q.w, VIEWED.x + VIEWED.w), y1 = std::min(q.y + q.h, VIEWED.y + VIEWED.h);
					if (x1 <= x0 || y1 <= y0) {
						return;
					}
					q = Rect{ x0, y0, x1 - x0, y1 - y0 };
				}
				rect_fill(q, colour);
				return;
			}
			std::array<float, 2> pts[12];
			size_t n = 4;
			for (int k = 0; k < 4; ++k) {
				const float x = s[0] + ox + (k == 1 || k == 2 ? s[2] : 0.0f), y = s[1] + oy + (k >= 2 ? s[3] : 0.0f);
				pts[k] = { first.pivot_x + (x - first.pivot_x) * c - (y - first.pivot_y) * sn, first.pivot_y + (x - first.pivot_x) * sn + (y - first.pivot_y) * c };
			}
			if (cut_at_draw) { // (a convex quad cut by the view's four sides in turn)
				for (int side = 0; side < 4 && n >= 3; ++side) {
					std::array<float, 2> next[12];
					size_t m = 0;
					const auto inside = [&](const std::array<float, 2> &p) {
						return side == 0 ? p[0] >= VIEWED.x : side == 1 ? p[0] <= VIEWED.x + VIEWED.w : side == 2 ? p[1] >= VIEWED.y : p[1] <= VIEWED.y + VIEWED.h;
					};
					const auto cross = [&](const std::array<float, 2> &a, const std::array<float, 2> &b) {
						const float edge = side == 0 ? VIEWED.x : side == 1 ? VIEWED.x + VIEWED.w : side == 2 ? VIEWED.y : VIEWED.y + VIEWED.h;
						const int axis = side < 2 ? 0 : 1;
						const float t = (edge - a[static_cast<size_t>(axis)]) / (b[static_cast<size_t>(axis)] - a[static_cast<size_t>(axis)]);
						return std::array<float, 2>{ a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t };
					};
					for (size_t k = 0; k < n; ++k) {
						const std::array<float, 2> &a = pts[k], &b = pts[(k + 1) % n];
						if (inside(a)) {
							next[m++] = a;
						}
						if (inside(a) != inside(b)) {
							next[m++] = cross(a, b);
						}
					}
					n = m;
					std::copy(next, next + m, pts);
				}
				if (n < 3) {
					return;
				}
			}
			float xy[24];
			for (size_t k = 0; k < n; ++k) {
				xy[2 * k] = pts[k][0];
				xy[2 * k + 1] = pts[k][1];
			}
			if (cut_at_draw && !cut_is_drawn(xy, static_cast<int>(n))) { // (Stage 1778: a sliver the cut left, which Godot may refuse)
				return;
			}
			polygon(xy, 2 * n, colour);
		};
		for (const auto &s : found->second.dark) {
			fill(s, edge | static_cast<uint32_t>(a));
		}
		for (const auto &s : found->second.white) {
			fill(s, ink | static_cast<uint32_t>(a));
		}
		room_paint = was;
	};
	for (const auto &[i, level] : danger_level) { // (Stage 1952: under the white ones, which stand inside it)
		if (i >= 0 && i < static_cast<int>(view.items.size()) && visible(i)) {
			paint_ring({ i }, DANGER_SKIP + DANGER_WIDTH, level, DANGER_SKIP, 0xd0202800u, 0xffffff00u);
		}
	}
	for (const auto &[i, level] : focus_level) {
		if (i < 0 || i >= static_cast<int>(view.items.size()) || !visible(i)) {
			continue;
		}
		paint_ring(complex_of(i), FOCUS_WIDTH, level);
	}
	// the thin line of what is joined: its own level, eased in from 0 over 0.15 s as on main
	for (const auto &[i, level] : joined_level) {
		if (i < 0 || i >= static_cast<int>(view.items.size()) || !visible(i)) {
			continue;
		}
		for (const int j : joined_to(complex_of(i))) {
			paint_ring(complex_of(j), JOINED_WIDTH, level);
		}
	}
}

} // namespace lab
