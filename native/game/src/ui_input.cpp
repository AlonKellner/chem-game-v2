// signals' drags, typing, the ring, slides, drawing's primitives (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "lab/drawable.hpp"
#include "ui_kinds.hpp"

namespace lab {

auto Ui::Impl::begin_signal_drag(float x, float y) -> bool {
	for (int i = static_cast<int>(view.items.size()) - 1; i >= 0; --i) {
		if (plunger_grab(i, x, y)) { // (Stage 79) a syringe's plunger, by its handle: the hand holds it where it is
			if (guided() && !asks_drag_from("plunger:" + id(i))) {
				not_now();
				return true;
			}
			Rect h;
			plunger_handle(i, plunger_shown(view.items[static_cast<size_t>(i)]), h);
			plunging = i;
			plunge_dy = h.cy() - y;
			act({ { "do", "plunger" }, { "item", id(i) }, { "ml", view.items[static_cast<size_t>(i)].plunger_ml } });
			return true;
		}
	}
	for (int i = static_cast<int>(view.items.size()) - 1; i >= 0; --i) {
		if (frame_grab(i, x, y)) { // a thermal camera's frame, by its handle (Stage 48)
			if (guided() && !asks_drag_from("frame:" + id(i))) {
				not_now();
				return true;
			}
			const Rect f = camera_frame(i);
			framing = i;
			frame_in_hand = false;
			frame_dx = x - f.x;
			frame_dy = y - f.y;
			return true;
		}
		if (probe_grab(i, x, y)) { // a spectral viewer's probe (Stage 42)
			if (guided() && !asks_drag_from("probe:" + id(i))) {
				not_now();
				return true;
			}
			probing = i;
			probe_in_hand = false;
			return true;
		}
	}
	if (const int k = drawn_at(x, y); k >= 0 && k < DRAWN_KINDS) { // (Stage 241) a part's box in the cabinet
		if (guided() && !asks_drag_from(std::string("drawer:") + DRAWN[k])) {
			not_now();
			return true;
		}
		making = k;
		return true;
	}
	int best_kind = 0;
	const int best = handle_at(x, y, best_kind);
	if (best < 0) {
		return false;
	}
	static const char *const HANDLE[] = { "sense:", "outlet:", "port:" };
	if (guided() && !asks_drag_from(HANDLE[best_kind] + id(best))) {
		not_now();
		return true;
	}
	(best_kind == 0 ? sensing : best_kind == 1 ? draining : wiring) = best;
	return true;
}

auto Ui::Impl::handle_at(float x, float y, int &kind) const -> int {
	// a sensing port, an outlet, a signal port: their click areas may overlap on a small bench (a part is one
	// square; Stage 134, the user's "big clicks"), so the press takes the handle whose area's centre is nearest
	int best = -1;
	float best_d = 0;
	for (int k = 0; k < 3; ++k) {
		for (int i = static_cast<int>(view.items.size()) - 1; i >= 0; --i) {
			Rect r;
			const bool has = k == 0 ? sense_rect(i, r) : k == 1 ? outlet_rect(i, r) : port_rect(i, r);
			if (!has || (carrying && i == drag) || !at_least(Rect{ r.x - 4, r.y - 4, r.w + 8, r.h + 8 }).has(x, y)) { // (not what is in hand; Stage 278: 24 px)
				continue;
			}
			const float d = (r.cx() - x) * (r.cx() - x) + (r.cy() - y) * (r.cy() - y);
			if (best < 0 || d < best_d) {
				best = i;
				kind = k;
				best_d = d;
			}
		}
	}
	if (best < 0) {
		return -1;
	}
	// (Stage 278, GAME_SPEC §13.18) an item's body competes: where its centre is nearer, the press is the item's (a
	// part's middle picks it up); under a tutorial that asks for this handle's line, the handle's
	static const char *const HANDLE[] = { "sense:", "outlet:", "port:" };
	if (guided() && asks_drag_from(HANDLE[kind] + id(best))) {
		return best;
	}
	if (const int body = item_at(x, y, carrying ? drag : -1, true); body >= 0) {
		const Rect b = rect(body);
		if ((b.cx() - x) * (b.cx() - x) + (b.cy() - y) * (b.cy() - y) < best_d) {
			return -1;
		}
	}
	return best;
}

auto Ui::Impl::asks_drag_from(const std::string &what) const -> bool {
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (g.drag && g.what == what) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::guided_signal_drop(const std::string &what, int target, float x, float y) -> bool {
	if (!guided()) {
		return true;
	}
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (g.drag && g.what == what &&
				((g.to.rfind("item:", 0) == 0 && target >= 0 && id(target) == g.to.substr(5)) || (g.to.rfind("square:", 0) == 0 && target < 0 && BENCH.has(x, y)))) {
			return true;
		}
	}
	for (const TutorialGesture &g : tutorial->gestures()) {
		if (g.drag && g.what == what && g.to.rfind("square:", 0) == 0 && target >= 0) {
			return not_free(target);
		}
	}
	return not_now();
}

auto Ui::Impl::drop_making(int kind, float x, float y) -> void {
	int inner_col = 0, inner_row = 0;
	const std::vector<std::string> before = ids_now();
	if (!opened.empty() && circuit_panel().has(x, y)) {
		if (inner_square(x, y, inner_col, inner_row) &&
				act({ { "do", "part" }, { "kind", DRAWN[kind] }, { "at", { inner_col, inner_row } }, { "in", opened } })) {
			const int made = newest(before);
			choose_only(made);
			edit_part(made);
		}
		return;
	}
	if (!BENCH.has(x, y)) {
		return;
	}
	const int target = item_at(x, y, -1, true);
	if (!guided_signal_drop(std::string("drawer:") + DRAWN[kind], target, x, y)) {
		return;
	}
	// (Stage 1905) the four squares it is held over: its middle is the hand's point
	const auto corner = [&](float at, int most) { return std::clamp(static_cast<int>(std::floor(at / square() - 0.5f)), 0, std::max(0, most - PART_SQUARES)); };
	const int col = corner(x - BENCH.x, view.cols), row = corner(y - BENCH.y, view.rows);
	if (act({ { "do", "part" }, { "kind", DRAWN[kind] }, { "at", { col, row } } })) {
		const int made = newest(before);
		choose_only(made);
		edit_part(made);
		if (running() && senses(view.items[static_cast<size_t>(made)].part.kind)) {
			message.clear(); // the step says how it senses
		}
	}
}

auto Ui::Impl::drop_sensing(int source, float x, float y) -> void {
	const int target = item_at(x, y, -1, true);
	if (target < 0) {
		return;
	}
	if (!guided_signal_drop("sense:" + id(source), target, x, y)) {
		return;
	}
	const ItemView &t = view.items[static_cast<size_t>(target)];
	if (t.kind != "vessel" && t.kind != "balloon" && t.kind != "burner") {
		message = id(source) + " senses a vessel, a balloon or a burner";
		return;
	}
	if (act({ { "do", "sense" }, { "part", id(source) }, { "item", t.id } })) {
		edit_part(item_index(id(source)));
	}
}

auto Ui::Impl::drop_draining(int source, float x, float y) -> void {
	const int target = item_at(x, y, source, true), now = view.items[static_cast<size_t>(source)].drains_to;
	const std::string outlet_of = id(source);
	if (target < 0) {
		if (now >= 0 && !guided()) {
			act({ { "do", "undrain" }, { "of", outlet_of } });
		}
		return;
	}
	if (!guided_signal_drop("outlet:" + outlet_of, target, x, y)) {
		return;
	}
	const ItemView t = view.items[static_cast<size_t>(target)];
	if (t.kind != "vessel" || t.condenser) {
		message = "an outlet runs into a vessel";
		return;
	}
	if (now == target || (now >= 0 && !act({ { "do", "undrain" }, { "of", outlet_of } }))) {
		return;
	}
	act({ { "do", "under" }, { "item", t.id }, { "of", outlet_of } });
}

auto Ui::Impl::drop_wiring(int source, float x, float y) -> void {
	const int target = item_at(x, y, -1, true);
	if (target < 0) {
		return; // nowhere: nothing is joined
	}
	if (!guided_signal_drop("port:" + id(source), target, x, y)) {
		return;
	}
	const ItemView &t = view.items[static_cast<size_t>(target)];
	if (view.items[static_cast<size_t>(source)].kind == "controller" && !is_part(target)) {
		// a controller's rig has no settings: the valve, or the stirring, follows its level (§13.3, Stage 26)
		if (t.kind == "vessel" || t.kind == "burner") {
			act({ { "do", "rig" }, { "from", id(source) }, { "item", t.id }, { "control", t.kind == "burner" ? "valve" : "stir" } });
		} else {
			message = id(source) + " is rigged to a burner's valve or a vessel's stirring";
		}
		return;
	}
	if (t.kind == "timer" && view.items[static_cast<size_t>(source)].kind == "controller") {
		act({ { "do", "wire" }, { "from", id(source) }, { "to", t.id } }); // its level cannot reset a timer
		return;
	}
	if (t.kind == "timer") {
		Draft d;
		d.edit = Draft::Choose;
		d.part = id(source);
		d.item = t.id;
		open_edit(d);
	} else if (t.kind == "monitor" || t.kind == "alarm" || t.kind == "notice" || t.kind == "writer" || t.kind == "controller") {
		act({ { "do", "wire" }, { "from", id(source) }, { "to", t.id } });
	} else if (t.kind == "vessel") {
		edit_rig(id(source), t.id, "stir");
	} else if (t.kind == "burner") {
		edit_rig(id(source), t.id, "valve");
	} else {
		message = "\"" + t.id + "\" has no control to rig: a vessel's stirring, a burner's valve, a timer's reset";
	}
}

auto Ui::Impl::type(Ui::Key key, uint32_t codepoint) -> void {
	if (type_relabel(key, codepoint)) {
		return; // (Stage 1170) a vessel's label, being typed
	}
	if (key == Ui::KeyEscape && open_ring() != nullptr) {
		close_ring(); // (Stage 1246)
		return;
	}
	if (type_tutor(key, codepoint)) {
		return; // (Stage 237) the tutorial's texts
	}
	if (type_inspector(key, codepoint)) {
		return; // (Stage 227) the inspector's field
	}
	if (type_author(key, codepoint)) {
		return; // (Stage 220) the authored bench's name, being typed
	}
	if (type_menu(key, codepoint)) {
		return; // the experiments' search, while their list is open (Stage 78)
	}
	if (type_tubing(key)) {
		return; // a tubing being laid (Stage 97): laid, given up, its last point taken back
	}
	if (type_search(key, codepoint)) {
		return; // a search's field (Stage 61)
	}
	if (type_page(key, codepoint)) {
		return; // (Stage 1295) a page's calculators' fields; Esc back
	}
	if (type_compendium(key, codepoint)) {
		return; // (Stage 1277) the compendium's search
	}
	if (type_reference(key)) {
		return; // (Stage 1486) a table's source box, shut by Esc
	}
	if (type_predict(key, codepoint) || type_report(key, codepoint)) {
		return; // a prediction's field (Stage 55), the report's (Stage 54)
	}
	if (type_plan(key, codepoint)) {
		return; // the planner's fields (Stage 60)
	}
	if (type_calc(key, codepoint)) {
		return; // the calculator's fields (Stage 58)
	}
	if (type_note(key, codepoint)) {
		return; // the notebook's write row (Stage 55)
	}
	if (panel && draft.edit == Draft::None) {
		type_amount(key, codepoint); // the pour menu's amount (Stage 50)
		return;
	}
	if (draft.edit == Draft::None && type_supply(key, codepoint)) {
		return; // (Stage 151) a supply's voltage or current
	}
	if (draft.edit == Draft::None && (key == Ui::KeyBackspace || key == Ui::KeyUndo)) {
		// Nothing being typed (Stage 34): Backspace puts what is in hand, or what is chosen, in the trash; the
		// undo key brings back what was last put there. A tutorial's step asks for neither.
		if (guided() || panel || making >= 0) {
			if (guided()) {
				not_now();
			}
			return;
		}
		if (key == Ui::KeyUndo) {
			const int top = trash_top();
			if (top < 0) {
				message = "the trash is empty";
				return;
			}
			const std::string back = id(top);
			if (act({ { "do", "restore" } })) {
				choose_only(item_index(back));
			}
			return;
		}
		std::vector<std::string> away;
		if (carrying && drag >= 0) {
			away.push_back(id(drag));
			stop_pouring();
			carrying = false;
			drag = -1;
		} else {
			for (const int i : group) {
				away.push_back(id(i));
			}
		}
		for (const std::string &one : away) {
			const int i = item_index(one);
			if (i >= 0 && view.items[static_cast<size_t>(i)].place != "trash") {
				act({ { "do", "trash" }, { "item", one } });
			}
		}
		if (!away.empty()) {
			choose_only(-1);
		}
		return;
	}
	if (draft.edit == Draft::None) {
		if (key == Ui::KeyText && (codepoint == '[' || codepoint == ']' || codepoint == '-' || codepoint == '=' || codepoint == '+')) {
			// (Stage 174; the user, 2026-12-05: "I want to be able to speed up and down time with a keyboard shortcut")
			// the clock's speed to its next stop, 1, 2, 5 a decade (Stage 1421): ] or + faster, [ or - slower; the
			// player's at any time, as the slider is (a hand at work still runs at real time at the most)
			step_speed(codepoint == '[' || codepoint == '-' ? -1 : 1);
			return;
		}
		if (key == Ui::KeyText && (codepoint == 's' || codepoint == 'S') && shake_key()) {
			return; // (Stage 560) what is in hand, shaken
		}
		if (key == Ui::KeyText && (codepoint == 'm' || codepoint == 'M')) {
			pref_mute = !pref_mute; // (Stage 715, §13.22) the sound muted or not, kept in the settings
			settings_changed = true;
			return;
		}
		if (key == Ui::KeyText && (codepoint == 'z' || codepoint == 'Z')) {
			fall_asleep(); // (Stage 1079, §13.23) asleep now (not Ctrl+Z, undo's: the host takes that first)
			return;
		}
		if (key == Ui::KeyEscape && brushing) { // (Stage 360) the brush let go: no area
			brushing = brush_down = brush_in_hand = false;
			message.clear();
			if (brush_from_settings) {
				set_menu(true);
				menu_settings = true;
			}
			brush_from_settings = false;
			return;
		}
		if (key == Ui::KeyEscape && line_in_hand) {
			wiring = sensing = draining = -1; // (Stage 278) a handle's line in hand let go: none drawn
			line_in_hand = false;
			return;
		}
		if (key == Ui::KeyEscape && probing >= 0) {
			probing = -1; // a probe in hand goes back where it was (Stage 42)
			probe_in_hand = false;
			return;
		}
		if (key == Ui::KeyEscape && framing >= 0) {
			framing = -1; // a camera's frame in hand goes back where it was (Stage 48)
			frame_in_hand = false;
			return;
		}
		if (key == Ui::KeyEscape && making >= 0) {
			making = -1; // a part in hand goes back in the cabinet
			making_carried = false;
			return;
		}
		if (key == Ui::KeyEscape && hovering_chips()) {
			chips_shut = hover_to; // (Stage 738) the chips closed, still in hand: none again until the pointer leaves it
			hover_to = -1;
			return;
		}
		if (key == Ui::KeyEscape && carrying) {
			lands(); // (Stage 547)
			stop_pouring();
			carrying = false; // put back where it was (Stage 27)
			drag = -1;
			return;
		}
		if (key == Ui::KeyEscape && !panel) {
			choose_only(-1);
		}
		return;
	}
	if (key == Ui::KeyEscape) {
		if (allowed_click("edit:cancel")) {
			close_edit();
		}
		return;
	}
	if (key == Ui::KeyEnter) {
		commit();
		return;
	}
	if (focus == 6) {
		type_words(key, codepoint); // a writer's words, a goal's name
		return;
	}
	std::string *field = focus == 0 || focus == 1 ? &draft.text[static_cast<size_t>(focus)]
			: focus == 2											 ? &draft.preset
			: focus >= 3 && focus <= 5								 ? &draft.percent[static_cast<size_t>(focus - 3)]
			: focus >= 10 && focus < 13								 ? &draft.values[static_cast<size_t>(focus - 10)]
																	 : nullptr;
	if (field == nullptr) {
		return;
	}
	if (key == Ui::KeyBackspace) {
		if (fresh) {
			field->clear();
		} else if (!field->empty()) {
			field->pop_back();
		}
		fresh = false;
	} else if ((codepoint >= '0' && codepoint <= '9') || codepoint == '.' || (codepoint == '-' && (focus < 2 || focus >= 10)) || (codepoint == ':' && focus == 2)) {
		const std::string typed = (fresh ? std::string() : *field) + static_cast<char>(codepoint);
		if (typed.size() <= 16 && allowed_text(typed)) {
			*field = typed;
			fresh = false;
		}
	}
	if (focus >= 3 && focus <= 5) { // a valve's per cent (a goal's value, 10 and on, is no per cent: read past the three, once)
		read_percent(focus - 3);
	}
}

auto Ui::Impl::type_words(Ui::Key key, uint32_t codepoint) -> void {
	std::string &words = draft.says;
	if (key == Ui::KeyBackspace) {
		while (!words.empty() && (static_cast<unsigned char>(words.back()) & 0xC0) == 0x80) {
			words.pop_back(); // a character's continuing bytes
		}
		if (!words.empty()) {
			words.pop_back();
		}
		return;
	}
	if (key != Ui::KeyText || codepoint < 32 || codepoint == 127 || codepoint > 0x10FFFF || (codepoint >= 0xD800 && codepoint <= 0xDFFF)) {
		return;
	}
	std::string ch;
	if (codepoint < 0x80) {
		ch = std::string(1, static_cast<char>(codepoint));
	} else if (codepoint < 0x800) {
		ch = { static_cast<char>(0xC0 | (codepoint >> 6)), static_cast<char>(0x80 | (codepoint & 0x3F)) };
	} else if (codepoint < 0x10000) {
		ch = { static_cast<char>(0xE0 | (codepoint >> 12)), static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)), static_cast<char>(0x80 | (codepoint & 0x3F)) };
	} else {
		ch = { static_cast<char>(0xF0 | (codepoint >> 18)), static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F)), static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F)),
			static_cast<char>(0x80 | (codepoint & 0x3F)) };
	}
	const std::string typed = words + ch;
	if (typed.size() <= (draft.edit == Draft::Notice ? lab::MAX_CONTAINS : MAX_SAYS) && allowed_text(typed)) {
		words = typed;
	}
}

auto Ui::Impl::ring() -> void {
	refresh();
	paused = true;
	owed = 0.0;
	rung = view.ringing;
	chain.clear();
	std::vector<std::string> todo = rung;
	while (!todo.empty()) {
		const std::string at = todo.back();
		todo.pop_back();
		std::vector<std::string> inputs, on;
		for (const Wire &w : view.wires) {
			if (w.to == at) {
				inputs.push_back(w.from);
				const int i = item_index(w.from);
				if (i >= 0 && view.items[static_cast<size_t>(i)].part.out) {
					on.push_back(w.from);
				}
			}
		}
		for (const std::string &p : on.empty() ? inputs : on) {
			if (std::find(chain.begin(), chain.end(), p) == chain.end()) {
				chain.push_back(p);
				todo.push_back(p);
			}
		}
	}
	std::string said = rung.front() + " rang";
	for (const std::string &p : chain) {
		const int i = item_index(p);
		const Part &x = view.items[static_cast<size_t>(i)].part;
		if (x.kind == PartKind::Monitor && x.watching) {
			said += ": " + p + ", " + label(view, x.quantity) + " " + op_name(x.comparison.op) + " " + shown(x.quantity, x.comparison.a) +
					(two_values(x.comparison.op) ? " and " + shown(x.quantity, x.comparison.b) : "") + " (now " + shown(x.quantity, now(x.quantity)) + ")";
		} else if (x.kind == PartKind::Timer) {
			said += ": " + p + " at " + clock_text(seconds_of_ticks(x.left));
		} else if (x.kind == PartKind::Notice && !view.notices.empty()) {
			for (auto n = view.notices.rbegin(); n != view.notices.rend(); ++n) {
				if (static_cast<int>(n->level) >= x.notice_level && (x.quantity.item.empty() || n->item == x.quantity.item)) {
					said += ": " + p + " heard \"" + n->says + "\"";
					break;
				}
			}
		}
	}
	message = said;
	if (!chain.empty()) {
		const int first = item_index(chain.front());
		const Part &x = view.items[static_cast<size_t>(first)].part;
		const int shown_item = x.kind == PartKind::Monitor ? item_index(x.quantity.item) : first;
		if (shown_item >= 0) {
			choose_only(shown_item);
		}
	}
}

auto Ui::Impl::slide(float x) -> void {
	const Rect r = pour_slider();
	const double f = (x - r.x) / r.w;
	// (Stage 572) the track's last pixel is all of it: a press at its end pours all, not all but a pixel's share
	pour_fraction = f < 0.02 ? 0.02 : x >= r.x + r.w - 1.0f ? 1 : f;
	amount.clear(); // (the slider's amount, not what was typed: Stage 50)
}

auto Ui::Impl::turn(float x) -> void {
	Rect r;
	if (!(collar_drag ? collar_rect(valve_drag, r) : valve_rect(valve_drag, r))) {
		return;
	}
	double open = (x - r.x) / r.w;
	open = open < 0 ? 0 : open > 1 ? 1 : open;
	if (collar_drag) {
		act({ { "do", "collar" }, { "burner", id(valve_drag) }, { "to", open } });
	} else if (view.items[static_cast<size_t>(valve_drag)].kind == "burner") {
		act({ { "do", "valve" }, { "burner", id(valve_drag) }, { "to", open } });
	} else if (const KindSlider *slider = slider_kind(view.items[static_cast<size_t>(valve_drag)].kind)) {
		slider->turn(*this, valve_drag, open); // (Stage 55; Stage 185 its entry's)
	} else {
		act({ { "do", "cap" }, { "item", id(valve_drag) }, { "to", open } });
	}
}

auto Ui::Impl::image(const Rect &r, const Picture &p) -> void {
	const Rect s = room_paint != 0 ? on_screen(r) : r;
	DrawCommand c{ DrawCommand::Image, 0xffffffff, 1, static_cast<int32_t>(list.images.size()), 0, s.x, s.y, s.w, s.h };
	list.commands.push_back(c);
	list.images.push_back(DrawImage{ p.w, p.h, p.rgb.data(), p.hash });
}

auto Ui::Impl::line(float x1, float y1, float x2, float y2, uint32_t color, float width) -> void {
	const float mx = (x1 + x2) / 2.0f, my = (y1 + y2) / 2.0f;
	const float w = pw(width, mx, my);
	const bool clip = clipped_at(mx, my);
	if (room_paint != 0 && in_view(mx, my)) { // (Stage 290: both ends by its middle's part of the screen, a panel's as it is)
		x1 = sx(x1);
		y1 = sy(y1);
		x2 = sx(x2);
		y2 = sy(y2);
	}
	if (clip) {
		// (Stage 290) kept to the view's part of the screen (Liang-Barsky)
		const float dx = x2 - x1, dy = y2 - y1;
		float t0 = 0.0f, t1 = 1.0f;
		const float p[4] = { -dx, dx, -dy, dy }, q[4] = { x1 - VIEWED.x, VIEWED.x + VIEWED.w - x1, y1 - VIEWED.y, VIEWED.y + VIEWED.h - y1 };
		for (int k = 0; k < 4; ++k) {
			if (p[k] == 0.0f) {
				if (q[k] < 0.0f) {
					return;
				}
			} else {
				const float t = q[k] / p[k];
				if (p[k] < 0.0f) {
					t0 = std::max(t0, t);
				} else {
					t1 = std::min(t1, t);
				}
			}
		}
		if (t0 > t1) {
			return;
		}
		const float ax = x1 + t0 * dx, ay = y1 + t0 * dy;
		x2 = x1 + t1 * dx;
		y2 = y1 + t1 * dy;
		x1 = ax;
		y1 = ay;
	}
	list.commands.push_back(DrawCommand{ DrawCommand::Line, color, w, 0, 0, x1, y1, x2, y2 });
}

auto Ui::Impl::circle(float x, float y, float r, uint32_t color) -> void {
	if (clipped_at(x, y) && !VIEWED.has(sx(x), sy(y))) {
		return; // (Stage 290: one whose middle the view does not show)
	}
	if (room_paint != 0) {
		r = room_paint == 1 ? r * scale_at(x, y) : r;
		to_screen(x, y);
	}
	list.commands.push_back(DrawCommand{ DrawCommand::Circle, color, 1, 0, 0, x, y, r, 0 });
}

auto Ui::Impl::polygon(const float *xy, size_t count, uint32_t color) -> void {
	const auto first = static_cast<int32_t>(list.points.size() / 2);
	if (room_paint == 0 || count < 2) {
		list.points.insert(list.points.end(), xy, xy + count);
		list.commands.push_back(DrawCommand{ DrawCommand::Polygon, color, 1, first, static_cast<int32_t>(count / 2), 0, 0, 0, 0 });
		return;
	}
	// (Stage 290) its points placed by its middle's part of the screen, as one: the view's or the screen's own
	float mx = 0.0f, my = 0.0f;
	const size_t n = count / 2;
	for (size_t k = 0; k + 1 < count; k += 2) {
		mx += xy[k] / static_cast<float>(n);
		my += xy[k + 1] / static_cast<float>(n);
	}
	const bool by_view = in_view(mx, my), clip = clipped_at(mx, my);
	std::vector<float> pts(xy, xy + count);
	if (by_view) {
		for (size_t k = 0; k + 1 < pts.size(); k += 2) {
			pts[k] = sx(pts[k]);
			pts[k + 1] = sy(pts[k + 1]);
		}
	}
	if (clip) {
		// kept to the view's part of the screen (Sutherland-Hodgman, an edge of VIEWED at a time)
		for (int edge = 0; edge < 4 && !pts.empty(); ++edge) {
			const auto inside = [&](float px, float py) {
				return edge == 0 ? px >= VIEWED.x : edge == 1 ? px <= VIEWED.x + VIEWED.w : edge == 2 ? py >= VIEWED.y : py <= VIEWED.y + VIEWED.h;
			};
			const auto cross = [&](float ax, float ay, float bx, float by, float &cx, float &cy) {
				const float t = edge == 0 ? (VIEWED.x - ax) / (bx - ax) : edge == 1 ? (VIEWED.x + VIEWED.w - ax) / (bx - ax) : edge == 2 ? (VIEWED.y - ay) / (by - ay) : (VIEWED.y + VIEWED.h - ay) / (by - ay);
				cx = ax + t * (bx - ax);
				cy = ay + t * (by - ay);
			};
			std::vector<float> out;
			const size_t m = pts.size() / 2;
			for (size_t k = 0; k < m; ++k) {
				const float ax = pts[2 * ((k + m - 1) % m)], ay = pts[2 * ((k + m - 1) % m) + 1], bx = pts[2 * k], by = pts[2 * k + 1];
				const bool a_in = inside(ax, ay), b_in = inside(bx, by);
				float cx = 0.0f, cy = 0.0f;
				if (b_in) {
					if (!a_in) {
						cross(ax, ay, bx, by, cx, cy);
						out.insert(out.end(), { cx, cy });
					}
					out.insert(out.end(), { bx, by });
				} else if (a_in) {
					cross(ax, ay, bx, by, cx, cy);
					out.insert(out.end(), { cx, cy });
				}
			}
			pts = std::move(out);
		}
		if (!cut_is_drawn(pts.data(), static_cast<int>(pts.size() / 2))) { // (Stage 1778: nothing of it in the view, or a sliver)
			return;
		}
	}
	list.points.insert(list.points.end(), pts.begin(), pts.end());
	list.commands.push_back(DrawCommand{ DrawCommand::Polygon, color, 1, first, static_cast<int32_t>(pts.size() / 2), 0, 0, 0, 0 });
}

auto Ui::Impl::text(float x, float y, const std::string &s, uint32_t color, float size) -> void {
	if (clipped_at(x, y) && !VIEWED.has(sx(x), sy(y))) {
		return; // (Stage 290: one whose start the view does not show)
	}
	const auto offset = static_cast<int32_t>(list.text.size());
	list.text += s;
	list.text += '\0';
	if (room_paint != 0) {
		to_screen(x, y);
	}
	list.commands.push_back(DrawCommand{ DrawCommand::Text, color, 1, offset, static_cast<int32_t>(s.size()), x, y, 0, size });
}

// (Stage 278, D30) what a press takes on the bench, in the press's own order: a plunger's handle, a frame's, a probe,
// a handle (or the body nearer), an item
std::string Ui::press_takes(float x, float y, float least) const {
	const Impl &m = *impl_;
	if (!m.to_panel(x, y)) { // (Stage 679: over an open panel, its space's)
		m.to_layout(x, y); // (Stage 290) a press on the screen: the bench's through the view
	}
	const float was = m.least_px;
	m.least_px = least;
	std::string out;
	const int n = static_cast<int>(m.view.items.size());
	for (int i = n - 1; i >= 0 && out.empty(); --i) {
		if (m.plunger_grab(i, x, y)) {
			out = "plunger:" + m.id(i);
		}
	}
	for (int i = n - 1; i >= 0 && out.empty(); --i) {
		if (m.frame_grab(i, x, y)) {
			out = "frame:" + m.id(i);
		} else if (m.probe_grab(i, x, y)) {
			out = "probe:" + m.id(i);
		}
	}
	if (int kind = 0; out.empty()) {
		if (const int h = m.handle_at(x, y, kind); h >= 0) {
			static const char *const HANDLE[] = { "sense:", "outlet:", "port:" };
			out = HANDLE[kind] + m.id(h);
		}
	}
	if (out.empty()) {
		if (const int i = m.item_at(x, y, -1, true); i >= 0) {
			out = "item:" + m.id(i);
		}
	}
	m.least_px = was;
	return out;
}

std::vector<Ui::PressTarget> Ui::press_targets() const {
	const Impl &m = *impl_;
	std::vector<PressTarget> out;
	for (int i = 0; i < static_cast<int>(m.view.items.size()); ++i) {
		const ItemView &v = m.view.items[static_cast<size_t>(i)];
		const bool on_bench = v.place == "bench" || v.place == "on" || v.place == "under" || v.place == "in" || v.place == "circuit";
		if (!on_bench || !m.visible(i) || v.kind == "tray") {
			continue;
		}
		// (Stage 290) each where the screen shows it; one the view does not show is not on the screen
		const auto shown = [&](const std::string &name, float x, float y) {
			if (Impl::in_view(x, y)) {
				m.to_screen(x, y);
				if (!Impl::in_view(x, y)) {
					return;
				}
			}
			out.push_back({ name, x, y });
		};
		const Rect body = m.rect(i);
		shown("item:" + v.id, body.cx(), body.cy());
		static const char *const HANDLE[] = { "sense:", "outlet:", "port:" };
		for (int k = 0; k < 3; ++k) {
			Rect r;
			if (k == 0 ? m.sense_rect(i, r) : k == 1 ? m.outlet_rect(i, r) : m.port_rect(i, r)) {
				shown(HANDLE[k] + v.id, r.cx(), r.cy());
			}
		}
		if (Rect h; m.plunger_handle(i, m.plunger_shown(v), h)) {
			shown("plunger:" + v.id, h.cx(), h.cy());
		}
	}
	return out;
}

} // namespace lab
