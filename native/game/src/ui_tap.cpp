// (Stage 1398, GAME_SPEC §13 water tap: a vessel held under it; docs/TDD_1398_TAP_HELD.md) the tap track's T4: a vessel in
// hand pressed over a water tap goes under its nozzle and is filled to its bar's line, the pour bar's gesture with the
// tap the target. Its bar beside it, on the side away from the tap's pillar, its line what it is to hold: dragged up or
// down from the press (or a mark at a time by the arrow keys), held still STILL_S, the tap fills it to the line and shuts
// itself; moved, the tap shut until it is still again; let go, the tap shut and the vessel back to the hand
#include "ui_kinds.hpp"

#include <algorithm>

namespace lab {

namespace {

float smooth(double u) {
	u = std::clamp(u, 0.0, 1.0);
	return static_cast<float>(u * u * (3.0 - 2.0 * u));
}

} // namespace

auto Ui::Impl::under_nozzle(const Rect &r) const -> Rect {
	float mx = 0, my = 0;
	tap_mouth(rect(tap_fill), mx, my);
	return Rect{ mx - 0.5f * r.w, my + NOZZLE_GAP, r.w, r.h };
}

auto Ui::Impl::begin_tap_fill(int tap) -> bool {
	if (drag < 0 || drag >= static_cast<int>(view.items.size()) || !carrying || carrying_group() || tap < 0 || tap >= static_cast<int>(view.items.size())) {
		return false;
	}
	const ItemView &v = view.items[static_cast<size_t>(drag)];
	const glass::Vessel *g = glass_of(v);
	if (v.kind != "vessel" || v.place != "bench" || g == nullptr || !(g->capacity() > 0.0)) {
		return false; // (a vessel on the bench only: one taken from the cabinet is put down first)
	}
	const Rect at = drawn(drag); // where it is in hand now: its way to the nozzle begins there
	frozen_scale.clear(); // (Stage 1678) a tap's fill reads the layers' scale as it is when it begins
	tap_fill = tap;
	const Rect place = under_nozzle(at);
	hand_held = true; // (Stage 647's hook: held there, not at the pointer)
	held_x = place.x + grab_x;
	held_y = place.y + grab_y;
	held_since = clock;
	tap_from = at;
	tap_running = tap_seen_open = false;
	tap_run_to = -1.0;
	bar_on = true;
	bar_x = sx(px);
	bar_y = pointer_screen_y; // (Stage 1745: the pointer's own height, as on main: sy(py) carries the faint pair's hold offset for a moment after it)
	bar_ml = v.held_ml(); // (what it holds: nothing to fill until the line is raised)
	begin_bar_press();
	bar_colours.clear();
	bar_bed = BED_COLOUR;
	return true;
}

auto Ui::Impl::tap_drawn(int index, Rect &r) const -> void {
	if (index != drag) {
		return;
	}
	if (tap_fill >= 0) {
		const float e = smooth((clock - held_since) / HAND_S); // (SM1: from where it was in hand to the nozzle)
		r.x = tap_from.x + (r.x - tap_from.x) * e;
		r.y = tap_from.y + (r.y - tap_from.y) * e;
	} else if (tap_left_item == index && clock - tap_left_at < HAND_S) {
		const float e = smooth((clock - tap_left_at) / HAND_S); // (and back to the hand)
		r.x = tap_left_rect.x + (r.x - tap_left_rect.x) * e;
		r.y = tap_left_rect.y + (r.y - tap_left_rect.y) * e;
	}
}

auto Ui::Impl::bar_beside(int vessel, int tap) const -> std::optional<Bar> {
	if (vessel < 0 || vessel >= static_cast<int>(view.items.size()) || tap < 0 || tap >= static_cast<int>(view.items.size())) {
		return std::nullopt;
	}
	const ItemView &v = view.items[static_cast<size_t>(vessel)];
	Bar bar;
	bar.item = vessel;
	bar.g = glass_of(v);
	bar.capacity = bar.g != nullptr ? bar.g->capacity() : 0.0;
	bar.scale = v.print_scale > 0.0 ? v.print_scale : 1.0;
	if (bar.g == nullptr || !(bar.capacity > 0.0)) {
		return std::nullopt;
	}
	// (Screen, on T4) beside the vessel, its foot at the vessel's foot, on its side away from the tap's pillar
	const Rect at = drawn(vessel), pillar = tap_pillar(rect(tap));
	bar.out = at.cx() < pillar.cx() ? -1 : 1;
	bar.foot = sy(at.y + at.h);
	bar.left = bar.out > 0 ? sx(at.x + at.w) + BAR_GAP + BAR_WRITE : sx(at.x) - BAR_GAP - BAR_FULL;
	return bar;
}

auto Ui::Impl::tap_bar() const -> std::optional<Bar> {
	if (tap_fill >= 0) {
		return bar_on ? bar_beside(drag, tap_fill) : std::nullopt;
	}
	return drag < 0 && !carrying ? bar_beside(stand_vessel, stand_tap) : std::nullopt; // (Stage 1400)
}

auto Ui::Impl::tap_bar_stops() const -> std::vector<double> {
	// what it is to hold: what it holds now, each of its marks over that, its brim
	std::vector<double> stops;
	const std::optional<Bar> bar = tap_bar();
	if (!bar) {
		return stops;
	}
	const double has = std::min(view.items[static_cast<size_t>(bar->item)].held_ml(), bar->capacity);
	stops.push_back(has);
	for (size_t k = 0; bar->marked() && k < bar->g->marks.size(); ++k) {
		const double at = bar->g->marks[k].ml / bar->scale;
		if (at > has && at < bar->capacity) {
			stops.push_back(at);
		}
	}
	stops.push_back(bar->capacity);
	std::sort(stops.begin(), stops.end());
	return stops;
}

auto Ui::Impl::bar_line(const Bar &bar, double has, float on) const -> double {
	if (pointer_on_layers(bar)) { // (Stage 1678, S2c) the layers' column by its own scale, at least what it holds, never a drop over it
		const double ml = std::clamp(layers_ml_at(bar, on), has, bar.capacity);
		return ml - has < BAR_NEAR_ML ? has : ml;
	}
	double ml = std::clamp(bar.ml_at(on), has, bar.capacity);
	const std::vector<double> stops = tap_bar_stops();
	std::vector<float> ys;
	for (const double s : stops) {
		ys.push_back(bar.y_of(s));
	}
	float nearest = SNAP_PX + 1.0f;
	for (size_t k = 0; k < stops.size(); ++k) {
		const float off = std::fabs(on - ys[k]);
		if (off <= lock_px(ys, k) && off < nearest) {
			nearest = off;
			ml = stops[k];
		}
	}
	return ml;
}

auto Ui::Impl::tap_bar_target(float y) const -> double {
	const std::optional<Bar> bar = tap_bar();
	if (!bar) {
		return bar_ml;
	}
	// the pointer's height from the press moves the line from what it holds (the press is on the tap, over the bar)
	const double has = std::min(view.items[static_cast<size_t>(bar->item)].held_ml(), bar->capacity);
	// (the line moves by the pointer's height from the press, from where what it holds stands on the scale the pointer reads)
	if (pointer_on_layers(*bar) && pointer_screen_y >= bar->top() - 1.0f && pointer_screen_y <= bar->foot + 1.0f) {
		return bar_line(*bar, has, pointer_screen_y); // (the layers' column is pointed at where it is, as the pour bars' are)
	}
	if (pointer_on_layers(*bar)) { // (beside the bar but off its height: the target stays where it stands, on the scale the pointer reads)
		return bar_line(*bar, has, layers_y_of(*bar, has) + (y - bar_y));
	}
	return bar_line(*bar, has, bar->y_of(has) + (y - bar_y));
}

auto Ui::Impl::tap_fill_frame(double seconds) -> void {
	if (tap_fill < 0) {
		return;
	}
	// (Screen's review) the vessel or the tap gone (a command, an undo), or the hand empty: ended, the vessel never left
	// held at the nozzle
	if (drag < 0 || drag >= static_cast<int>(view.items.size()) || tap_fill >= static_cast<int>(view.items.size()) || !carrying || view.items[static_cast<size_t>(tap_fill)].kind != "water_tap" || view.items[static_cast<size_t>(tap_fill)].place != "bench" || view.items[static_cast<size_t>(drag)].place != "bench") {
		end_tap_fill();
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(drag)], &t = view.items[static_cast<size_t>(tap_fill)];
	bar_still_s += seconds;
	if (tap_running) {
		tap_seen_open = tap_seen_open || t.cap > 0.0;
		if (bar_ml != tap_run_to) { // moved: shut until it is still again
			act({ { "do", "cap" }, { "item", t.id }, { "to", 0.0 } });
			tap_running = false;
		} else if (tap_seen_open && !(t.cap > 0.0)) { // the line reached: the tap has shut itself; said once
			tap_running = false;
			spoken += (spoken.empty() ? "" : ". ") + text_of("Filled from the tap to %.0f mL: ", tap_run_to * bar_scale()) + plain_name(drag);
		}
		return;
	}
	if (bar_still_s >= STILL_S && bar_ml != tap_run_to && bar_ml > v.held_ml() + BAR_NEAR_ML) {
		tap_run_to = bar_ml;
		tap_seen_open = false;
		// (what is to be held, of its liquid: what it holds besides, its bed, stays as it is)
		const double to_ml = bar_ml - (v.held_ml() - v.liquid_ml);
		tap_running = act({ { "do", "fill" }, { "tap", t.id }, { "item", v.id }, { "to_ml", to_ml } });
	}
}

auto Ui::Impl::end_tap_fill(bool tell) -> void {
	if (tap_fill < 0) {
		return;
	}
	if (tell && tap_running && tap_fill < static_cast<int>(view.items.size()) && view.items[static_cast<size_t>(tap_fill)].kind == "water_tap") {
		act({ { "do", "cap" }, { "item", view.items[static_cast<size_t>(tap_fill)].id }, { "to", 0.0 } }); // let go early: shut
	}
	if (drag >= 0 && drag < static_cast<int>(view.items.size())) {
		tap_left_rect = drawn(drag); // (and back to the hand from there)
		tap_left_item = drag;
		tap_left_at = clock;
	}
	tap_fill = -1;
	frozen_scale.clear();
	tap_running = tap_seen_open = false;
	tap_run_to = -1.0;
	hand_held = false; // (Stage 647, as a put-down)
	bar_on = false;
}

// (Stage 1400) T5: the tap that runs into a vessel standing under it
auto Ui::Impl::tap_over(int vessel) const -> int {
	if (vessel < 0 || vessel >= static_cast<int>(view.items.size()) || view.items[static_cast<size_t>(vessel)].kind != "vessel") {
		return -1;
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &t = view.items[static_cast<size_t>(i)];
		if (t.kind == "water_tap" && t.place == "bench" && t.runs_into == view.items[static_cast<size_t>(vessel)].id) {
			return i;
		}
	}
	return -1;
}

auto Ui::Impl::tap_stand_frame(double) -> void {
	// a fill under way: watched to its end, said once
	if (stand_running) {
		const bool tap = stand_tap >= 0 && stand_tap < static_cast<int>(view.items.size()) && view.items[static_cast<size_t>(stand_tap)].kind == "water_tap";
		if (!tap) {
			stand_running = false;
		} else {
			const ItemView &t = view.items[static_cast<size_t>(stand_tap)];
			stand_seen_open = stand_seen_open || t.cap > 0.0;
			if (stand_seen_open && !(t.cap > 0.0)) {
				stand_running = false;
				if (stand_vessel >= 0 && stand_vessel < static_cast<int>(view.items.size())) {
					spoken += (spoken.empty() ? "" : ". ") + text_of("Filled from the tap to %.0f mL: ", stand_to * (view.items[static_cast<size_t>(stand_vessel)].print_scale > 0.0 ? view.items[static_cast<size_t>(stand_vessel)].print_scale : 1.0)) + plain_name(stand_vessel);
				}
			}
		}
	}
	// what the hand rests on: a vessel the tap runs into, nothing in hand (or the keys' focus on its square, or its stop)
	int over = -1;
	const bool empty = drag < 0 && !carrying && !panel && tap_fill < 0;
	if (empty && !kb_shown) {
		over = on_tables(pointer_screen_x, pointer_screen_y) ? -1 : item_at(px, py, -1, true); // (Stage 1712: resting on the tables' panel is on nothing under it)
	} else if (empty && kb_shown) {
		float x = 0.0f, y = 0.0f;
		if (kb_focus.rfind("square:", 0) == 0) {
			kb_square_point(kb_focus, x, y, over);
		} else if (kb_focus.rfind("fill:", 0) == 0) {
			over = item_index(kb_focus.substr(5));
		}
	}
	over = tap_over(over) >= 0 ? over : -1;
	if (over >= 0 && guided() && !asks_click("fill:" + id(over) + "@")) {
		over = -1; // (Stage 1412) a strict tutorial's: where its step asks for the vessel's bar
	}
	const std::optional<Bar> bar = bar_beside(stand_vessel, stand_tap);
	Rect zone = bar ? bar->pair() : Rect{};
	zone = Rect{ zone.x - BAR_GAP - BAR_WRITE, zone.y - BAR_GAP, zone.w + 2.0f * BAR_GAP + BAR_WRITE, zone.h + 2.0f * BAR_GAP }; // (Stage 1665: with the writing's room on the mL column's left, where the hand comes from its vessel)
	// (Stage 1669) the way from the vessel to its bar is the bar's too: the hull of the vessel as drawn and the bar's zone, so a
	// hand that goes from one to the other by the straight way (a small vessel seen whole, its body narrower than the gap)
	// does not lose the bar on the way
	Rect hull = zone;
	if (bar && stand_vessel >= 0) {
		const Rect d = drawn(stand_vessel);
		const float l = sx(d.x), t = sy(d.y), r = sx(d.x + d.w), b = sy(d.y + d.h);
		const float hl = std::min(zone.x, l), ht = std::min(zone.y, t), hr = std::max(zone.x + zone.w, r), hb = std::max(zone.y + zone.h, b);
		hull = Rect{ hl, ht, hr - hl, hb - ht };
	}
	const bool on_bar = bar && empty && !kb_shown && hull.has(pointer_screen_x, pointer_screen_y);
	if (over != stand_hover) {
		stand_hover = over;
		stand_hover_since = clock;
	}
	if (stand_vessel >= 0 && !(over == stand_vessel || on_bar || stand_running) ) {
		stand_vessel = stand_tap = -1; // (the hand gone from it and its bar, nothing running)
	}
	if (stand_vessel >= 0 && !stand_running && tap_over(stand_vessel) != stand_tap) {
		stand_vessel = stand_tap = -1; // (moved from under it)
	}
	if (stand_vessel < 0 && over >= 0 && (kb_shown || clock - stand_hover_since >= CHIPS_REST_S)) {
		stand_vessel = over;
		stand_tap = tap_over(over);
		bar_ml = view.items[static_cast<size_t>(over)].held_ml(); // (its line at what it holds)
		bar_colours.clear();
		bar_bed = BED_COLOUR;
	}
	const Rect line_zone = bar ? bar->box() : Rect{}; // (Stage 1678: the line is read on both columns)
	stand_preview_y = on_bar && Rect{ line_zone.x - BAR_GAP, line_zone.y - BAR_GAP, BAR_FULL + BAR_GAP, line_zone.h + 2.0f * BAR_GAP }.has(pointer_screen_x, pointer_screen_y) ? pointer_screen_y : -1.0f;
}

auto Ui::Impl::stand_bar_at(float x, float y) const -> bool {
	if (stand_vessel < 0 || drag >= 0 || carrying || tap_fill >= 0 || kb_pressing) {
		return false;
	}
	const std::optional<Bar> bar = bar_beside(stand_vessel, stand_tap);
	if (!bar) {
		return false;
	}
	const Rect b = bar->box();
	return Rect{ b.x - BAR_GAP, b.y, BAR_FULL + BAR_GAP, b.h }.has(x, y); // (Stage 1678: both columns, the layers' read by its own scale)
}

auto Ui::Impl::press_stand_bar() -> bool {
	const std::optional<Bar> bar = stand_bar_at(pointer_screen_x, pointer_screen_y) ? bar_beside(stand_vessel, stand_tap) : std::nullopt;
	if (!bar) {
		return false;
	}
	const double has = std::min(view.items[static_cast<size_t>(stand_vessel)].held_ml(), bar->capacity);
	bar_ml = bar_line(*bar, has, pointer_screen_y);
	stand_fill(bar_ml);
	return true;
}

auto Ui::Impl::stand_fill(double ml) -> void {
	if (stand_vessel < 0 || stand_tap < 0) {
		return;
	}
	// (Stage 1582) what is needed is taken before `act`, which makes the view again and frees its items: a reference kept
	// across it reads freed memory (ASan, main's run 51947755070: use-after-free at the spoken line)
	const ItemView &v = view.items[static_cast<size_t>(stand_vessel)], &t = view.items[static_cast<size_t>(stand_tap)];
	const std::string tap_id = t.id;
	const double tap_cap = t.cap, held = v.held_ml(), liquid = v.liquid_ml, scale = v.print_scale > 0.0 ? v.print_scale : 1.0;
	if (ml <= held + BAR_NEAR_ML) { // at or under what it holds: the tap shut, if it runs; said once
		if (stand_running || tap_cap > 0.0) {
			act({ { "do", "cap" }, { "item", tap_id }, { "to", 0.0 } });
			spoken += (spoken.empty() ? "" : ". ") + text_of("The tap stopped: %.0f mL in ", held * scale) + plain_name(stand_vessel);
		}
		stand_running = false;
		bar_ml = held; // (what it held as the tap was shut)
		return;
	}
	stand_to = ml;
	stand_seen_open = false;
	stand_running = act({ { "do", "fill" }, { "tap", tap_id }, { "to_ml", ml - (held - liquid) } });
}

} // namespace lab
