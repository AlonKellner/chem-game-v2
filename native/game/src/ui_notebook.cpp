// the view, the circuit's press, notices, the notebook, pictures (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_impl.hpp"
#include "lab/part_look.hpp"
#include "ui_kinds.hpp"
#include "chem/math.hpp"

#include <bit>
#include <limits>

namespace lab {

auto Ui::Impl::view_owed_pay() -> void {
	if (view_owed.any()) {
		set_view(view_pay(vw, view_owed, screen_ms(), VIEW_ROOM), true);
	}
}

auto Ui::Impl::set_view(const View &v, bool keep_owed) -> void {
	if (!keep_owed) {
		view_owed = ViewOwed{};
	}
	if (v != vw) {
		vw = v;
		if (frames_made > 0) {
			view_changed_ms = screen_ms(); // (Stage 280: the screen's time; Stage 290: once a frame has been shown, as
			// before one nothing is on the screen to carry)
		}
	}
}

auto Ui::Impl::placed_bounds() const -> std::optional<Rect> {
	float l = std::numeric_limits<float>::infinity(), t = l, r = -l, b = -l;
	const auto take = [&](float x0, float y0, float x1, float y1) {
		l = std::min(l, x0);
		t = std::min(t, y0);
		r = std::max(r, x1);
		b = std::max(b, y1);
	};
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		const bool placed = v.place == "bench" || v.place == "on" || v.place == "under" || v.place == "in" || v.place == "circuit";
		if (!placed || !visible(i) || v.kind == "tray") { // (as Ui::press_targets: what a press on the bench may take)
			continue;
		}
		const Rect body = rect(i);
		if (body.w > 0.0f && body.h > 0.0f) {
			take(body.x, body.y, body.x + body.w, body.y + body.h);
		}
		// its handles too (a press on them is the bench's: as Ui::press_targets), a syringe's plunger drawn out among them
		const auto handle = [&](const Rect &h) {
			if (h.w > 0.0f && h.h > 0.0f) {
				take(h.x, h.y, h.x + h.w, h.y + h.h);
			}
		};
		for (int k = 0; k < 3; ++k) {
			if (Rect h; k == 0 ? sense_rect(i, h) : k == 1 ? outlet_rect(i, h) : port_rect(i, h)) {
				handle(h);
			}
		}
		if (Rect h; plunger_handle(i, plunger_shown(v), h)) {
			handle(h);
		}
	}
	for (const TubingView &tube : view.tubings) {
		for (const std::array<double, 2> &p : tube.path) {
			const float x = bench_px_x(p[0]), y = bench_px_y(p[1]);
			take(x, y, x, y);
		}
	}
	if (!(r >= l && b >= t)) {
		return std::nullopt;
	}
	// what is placed counts by its place, not its middle (a tall thing may reach past the room's top); the box is the
	// room's part of it
	Rect box{ l, t, std::max(r - l, 1.0f), std::max(b - t, 1.0f) };
	return clip_to_view(box) ? std::optional<Rect>(box) : std::nullopt;
}

auto Ui::Impl::view_limit() const -> ViewRoom {
	if (view.cols <= 0 || view.rows <= 0 || whole_room) {
		return ViewRoom{}; // (no bench yet: no bounds; Stage 1769: a play at the room's scales)
	}
	float l = BENCH.x, t = BENCH.y, r = BENCH.x + static_cast<float>(view.cols) * square(), b = BENCH.y + static_cast<float>(view.rows) * square() + BENCH_SHOWN;
	if (const std::optional<Rect> placed = placed_bounds()) {
		l = std::min(l, placed->x);
		t = std::min(t, placed->y);
		r = std::max(r, placed->x + placed->w);
		b = std::max(b, placed->y + placed->h);
	}
	// (the room's own layout is all there is to show: no bound past it, so a view kept within the room, as a resume's, is the same)
	l = std::max(l, VIEW_ROOM.x);
	t = std::max(t, VIEW_ROOM.y);
	r = std::min(r, VIEW_ROOM.x + VIEW_ROOM.w);
	b = std::min(b, VIEW_ROOM.y + VIEW_ROOM.h);
	return ViewRoom{ l, t, r - l, b - t };
}

// what a fit takes in: what is placed, a tap's sink, and the squares the lesson's step is asking the hand to reach (Stage 1669): what a player must see
auto Ui::Impl::fit_box() const -> std::optional<Rect> {
	const std::optional<Rect> placed = placed_bounds();
	if (!placed) {
		return std::nullopt;
	}
	float l = placed->x, t = placed->y, r = placed->x + placed->w, b = placed->y + placed->h;
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) { // (Stage 1854) a tap's sink, in the bench under it: poured into, and its labels hang from it
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind == "water_tap" && v.place == "bench" && visible(i)) {
			const Rect sink = tap_sink(rect(i));
			l = std::min(l, sink.x);
			t = std::min(t, sink.y);
			r = std::max(r, sink.x + sink.w);
			b = std::max(b, sink.y + sink.h);
		}
	}
	if (tutorial && running()) {
		const float sq = square();
		for (const TutorialGesture &g : tutorial->step_gestures()) {
			for (const std::string &name : { g.what, g.to }) {
				int col = 0, row = 0;
				if (std::sscanf(name.c_str(), "square:%d,%d", &col, &row) == 2 && col >= 0 && row >= 0) {
					l = std::min(l, BENCH.x + static_cast<float>(col) * sq);
					t = std::min(t, BENCH.y + static_cast<float>(row) * sq);
					r = std::max(r, BENCH.x + static_cast<float>(col + 1) * sq);
					b = std::max(b, BENCH.y + static_cast<float>(row + 1) * sq);
				}
			}
		}
	}
	return Rect{ l, t, r - l, b - t };
}

auto Ui::Impl::fit_view() const -> View {
	const std::optional<Rect> box = fit_box();
	if (!box) {
		return default_view();
	}
	return view_fit(VIEW_ROOM, ViewRoom{ box->x, box->y, box->w, box->h }, FIT_CLOSE, FIT_MOST, view_limit());
}

// (Stage 1669, the user, 2026-12-29: "puzzles open with unreasonably far zoomed out scales") a puzzle's opening view is the fit itself, in the room the
// screen's own panels leave: between the booknotes' columns, and right of the goal strip where the fit would stand under it; never wider than the grid
auto Ui::Impl::opening_view() const -> View {
	const std::optional<Rect> box = fit_box();
	const bool game = std::any_of(view.goals.begin(), view.goals.end(), [](const Goal &g) { return g.game; });
	if (!box || !game) {
		return default_view();
	}
	const ViewRoom limit = view_limit();
	const auto fit_in = [&](const ViewRoom &room) {
		const float w = box->w * (1.0f + 2.0f * FIT_CLOSE), h = box->h * (1.0f + 2.0f * FIT_CLOSE);
		float scale = FIT_MOST;
		if (w > 0.0f) {
			scale = std::min(scale, room.w / w);
		}
		if (h > 0.0f) {
			scale = std::min(scale, room.h / h);
		}
		scale = std::max(scale, view_least(VIEW_ROOM, limit)); // (never wider than the grid, whatever the panels take)
		View v;
		v.scale = std::clamp(scale, view_least(VIEW_ROOM, limit), VIEW_MOST);
		// the box's middle at the room's middle (the room's place on the screen: its left edge from VIEW_ROOM's)
		v.x = box->x + box->w / 2.0f - (room.x + room.w / 2.0f - VIEW_ROOM.x) / v.scale;
		v.y = box->y + box->h / 2.0f - (room.y + room.h / 2.0f - VIEW_ROOM.y) / v.scale;
		return view_within(v, VIEW_ROOM, limit);
	};
	// (a solved puzzle's "next" button stands in the top strip: the labels over the highest vessel stay clear of it, NX1 of Stage 1670)
	const float top = NEXT_SOLVED.y + NEXT_SOLVED.h + NEXT_LABEL_CLEAR;
	// (Stage 1790) the band under the lowest vessels' feet, where a plate and a goal's label stand: part of what the opening shows
	constexpr float FOOT_BAND = 80.0f;
	const ViewRoom between{ VIEW_ROOM.x + LEFT_OPEN, VIEW_ROOM.y + top, VIEW_ROOM.w - 2.0f * LEFT_OPEN, VIEW_ROOM.h - top - FOOT_BAND };
	View v = fit_in(between);
	const std::vector<const Goal *> goals = strip_goals();
	if (!goals.empty()) {
		// the strip stands top left, a column of GOAL_CHIPS_A_COLUMN chips, the next column beside it
		const std::size_t rows = std::min<std::size_t>(goals.size(), GOAL_CHIPS_A_COLUMN), columns = (goals.size() + GOAL_CHIPS_A_COLUMN - 1) / GOAL_CHIPS_A_COLUMN;
		const float sl = goal_strip_shown_x, st = goal_strip_shown_y;
		const float sr = sl + static_cast<float>(columns) * (GOAL_CHIP_W + 12.0f), sb = st + static_cast<float>(rows) * (GOAL_CHIP_H + 6.0f) + 6.0f; // (Stage 1814: without the under lines, which come as the player works)
		// the box on the screen under this view
		const float bl = VIEW_ROOM.x + (box->x - v.x) * v.scale, bt = VIEW_ROOM.y + (box->y - v.y) * v.scale;
		const float br = bl + box->w * v.scale, bb = bt + box->h * v.scale;
		if (bl < sr && br > sl && bt < sb && bb > st) {
			const float left = std::max(between.x, sr + 12.0f);
			v = fit_in(ViewRoom{ left, between.y, between.x + between.w - left, between.h });
		}
	}
	return v;
}

auto Ui::Impl::default_view() const -> View {
	const std::optional<Rect> placed = placed_bounds();
	// nothing placed: the bench's middle at EMPTY_SCALE (Stage 679: the room all of the screen, its middle the bench's no
	// longer; Stage 290's "the room's middle" was the bench's)
	View v = placed ? view_fit(VIEW_ROOM, ViewRoom{ placed->x, placed->y, placed->w, placed->h }) : view_centred_on(VIEW_ROOM, BENCH.cx(), BENCH.cy(), EMPTY_SCALE);
	if (placed) {
		// (Stage 779) what is placed clear of the booknotes' columns at the screen's edges (the storage tab stands at the
		// bench's height now): as large as the room between them shows it whole, centred on the screen as before
		const ViewRoom between{ VIEW_ROOM.x + LEFT_OPEN, VIEW_ROOM.y, VIEW_ROOM.w - 2.0f * LEFT_OPEN, VIEW_ROOM.h };
		const View inside = view_fit(between, ViewRoom{ placed->x, placed->y, placed->w, placed->h });
		if (inside.scale < v.scale) {
			v = view_centred_on(VIEW_ROOM, placed->x + placed->w / 2.0f, placed->y + placed->h / 2.0f, inside.scale);
		}
	}
	// (Stage 779, the mockup) the bench at the screen's foot: its top BENCH_SHOWN px over the screen's bottom
	const float top = BENCH.y + static_cast<float>(view.rows) * square() - stand_px();
	float want = top - (VIEW_ROOM.y + VIEW_ROOM.h - BENCH_SHOWN - VIEW_ROOM.y) / v.scale;
	if (placed) {
		// never past what is placed: its foot (a condenser's outlet, a vessel on a back row seen close) kept on the screen,
		// PLACED_CLEAR px over its foot
		want = std::max(want, placed->y + placed->h - (VIEW_ROOM.h - PLACED_CLEAR) / v.scale);
	}
	if (want < v.y) {
		v.y = want; // (what is placed only goes down the screen, onto the bench at its foot)
		v = view_within(v, VIEW_ROOM);
	}
	// (Stage 1669, the user, play note 4, 2026-12-27: "The farthest zoom should at most fit the entire grid on screen") one
	// floor for every way to a view: a bench whose placing is wide opens no wider than the grid shows
	if (const ViewRoom limit = view_limit(); view_limited(limit) && v.scale < view_least(VIEW_ROOM, limit)) {
		v = view_within(View{ view_least(VIEW_ROOM, limit), 0.0f, 0.0f }, VIEW_ROOM, limit);
	}
	return v;
}

auto Ui::Impl::room_at(float x, float y) const -> bool {
	if (!VIEWED.has(x, y) || under_panel(x, y, false) || right_holds(x, y) || view_buttons_at(x, y) || draft.edit != Draft::None || panel || (hovering_chips() && chip_at(x, y)) ||
			(!opened.empty() && circuit_panel().has(x, y))) { // (Stage 738: the hovered pair's chips, the screen's; Stage 1191: the right button's details, still held, cover only what they hold)
		return false;
	}
	return !(notices_open && NOTICES.has(x, y)) && !(debug_shown() && DEBUG.has(x, y)) && !(notebook_open && NOTEBOOK.has(x, y)) && !tab_covers(x, y) && !(scanning() >= 0 && SCAN.has(x, y)) && !menu; // (Stage 1649: nor the reference tab's)
}

auto Ui::Impl::room_name(std::string_view what) const -> bool {
	if (what == "tubing:new" || what == "circuit:create") {
		return true; // (Stage 241) the glass tubing's box, in the cabinet; "create circuit", on Storage's top
	}
	static const char *const ROOMS[] = { "item:", "square:", "cabinet", "tab:", "drawer:", "trash", "outbox", "slot:", "goal:", "port:", "sense:", "outlet:", "probe:", "flame:", "holder:", "screen:", "frame:", "lens:", "plunger:", "depth:",
		"clip:", "jack:", "tubing:", "tubing-point:", "held:" }; // (Stage 1398: held:, the item in hand) (Stage 290: an electrode's clip, a jack, a laid tubing and its points, drawn with the bench)
	for (const char *prefix : ROOMS) {
		const std::string_view p(prefix);
		if (what.substr(0, p.size()) != p) {
			continue;
		}
		// (a part in an open circuit is the circuit's panel's)
		const size_t colon = what.find(':');
		if (colon != std::string_view::npos && p.back() == ':') {
			std::string_view name = what.substr(colon + 1);
			name = name.substr(0, name.find('@'));
			const int i = item_index(std::string(name));
			if (i >= 0 && view.items[static_cast<size_t>(i)].place == "circuit") {
				return false;
			}
		}
		return true;
	}
	return false;
}

auto Ui::Impl::composed(LabView made, const std::string &query, const std::string &only, int tab) -> LabView {
	// (Stage 173) a search that asks no word leaves every supply, and asks none its keywords: they were made of each
	// supply at every frame, two fifths of a frame of the demo's bench (a query no keyword could meet meets none)
	const bool all = only.empty() && lab::search::matches(query, {});
	for (size_t k = 0; k < made.supplies.size(); ++k) { // (Stage 61) those the search leaves, in the cabinet's boxes
		const ItemView &s = made.supplies[k];
		if (only.empty() && tab != themes::All && !themes::in(themes::of(s, !made.limits.withholds("ph")), tab)) {
			continue; // (Stage 241) of another tab's theme
		}
		if (all || (only.empty() ? lab::search::matches(query, lab::search::keywords(s, {}, made.secret)) : s.id == only)) {
			made.items.push_back(s);
			made.items.back().place = "cabinet";
		}
	}
	return made;
}

auto Ui::Impl::refresh() -> void {
	// (Stage 301, GAME_SPEC §13.20) a pair's other lab's face, kept in step with the lab shown; the pair ended, the real
	// lab's face shown, side by side no more
	const bool paired = lab && lab->ideal() != nullptr;
	if (paired && !faced) {
		other_face = Face{};
		other_face.ideal_shown = !ideal_shown;
		faced = true;
	} else if (!paired && faced) {
		show_sides(false);
		if (ideal_shown) {
			swap_face();
		}
		other_face = Face{};
		faced = false;
	}
	ideal_shown = ideal_shown && paired;
	refresh_face();
	note_flows(); // (Stage 265: the shown lab's, as each view is taken, not as often as the screen is composed)
	if (!ideal_shown) {
		see_reactions(); // (Stage 1173, §13.29) the real lab's processes seen running, logged once
	}
	if (faced) {
		swap_face();
		refresh_face();
		note_flows();
		if (ideal_shown) {
			see_reactions(); // (the real lab's, behind the ideal one shown)
		}
		swap_face();
	}
	if (!tab_shown(cabinet_tab)) {
		cabinet_tab = themes::All; // (a bench with none of its theme)
	}
	debug_open = debug_open && lab_view.debug_allowed(); // (Stage 214, GAME_SPEC §13.10) shut where the open file withholds it
	if (!opened.empty() && item_index(opened) < 0) {
		opened.clear(); // the open circuit was given back, or scrapped
	}
}

auto Ui::Impl::refresh_face() -> void {
	// (Stage 68) the lab's view taken again only once the lab has changed (a tutorial's frame took it twice a second
	// of the clock); what the screen adds to it, as it now stands
	if (const uint64_t stamp = seen().stamp(); stamp != viewed) { // (Stage 300: the lab drawn, a pair's real or ideal one)
		const auto taken = std::find_if(std::begin(batch.taken), std::end(batch.taken), [&](const Batch::Taken &t) { return t.stamp == stamp; });
		if (taken != std::end(batch.taken)) { // (Stage 512) taken as its steps ended, on their thread
			lab_view = std::move(taken->view);
			taken->stamp = 0;
		} else {
			lab_view = seen().view();
			++views_made;
		}
		viewed = stamp;
	}
	// (Stage 1663) what the lab held back of a command it took, in the player's words: shown where a refusal's reason
	// is shown, since an Event notice alone is read only in the notices panel, which is shut, and the player sees
	// nothing at all. Here because both ways pass through here, threaded and not, and because the view is ALREADY
	// made: reading it in Ui::frame built the whole view, totals and all, on every stepped frame to read one string.
	// It stays up as a refusal's reason does, rather than going when the cap goes about a second later -- a line that
	// clears itself before it can be read is the same fault wearing another hat.
	//
	// ONCE A SHAKE, which means the remembering must END with the cap. Said and never forgotten, it was once a BENCH:
	// a click clears `message` (ui_input.cpp), the next shake asks for words equal to the ones remembered, and nothing
	// at all is shown. So the memory is let go the moment the lab holds nothing back, and the line it put up may stay.
	if (const std::string &held = lab_view.held_back; held.empty()) {
		held_back_said.clear();
	} else if (held != held_back_said) {
		message = held;
		held_back_said = held;
	}
	// (Stage 1713) the words about the person's gear at a hazardous hold, told once by the notice line, whole: the Warning is
	// in the notices panel, which is shut in play. A bench's first view only sets the count (what was said before is not news).
	if (lab_view.person_said_n != person_said_seen) {
		if (lab_view.person_said_n > person_said_seen && person_said_seen_set) {
			message = lab_view.person_said;
		}
		person_said_seen = lab_view.person_said_n;
	}
	person_said_seen_set = true;
	supply_base = static_cast<int>(lab_view.items.size());
	// (Stage 241) the tabs with something in them on this bench (the parts', and the glass tubing's, always)
	cabinet_tabs = (1u << themes::All) | (1u << themes::Glass) | (1u << themes::Parts);
	for (const ItemView &s : lab_view.supplies) {
		cabinet_tabs |= themes::of(s, !lab_view.limits.withholds("ph")); // (Stage 246: none by pH where it is withheld)
	}
	view = composed(lab_view, supplies_query, capture_only, tab_shown(cabinet_tab) ? cabinet_tab : static_cast<int>(themes::All));
	// (Stage 1438) fewer things than there were (another tab of Supplies, another bench): one last pointed at or chosen past
	// their end is no more
	const int things = static_cast<int>(view.items.size());
	hover = hover < things ? hover : -1;
	selected = selected < things ? selected : -1;
	cabinet_count = 0;
	for (const ItemView &v : view.items) {
		cabinet_count += v.place == "cabinet" && v.kind != "tray" ? 1 : 0;
	}
	// and the parts the tab and the search leave, after the supplies (none while a supply's picture is composed alone)
	cabinet_parts.clear();
	for (int k = 0; k <= DRAWN_KINDS && capture_only.empty(); ++k) {
		const std::string kind = k < DRAWN_KINDS ? DRAWN[k] : "tubing";
		std::vector<std::string> words = lab::search::words(k < DRAWN_KINDS ? kind + " part signal" : "glass tubing tube part");
		for (const char *w : DRAWN_SAYS[k]) {
			for (std::string &x : lab::search::words(w)) {
				words.push_back(std::move(x));
			}
		}
		if (themes::in(themes::of_kind(kind), cabinet_tab) && lab::search::matches(supplies_query, words)) {
			cabinet_parts.push_back(k);
		}
	}
}

auto Ui::Impl::circuit_press(float x, float y) -> bool {
	if (!opened.empty() && circuit_close().has(x, y)) {
		opened.clear();
		return true;
	}
	if (!opened.empty() && circuit_up().has(x, y)) {
		opened = view.items[static_cast<size_t>(opened_index())].part.in; // the circuit around it, or none
		return true;
	}
	if (create_circuit_rect().has(x, y) && !circuit_parts().empty()) {
		if (!allowed_click("circuit:create")) {
			return true;
		}
		json names = json::array();
		for (const std::string &n : circuit_parts()) {
			names.push_back(n);
		}
		const std::vector<std::string> before = ids_now();
		if (act({ { "do", "circuit" }, { "parts", names } })) {
			choose_only(newest(before));
		}
		return true;
	}
	return false;
}

auto Ui::Impl::notices_press(float x, float y) -> bool {
	if (notices_button().has(x, y)) {
		right_event(right_panel::Event::NoticesPressed);
		debug_open = debug_open && !notices_open;
		return true;
	}
	if (!notices_open) {
		return false;
	}
	if (notices_close().has(x, y)) {
		right_event(right_panel::Event::NoticesPressed); // (open: this shuts them)
		return true;
	}
	for (int k = 0; k < 4; ++k) {
		if (hear_rect(k).has(x, y)) {
			hear[static_cast<size_t>(k)] = !hear[static_cast<size_t>(k)];
			return true;
		}
	}
	return NOTICES.has(x, y); // the panel takes what falls on it
}

auto Ui::Impl::paint_notices() -> void {
	// the newest heard, beside the clock
	for (auto n = view.notices.rbegin(); n != view.notices.rend(); ++n) {
		if (hear[static_cast<size_t>(n->level)]) {
			std::string line = when(n->ticks) + "  " + n->says;
			if (line.size() > 42) {
				line = typeset::start_of(line, 40) + ".."; // short of the lights' button (Stage 90)
			}
			text(MENU_X + 16, MENU_CARD.y + MENU_CARD.h - 14, line, level_colour(n->level), 14); // (Stage 779: the clock's menu's foot)
			break;
		}
	}
	button(notices_button(), text_of("notices %.0f", static_cast<double>(view.notices.size())), notices_open, 15);
	if (!notices_open) {
		return;
	}
	rect_fill(NOTICES, PANEL_FILL);
	outline(NOTICES, GLASS, 1);
	text(NOTICES.x + 20, NOTICES.y + 36, "what happened, newest first", INK, 20);
	button(notices_close(), "close");
	for (int k = 0; k < 4; ++k) {
		button(hear_rect(k), std::string(level_name(static_cast<lab::Notice::Level>(k))) + (hear[static_cast<size_t>(k)] ? "" : " (off)"), hear[static_cast<size_t>(k)], 15);
	}
	float y = NOTICES.y + 120;
	for (auto n = view.notices.rbegin(); n != view.notices.rend() && y < NOTICES.y + NOTICES.h - 20; ++n) {
		if (!hear[static_cast<size_t>(n->level)]) {
			continue; // silenced, and kept
		}
		text(NOTICES.x + 20, y, when(n->ticks) + "  " + level_name(n->level), level_colour(n->level), 14);
		for (const std::string &l : wrapped(n->says, 54)) {
			text(NOTICES.x + 150, y, l, level_colour(n->level), 14);
			y += 20;
		}
		y += 6;
	}
}

auto Ui::Impl::notebook_rect(const std::string &what) -> Rect {
	// (Stage 58) the panel's tabs; the reference's pages; the calculator's kinds, its reaction's arrows, its note
	for (int k = 0; k < TAB_COUNT; ++k) {
		if (what == TABS[k]) {
			if (list_tab(k)) { // (Stage 1173) after the planner, the first four where they were; (Stage 1368, Screen) three short
				// words at 16 px between the planner's and the close, each as wide as its word and 9 px: log, metal, pH
				return k == LOG_TAB ? Rect{ NOTEBOOK.x + 356, NOTEBOOK.y + 12, 33, 30 } : k == CHART_TAB ? Rect{ NOTEBOOK.x + 392, NOTEBOOK.y + 12, 54, 30 } : Rect{ NOTEBOOK.x + 449, NOTEBOOK.y + 12, 31, 30 };
			}
			return Rect{ NOTEBOOK.x + 20 + static_cast<float>(k) * 84, NOTEBOOK.y + 12, 80, 30 }; // (Stage 60: four)
		}
	}
	if (what == "close") { // (Stage 1173: "×" in 40 by 30 at the panel's edge, room for the log's and the chart's tabs; never smaller)
		return Rect{ NOTEBOOK.x + NOTEBOOK.w - 46, NOTEBOOK.y + 12, 40, 30 };
	}
	if (what == "erase") {
		return Rect{ NOTEBOOK.x + NOTEBOOK.w - 100, NOTEBOOK.y + 52, 80, 30 };
	}
	if (what == "export") { // (Stage 145) beside erase
		return Rect{ NOTEBOOK.x + NOTEBOOK.w - 190, NOTEBOOK.y + 52, 80, 30 };
	}
	// (Stage 205) the export panel under "export": a box a format, then "save to..."
	constexpr float PANEL_X = NOTEBOOK.x + NOTEBOOK.w - 400, PANEL_Y = NOTEBOOK.y + 88;
	if (what == "export:panel") {
		return Rect{ PANEL_X, PANEL_Y, 380, 36 + EXPORT_FORMAT_COUNT * 34.0f + 50 };
	}
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		if (what == std::string("format:") + EXPORT_FORMATS[k]) {
			return Rect{ PANEL_X + 12, PANEL_Y + 34 + static_cast<float>(k) * 34, 356, 30 };
		}
	}
	if (what == "save") {
		return Rect{ PANEL_X + 12, PANEL_Y + 34 + EXPORT_FORMAT_COUNT * 34.0f + 10, 160, 30 };
	}
	// (Stage 60) the planner: its target's fields, each step's arrows and yield, adding and taking off a step, the goal
	if (what == "plan:target" || what == "plan:grams" || what == "plan:purity") {
		const float x = what == "plan:target" ? 90.0f : what == "plan:grams" ? 300.0f : 430.0f;
		return Rect{ NOTEBOOK.x + x, NOTEBOOK.y + 100, what == "plan:target" ? 160.0f : what == "plan:grams" ? 80.0f : 60.0f, 30 };
	}
	if (what.rfind("plan:", 0) == 0 && (what.rfind("plan:prev:", 0) == 0 || what.rfind("plan:next:", 0) == 0 || what.rfind("plan:yield:", 0) == 0)) {
		const int k = std::atoi(what.c_str() + what.rfind(':') + 1);
		const float row = NOTEBOOK.y + 150 + static_cast<float>(k) * 66;
		if (what.rfind("plan:yield:", 0) == 0) {
			return Rect{ NOTEBOOK.x + 430, row + 20, 60, 30 };
		}
		return Rect{ NOTEBOOK.x + (what.rfind("plan:prev:", 0) == 0 ? 20.0f : 56.0f), row + 22, 32, 28 };
	}
	if (what == "plan:add" || what == "plan:remove") {
		return Rect{ NOTEBOOK.x + (what == "plan:add" ? 20.0f : 140.0f), NOTEBOOK.y + 420, 110, 30 };
	}
	if (what == "plan:goal") {
		return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 960, 240, 30 };
	}
	for (int k = 0; k < 5; ++k) {
		if (what == std::string("calc:") + KINDS[k]) {
			return Rect{ NOTEBOOK.x + 20 + static_cast<float>(k) * 98, NOTEBOOK.y + 60, 94, 30 };
		}
	}
	if (what == "calc:prev" || what == "calc:next") {
		return Rect{ NOTEBOOK.x + (what == "calc:prev" ? 20.0f : 70.0f), NOTEBOOK.y + 104, 44, 30 };
	}
	if (what == "calc:note") {
		return Rect{ NOTEBOOK.x + 20, NOTEBOOK.y + 960, 220, 30 };
	}
	if (what == "calc:compendium") { // (Stage 1404; Screen) the line's link: what two substances do is on a page of the compendium
		const float lead = static_cast<float>(typeset::width(CALC_TO_PAGE, 13.0f));
		return Rect{ NOTEBOOK.x + 20 + lead, NOTEBOOK.y + 906, static_cast<float>(typeset::width("compounds", 13.0f, typeset::Face::Bold)) + 4.0f, 24 };
	}
	if (what.rfind("calc:field:", 0) == 0) {
		const int k = std::atoi(what.c_str() + 11);
		return Rect{ NOTEBOOK.x + 280, NOTEBOOK.y + 150 + static_cast<float>(k) * 40, 220, 30 };
	}
	// (Stage 55) the write row under the plot: its label's field, its value's, and "write"
	if (what == "write:label" || what == "write:value" || what == "write") {
		static const float AT[] = { 80, 236, 400 }, W[] = { 130, 130, 90 };
		const int k = what == "write:label" ? 0 : what == "write:value" ? 1 : 2;
		return Rect{ NOTEBOOK.x + AT[k], NOTEBOOK.y + 790, W[k], 30 };
	}
	for (int k = 0; k < 11; ++k) {
		if (what == NOTE_BUTTONS[k]) {
			if (k < 2) {
				return Rect{ NOTEBOOK.x + NOTEBOOK.w - 210 + static_cast<float>(k) * 100, NOTEBOOK.y + 12, 90, 30 };
			}
			if (k < 7) {
				static const float AT[] = { 20, 170, 240, 390, 460 }, W[] = { 145, 64, 145, 64, 64 }; // (Stage 55: within the panel)
				return Rect{ NOTEBOOK.x + AT[k - 2], NOTEBOOK.y + 316, W[k - 2], 30 };
			}
			return Rect{ NOTEBOOK.x + 150 + static_cast<float>(k - 7) * 84, NOTEBOOK.y + 980, 78, 28 };
		}
	}
	return Rect{};
}

auto Ui::Impl::note_labels() const -> std::vector<std::string> {
	std::vector<std::string> out;
	for (const NoteEntry &e : view.notebook) {
		if (std::find(out.begin(), out.end(), e.label) == out.end()) {
			out.push_back(e.label);
		}
	}
	return out;
}

auto Ui::Impl::note_celsius(const std::string &label) const -> bool {
	return lab::note_celsius(view.notebook, label);
}

auto Ui::Impl::plot_points() const -> std::vector<std::pair<double, double>> {
	return plot_pairs(view.notebook, plot_x, plot_y, plot_tx, plot_ty);
}

auto Ui::Impl::plot_export() const -> exports::Plot {
	exports::Plot p;
	// an axis titled as the panel's, with its transform and its unit
	const auto title = [&](const std::string &label, AxisTransform t) {
		if (label.empty()) {
			return std::string(transform_name(t, false)) + "time (s)";
		}
		std::string unit;
		for (const NoteEntry &e : view.notebook) {
			if (e.label == label) {
				unit = e.unit;
				break;
			}
		}
		const bool celsius = note_celsius(label);
		return std::string(transform_name(t, celsius)) + label + (t == AxisTransform::Inverse && celsius ? " (1/K)" : unit.empty() || t != AxisTransform::Plain ? "" : " (" + unit + ")");
	};
	p.x_label = title(plot_x, plot_tx);
	p.y_label = title(plot_y, plot_ty);
	p.points = plot_points();
	p.fit = plot_fit;
	std::vector<double> xv, yv;
	for (const auto &[x, y] : p.points) {
		xv.push_back(x);
		yv.push_back(y);
	}
	p.line = fit_line(xv, yv);
	return p;
}

auto Ui::Impl::report_rows() const -> std::vector<exports::ReportRow> {
	std::vector<exports::ReportRow> rows;
	if (!tutorial) {
		return rows;
	}
	const std::vector<TutorialReport> &items = tutorial->report();
	for (size_t k = 0; k < items.size(); ++k) {
		exports::ReportRow r;
		r.label = items[k].label;
		r.unit = items[k].unit;
		const std::string typed = k < answers.size() ? answers[k] : std::string();
		for (size_t i = 0; i < items[k].choices.size(); ++i) {
			r.choices.push_back(items[k].choices[i].label);
			r.picked.push_back(i < typed.size() && typed[i] == '1');
		}
		if (items[k].choices.empty()) {
			r.answer = typed;
		}
		if (k < predictions.size()) {
			r.prediction = predictions[k];
		}
		if (k < report_checks.size() && report_checks[k].done) {
			const ReportCheck &c = report_checks[k];
			r.checked = true;
			r.within = c.within;
			r.why = c.why;
			if (lab_view.limits.report_truth) {
				r.held = c.held; // (Stage 214: what holds, only where the open file shows the truth)
			}
			if (items[k].choices.empty() && c.why.empty() && lab_view.limits.report_truth) { // (Stage 214: not where the file keeps it)
				r.truth = c.truth; // as the panel shows it: a truth only where the check had nothing against it
			}
			r.tolerance = items[k].tolerance;
			r.relative = items[k].relative;
		}
		rows.push_back(std::move(r));
	}
	return rows;
}

auto Ui::Impl::make_exports() const -> std::vector<exports::File> {
	std::vector<exports::File> out{
		{ "notebook.json", exports::notebook_json(view) },
		{ "notebook.csv", exports::notebook_csv(view) },
		{ "notebook-wide.csv", exports::notebook_wide_csv(view) },
	};
	if (!plot_y.empty()) {
		const exports::Plot p = plot_export();
		if (!p.points.empty()) {
			out.push_back({ "plot.svg", exports::plot_svg(p) });
		}
	}
	const std::vector<exports::ReportRow> rows = report_rows();
	if (!rows.empty()) {
		const std::string title = shown_k >= 0 && shown_k < static_cast<int>(catalogue.size()) ? catalogue[static_cast<size_t>(shown_k)].title + ": the report" : std::string("The report");
		out.push_back({ "report.json", exports::report_json(rows) });
		out.push_back({ "report.csv", exports::report_csv(rows) });
		out.push_back({ "report.md", exports::report_markdown(title, rows) });
	}
	for (const auto &[id, v] : viewers) {
		if (v.probe.read_count() > 0) {
			out.push_back({ "spectrum-" + id + ".csv", exports::spectrum_csv(id, v.probe) });
		}
	}
	return out;
}

// (Stage 205, GAME_SPEC §13.9) the export panel's press: a format's box turned, or "save to..." (the chosen set, for the
// host to write where the player says); false outside it
auto Ui::Impl::export_press(float x, float y) -> bool {
	if (!notebook_rect("export:panel").has(x, y)) {
		return false;
	}
	for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
		if (notebook_rect(std::string("format:") + EXPORT_FORMATS[k]).has(x, y)) {
			export_on[static_cast<size_t>(k)] = !export_on[static_cast<size_t>(k)];
			settings_changed = true; // (Stage 238: the host keeps them)
		}
	}
	if (notebook_rect("save").has(x, y)) {
		asked_exports = chosen_exports(); // (Stage 145, GAME_SPEC §13.9) for the host to write: the lab is not touched
		if (asked_exports.empty()) {
			message = "no format chosen: nothing to save";
		} else {
			export_open = false;
			message = "exported " + std::to_string(asked_exports.size()) + " files";
		}
	}
	return true;
}

auto Ui::Impl::chosen_exports() const -> std::vector<exports::File> {
	const auto on = [&](const std::string &name) {
		const std::string ext = name.substr(name.rfind('.') + 1);
		for (int k = 0; k < EXPORT_FORMAT_COUNT; ++k) {
			if (ext == EXPORT_FORMATS[k]) {
				return export_on[static_cast<size_t>(k)];
			}
		}
		return false;
	};
	std::vector<exports::File> out;
	std::optional<doc::Document> report; // (made once, where a format of it is chosen)
	for (const char *format : doc::REPORT_FORMATS) {
		if (on(std::string(".") + format)) {
			if (!report) {
				report = lab_report();
			}
			out.push_back({ std::string("lab-report.") + format, doc::written(*report, format) });
		}
	}
	for (exports::File &f : make_exports()) {
		if (on(f.name)) {
			out.push_back(std::move(f));
		}
	}
	return out;
}

const std::vector<std::string> &Ui::export_format_names() {
	static const std::vector<std::string> names(std::begin(Impl::EXPORT_FORMATS), std::end(Impl::EXPORT_FORMATS));
	return names;
}

std::vector<std::string> Ui::export_formats() const {
	std::vector<std::string> out;
	for (int k = 0; k < Impl::EXPORT_FORMAT_COUNT; ++k) {
		if (impl_->export_on[static_cast<size_t>(k)]) {
			out.emplace_back(Impl::EXPORT_FORMATS[k]);
		}
	}
	return out;
}

void Ui::set_export_formats(const std::vector<std::string> &formats) {
	impl_->collect();
	for (int k = 0; k < Impl::EXPORT_FORMAT_COUNT; ++k) {
		impl_->export_on[static_cast<size_t>(k)] = std::find(formats.begin(), formats.end(), Impl::EXPORT_FORMATS[k]) != formats.end();
	}
}

auto Ui::Impl::notebook_press(float x, float y) -> bool {
	if (notebook_button().has(x, y)) {
		notebook_open = !notebook_open;
		notices_open = notices_open && !notebook_open;
		debug_open = debug_open && !notebook_open;
		return true;
	}
	if (!notebook_open) {
		return false;
	}
	for (int k = 0; k < TAB_COUNT; ++k) {
		if (notebook_rect(TABS[k]).has(x, y)) {
			notebook_tab = k; // (Stage 58)
			note_focus = 0;
			calc_focus = -1;
			comp_focus = false; // (Stage 1277)
			return true;
		}
	}
	if (notebook_rect("close").has(x, y)) {
		notebook_open = false;
		comp_focus = false;
		return true;
	}
	if (notebook_tab == 1) {
		if (notebook_rect("calc:compendium").has(x, y)) { // (Stage 1404) the compendium's list, where a page's calculator is
			open_tables(1); // (Stage 1712) the tables' tab, where the compendium is now
			page_shut();
			calc_focus = -1;
			return true;
		}
		calc_press(x, y);
		return NOTEBOOK.has(x, y);
	}
	if (notebook_tab == 3) {
		plan_press(x, y);
		return NOTEBOOK.has(x, y);
	}
	if (list_tab(notebook_tab)) {
		return NOTEBOOK.has(x, y); // (Stage 1173) rows to read: a press on them does nothing
	}
	if (notebook_tab == 2) {
		for (int k = 0; k < PAGE_COUNT; ++k) {
			if (Rect strip; ref_button(k, strip) && strip.has(x, y)) { // (Stage 1486: the pages the bench gives, in two rows)
				if (k <= 1) { // (Stage 1487) "elements" and "compendium": the compendium's table and its list, one state with its switch
					const bool table = k == 0, gently = comp_views_shown();
					if (reference_page == 1 || table || from_mixture()) { // (Stage 1295) the compendium again: its views
						page_shut();
					}
					comp_choose(table, gently);
					reference_page = 1;
				} else {
					reference_page = k;
				}
				comp_focus = false;
				return true;
			}
		}
		if (ref_table_shown()) {
			ref_press(x, y); // (Stage 1486, §13.35) a table's why, a marker, a row
		} else if (reference_page == MIXTURES_PAGE) {
			mixtures_press(x, y); // (Stage 1730)
		} else if (nb_body() && page_shown()) { // (Stage 1649: the notebook's own: not what the reference tab shows under another page)
			page_press(x, y); // (Stage 1295, §13.28) a page's parts
		} else if (nb_body() && compendium_shown()) {
			comp_press(x, y); // (Stage 1277, §13.27) its search, its chips, a row
		} else if (nb_body() && ptable_shown()) {
			pt_press(x, y); // (Stage 1411) a slot: an open one's page
		}
		return NOTEBOOK.has(x, y);
	}
	if (export_open && export_press(x, y)) {
		return true;
	}
	const std::vector<std::string> labels = note_labels();
	const auto next = [&](const std::string &now, bool time) {
		// the next column after `now`: the time first when it may be one
		std::vector<std::string> all;
		if (time) {
			all.emplace_back();
		}
		all.insert(all.end(), labels.begin(), labels.end());
		if (all.empty()) {
			return now;
		}
		const auto at = std::find(all.begin(), all.end(), now);
		return at == all.end() || at + 1 == all.end() ? all.front() : *(at + 1);
	};
	const auto cycle = [](AxisTransform t) { return static_cast<AxisTransform>((static_cast<int>(t) + 1) % 3); };
	note_focus = notebook_rect("write:label").has(x, y) ? 1 : notebook_rect("write:value").has(x, y) ? 2 : 0;
	note_fresh = note_focus != 0;
	if (notebook_rect("close").has(x, y)) {
		notebook_open = false;
	} else if (notebook_rect("write").has(x, y)) {
		write_note();
	} else if (notebook_rect("erase").has(x, y)) {
		act({ { "do", "erase" } });
	} else if (notebook_rect("export").has(x, y)) {
		export_open = !export_open; // (Stage 205: the formats chosen first, then "save to...")
	} else if (notebook_rect("x").has(x, y)) {
		plot_x = next(plot_x, true);
	} else if (notebook_rect("tx").has(x, y)) {
		plot_tx = cycle(plot_tx);
	} else if (notebook_rect("y").has(x, y)) {
		plot_y = next(plot_y, false);
	} else if (notebook_rect("ty").has(x, y)) {
		plot_ty = cycle(plot_ty);
	} else if (notebook_rect("fit").has(x, y)) {
		plot_fit = !plot_fit;
	} else if (const auto read = std::find_if(view.notebook.rbegin(), view.notebook.rend(), [](const NoteEntry &e) { return !e.quantity.item.empty(); });
			read != view.notebook.rend()) {
		// a logger for the last quantity recorded (not a number written)
		const NoteEntry &last = *read;
		const json q = { { "item", last.quantity.item }, { "what", last.quantity.what }, { "measure", last.quantity.measure } };
		for (const double every : { 1.0, 5.0, 30.0 }) {
			if (notebook_rect("log:" + text_of("%.0f", every)).has(x, y)) {
				json c = q;
				c["do"] = "log";
				c["every"] = every;
				c["label"] = last.label;
				act(c);
			}
		}
		if (notebook_rect("unlog").has(x, y)) {
			json c = q;
			c["do"] = "unlog";
			act(c);
		}
	}
	return NOTEBOOK.has(x, y); // the panel takes what falls on it
}

auto Ui::Impl::write_note() -> void {
	char *end = nullptr;
	const double v = std::strtod(note_value.c_str(), &end);
	if (note_label.empty() || note_value.empty() || end == nullptr || *end != '\0') {
		message = "write a label and a number, then \"write\"";
		return;
	}
	if (act({ { "do", "note" }, { "label", note_label }, { "value", v } })) {
		note_value.clear();
		note_focus = 2;
	}
}

namespace {
// a picture's key: FNV-1a of what is drawn of it, written out (the same on every build of the same source)
std::atomic<unsigned long long> picture_keys_spelled{ 0 }; // (Stage 528)

std::string key_text(const std::string &text) {
	uint64_t h = 1469598103934665603ull;
	for (const char c : text) {
		h = (h ^ static_cast<uint8_t>(c)) * 1099511628211ull;
	}
	char out[17];
	std::snprintf(out, sizeof out, "%016llx", static_cast<unsigned long long>(h));
	return out;
}
} // namespace

unsigned long long supply_keys_spelled() {
	return picture_keys_spelled.load(std::memory_order_relaxed);
}

auto Ui::Impl::picture_key(const ItemView &s) const -> const std::string & {
	const auto bits = [](double v) { return std::bit_cast<uint64_t>(v); };
	const uint64_t nominal = bits(s.nominal_ml), volume = bits(s.volume_ml), wall = bits(s.wall_mm), floor = bits(s.floor_mm);
	const auto of = std::tie(s.kind, s.glassware, s.label, nominal, volume, s.w, s.h, wall, floor, s.condenser);
	KeptKey &kept = kept_keys[s.id];
	bool same = !kept.key.empty() && kept.of == of && kept.holds.size() == s.contents.size();
	for (size_t i = 0; same && i < s.contents.size(); ++i) {
		const SubstanceView &c = s.contents[i];
		const uint64_t mol = bits(c.mol), size = bits(c.size_um);
		same = kept.holds[i] == std::tie(c.species, c.phase, mol, c.particles, size);
	}
	if (!same) {
		kept.of = of;
		kept.holds.clear();
		for (const SubstanceView &c : s.contents) {
			kept.holds.emplace_back(c.species, c.phase, bits(c.mol), c.particles, bits(c.size_um));
		}
		kept.key = spell_picture_key(s);
	}
	return kept.key;
}

auto Ui::Impl::spell_picture_key(const ItemView &s) -> std::string {
	picture_keys_spelled.fetch_add(1, std::memory_order_relaxed);
	// (Stage 679: 4, a picture made where Supplies opens on the screen, not in its own space past the screen's edge)
	// (Stage 779: 5, made of its tile's picture alone, where it is painted)
	json j = { { "pictures", 5 }, { "renderer", renderer_key() }, { "box", CAB_BOX }, { "kind", s.kind }, { "glassware", s.glassware }, { "ml", s.nominal_ml }, { "volume", s.volume_ml }, { "w", s.w },
		{ "h", s.h }, { "label", s.label }, { "wall", s.wall_mm }, { "floor", s.floor_mm }, { "condenser", s.condenser } };
	json held = json::array();
	for (const SubstanceView &c : s.contents) {
		held.push_back({ c.species, std::string(1, c.phase), std::round(c.mol * 1e9) / 1e9, c.particles, std::round(c.size_um) });
	}
	j["holds"] = held;
	return key_text(j.dump());
}

auto Ui::Impl::part_picture_key(int k) const -> const std::string & {
	std::string &kept = kept_part_keys[static_cast<size_t>(k)];
	if (!kept.empty()) {
		return kept;
	}
	// (Stage 246) a part's box: the same in every bench of one square's size (all the game's: Stage 134) (Stage 1905: 6, a new look)
	const json j = { { "pictures", 6 }, { "renderer", renderer_key() }, { "box", CAB_BOX }, { "part", part_entry(k) }, { "side", std::lround(part_side() * 100.0f) }, { "look", part_look::look() } };
	return kept = key_text(j.dump());
}

auto Ui::Impl::wall_at(const OpticsRoom &room, double x, double y) -> double {
	double r = x >= room.x && x < room.x + room.w && y >= room.y && y < room.y + room.h ? room.bench : room.elsewhere;
	for (const OpticsShape &s : room.shapes) {
		if (x >= s.x && x < s.x + s.w && y >= s.y && y < s.y + s.h) {
			r = s.radiance;
		}
	}
	return r;
}

auto Ui::Impl::capture_box(const OpticsScene &scene, const OpticsRoom &room, Rect box) -> Picture {
	Picture p;
	p.w = static_cast<int>(box.w);
	p.h = static_cast<int>(box.h);
	p.rgb.assign(static_cast<size_t>(p.w) * static_cast<size_t>(p.h) * 3, 0);
	const auto encode = [](double v) {
		v = std::clamp(v, 0.0, 1.0);
		return v <= 0.0031308 ? 12.92 * v : 1.055 * chem::portable::pow(v, 1.0 / 2.4) - 0.055;
	};
	uint64_t h = 1469598103934665603ull;
	for (int y = 0; y < p.h; ++y) {
		for (int x = 0; x < p.w; ++x) {
			const int sx = static_cast<int>(box.x) + x, sy = static_cast<int>(box.y) + y;
			double rgba[4];
			optics_pixel(scene, sx, sy, rgba);
			const double wall = encode(wall_at(room, sx + 0.5, sy + 0.5));
			for (int c = 0; c < 3; ++c) {
				const double v = rgba[c] * rgba[3] + wall * (1.0 - rgba[3]);
				const auto byte = static_cast<uint8_t>(std::lround(std::clamp(v, 0.0, 1.0) * 255.0));
				p.rgb[(static_cast<size_t>(y) * static_cast<size_t>(p.w) + static_cast<size_t>(x)) * 3 + static_cast<size_t>(c)] = byte;
				h = (h ^ byte) * 1099511628211ull;
			}
		}
	}
	p.hash = h;
	return p;
}

auto Ui::Impl::capture_one(const std::string &supply, bool wait) -> void {
	const ItemView *s = nullptr;
	for (const ItemView &v : view.supplies) {
		s = v.id == supply ? &v : s;
	}
	const int part = part_of_entry(supply); // (Stage 246) or a part's box
	if (s == nullptr && part < 0) {
		return;
	}
	const std::string key = s != nullptr ? picture_key(*s) : part_picture_key(part);
	// (Stage 253) the screen's scene as it was, put back once the picture's is made: the next scene of the screen is
	// told from this one (what lies in each body, and on which rows it changed: the pass's kept beams), never from a
	// picture's (every body new to it, every kept beam traced again, and the changes between lost)
	OpticsScene screen_scene = scene;
	const std::vector<OpticsBody> screen_flat = flat_bodies;
	const View screen_at = composed_at;
	const int scrolled = cabinet_from;
	const View seen = vw;
	const float pass_was = pass_scale;
	const bool long_wave = infrared;
	vw = view_whole(VIEW_ROOM);
	pass_scale = 1.0f; // (Stage 255) a picture is the screen's own pixels, whatever a side screen's pass is
	infrared = false; // (Stage 244) a picture is the visible's, whatever the debug view: it was the long-wave's under its key
	// (Stage 528) and the supply's alone, whatever is in hand: a vessel carried over the first box, where a picture is
	// composed, was in it (a beaker's picture with a flask over it, kept by the host under the beaker's key)
	const int in_hand = std::exchange(drag, -1), part_in_hand = std::exchange(making, -1); // (Stage 1905: and a part, drawn by the pass since)
	// (Stage 679) Supplies open while it is made: the supply's body where the panel opens on the screen, as it is seen
	const Side left_was = left_notes;
	const decltype(drawn_share) drawn_was = drawn_share; // (Stage 1326: and drawn open, not sliding)
	left_notes.hover = Drawer::Supplies;
	drawn_share[static_cast<size_t>(Drawer::Supplies)] = 1.0;
	capture_only = supply;
	cabinet_from = 0;
	refresh();
	compose();
	std::optional<Rect> box = cabinet_box(0);
	if (box) {
		box->x -= space_of(Drawer::Supplies);
	}
	if (box) {
		if (wait) {
			pictures[key] = capture_box(scene, room_drawn, tile_picture(*box)); // (Stage 779: where it is painted)
			pictures_new = true;
		} else {
			capturing_key = key;
			capturing = std::async(std::launch::async, [frozen = scene, room = room_drawn, at = tile_picture(*box)]() { return capture_box(frozen, room, at); });
		}
	}
	capture_only.clear();
	left_notes = left_was;
	drawn_share = drawn_was;
	cabinet_from = scrolled;
	vw = seen;
	pass_scale = pass_was;
	infrared = long_wave;
	drag = in_hand;
	making = part_in_hand;
	scene = std::move(screen_scene);
	flat_bodies = screen_flat;
	composed_at = screen_at;
	refresh();
}

auto Ui::Impl::follow_pictures() -> void {
	if (capturing.valid() && capturing.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
		pictures[capturing_key] = capturing.get();
		pictures_new = true;
	}
	if (!capture_ahead || capturing.valid()) {
		return;
	}
	for (const ItemView &s : view.supplies) {
		if (pictures.find(picture_key(s)) == pictures.end()) {
			capture_one(s.id, false);
			return;
		}
	}
	for (int k = 0; k <= DRAWN_KINDS; ++k) { // (Stage 246) the parts' boxes after them
		if (pictures.find(part_picture_key(k)) == pictures.end()) {
			capture_one(part_entry(k), false);
			return;
		}
	}
}

} // namespace lab
