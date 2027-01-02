// drop, press (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "ui_kinds.hpp"

namespace lab {

auto Ui::Impl::drop(int index, float x, float y) -> void {
	// (Stage 1409, GAME_SPEC §13.1) a put-down the lab refused leaves the thing where it was: said, after the refusal, with
	// where (before, only the refusal: '"m1" stands there', and the cuvette back in its well unsaid). The lab may answer
	// after this returns (a move waits for what runs beside the frame): the thing as it was is kept until an answer that
	// is not a step of the drop, or the next press
	const bool outer = dropping == 0 && index >= 0 && index < supply_base;
	if (outer) {
		put_down = view.items[static_cast<size_t>(index)];
	}
	++dropping;
	drop_to(index, x, y);
	--dropping;
}

// (Stage 1559, GAME_SPEC §13.24) a thing let go with the pointer on a mark's tape stands on the mark: its foot row the
// mark's, its columns over it. However it was held (by its middle, its rim), the tape under the pointer is where it goes
auto Ui::Impl::snap_to_mark(float x, float y, const ItemView &v, int &col, int &row) const -> void {
	for (size_t m = 0; m < view.items.size(); ++m) {
		const ItemView &k = view.items[m];
		if (k.kind != "mark" || k.place != "bench" || k.col < 0 || !rect(static_cast<int>(m)).has(x, y) || v.kind == "mark" || k.w > 1 || k.h > 1) { // (Stage 1799: a rectangle is a place to fit into, not a tape to snap to)
			continue;
		}
		row = std::clamp(k.row - v.h + 1, 0, std::max(0, view.rows - v.h));
		col = std::clamp(std::clamp(col, k.col - v.w + 1, k.col), 0, std::max(0, view.cols - v.w));
		return;
	}
}

auto Ui::Impl::said_back() -> void {
	if (!put_down || message.empty()) {
		return;
	}
	const ItemView was = *put_down;
	put_down.reset();
	const int now = item_index(was.id);
	if (now < 0 || now >= supply_base) {
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(now)];
	if (v.place != was.place || v.col != was.col || v.row != was.row || v.held_by != was.held_by || v.held_at != was.held_at || v.stands_in != was.stands_in) {
		return; // it went elsewhere: what the refusal said is all
	}
	if (const std::string where = back_where(now); !where.empty()) {
		message += (message.back() == '.' ? " " : ". ") + ("\"" + v.id + "\" is back where it was, " + where);
	}
}

auto Ui::Impl::back_where(int index) const -> std::string {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const auto named = [&](int at) { return "\"" + view.items[static_cast<size_t>(at)].id + "\""; };
	for (size_t b = 0; b < view.items.size(); ++b) {
		if (view.items[b].place == "under" && view.items[b].under == index) {
			return "at " + named(static_cast<int>(b)); // (a balance's pan, a spectrophotometer's well)
		}
	}
	if (v.held_by >= 0) {
		return "in " + named(v.held_by);
	}
	if (v.place == "on" && v.on >= 0) {
		return "on " + named(v.on);
	}
	if (v.place == "in" && !v.stands_in.empty()) {
		return "in \"" + v.stands_in + "\"";
	}
	if (v.place == "under" && v.under >= 0) {
		return "under " + named(v.under);
	}
	if (v.place == "bench") {
		return "on its square";
	}
	if (v.place == "cabinet") {
		return "in Supplies";
	}
	return "";
}

auto Ui::Impl::drop_to(int index, float x, float y) -> void {
	if (author_drop(index, x, y)) {
		return; // (Stage 220) authoring: an item of the file to the cabinet (a supply), the outbox or the trash (out of it)
	}
	const ItemView v = view.items[static_cast<size_t>(index)];
	int target = item_at(x, y, index, true);
	if (const int in = tip_in(index, x - grab_x + rect(index).w / 2, y - grab_y + rect(index).h); in >= 0) {
		target = in; // (Stage 474) an empty pipette: the vessel its tip is in, wherever the hand is
	}
	clearing = cleared = false; // (Stage 689: a gesture of its own)
	// first it comes off what it is joined to
	const bool was_on = v.place == "on", was_under = v.place == "under";
	if (target >= 0 && (target == v.on || target == v.under || (!v.stands_in.empty() && view.items[static_cast<size_t>(target)].id == v.stands_in))) {
		return; // put back where it was (Stage 71: in the vessel it stands in)
	}
	if (!guided_drop(index, target, x, y)) {
		return; // back where it was
	}
	if (index >= supply_base) {
		// (Stage 61) a supply: a copy of it is taken out, and it is that copy that lands; back over Supplies or into the
		// trash, nothing is taken
		if (CABINET.has(x, y) || TRASH.has(x, y)) {
			return;
		}
		if (BENCH.has(x, y) && target < 0) {
			const int col = std::clamp(static_cast<int>((x - BENCH.x) / square()) - anchor_c, 0, std::max(0, view.cols - v.w));
			const int row = std::clamp(static_cast<int>((y - BENCH.y) / square()) - anchor_r, 0, std::max(0, view.rows - v.h));
			if (act({ { "do", "take" }, { "supply", v.id }, { "at", { col, row } } })) {
				choose_only(item_index(lab->last_taken()));
			}
			return;
		}
		// onto equipment: its copy taken out and dropped there; refused there, the lab as it was before, that copy too
		std::unique_ptr<Lab> before = lab->copy(); // (Stage 188: a copy, not a save's text)
		if (!act({ { "do", "take" }, { "supply", v.id } })) {
			return;
		}
		const std::string copy = lab->last_taken();
		const int made = item_index(copy);
		message.clear();
		if (made >= 0 && made < supply_base) {
			drop(made, x, y);
		}
		const int now = item_index(copy);
		if (!message.empty() && (now < 0 || view.items[static_cast<size_t>(now)].place == "outbox")) {
			const std::string refused = message;
			lab.place(std::move(before), "rollback"); // (Stage 186: why, for a journal)
			refresh();
			message = refused;
		}
		return;
	}
	if (is_part_kind(v.kind)) {
		// a signal part: along the bench or within its open circuit, or back to the cabinet's parts
		int inner_col = 0, inner_row = 0;
		if (TRASH.has(x, y)) {
			if (v.place != "trash") {
				act({ { "do", "trash" }, { "item", v.id } }); // (Stage 34: kept, with its settings, to be taken up again)
			}
			choose_only(-1);
		} else if (CABINET.has(x, y)) {
			act({ { "do", "stow" }, { "item", v.id } });
			choose_only(-1);
		} else if (v.place == "circuit") {
			if (inner_square(x, y, inner_col, inner_row)) {
				act({ { "do", "place" }, { "item", v.id }, { "at", { inner_col, inner_row } } });
			} else {
				message = "a part in a circuit stays in it: \"give back\" the circuit to take its parts out";
			}
		} else if (!opened.empty() && circuit_panel().has(x, y)) {
			message = "a part goes into a circuit when the circuit is made: select it with the others, and \"create circuit\"";
		} else if (BENCH.has(x, y) && target < 0) {
			const int col = std::clamp(static_cast<int>((x - BENCH.x) / square()) - anchor_c, 0, view.cols - 1);
			const int row = std::clamp(static_cast<int>((y - BENCH.y) / square()) - anchor_r, 0, view.rows - 1);
			act({ { "do", "place" }, { "item", v.id }, { "at", { col, row } } });
		} else if (target >= 0 || OUTBOX.has(x, y)) {
			message = "a part stands on a free square of the bench: wire it from its port, on its right";
		}
		return;
	}
	if (was_on && !act({ { "do", "detach" }, { "item", v.id } })) {
		return;
	}
	const UiKind *stand = stand_kind(v.kind); // (Stage 185) a balance, a spectrophotometer: what its entry takes off it
	if (was_under && !act(stand != nullptr ? json{ { "do", stand->stand->off }, { stand->name, v.id } } : json{ { "do", "unheat" }, { "burner", v.id } })) {
		return;
	}
	if (target >= 0) {
		const ItemView t = view.items[static_cast<size_t>(target)];
		if (const UiKind *kind = ui_kind(v.kind); kind != nullptr && kind->drop != nullptr) { // (Stage 183) its entry's
			kind->drop(*this, v, t);
			return;
		}
		if (v.kind == "burner") {
			if (t.kind == "vessel") {
				act({ { "do", "heat" }, { "burner", v.id }, { "vessel", t.id } });
			} else if (const UiKind *on = stand_kind(t.kind); on != nullptr && on->stand->any && v.spirit && takes_on(t)) {
				act({ { "do", on->stand->on }, { on->name, t.id }, { on->stand->held, v.id }, { "onto", true } }); // (Stage 124) on its pan (Stage 185: a stand's)
			}
		} else if ((t.kind == "refractometer" || t.kind == "density_meter") && v.kind == "vessel") {
			// (Stage 474) a vessel carried onto a refractometer, or a density meter: drops on its prism, or its pump's sample
			act({ { "do", "sample" }, { t.kind, t.id }, { "from", v.id } });
		} else if (paper_over_funnel(v, t)) {
			// (Stage 1858) a paper set in a funnel: from where the hand let it go, down into it
			const auto let_go = landings.find(v.id);
			const std::optional<Rect> from_hand = let_go != landings.end() ? std::optional<Rect>(let_go->second.from) : std::nullopt;
			if (act({ { "do", "line" }, { "item", v.id }, { "in", t.id } }) && from_hand) {
				paper_ways[t.id] = PaperWay{ *from_hand, clock };
			}
			if (item_index(v.id) >= 0 && view.items[static_cast<size_t>(item_index(v.id))].place == "retired") {
				choose_only(item_index(t.id)); // (it is its funnel's: chosen on, it stood outlined beside the bench)
			}
		} else if (has_outlet(v) && t.kind == "vessel" && !residue_only(v)) {
			// (Stage 52) a pipette, empty, draws to its mark from what it is dipped into; full, or a burette, stands on
			// the vessel, its tip in the mouth, and drains into it. (Stage 85, 1631) Empty is no more than its `empty_ml` (a pipette's tolerance; a dropper's, under a drop): what
			// stays in a drained tip, a few hundredths of a microlitre, is not a pipette to drain again
			const glass::Vessel *made = glass::drawing(v.glassware, v.nominal_ml);
			if (made != nullptr && !(v.condensed_ml > made->empty_ml)) {
				// (Stage 474) its tip in the liquid: drawn where it stands
				const std::optional<double> at = tip_mm(index, target, y - grab_y + rect(index).h); // (its rect's size; it is let go)
				act(at ? json{ { "do", "fill" }, { "item", v.id }, { "from", t.id }, { "at_mm", *at } } : json{ { "do", "fill" }, { "item", v.id }, { "from", t.id } });
			} else {
				act({ { "do", "attach" }, { "item", v.id }, { "to", t.id } });
			}
		} else if (const UiKind *on = stand_kind(t.kind); on != nullptr && v.kind == "vessel" && takes_on(t)) {
			act({ { "do", on->stand->on }, { on->name, t.id }, { on->stand->held, v.id }, { "onto", true } }); // set on its pan (Stage 50), into its well (Stage 55; Stage 185: its entry's)
		} else if (t.kind == "burner" && t.oven && v.kind == "vessel") {
			// (Stage 85) a vessel onto a drying oven: into it, warmed at its temperature
			act({ { "do", "heat" }, { "burner", t.id }, { "vessel", v.id }, { "onto", true } });
		} else if (t.kind == "burner" && t.spirit && v.kind == "vessel") {
			// (Stage 124) a vessel onto a spirit burner: over it, on a gauze on a tripod
			act({ { "do", "heat" }, { "burner", t.id }, { "vessel", v.id } }); // (the burner goes to it, as one is carried: combustion puts it back on its square)
		} else if (t.kind == "burner" && !t.lamp.empty()) {
			message = "\"" + t.id + "\" is a lamp: it takes nothing";
		} else if (t.kind == "burner" && v.kind == "vessel" && v.liquid_ml > 0.0) {
			// (Stage 82) a vessel of a solution onto a burner: a loop dipped in it, held in the flame (a lit one's); (Stage 1374,
			// Playtest: one_burner's player meant to heat the cup, and was told "the burner burner is not lit", or, lit, nothing)
			// refused, how a vessel is heated said after the refusal (a flame test done says nothing: the screen's message is a
			// refusal's, and the flame's colour is what it shows)
			if (!act({ { "do", "flame_test" }, { "burner", t.id }, { "from", v.id } }) && !message.empty()) {
				message += ". " + HEAT_HOW;
			}
		} else if (const KindDef *holder = kind_def(t.kind); holder != nullptr && holder->places > 0 && v.kind == "vessel" && t.place == "bench") {
			// (Stage 423, GAME_SPEC §13 rack) a vessel onto a rack: stood in the place under it
			const int col = static_cast<int>((x - BENCH.x) / square());
			// (Stage 468) a centrifuge, its places round its rotor out of sight: the first free one
			if (t.w == holder->places) {
				act({ { "do", "load" }, { holder->name, t.id }, { "item", v.id }, { "place", std::clamp(col - t.col + 1, 1, holder->places) } });
			} else {
				act({ { "do", "load" }, { holder->name, t.id }, { "item", v.id } });
			}
		} else if (t.kind == "burner" && v.kind == "vessel") {
			message = "\"" + t.id + "\" takes nothing put onto it. " + HEAT_HOW; // (Stage 1028, Playtest)
		} else if (t.kind != "vessel") {
			message = "\"" + t.id + "\" takes nothing";
		} else if (v.kind == "balloon" || v.kind == "stopper" || v.condenser) {
			act({ { "do", "attach" }, { "item", v.id }, { "to", t.id } });
		} else if (t.condenser) {
			// (Stage 34: an outlet is led to a vessel by a line drawn from it, as a part's port is wired)
			message = "drag a line from \"" + t.id + "\"'s outlet to the vessel it runs into";
		} else {
			// a vessel over a vessel: ask what to pour or tip
			panel = true;
			from = index;
			to = target;
			pour_fraction = v.liquid_ml > 50.0 ? 50.0 / v.liquid_ml : 1.0;
			amount.clear();
			if (!home_in.empty()) {
				// (Stage 1803) taken out of another vessel, it is held over this one while the chips ask, as one carried by a
				// click is (Stage 647): gone home to its bath, it could be poured from no more ("take it out first")
				landings.erase(id(index));
				drag = index;
				carrying = true;
				hand_held = true;
				home_after = true;
				held_x = px;
				held_y = py;
				held_since = clock;
			}
		}
		return;
	}
	if (OUTBOX.has(x, y)) {
		json c = { { "do", "submit" }, { "item", v.id } };
		if (slot_at(x, y) > 0) {
			c["slot"] = slot_at(x, y);
		}
		fresh_dropped_in_storage = act(c) && v.id == fresh_copy; // (Stage 61: a fresh copy set in Storage stays there)
		return;
	}
	if (TRASH.has(x, y)) {
		if (view.items[static_cast<size_t>(index)].place != "trash") {
			act({ { "do", "trash" }, { "item", v.id } });
			choose_only(-1);
		}
		return;
	}
	if (CABINET.has(x, y)) {
		const std::string &stood = view.items[static_cast<size_t>(index)].place;
		if (stood == "bench" || stood == "trash") {
			act({ { "do", "stow" }, { "item", v.id } });
		}
		return;
	}
	if (BENCH.has(x, y)) {
		// the square under the pointer takes the square of the footprint it was held by, the whole of it on the bench
		const int col = std::clamp(static_cast<int>((x - BENCH.x) / square()) - anchor_c, 0, std::max(0, view.cols - v.w));
		int row = std::clamp(static_cast<int>((y - BENCH.y) / square()) - anchor_r, 0, std::max(0, view.rows - v.h));
		int at_col = col;
		snap_to_mark(x, y, v, at_col, row); // (Stage 1559) let go on a mark's tape: stood on it, by its foot
		act({ { "do", "place" }, { "item", v.id }, { "at", { at_col, row } } });
	}
}

auto Ui::Impl::press(float x, float y) -> void {
	clearing = cleared = false; // (Stage 689)
	// (Stage 1712) the tables' panel is over the room: where the pointer lies on it, in SCREEN positions, no tool of the bench gets the press (a lead's
	// jack, a clip, a pour, the lift): it is decided first, here, but where something painted in front of it lies (over_tables: its press)
	press_on_chip = chips_shown() && chip_at(screen_px, screen_py);
	if (!over_tables(screen_px, screen_py) && tables_press(screen_px, screen_py)) {
		return;
	}
	put_down.reset(); // (Stage 1409: a gesture of its own)
	if (details_by_right) {
		// (Stage 1028) the details the right button opened: a press on what they hold is theirs; anywhere else, even on
		// what lies under them, shuts them and goes on to what is there
		details_by_right = false;
		const std::string on = name_at(screen_px, screen_py, {});
		if (!panel_open(Drawer::Details).has(screen_px, screen_py) || on.empty() || room_name(on)) {
			right_notes.hover = right_notes.hover == Drawer::Details ? Drawer::None : right_notes.hover;
		}
	}
	about_of.clear(); // (Stage 246) any press lets the cabinet's description go; the right button on an entry shows one
	if (!relabel_of.empty()) {
		// (Stage 1170) a press in the label's field leaves it; any other leaves the label as it was
		if (Rect r; relabel_rect(selected, r) && (relabel_at.empty() ? r.has(x, y) : r.has(screen_px, screen_py))) { // (Stage 1712: at its label it is the screen's, zoomed or not)
			return;
		}
		relabel_of.clear();
	}
	if (label_press(screen_px, screen_py)) {
		return; // (Stage 1246) a HUD label, or a chip of its ring
	}
	if (chips_press(x, y)) {
		return; // (Stage 738) a press on the hovered pair's chips, over everything: pinned, and theirs
	}
	// (Stage 779, inbox request 673, the user: "the burner controls still can't be used") a burner's card is drawn over the
	// bench and what stands on it: a press on its knob or on it is the card's, before anything the card covers takes it
	if (draft.edit == Draft::None && knob_press(screen_px, screen_py)) {
		return;
	}
	if (!(mods & Ui::ModRight) && press_stand_bar()) {
		return; // (Stage 1400) a press on a standing vessel's fill bar: filled to it
	}
	if (framing >= 0 && frame_in_hand) {
		drop_frame(framing, x, y); // a frame in hand (Stage 48): this press is where it goes
		return;
	}
	if (line_in_hand) {
		end_line(x, y); // (Stage 278) a handle's line in hand: this press is where it ends
		return;
	}
	if (press_lead(x, y)) {
		return; // (Stage 110) a multimeter's jack, or the electrode a begun lead ends on
	}
	if (search_press(x, y)) {
		return; // a search's field, to type into (Stage 61)
	}
	if (drag < 0 && making < 0 && tab_press(x, y)) {
		return; // (Stage 241) the cabinet's tab
	}
	if (cabinet_most_from() > 0 && Rect{ CAB_BAR_X - 6, CAB_TOP, 20, cabinet_track().h }.has(x, y) && drag < 0) {
		cabinet_scrolling = true; // the cabinet's bar, held (Stage 48)
		cabinet_scroll_to(y);
		return;
	}
	if (storage_most_from() > 0 && Rect{ storage_track().x, storage_track().y - 6, storage_track().w, 18 }.has(x, y) && drag < 0) {
		storage_scrolling = true; // Storage's bar, held (Stage 61)
		storage_scroll_to(x);
		return;
	}
	if (probing >= 0 && probe_in_hand) {
		drop_probing(probing, x, y); // a probe in hand (Stage 42): this press is where it goes
		return;
	}
	if (making >= 0 && making_carried) {
		return; // a part in hand (Stage 34): this press is where it goes, at its release
	}
	if (recorder_press(x, y)) {
		return; // (Stage 234) the recorder's bar, and its step's checks
	}
	if (help_press(screen_px, screen_py)) {
		return; // (Stage 1171) a puzzle's help, a section's summary: the player's, like the list
	}
	if (menu_press(x, y)) {
		return; // the experiments are the player's, like the clock (Stage 41)
	}
	if (author_press(x, y)) {
		return; // (Stage 220) the author's bar, in the clock's place
	}
	if ((mods & Ui::ModRight) && !laying && making < 0 && drag < 0 && draft.edit == Draft::None && !panel) {
		if (const std::optional<Rect> b = tubing_button(); b && b->has(x, y)) {
			choose_only(-1);
			about_of = "tubing:new";
			return;
		}
		if (const int k = drawn_at(x, y); k >= 0 && k < DRAWN_KINDS) {
			choose_only(-1);
			about_of = std::string("drawer:") + DRAWN[k];
			return;
		}
	}
	if (draft.edit == Draft::None && !panel && tubing_press(x, y)) {
		return; // glass tubing (Stage 97): being laid, its button, a chosen one's
	}
	if (draft.edit != Draft::None) {
		// the clock stays the player's while a part is set, and so does the tutorial's switch
		if (!pause_rect().has(x, y) && !speed_rect().has(x, y) &&
				!(strict_shown() && strict_rect().has(x, y))) {
			edit_press(x, y);
			return;
		}
	}
	if (notices_press(x, y) || debug_press(x, y) || notebook_press(x, y) || ref_tab_press(x, y) || press_scan(scanning(), x, y) || predict_press(x, y) || report_press(x, y)) {
		return; // the notices and the debug panel are the player's, like the clock, under a tutorial too
	}
	if (strict_shown() && strict_rect().has(x, y)) {
		strict = !strict; // the player's at any time (Stage 41): strict again holds the player to this step at once
		message.clear();
		return;
	}
	if (!panel && draft.edit == Draft::None && circuit_press(x, y)) {
		return;
	}
	if (!panel && draft.edit == Draft::None && goal_press(x, y)) {
		return;
	}
	if (!panel && draft.edit == Draft::None && (part_press(x, y) || begin_signal_drag(x, y))) {
		return;
	}
	if (panel) {
		if (pour_slider().has(x, y) && view.items[static_cast<size_t>(from)].kind != "burner" && !has_chip("drop") && view.items[static_cast<size_t>(from)].liquid_ml > 0.0) {
			if (guided() && !asks_click("panel:pour") && !asks_click("panel:slider@")) {
				not_now();
				return;
			}
			slider_drag = true;
			slide(x);
			return;
		}
		const bool gently = gentle_button().has(x, y);
		if ((pour_button().has(x, y) || gently) && !(view.items[static_cast<size_t>(from)].liquid_ml > 0.0)) {
			// (Stage 256) nothing liquid in it: the hand tips it over the other, nothing comes, and it is set back, as after
			// a pour (a tutorial's "pour it all first" where a drier or damper room left none)
			if (allowed_click(gently ? "panel:gentle" : "panel:pour")) {
				panel = false;
				put_back();
			}
			return;
		}
		if ((pour_button().has(x, y) || gently) && view.items[static_cast<size_t>(from)].liquid_ml > 0.0) {
			if (!allowed_click(gently ? "panel:gentle" : "panel:pour")) {
				return;
			}
			const std::optional<double> asked = typed();
			const double ml = asked ? *asked : view.items[static_cast<size_t>(from)].liquid_ml * pour_fraction;
			json command = { { "do", "pour" }, { "from", id(from) }, { "to", id(to) } };
			if (pour_fraction >= 1.0 && !asked) {
				command["all"] = true;
			} else {
				command["ml"] = ml;
			}
			if (view.instruments) {
				command["about"] = true; // a hand's pour (Stage 50)
			}
			if (gently) {
				command["gentle"] = true;
			}
			// (Stage 527: its every step run; where a host draws on meanwhile, beside its frames)
			act_beside(command, [this](bool ok) {
				if (ok) {
					panel = false;
					put_back(); // the menu acted for the vessel in hand: it is set back on its place (Stage 27)
				}
			});
			return;
		}
		for (const auto &[species, r] : tip_buttons()) {
			if (r.has(x, y)) {
				if (!allowed_click("panel:tip:" + species)) {
					return;
				}
				// all of it, or the grams typed (Stage 50; from a vessel with no liquid); by instruments the solids, by hand
				json command = { { "do", "tip" }, { "from", id(from) }, { "to", id(to) } };
				if (species != "solid") { // (Stage 1170; Stage 1511: "the solid", a mix's or by instruments, all its solids in proportion)
					command["species"] = species;
				}
				if (const std::optional<double> g = typed(); g && !amount_in_ml()) {
					command["g"] = *g;
				} else {
					command["all"] = true;
				}
				if (view.instruments) {
					command["about"] = true;
				}
				if (act(command)) {
					panel = false;
					put_back();
				}
				return;
			}
		}
		if (mark_button().has(x, y) && has_mark(view.items[static_cast<size_t>(to)]) && !has_mark(view.items[static_cast<size_t>(from)])) {
			// (Stage 52) a volumetric flask made up to its mark from what is over it
			if (allowed_click("panel:mark") && act({ { "do", "fill" }, { "item", id(to) }, { "from", id(from) } })) {
				panel = false;
				put_back();
			}
			return;
		}
		if (could_bridge() && bridge_button().has(x, y)) { // (Stage 110) a salt bridge from the one into the other
			std::string name = "bridge";
			for (int n = 2; std::any_of(view.tubings.begin(), view.tubings.end(), [&](const TubingView &t) { return t.id == name; }); ++n) {
				name = "bridge " + std::to_string(n);
			}
			if (allowed_click("panel:bridge") && act({ { "do", "bridge" }, { "item", name }, { "from", id(from) }, { "to", id(to) } })) {
				panel = false;
				put_back();
			}
			return;
		}
		if (has_chip("drop") && chip_rect("drop").has(x, y)) { // (Stage 1664) one press of a dropper's bulb: one drop; the chips stay for the next press
			if (allowed_click("panel:drop")) {
				act({ { "do", "drop" }, { "from", id(from) }, { "to", id(to) } });
				if (!has_chip("drop")) { // (the last drop went: nothing to press, nothing to type; it is put back as the heat chip's is)
					panel = false;
					put_back();
				}
			}
			return;
		}
		if (has_chip("heat") && chip_rect("heat").has(x, y)) { // (Stage 783) a spirit burner's: under it
			if (allowed_click("panel:heat") && taken_off(from) && act({ { "do", "heat" }, { "burner", id(from) }, { "vessel", id(to) } })) {
				panel = false;
				put_back();
			}
			return;
		}
		if (could_stand() && stand_button().has(x, y)) {
			if (allowed_click("panel:stand") && taken_off(from) && act({ { "do", "stand" }, { "item", id(from) }, { "in", id(to) } })) {
				panel = false;
				put_back(); // it stands in the other now
			}
			return;
		}
		if (could_join() && join_button().has(x, y)) {
			const bool tube = view.items[static_cast<size_t>(to)].syringe;
			if (allowed_click(tube ? "panel:tube" : "panel:attach") &&
					act(tube ? json{ { "do", "tube" }, { "item", id(from) }, { "to", id(to) } } : json{ { "do", "attach" }, { "item", id(from) }, { "to", id(to) } })) {
				panel = false;
				put_back(); // on the other's mouth, or back where it was with its tube
			}
			return;
		}
		if (invert_button().has(x, y) && (!guided() || asks_click("panel:invert"))) {
			if (allowed_click("panel:invert") && act({ { "do", "invert" }, { "item", id(from) }, { "over", id(to) } })) {
				panel = false;
				put_back(); // it stands upside down over the other now: its cap is in the readout, shut
				choose_only(from);
			}
			return;
		}
		if (cancel_button().has(x, y) || !chip_at(x, y)) { // (pinned: a press on none of them closes them, as before Stage 738's ring)
			chips_shut = to; // (Stage 738: closed over it until the pointer leaves it)
			panel = false; // still in hand
		}
		return;
	}
	if (!view.trash.empty() && empty_rect().has(x, y) && !guided()) {
		act({ { "do", "empty_trash" } });
		choose_only(-1);
		return;
	}
	if (lab->ideal() != nullptr && (shadow_rect(0).has(x, y) || shadow_rect(1).has(x, y))) { // (Stage 300) a pair's toggle
		show_ideal(shadow_rect(1).has(x, y)); // (Stage 301: side by side, the half the keys act on)
		return;
	}
	if (lab->ideal() != nullptr && shadow_rect(2).has(x, y)) { // (Stage 301) "both": side by side, or one screen again
		show_sides(!pair_sides);
		return;
	}
	if (view_button_shown() && view_rect().has(x, y)) {
		set_view(view_whole(VIEW_ROOM)); // the player's at any time, like the clock (Stage 42)
		return;
	}
	if (fit_button_shown() && fit_rect().has(x, y)) {
		const View f = fit_view(); // (Stage 1669) the way home is paid over time, as a zoom out's pull is
		set_view(vw);
		goal_view_on = false; // (a double click's easing of the view ends: the press is the player's)
		view_owe(view_owed, View{ f.scale - vw.scale, f.x - vw.x, f.y - vw.y }, screen_ms());
		return;
	}
	if (!author.on && gear_press(x, y)) { // (Stage 1570) a piece of gear in the person's pill: worn or taken off
		return;
	}
	if (pause_rect().has(x, y)) {
		if (paused) {
			play();
		} else {
			paused = true;
		}
		return;
	}
	if (speed_rect().has(x, y)) {
		speed_drag = true;
		set_speed(x);
		play();
		return;
	}
	if (check_rect().has(x, y)) {
		check_every_step = !check_every_step;
		return;
	}
	if (reset_rect().has(x, y)) {
		reset_bench();
		return;
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		Rect r;
		if (valve_rect(i, r)) {
			Rect wide = r;
			wide.x -= 8;
			wide.w += 16;
			wide.y -= 6;
			wide.h += 12;
			if (wide.has(x, y)) {
				const std::string &kind = view.items[static_cast<size_t>(i)].kind;
				const KindSlider *slider = slider_kind(kind); // (Stage 185) its entry's
				if (!allowed_click((kind == "burner" ? "valve:" : slider != nullptr ? slider->click : "cap:") + id(i) + "@")) {
					return;
				}
				valve_drag = i;
				collar_drag = false;
				turn(x);
				return;
			}
		}
		if (collar_rect(i, r)) { // (Stage 523)
			if (Rect{ r.x - 8, r.y - 6, r.w + 16, r.h + 12 }.has(x, y)) {
				if (allowed_click("collar:" + id(i) + "@")) {
					valve_drag = i;
					collar_drag = true;
					turn(x);
				}
				return;
			}
			if (collar_follow_rect(i, r) && r.has(x, y)) {
				if (allowed_click("collar:" + id(i) + ":follow")) {
					act({ { "do", "collar" }, { "burner", id(i) }, { "to", view.items[static_cast<size_t>(i)].collared ? json() : json(view.items[static_cast<size_t>(i)].valve) } });
				}
				return;
			}
		}
		for (const CameraButton &b : camera_buttons(i)) {
			if (b.r.has(x, y)) {
				if (allowed_click("readout:camera:" + b.name)) {
					act(b.command); // a thermal camera's control (Stage 48)
				}
				return;
			}
		}
		if (probe_home_rect(i, r) && r.has(x, y)) {
			if (!allowed_click("readout:probe:holder")) {
				return;
			}
			act({ { "do", "probe" }, { "viewer", id(i) } });
			return;
		}
		if (divider_rect(i, r) && r.has(x, y)) {
			if (!allowed_click("divider:" + id(i))) {
				return;
			}
			act({ { "do", "divider" }, { "vessel", id(i) }, { "on", !(view.items[static_cast<size_t>(i)].divider_mm > 0.0) } });
			return;
		}
		if (paper_rect(i, r) && r.has(x, y)) { // (Stage 1858)
			if (!allowed_click("paper:" + id(i))) {
				return;
			}
			take_paper(i);
			return;
		}
		if (stir_rect(i, r) && r.has(x, y)) {
			if (!allowed_click("stir:" + id(i))) {
				return;
			}
			act({ { "do", "stir" }, { "vessel", id(i) }, { "on", !view.items[static_cast<size_t>(i)].stirred } });
			return;
		}
		for (const auto &[name, b] : spectro_buttons(i)) {
			if (b.has(x, y)) {
				// (Stage 55) its blank, or a nanometre down or up; (Stage 56) its holder on or off, 5 C down or up
				const ItemView &sv = view.items[static_cast<size_t>(i)];
				const bool holding = name == "holder" || name == "h-" || name == "h+";
				const std::string named = name == "blank" ? "blank:" + id(i) : holding ? "cell:" + id(i) + (name == "holder" ? "" : name == "h-" ? ":-" : ":+") : "nm:" + id(i) + ":" + name;
				if (allowed_click(named)) {
					if (holding) {
						const double now = sv.holder_c ? *sv.holder_c : 25.0;
						const json c = name == "holder" ? (sv.holder_c ? json(nullptr) : json(25.0)) : json(std::clamp(now + (name == "h+" ? 5.0 : -5.0), spectro::model().holder_least_c, spectro::model().holder_most_c));
						act({ { "do", "holder" }, { "spectrophotometer", id(i) }, { "celsius", c } });
					} else {
						const double nm = sv.nm + (name == "+" ? 1.0 : -1.0);
						act(name == "blank" ? json{ { "do", "blank" }, { "spectrophotometer", id(i) } } : json{ { "do", "tune" }, { "spectrophotometer", id(i) }, { "nm", nm } });
					}
				}
				return;
			}
		}
		if (Rect volts, amps; supply_rects(i, volts, amps) && (volts.has(x, y) || amps.has(x, y))) {
			// (Stage 151) a supply's voltage or current set to what was typed
			const bool sets_volts = volts.has(x, y);
			if (allowed_click((sets_volts ? "volts:" : "amps:") + id(i))) {
				char *end = nullptr;
				const double value = std::strtod(supply_text.c_str(), &end);
				if (supply_text.empty() || end == supply_text.c_str()) {
					message = "type a number first: volts (0 to 30) or amps (0.001 to 3)";
				} else if (act({ { "do", "supply" }, { "item", id(i) }, { sets_volts ? "volts" : "amps", value } })) {
					supply_text.clear();
				}
			}
			return;
		}
		if (Rect held; safety_button_rect(i, held) && held.has(x, y)) {
			// (Stage 608) a safety burner's button: held while the pointer is down on it; (Stage 613) from the keyboard a press
			// holds it until the next (a latch: a hold no one need keep up, WCAG 2.5.7), and a press on it held lets it go
			if (allowed_click("button:" + id(i))) {
				if (view.items[static_cast<size_t>(i)].button_held) {
					act({ { "do", "button" }, { "burner", id(i) }, { "held", false } });
				} else if (act({ { "do", "button" }, { "burner", id(i) }, { "held", true } })) {
					pressing_button = i;
				}
			}
			return;
		}
		if (Rect light, snuff; spirit_rects(i, light, snuff) && (light.has(x, y) || snuff.has(x, y))) {
			const bool lights = light.has(x, y); // (Stage 124) a spirit burner's match, its cap
			if (allowed_click((lights ? "light:" : "snuff:") + id(i))) {
				act({ { "do", lights ? "light" : "snuff" }, { "burner", id(i) } });
			}
			return;
		}
		if (press_spin(i, x, y)) { // (Stage 468) a centrifuge's controls
			return;
		}
		if (wipe_rect(i, r) && r.has(x, y)) { // (Stage 474) a refractometer's prism wiped, a density meter's U-tube pushed out
			if (allowed_click("wipe:" + id(i))) {
				act({ { "do", "empty" }, { view.items[static_cast<size_t>(i)].kind, id(i) } });
			}
			return;
		}
		if (tare_rect(i, r) && r.has(x, y)) {
			if (allowed_click("tare:" + id(i))) {
				act({ { "do", "tare" }, { "balance", id(i) } }); // (Stage 50)
			}
			return;
		}
		if (screw_rect(i, r) && r.has(x, y)) {
			if (!allowed_click("screw:" + id(i))) {
				return;
			}
			act({ { "do", "cap" }, { "item", id(i) }, { "to", view.items[static_cast<size_t>(i)].screwed ? 1.0 : 0.0 } });
			return;
		}
		if (pump_rect(i, r) && r.has(x, y)) { // (Stage 101)
			if (allowed_click("pump:" + id(i))) {
				act({ { "do", "pump" }, { "item", id(i) }, { "on", !view.items[static_cast<size_t>(i)].pumping } });
			}
			return;
		}
		if (lock_rect(i, r) && r.has(x, y)) {
			if (!allowed_click("lock:" + id(i))) {
				return;
			}
			act({ { "do", "plunger" }, { "item", id(i) }, { "lock", !view.items[static_cast<size_t>(i)].plunger_locked } });
			return;
		}
		if (Rect hold, free; hold_rects(i, hold, free) && (hold.has(x, y) || (free.has(x, y) && view.items[static_cast<size_t>(i)].plunger_held))) {
			// (Stage 278) the plunger held at the volume typed, as a hand would; or let go
			const bool holds = hold.has(x, y);
			if (!allowed_click((holds ? "hold:" : "free:") + id(i))) {
				return;
			}
			if (!holds) {
				act({ { "do", "plunger" }, { "item", id(i) }, { "free", true } });
				return;
			}
			char *end = nullptr;
			const double ml = std::strtod(supply_text.c_str(), &end);
			if (supply_text.empty() || end == supply_text.c_str()) {
				message = "type a volume first, in mL";
			} else if (act({ { "do", "plunger" }, { "item", id(i) }, { "ml", ml } })) {
				supply_text.clear();
			}
			return;
		}
	}
	if (Rect r; !carrying && relabel_rect(selected, r) && r.has(x, y)) { // (Stage 1170) its own label, to type
		if (allowed_click("relabel:" + id(selected))) {
			relabel_of = id(selected);
			relabel_at.clear();
			relabel_text = view.items[static_cast<size_t>(selected)].second_label;
		}
		return;
	}
	for (const auto &[what, r] : record_buttons()) {
		if (r.has(x, y) && !carrying) {
			if (allowed_click("record:" + id(selected) + ":" + what)) {
				act({ { "do", "record" }, { "item", id(selected) }, { "what", what } }); // into the notebook (Stage 54)
			}
			return;
		}
	}
	if (!carrying && hand_settings.w > 0.0f && hand_settings.has(x, y) && hand_settings_of >= 0) { // (Stage 1808 A) the outline's "settings": the controls, as the right button opened them before
		const int chose = hand_settings_of;
		choose_only(chose);
		right_notes.hover = Drawer::Details;
		details_by_right = true;
		right_x = screen_px;
		right_y = screen_py;
		return;
	}
	if (carrying && drag >= 0) {
		// a press while carrying (Stage 27): over a vessel it pours into, a held pour, or with the right button
		// the full menu; anywhere else its release puts it down
		int target = item_at(x, y, drag, true);
		// (Stage 1745) the faint pair stands: a press on the pair's rectangle is on the vessel it stands for (over a neighbour too); elsewhere exactly as before
		if (hover_to >= 0 && pair_takes(screen_px, screen_py)) {
			target = hover_to;
		}
		// (Stage 71) over its own place in the vessel it stands in: put down there, not poured into it
		const ItemView &held = view.items[static_cast<size_t>(drag)];
		const bool own = target >= 0 && !held.stands_in.empty() && view.items[static_cast<size_t>(target)].id == held.stands_in && own_place(drag, x, y);
		// (Stage 1398) pressed over a water tap with a vessel in hand: held under its nozzle, filled to its bar's line
		if (!pouring && tap_fill < 0 && !(mods & Ui::ModRight) && target >= 0 && target < supply_base && view.items[static_cast<size_t>(target)].kind == "water_tap" && begin_tap_fill(target)) {
			return;
		}
		if (pouring) {
			// let go and pressed again before it was back in the hand: over the vessel it poured into, it tilts again; (Stage
			// 1338, Playtest) over another it can pour into, it comes back first and pours there from the hand, never on
			// into the one it left
			pour_next = target != pour_over && !own && !(mods & Ui::ModRight) && !guided() && pours_into(drag, target) ? target : -1;
			// (Stage 1830, Fl-3) pressed on the pair that is still drawn as it goes, in the hand's way back: at the height pressed, as a press on the faint pair is, never the whole vessel
			faint_aim_y = -1.0f;
			faint_kept = false;
			if (pour_next < 0 && !(mods & Ui::ModRight) && !guided() && !press_by_keys() && bars_gone_takes(screen_px, screen_py)) {
				faint_kept = true;
				faint_aim_y = screen_py;
				const float centre = bars_gone_rect.x + BAR_WRITE + 8.0f + 0.5f * BAR_FULL;
				if (screen_px > centre + SIDE_PLAY_PX) {
					pour_layers = true;
				} else if (screen_px < centre - SIDE_PLAY_PX) {
					pour_layers = false;
				}
			}
			return;
		}
		// (Stage 783) a spirit burner over a vessel has chips and pours nothing: the right button pins them, its plain drop heats
		const bool asks = (mods & Ui::ModRight) != 0 && offers_chips(drag, target);
		if (!own && (asks || pours_into(drag, target))) {
			if (mods & Ui::ModRight) {
				if (guided() && !guided_drop(drag, target, x, y)) {
					return;
				}
				panel = true;
				hand_held = true; // (Stage 647: held there while the panel asks)
				held_x = px;
				held_y = py;
				held_since = clock;
				from = drag;
				to = target;
				pour_fraction = view.items[static_cast<size_t>(drag)].liquid_ml > 50.0 ? 50.0 / view.items[static_cast<size_t>(drag)].liquid_ml : 1.0;
				amount.clear();
				return;
			}
			if (guided()) {
				not_now(); // a tutorial pours by the menu, an amount
				return;
			}
			faint_aim_y = -1.0f;
			faint_kept = faint_bars() && !press_by_keys(); // (Stage 1745: pressed over the faint pair's vessel: the pair stays where it stands)
			// (Stage 1745) a press on the pair's columns chooses that height: the aim as after the press today, the line, the words and the snap the same
			// (anywhere in the pair's rectangle between the bars' top and foot, the words included; at or below the foot: all)
			const std::optional<Bar> on_bars = faint_bar();
			const bool at_height = on_bars && pair_takes(screen_px, screen_py) && screen_py < on_bars->foot; // (a press above the top is the top: bar_target clamps it)
			if (!begin_pour(target)) {
				faint_kept = false;
			} else if (at_height) {
				faint_aim_y = screen_py; // (taken by the first frame the pour's bars stand: the pointer's own height, never the cup's)
			}
			return;
		}
		if (!(mods & Ui::ModRight)) {
			putting_down = true;
			sink_press = target < 0 ? sink_under(x, y) : -1; // (Stage 1844) held on, it pours into the sink
			sink_since = clock;
		} else if (const int its = target < 0 ? item_at(x, y, -1, true) : -1; its >= 0 && carried_by(its, drag)) {
			// (Stage 1782) where what is on or in it stood, or what a rack in the hand has in its places: it goes with it, and there is nothing to ask
			message = "\"" + id(its) + "\" goes with \"" + id(drag) + "\": put \"" + id(drag) + "\" down first";
		}
		return;
	}
	if (mods & Ui::ModRight) {
		// the right button on an item chooses it, not picking it up: its controls in the readout (Stage 27; asked
		// for by the user, 2026-11-22)
		const int chose = item_at(x, y);
		if (chose >= 0 && chose < supply_base && right_act(chose)) { // (Stage 1808 A) an empty hand: the right button does its one thing
			return;
		}
		if (chose >= 0) {
			choose_only(chose); // as a click chose it before: it changes nothing in the lab, under a tutorial too
			if (chose >= supply_base) {
				about_of = "item:" + id(chose); // (Stage 246) a supply: what it is, under what it holds
			} else {
				// (Stage 1028, Playtest: "Right-click the spectrophotometer and drag its wavelength", three of three players
				// stopped there) its controls are in the details, shut since Stage 679 with nothing pointing at them: the
				// right button opens them, as a hand on their booknote does, and holds them open until the pointer has been
				// in them, or a press falls anywhere but on them (a menu's way: the bench under them not covered for long)
				right_notes.hover = Drawer::Details;
				details_by_right = true;
				right_x = screen_px; // (Stage 1191)
				right_y = screen_py;
			}
		}
		return;
	}
	int hit = item_at(x, y);
	if (hit < 0 && !opened.empty() && circuit_panel().has(x, y)) {
		return; // the open circuit's panel: no rectangle across it
	}
	std::optional<Rect> held_by; // (Stage 61) what was pressed, when it is not what is held: a supply's box
	if (hit >= supply_base && !(mods & Ui::ModAny)) {
		// (Stage 61) a supply pressed: its copy taken out at once, a real item in hand at its full size, simulated and
		// drawn by the pass; put nowhere, back over Supplies or refused where it is dropped, the lab is as it was
		held_by = rect(hit);
		std::unique_ptr<Lab> before = lab->copy(); // (Stage 188: a copy, not a save's text)
		if (!act({ { "do", "take" }, { "supply", id(hit) } })) {
			return;
		}
		fresh_copy = lab->last_taken();
		fresh_undo = std::move(before);
		hit = item_index(fresh_copy);
		if (hit < 0) {
			return;
		}
	}
	if (hit < 0 && BENCH.has(x, y)) {
		// (Stage 97) a laid tubing: chosen, its button beside it; (Stage 673) under a tutorial too, where a step asks for it
		if (const std::string on = tubing_at(x, y); !on.empty() && (!guided() || asks_click("tubing:" + on))) {
			tubing_chosen = on;
			tubing_menu = Rect{ x + 10, y - 30, 84, 24 };
			return;
		}
	}
	if (hit < 0 && BENCH.has(x, y)) {
		marquee = true; // a rectangle, or, let go where it began, a click on nothing
		return;
	}
	if (hit < 0 && (CABINET.has(x, y) || OUTBOX.has(x, y)) && !(mods & Ui::ModAny)) {
		choose_only(-1); // a click on nothing lets go of the selection
	}
	if (hit >= 0) { // (Stage 61: what is in Storage is taken up as anything off the bench is)
		// a press takes it in hand; a release without moving it selects it (§13.3),
		// and a drop the tutorial does not ask for is refused when it is let go
		grab(hit, x, y, held_by);
	}
}

auto Ui::Impl::grab(int hit, float x, float y, std::optional<Rect> held_by) -> void {
	const Rect r = held_by ? *held_by : rect(hit); // (held where it was pressed: a supply's box, its copy's size)
	lift_place = held_by ? r : seen(hit); // (Stage 557: as it was seen, before it is in hand)
	lifted = false;
	risen = 0.0f; // (Stage 646)
	drag = hit;
	taken_at = clock; // (Stage 547: from off the bench, it comes to its full size from here)
	taken_from = r;
	hand_viewed = in_view(px, py); // (as it is where it was pressed)
	hand_since = -1.0e9;
	grab_x = x - r.x;
	grab_y = y - r.y;
	if (held_by) {
		const Rect own = rect(hit); // (drawn() scales the hold from the copy's rectangle to its full size)
		grab_x *= own.w / std::fmax(r.w, 1.0f);
		grab_y *= own.h / std::fmax(r.h, 1.0f);
	}
	moved = false;
	const ItemView &v = view.items[static_cast<size_t>(hit)];
	home_in = v.place == "in" && v.kind == "vessel" && holder_of(hit) >= 0 ? id(holder_of(hit)) : std::string();
	if (v.place == "bench") { // held by the square under the pointer
		const float shift = rect(hit).cx() - foot(v).cx(); // (Stage 557: of its footprint where it is drawn, at an instrument's middle)
		anchor_shift = shift;
		anchor_c = std::clamp(static_cast<int>((x - shift - BENCH.x) / square()) - v.col, 0, v.w - 1);
		anchor_r = std::clamp(static_cast<int>((y - BENCH.y) / square()) - v.row, 0, v.h - 1);
	} else { // held by its body, which lands under the pointer
		anchor_shift = 0.0f;
		body_square(hit, anchor_c, anchor_r);
	}
}

// (Stage 278) a handle's line in hand ended at (x, y), as a drag let go there ends it
auto Ui::Impl::end_line(float x, float y) -> void {
	const int w = wiring, s = sensing, d = draining;
	wiring = sensing = draining = -1;
	line_in_hand = false;
	if (w >= 0) {
		drop_wiring(w, x, y);
	} else if (s >= 0) {
		drop_sensing(s, x, y);
	} else if (d >= 0) {
		drop_draining(d, x, y);
	}
}

// (Stage 148) the bench opened again as it was opened, on its lab's own tables (open_again); (Stage 1209) a spoilt
// bench's fresh start, its spoils untold
auto Ui::Impl::reset_bench() -> void {
	std::string why;
	if (!open_again(lab->tables(), "reset", why)) {
		message = why;
		return;
	}
	spoils_told.clear();
	carrying = false; // (Stage 1209: a card's fresh start may come with a vessel in hand, as a choice from the list does)
	drag = -1;
	pouring = false;
}

// (Stage 783) a spirit burner chosen from the chips is taken off what it was on or under first, as its plain drop does;
// true for anything else
auto Ui::Impl::taken_off(int index) -> bool {
	const ItemView v = view.items[static_cast<size_t>(index)];
	if (v.kind != "burner") {
		return true;
	}
	return !(v.place == "on" && !act({ { "do", "detach" }, { "item", v.id } })) && !(v.place == "under" && !act({ { "do", "unheat" }, { "burner", v.id } }));
}

// The bench opened again, fresh, on `tables` (Stage 148: the reset's, on its lab's own; Stage 1207: a model chosen, on
// its): its tutorial from its first step, its report anew; a pair a pair again (Stage 300), shown as it was (Stage 301).
// False, with why, where the bench does not open on them: nothing changes.
auto Ui::Impl::open_again(const Tables &tables, const char *why_placed, std::string &why) -> bool {
	std::unique_ptr<Lab> again = Lab::open(bench, why, tables);
	if (!again) {
		return false;
	}
	const std::string paired = lab->shadow_made(); // (Stage 300) a pair's, a pair again
	const bool were_ideal = ideal_shown, were_sides = pair_sides; // (Stage 301: shown as it was)
	begin(std::move(again), why_placed);
	if (!paired.empty() && lab->ideal() == nullptr) {
		json c = json::parse(paired);
		c["do"] = "shadow";
		act(c);
	}
	if (lab->ideal() != nullptr) { // (Stage 302: a bench's pair too, whatever its "show" opened it on)
		show_ideal(were_ideal);
		show_sides(were_sides);
	}
	if (tutorial) {
		tutorial->restart();
		clear_report(); // (Stage 54: a report anew)
	}
	return true;
}

// (Stage 1808 A) the right button with an empty hand: a vessel is stirred, a spirit burner lit (again: out), a gas burner's flame turned on (again: off)
std::string Ui::Impl::right_action(int index) const {
	if (!puzzle_shown()) { // (Stage 1808 A: in a puzzle only; the lessons, the tutorials and the free lab as on main until A2 takes the switch away)
		return "";
	}
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (v.kind == "burner") {
		if (v.oven || !v.lamp.empty()) {
			return "";
		}
		if (v.spirit) {
			return v.capped ? "" : v.lit ? "snuff" : "light";
		}
		return v.valve > 0.0 ? "flame off" : "flame on";
	}
	if (paper_to_take(v)) { // (Stage 1858, GAME_SPEC §13 The filter paper) a drained funnel's paper, with what lies on it
		return "take paper";
	}
	if (Rect track; v.kind == "vessel" && !valve_rect(index, track) && (v.place == "bench" || v.place == "in") && v.liquid_ml > 0.0 && v.glassware != "thermometer") {
		return v.stirred ? "stop stirring" : "stir";
	}
	return "";
}

bool Ui::Impl::right_act(int index) {
	const std::string what = right_action(index);
	if (what.empty()) {
		return false;
	}
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (what == "light" || what == "snuff") {
		if (allowed_click((what == "light" ? "light:" : "snuff:") + id(index))) {
			act({ { "do", what }, { "burner", id(index) } });
		}
	} else if (what == "flame on" || what == "flame off") {
		if (allowed_click("valve:" + id(index))) {
			act({ { "do", "valve" }, { "burner", id(index) }, { "to", what == "flame on" ? 0.5 : 0.0 } });
		}
	} else if (what == "take paper") {
		if (allowed_click("paper:" + id(index))) {
			take_paper(index);
		}
	} else if (allowed_click("stir:" + id(index))) {
		act({ { "do", "stir" }, { "vessel", id(index) }, { "on", !v.stirred } });
	}
	return true;
}

Rect Ui::Impl::paper_lies(int funnel, const Rect &cone) const {
	const glass::Vessel *in = glass_of(view.items[static_cast<size_t>(funnel)]), *own = glass::find("filter_paper", 35.0);
	if (in == nullptr || own == nullptr || !(in->height > 0.0)) {
		return cone;
	}
	const float scale = cone.h / static_cast<float>(in->height), w = static_cast<float>(own->diameter) * scale, h = static_cast<float>(own->height) * scale;
	return Rect{ cone.cx() - 0.5f * w, cone.y + cone.h - static_cast<float>(in->stem) * scale - h, w, h };
}

// (Stage 1858, GAME_SPEC §13 The filter paper) a funnel's paper taken out of it into the hand, as a supply's copy comes: it
// rises from where it lay in the funnel. Put nowhere, it is in Storage
void Ui::Impl::take_paper(int index) {
	const Rect cone = drawn(index);
	if (!act({ { "do", "unline" }, { "item", id(index) } })) {
		return;
	}
	const int paper = item_index(lab->last_taken());
	if (paper < 0) {
		return;
	}
	choose_only(paper);
	const Rect lay = paper_lies(index, cone);
	// (held where the pointer has it, so that it stays where it lay; a pointer beside it, on its funnel's stem or on its button,
	// has it by its middle: held from there it went about far off the pointer)
	const bool on_it = lay.has(px, py);
	grab(paper, on_it ? px : lay.cx(), on_it ? py : lay.y + 0.5f * lay.h, lay);
	carrying = true;
}

} // namespace lab
