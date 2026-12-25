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
	bar_y = sy(py);
	bar_ml = v.held_ml(); // (what it holds: nothing to fill until the line is raised)
	bar_still_s = 0.0;
	bar_armed = false;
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

auto Ui::Impl::tap_bar() const -> std::optional<Bar> {
	if (tap_fill < 0 || !bar_on || drag < 0 || drag >= static_cast<int>(view.items.size())) {
		return std::nullopt;
	}
	Bar bar;
	bar.item = drag;
	bar.g = glass_of(view.items[static_cast<size_t>(drag)]);
	bar.capacity = bar_capacity();
	bar.scale = bar_scale();
	if (bar.g == nullptr || !(bar.capacity > 0.0)) {
		return std::nullopt;
	}
	// (Screen, on T4) beside the vessel, its foot at the vessel's foot, on its side away from the tap's pillar
	const Rect at = drawn(drag), pillar = tap_pillar(rect(tap_fill));
	bar.out = at.cx() < pillar.cx() ? -1 : 1;
	bar.foot = sy(at.y + at.h);
	bar.left = bar.out > 0 ? sx(at.x + at.w) + BAR_GAP : sx(at.x) - BAR_GAP - BAR_W;
	return bar;
}

auto Ui::Impl::tap_bar_stops() const -> std::vector<double> {
	// what it is to hold: what it holds now, each of its marks over that, its brim
	std::vector<double> stops;
	const std::optional<Bar> bar = tap_bar();
	if (!bar) {
		return stops;
	}
	const double has = std::min(view.items[static_cast<size_t>(drag)].held_ml(), bar->capacity);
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

auto Ui::Impl::tap_bar_target(float y) const -> double {
	const std::optional<Bar> bar = tap_bar();
	if (!bar) {
		return bar_ml;
	}
	// the pointer's height from the press moves the line from what it holds (the press is on the tap, over the bar)
	const double has = std::min(view.items[static_cast<size_t>(drag)].held_ml(), bar->capacity);
	const float on = bar->y_of(has) + (y - bar_y);
	double ml = std::clamp(bar->ml_at(on), has, bar->capacity);
	const std::vector<double> stops = tap_bar_stops();
	std::vector<float> ys;
	for (const double s : stops) {
		ys.push_back(bar->y_of(s));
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
	tap_running = tap_seen_open = false;
	tap_run_to = -1.0;
	hand_held = false; // (Stage 647, as a put-down)
	bar_on = false;
}

} // namespace lab
