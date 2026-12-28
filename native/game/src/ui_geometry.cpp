// squares, sizes, viewers, probes, flames, cameras, plungers, frames (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include <cstdio>
#include "ui_kinds.hpp"
#include "chem/math.hpp"
#include "lab/balloon.hpp"
#include "lab/conditions.hpp"
#include "lab/flame_field.hpp"

namespace lab {

auto Ui::Impl::body_square(int index, int &c, int &r) const -> void {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (is_part_kind(v.kind)) {
		c = r = 0;
		return;
	}
	float w = 0, h = 0;
	size_of(v, w, h);
	c = std::clamp(static_cast<int>(static_cast<float>(v.w) * square() / 2 / square()), 0, v.w - 1);
	r = std::clamp(static_cast<int>((static_cast<float>(v.h) * square() - stand_px() - h / 2) / square()), 0, v.h - 1);
}

auto Ui::Impl::balloon_mouth_cm(const ItemView &v) const -> double {
	if (v.place == "on" && v.on >= 0 && static_cast<size_t>(v.on) < view.items.size()) {
		if (const glass::Vessel *g = glass_of(view.items[static_cast<size_t>(v.on)]); g != nullptr) {
			return std::max(g->radius_outside(g->height), balloon::neck_cm());
		}
	}
	return balloon::neck_cm();
}

auto Ui::Impl::rubber_g(const ItemView &v) -> double {
	double g = 0.0;
	for (const SubstanceView &s : v.contents) {
		g += s.wall ? s.g : 0.0;
	}
	return g;
}

// (Stage 1429) how far the outline of one balloon's rubber is from another's, cm: the most any point of either lies from the
// other's (each as a line through its outside's radius at depths from its brim, the mouth both are held at, and its top;
// a point's distance to the other line's nearest piece, so that near its top, where the outline turns level, a top a hair
// higher is a hair away, not the width its radius at one depth would say)
auto Ui::Impl::balloon_moved_cm(const glass::Vessel &a, const glass::Vessel &b) -> double {
	constexpr int SAMPLES = 64;
	const auto outline = [](const glass::Vessel &v) {
		std::array<std::array<double, 2>, SAMPLES + 2> p{};
		for (int k = 0; k <= SAMPLES; ++k) {
			const double u = static_cast<double>(k) / SAMPLES, s = v.height * (1.0 - (1.0 - u) * (1.0 - u)); // (closer near the top)
			p[static_cast<size_t>(k)] = { v.radius_outside(v.height - std::min(s, v.height * (1.0 - 1e-9))), s };
		}
		p[SAMPLES + 1] = { 0.0, v.height };
		return p;
	};
	const auto from = [](const std::array<std::array<double, 2>, SAMPLES + 2> &p, const std::array<std::array<double, 2>, SAMPLES + 2> &q) {
		double most = 0.0;
		for (const std::array<double, 2> &x : p) {
			double near = 1e30;
			for (size_t k = 0; k + 1 < q.size(); ++k) {
				const double dx = q[k + 1][0] - q[k][0], dy = q[k + 1][1] - q[k][1], len = dx * dx + dy * dy;
				const double t = len > 0.0 ? std::clamp(((x[0] - q[k][0]) * dx + (x[1] - q[k][1]) * dy) / len, 0.0, 1.0) : 0.0;
				const double ex = x[0] - q[k][0] - t * dx, ey = x[1] - q[k][1] - t * dy;
				near = std::min(near, std::sqrt(ex * ex + ey * ey));
			}
			most = std::max(most, near);
		}
		return most;
	};
	const auto pa = outline(a), pb = outline(b);
	return std::max(from(pa, pb), from(pb, pa));
}

auto Ui::Impl::balloon_entry(const ItemView &v) const -> BalloonSnaps::BalloonDrawn & {
	BalloonSnaps::BalloonDrawn &d = snaps.balloon_last[balloon_key(v)];
	// a balloon shown burst for the first time: the entry its id was last drawn whole at (its own, or another place's: a pop on a
	// mouth takes it from "on" to "bench", where an entry of 0 mL, or of an older size, may stand)
	if (v.burst && !balloon_hold_legacy && !d.burst) {
		const std::string own = v.id + '\x01';
		const BalloonSnaps::BalloonDrawn *best = &d;
		for (const auto &[k, e] : snaps.balloon_last) {
			if (e.ml > 0.0 && !e.burst && k.compare(0, own.size(), own) == 0 && (best->ml <= 0.0 || e.whole_frame > best->whole_frame)) {
				best = &e;
			}
		}
		if (best != &d) {
			d.ml = best->ml;
			d.mouth_cm = best->mouth_cm;
			d.box = best->box;
			d.boxed = best->boxed;
		}
	}
	return d;
}

auto Ui::Impl::balloon_snap(const ItemView &v) const -> double {
	BalloonSnaps::BalloonDrawn &d = balloon_entry(v);
	if (!v.burst) {
		d.burst = false;
		return 1.0;
	}
	if (!d.burst) {
		d.burst = true;
		d.burst_frame = frames_made;
	}
	// (the first frame shown burst its first share: the torn shape whole on the SNAP_FRAMES-th; none drawn whole before, at once)
	return d.ml > 0.0 ? std::min(static_cast<double>(frames_made - d.burst_frame + 1) / SNAP_FRAMES, 1.0) : 1.0;
}

auto Ui::Impl::balloon_box(const ItemView &v, const Rect &own) const -> Rect {
	BalloonSnaps::BalloonDrawn &d = balloon_entry(v);
	if (!v.burst) {
		d.box = own;
		d.boxed = true;
		return own;
	}
	const float s = static_cast<float>(balloon_snap(v));
	if (!d.boxed || s >= 1.0f) {
		return own;
	}
	// (its size is its shape's, already drawn between the two: only where it stands, its foot's middle, moves here, from
	// where it stood whole to where it lies torn; its size lerped again would move it most on the last frame)
	const float cx = d.box.cx() + (own.cx() - d.box.cx()) * s, foot = d.box.y + d.box.h + (own.y + own.h - d.box.y - d.box.h) * s;
	return Rect{ cx - own.w / 2, foot - own.h, own.w, own.h };
}

auto Ui::Impl::balloon_shape(const ItemView &v) const -> std::shared_ptr<const glass::Vessel> {
	++balloon_asks;
	// (Stage 1647) the cabinet's balloon (0 mL) and one on the bench or in the outbox (792 mL) bear one id and were asked in turn:
	// each its own entry (by where it stands), or each ask found the other's shape held and compared and solved afresh
	const std::string key = balloon_hold_legacy ? v.id : v.id + '\x01' + v.place;
	if (v.kind != "balloon") {
		balloon_drawn.erase(key);
		snaps.balloon_last.erase(balloon_key(v)); // (Stage 1430: what it was drawn as whole goes with it)
		return nullptr;
	}
	if (v.burst) {
		// (Stage 1430, GAME_SPEC §13 "A balloon bursts") torn: back at its rest lengths, slack on its neck; drawn from the shape
		// last drawn whole to that over the screen's SNAP_FRAMES frames (by the volume's cube root, the mouth straight)
		balloon_drawn.erase(key);
		const double s = balloon_snap(v);
		const BalloonSnaps::BalloonDrawn &d = balloon_entry(v);
		const double from_ml = d.ml > 0.0 ? d.ml : balloon::torn_ml(), from_mouth = d.ml > 0.0 ? d.mouth_cm : balloon::neck_cm();
		const double shown_ml = balloon::between_ml(from_ml, balloon::torn_ml(), s);
		if (balloon_log) { // (Stage 1430) what a bursting balloon is drawn as, each frame it differs
			char text[160];
			std::snprintf(text, sizeof text, "id %s place %s burst drawn %.4f mL", v.id.c_str(), v.place.c_str(), shown_ml);
			balloon_states.insert(text);
		}
		return balloon::vessel(shown_ml, from_mouth + (balloon::neck_cm() - from_mouth) * s, rubber_g(v));
	}
	// (Stage 1623, SM1) its neck at the radius it is drawn at: rolled onto a mouth or off it over NECK_S
	const auto neck = necks.find(v.id);
	const double mouth = neck != necks.end() ? neck->second.at(clock) : balloon_mouth_cm(v);
	balloon_snap(v);
	BalloonSnaps::BalloonDrawn &last = balloon_entry(v);
	last.ml = v.gas_ml + v.condensed_ml;
	last.whole_frame = frames_made;
	last.mouth_cm = mouth;
	const double gas = v.gas_ml + v.condensed_ml, rubber = rubber_g(v);
	const double quarter_cm = 0.25 / (GLASS_PX_PER_CM * std::max(static_cast<double>(vw.scale), 1e-6));
	if (balloon_log) { // (Stage 1647) a test's record of every state a balloon is asked at, and where it stands
		char text[200];
		std::snprintf(text, sizeof text, "id %s place %s gas %.4f mL mouth %.4f cm rubber %.3f g quarter %.5f cm", v.id.c_str(), v.place.c_str(), gas, mouth, rubber, quarter_cm);
		balloon_states.insert(text);
	}
	BalloonDrawn &d = balloon_drawn[key];
	// (Stage 1647) asked again at what it was asked at (a pointer move, a hit test): the same answer, nothing solved or compared
	if (!balloon_hold_legacy && d.shape != nullptr && d.gas == gas && d.mouth == mouth && d.rubber == rubber && d.quarter == quarter_cm) {
		return d.shape;
	}
	++balloon_solves;
	std::shared_ptr<const glass::Vessel> now = balloon::vessel(gas, mouth, rubber);
	// (GAME_SPEC §13 A balloon's shape) held while it moves by no more than a quarter of the screen's pixel at the view (SM1:
	// the picture within that of the shape it holds), so a balloon filling by a sliver a frame is not traced anew each frame
	if (d.held == nullptr || now == nullptr || d.held == now || (++balloon_compares, balloon_moved_cm(*d.held, *now) > quarter_cm)) {
		d.held = now;
	}
	d.gas = gas;
	d.mouth = mouth;
	d.rubber = rubber;
	d.quarter = quarter_cm;
	d.shape = d.held;
	return d.shape;
}

auto Ui::Impl::height_y(int vessel, double mm, float &y) const -> bool {
	const ItemView &t = view.items[static_cast<size_t>(vessel)];
	const glass::Vessel *g = t.kind == "vessel" && !t.glassware.empty() ? glass::find(t.glassware, t.nominal_ml) : nullptr;
	if (g == nullptr || !(mm >= 0.0 && mm * 0.1 <= g->height - g->floor)) {
		return false;
	}
	const Rect b = rect(vessel);
	const double px_per_cm = b.w / (2.0 * g->widest());
	y = static_cast<float>(b.y + b.h - (g->floor + mm * 0.1) * px_per_cm);
	return true;
}

auto Ui::Impl::tip_mm(int pipette, int target, float tip_y) const -> std::optional<double> {
	if (pipette < 0 || target < 0) {
		return std::nullopt;
	}
	const ItemView &p = view.items[static_cast<size_t>(pipette)], &t = view.items[static_cast<size_t>(target)];
	const glass::Vessel *made = glass::drawing(p.glassware, p.nominal_ml);
	const glass::Vessel *g = t.kind == "vessel" && !t.glassware.empty() ? glass::find(t.glassware, t.nominal_ml) : nullptr;
	if (made == nullptr || g == nullptr || p.condensed_ml > made->empty_ml || !(t.liquid_ml > 0.0)) {
		return std::nullopt;
	}
	// its tip at the foot of its drawing; the vessel's floor over the foot of its own, at its drawing's scale
	const Rect b = rect(target);
	const double px_per_cm = b.w / (2.0 * g->widest());
	const double floor_y = b.y + b.h - g->floor * px_per_cm;
	const double over_cm = (floor_y - tip_y) / px_per_cm, level_cm = g->level(t.condensed_ml) - g->floor;
	if (over_cm > level_cm) {
		return std::nullopt;
	}
	return std::round(std::clamp(over_cm, 0.0, level_cm) * 10.0); // (to a millimetre)
}

auto Ui::Impl::tip_in(int pipette, float x, float tip_y) const -> int {
	if (pipette < 0) {
		return -1;
	}
	const ItemView &p = view.items[static_cast<size_t>(pipette)];
	const glass::Vessel *made = glass::drawing(p.glassware, p.nominal_ml);
	if (made == nullptr || p.condensed_ml > made->empty_ml) {
		return -1;
	}
	const int in = item_at(x, tip_y - 1.0f, pipette, true);
	return in >= 0 && tip_mm(pipette, in, tip_y) ? in : -1;
}

auto Ui::Impl::size_of(const ItemView &v, float &w, float &h) const -> void {
	if (const UiKind *kind = ui_kind(v.kind)) { // (Stage 183) its entry's: a rod, a meter, an LED, a resistor, a supply; (Stage 185) an instrument
		w = kind->w;
		h = kind->h;
	} else if (v.kind == "burner" && !v.lamp.empty()) {
		w = 56; // (Stage 85) a discharge lamp: its base, and its tube over it, within its own rectangle
		h = 26 + 64;
	} else if (v.kind == "burner" && v.spirit) {
		w = 40; // (Stage 124) a spirit burner: its glass bottle and its collar; its wick and flame over it
		h = 34;
	} else if (v.kind == "burner") {
		w = 56;
		h = 26;
	} else if (v.kind == "stopper" && v.lid_mm > 0.0) { // (Stage 111) a crucible's lid
		w = 44;
		h = 7;
	} else if (v.kind == "stopper") { // a rubber bung (Stage 28)
		w = 24;
		h = 16;
	} else if (v.kind == "balloon") {
		// (Stage 1429, GAME_SPEC §13 A balloon's shape) its simulated shape at what it holds, on its mouth, at glassware's scale
		// (its rubber's outside: what the optics draws in this box)
		const std::shared_ptr<const glass::Vessel> shape = balloon_shape(v);
		w = static_cast<float>(shape->diameter) * GLASS_PX_PER_CM;
		h = static_cast<float>(shape->height) * GLASS_PX_PER_CM;
	} else if (v.condenser) {
		w = 44;
		h = 120;
	} else if (const glass::Vessel *made = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml)) {
		// glassware (GAME_SPEC §12.3, Stage 24): its standard's shape; (Stage 71, asked for by the user: "vessel sizes
		// should never change once rendered, they are orthogonally projected to the screen") all of it at one scale,
		// its real size: a tube stands inside a beaker as it is
		w = static_cast<float>(2.0 * made->widest()) * GLASS_PX_PER_CM;
		h = static_cast<float>(made->height) * GLASS_PX_PER_CM;
		if (h > TALL_MOST) { // tall glassware (Stage 52): no taller than fits over a flask, in its own proportions
			w *= TALL_MOST / h;
			h = TALL_MOST;
		}
	} else {
		w = static_cast<float>(40.0 + 8.0 * chem::portable::cbrt(v.volume_ml));
		h = w * 1.25f;
	}
	// (Stage 102) at the bench's scale (1 on the lab's bench of 15 rows)
	w *= px_scale();
	h *= px_scale();
}

auto Ui::Impl::place_on(int index, double u, double v, float &x, float &y) const -> void {
	const Rect r = drawn(index);
	const ItemView &it = view.items[static_cast<size_t>(index)];
	double ax = r.x + u * r.w, ay = r.y + v * r.h;
	if (it.inverted && it.pours_into >= 0) {
		ax = 2.0 * r.cx() - ax;
		ay = 2.0 * r.cy() - ay;
	}
	float angle = 0, pvx = 0, pvy = 0;
	if (turned(index, r, angle, pvx, pvy)) {
		const double c = chem::portable::cos(angle), sn = chem::portable::sin(angle), dx = ax - pvx, dy = ay - pvy;
		ax = pvx + dx * c - dy * sn;
		ay = pvy + dx * sn + dy * c;
	}
	x = static_cast<float>(ax);
	y = static_cast<float>(ay);
}

auto Ui::Impl::frame_of(int index, float x, float y, double &u, double &v) const -> void {
	const Rect r = drawn(index);
	const ItemView &it = view.items[static_cast<size_t>(index)];
	double ax = x, ay = y;
	float angle = 0, pvx = 0, pvy = 0;
	if (turned(index, r, angle, pvx, pvy)) {
		const double c = chem::portable::cos(angle), sn = chem::portable::sin(angle), dx = ax - pvx, dy = ay - pvy;
		ax = pvx + dx * c + dy * sn;
		ay = pvy - dx * sn + dy * c;
	}
	if (it.inverted && it.pours_into >= 0) {
		ax = 2.0 * r.cx() - ax;
		ay = 2.0 * r.cy() - ay;
	}
	u = r.w > 0 ? (ax - r.x) / r.w : 0.5;
	v = r.h > 0 ? (ay - r.y) / r.h : 0.5;
}

auto Ui::Impl::probe_point(int index, float &x, float &y) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (probing == index) {
		x = hand_x(); // (Stage 647: the hand's point)
		y = hand_y();
		return true;
	}
	if (!v.probe_on.empty()) {
		const int t = item_index(v.probe_on);
		if (t >= 0 && visible(t) && !hidden(t)) {
			place_on(t, v.probe_u, v.probe_v, x, y);
			return true;
		}
	} else if (v.probe_room) {
		x = BENCH.x + static_cast<float>(v.probe_u) * square();
		y = BENCH.y + static_cast<float>(v.probe_v) * square();
		return true;
	}
	viewer_rest(drawn(index), x, y);
	return false;
}

auto Ui::Impl::probe_grab(int index, float x, float y) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (!kind_takes(v.kind, "probe") || v.place != "bench" || hidden(index)) { // (Stage 185: a viewer, by its lab entry's commands)
		return false;
	}
	float hx = 0, hy = 0;
	probe_point(index, hx, hy);
	const float least = at_least(Rect{ hx, hy, 0, 0 }).w / 2; // (Stage 278: its tip's disc at least 24 px across)
	return chem::portable::hypot(x - hx, y - hy) < std::max(10.0f, least) || chem::portable::hypot(x - (hx + 13.0f), y - (hy - 13.0f)) < 8.0f;
}

auto Ui::Impl::probe_home_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !kind_takes(v.kind, "probe") || v.place != "bench" || draft.edit != Draft::None || (v.probe_on.empty() && !v.probe_room)) {
		return false;
	}
	r = Rect{ READOUT.x + 16, readout_top() + 90, 150, 30 };
	return true;
}

auto Ui::Impl::flame_px_m(const Rect &r, const ItemView &v) -> float {
	return r.w / (v.spirit ? 40.0f : 56.0f) * GLASS_PX_PER_CM * 100.0f * static_cast<float>(flame_field::look(flame_kind(v)).drawn);
}

auto Ui::Impl::flame_rect(const Rect &r, const ItemView &v, double gap_m, int over) -> Rect {
	const flame_field::Kind *k = flame_field::kind(flame_kind(v));
	const flame_field::Box f = k != nullptr ? flame_field::box_at(*k, flame_param(v), gap_m, over) : flame_field::Box{}; // (Stage 559: its box alone, not its field)
	const float px = flame_px_m(r, v), wide = static_cast<float>(f.half_width_m) * px, high = static_cast<float>(f.height_m) * px;
	const float base = v.spirit ? r.y - 4.0f * r.w / 40.0f : r.y; // (a spirit burner's wick's top, Stage 124)
	return Rect{ r.cx() - wide, base - high, 2.0f * wide, high };
}

// (Stage 557, the user) what is on the hand's layer, in hand or on its way from it, is before a flame, not over it: a flame
// takes for its floor only what stands on its own layer
auto Ui::Impl::in_front(int j) const -> bool {
	return hand_has(j) || lands_in_hand(j, seen(j));
}

auto Ui::Impl::flame_gap_m(int i, const ItemView *as) const -> double {
	if (i < 0 || i >= supply_base) { // (a supply's in the cabinet: nothing stands over it)
		return 0.0;
	}
	const Rect r = drawn(i);
	const ItemView &v = as != nullptr ? *as : view.items[static_cast<size_t>(i)];
	const Rect f = flame_rect(r, v);
	const float base = f.y + f.h;
	float lowest = f.y;
	for (int j = 0; j < static_cast<int>(view.items.size()); ++j) {
		const ItemView &o = view.items[static_cast<size_t>(j)];
		if (j == i || o.place != "bench" || !visible(j) || in_front(j)) { // (Stage 557: what is held before it is no floor)
			continue;
		}
		const Rect a = drawn(j);
		const float bottom = a.y + a.h;
		if (bottom > lowest && bottom < base && a.x < f.x + f.w && a.x + a.w > f.x) {
			lowest = bottom;
		}
	}
	const double per_m = flame_px_m(r, v);
	// (Stage 648) what stands over a flame on the bench stands at its one gap, where the flame is solved (lab_tests hold
	// every glass over every burner to it); a vessel coming down onto its tripod higher, the flame between its free one and
	// that; lower (a lit burner carried under a glass) the bench's
	return lowest > f.y && per_m > 0.0 ? std::round((base - lowest) / per_m * 2e4) / 2e4 : 0.0;
}

auto Ui::Impl::flame_over_m(int i, const ItemView *as) const -> double {
	if (i < 0 || i >= supply_base) {
		return 0.0;
	}
	const Rect r = drawn(i);
	const ItemView &v = as != nullptr ? *as : view.items[static_cast<size_t>(i)];
	const Rect f = flame_rect(r, v);
	const float base = f.y + f.h;
	float lowest = f.y, wide = 0.0f;
	for (int j = 0; j < static_cast<int>(view.items.size()); ++j) {
		const ItemView &o = view.items[static_cast<size_t>(j)];
		if (j == i || o.place != "bench" || !visible(j) || in_front(j)) { // (Stage 557: what is held before it is no floor)
			continue;
		}
		const Rect a = drawn(j);
		const float bottom = a.y + a.h;
		if (bottom > lowest && bottom < base && a.x < f.x + f.w && a.x + a.w > f.x) {
			lowest = bottom;
			wide = 0.5f * a.w;
		}
	}
	const double per_m = flame_px_m(r, v);
	return per_m > 0.0 ? wide / per_m : 0.0;
}

auto Ui::Impl::flame_floor_item(int i, const ItemView *as) const -> int {
	if (i < 0 || i >= supply_base) {
		return -1;
	}
	const Rect r = drawn(i);
	const Rect f = flame_rect(r, as != nullptr ? *as : view.items[static_cast<size_t>(i)]);
	const float base = f.y + f.h;
	float lowest = f.y;
	int floor = -1;
	for (int j = 0; j < static_cast<int>(view.items.size()); ++j) {
		const ItemView &o = view.items[static_cast<size_t>(j)];
		if (j == i || o.place != "bench" || !visible(j) || in_front(j)) { // (as flame_gap_m: what is held before it is no floor)
			continue;
		}
		const Rect a = drawn(j);
		const float bottom = a.y + a.h;
		if (bottom > lowest && bottom < base && a.x < f.x + f.w && a.x + a.w > f.x) {
			lowest = bottom;
			floor = j;
		}
	}
	return floor;
}

auto Ui::Impl::flame_over(int i, const ItemView *as) const -> int {
	const int j = flame_floor_item(i, as);
	return j < 0 ? flame_field::FREE : view.items[static_cast<size_t>(j)].glassware == "crucible" ? flame_field::CRUCIBLE : flame_field::GAUZE;
}

auto Ui::Impl::flame_open(int i) const -> Rect {
	const Rect r = drawn(i);
	Rect f = flame_rect(r, view.items[static_cast<size_t>(i)], flame_gap_m(i), flame_over(i)); // (Stage 320: its field under its floor)
	const float base = f.y + f.h;
	for (int j = 0; j < static_cast<int>(view.items.size()); ++j) {
		const ItemView &o = view.items[static_cast<size_t>(j)];
		if (j == i || o.place != "bench" || !visible(j) || in_front(j)) { // (Stage 557: what is held before it is no floor)
			continue;
		}
		const Rect a = drawn(j);
		const float bottom = a.y + a.h;
		if (bottom > f.y && bottom < base && a.x < f.x + f.w && a.x + a.w > f.x) {
			f.h = std::max(0.0f, f.h - (bottom - f.y));
			f.y = bottom;
		}
	}
	return f;
}

auto Ui::Impl::flame_at(float x, float y) const -> int {
	for (int i = static_cast<int>(view.items.size()) - 1; i >= 0; --i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.kind == "burner" && v.flame_shows() && v.place == "bench" && visible(i)) {
			Rect f = flame_open(i); // (Stage 124: a spirit burner's too; Stage 313: below what stands over it)
			f.x -= 4;
			f.w += 8;
			if (f.has(x, y)) {
				return i;
			}
		}
	}
	return -1;
}

auto Ui::Impl::drop_probing(int index, float x, float y) -> void {
	probing = -1;
	probe_in_hand = false;
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const Rect r = drawn(index);
	json c = { { "do", "probe" }, { "viewer", v.id } };
	if (viewer_screen(r).has(x, y)) {
		double u = 0, w = 0;
		frame_of(index, x, y, u, w);
		c["on"] = v.id;
		c["at"] = { u, w };
	} else if (Rect{ r.x - 6, r.y - 6, r.w + 12, r.h + 12 }.has(x, y)) {
		// home
	} else if (const int t = flame_at(x, y) >= 0 ? flame_at(x, y) : item_at(x, y, index); t >= 0) {
		double u = 0, w = 0;
		frame_of(t, x, y, u, w);
		c["on"] = id(t);
		c["at"] = { u, w };
	} else if (ROOM.has(x, y)) {
		c["at"] = { (x - BENCH.x) / square(), (y - BENCH.y) / square() };
	}
	act(c);
}

auto Ui::Impl::camera_bit(int index) const -> uint32_t {
	int k = 0;
	for (int i = 0; i < index; ++i) {
		k += kind_takes(view.items[static_cast<size_t>(i)].kind, "frame") ? 1 : 0; // (Stage 185: a camera, by its lab entry's commands)
	}
	return 1u << (k % 23); // (Stage 61: the 24th the panels')
}

auto Ui::Impl::camera_frame(int index) const -> Rect {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const Rect screen = camera_screen(drawn(index));
	if (framing == index) {
		return Rect{ hand_x() - frame_dx, hand_y() - frame_dy, screen.w, screen.h }; // (Stage 647: the hand's point)
	}
	if (v.thermal.frame_room) {
		return Rect{ BENCH.x + static_cast<float>(v.thermal.frame_x) * square(), BENCH.y + static_cast<float>(v.thermal.frame_y) * square(), screen.w, screen.h };
	}
	return screen;
}

auto Ui::Impl::plunger_handle(int index, double ml, Rect &h) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const glass::Vessel *g = glass_of(v);
	if (g == nullptr || !g->syringe || v.inverted || v.pours_into >= 0 || hidden(index) || (v.place != "bench" && v.place != "on" && v.place != "in") ||
			(index == drag && (carrying || moved))) {
		return false;
	}
	h = handle_of(drawn(index), *g, ml);
	return true;
}

auto Ui::Impl::plunger_ml_at(int index, float y) const -> double {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const glass::Vessel *g = glass_of(v);
	const Rect r = drawn(index);
	const float px_cm = r.h / static_cast<float>(g->height);
	const float face = y + 0.5f * HANDLE_H * px_cm / GLASS_PX_PER_CM + static_cast<float>(g->plunger_length) * px_cm; // (the handle at the bench's scale, as handle_of draws it)
	const double cm = (r.y + r.h - face) / px_cm;
	return std::clamp((cm - g->plunger_least) * g->plunger_area(), 0.0, g->nominal_ml);
}

auto Ui::Impl::plunge(float y) -> void {
	if (plunging < 0 || plunging >= static_cast<int>(view.items.size())) {
		return;
	}
	const double ml = plunger_ml_at(plunging, y + plunge_dy);
	act({ { "do", "plunger" }, { "item", id(plunging) }, { "ml", ml } });
}

auto Ui::Impl::frame_grab(int index, float x, float y) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (!kind_takes(v.kind, "frame") || v.place != "bench" || hidden(index)) {
		return false;
	}
	const Rect h = frame_handle(index);
	return at_least(Rect{ h.x - 4, h.y - 4, h.w + 8, h.h + 8 }).has(x, y); // (Stage 278: 24 px)
}

auto Ui::Impl::drop_frame(int index, float x, float y) -> void {
	framing = -1;
	frame_in_hand = false;
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const Rect screen = camera_screen(drawn(index)), f{ x - frame_dx, y - frame_dy, screen.w, screen.h };
	const float over = std::fmax(0.0f, std::fmin(f.x + f.w, screen.x + screen.w) - std::fmax(f.x, screen.x)) * std::fmax(0.0f, std::fmin(f.y + f.h, screen.y + screen.h) - std::fmax(f.y, screen.y));
	if (over > 0.5f * screen.w * screen.h) {
		act({ { "do", "frame" }, { "item", v.id }, { "home", true } });
	} else {
		act({ { "do", "frame" }, { "item", v.id }, { "room", { (f.x - BENCH.x) / square(), (f.y - BENCH.y) / square() } } });
	}
}

auto Ui::Impl::camera_buttons(int index) const -> std::vector<CameraButton> {
	std::vector<CameraButton> out;
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !kind_takes(v.kind, "thermal") || v.place != "bench" || draft.edit != Draft::None) {
		return out;
	}
	const ThermalSettings &t = v.thermal;
	const float x0 = READOUT.x + 16, y0 = readout_top() + 40;
	const auto set = [&](json fields) {
		fields["do"] = "thermal";
		fields["item"] = v.id;
		return fields;
	};
	// (Stage 1454) each button says its own palette's short name: the names come in their table's order, not this list's
	const auto short_name = [](const std::string &name) -> std::string {
		if (name == "ironbow") {
			return "iron";
		}
		const size_t hot = name.find("_hot");
		return hot == std::string::npos ? name : name.substr(0, hot);
	};
	const std::vector<std::string> &names = thermal_palette_names();
	for (size_t k = 0; k < names.size() && k < 5; ++k) {
		out.push_back({ Rect{ x0 + static_cast<float>(k) * 92, y0, 86, 28 }, "palette:" + names[k], short_name(names[k]), set({ { "palette", names[k] } }), t.palette == names[k] });
	}
	const auto round2 = [](double x) { return std::round(x * 100.0) / 100.0; };
	const CameraState *st = cameras.count(v.id) ? &cameras.at(v.id) : nullptr;
	const double reflected = t.reflected_c.value_or(view.room_celsius);
	const double lo = st ? st->span.low_c : t.level_c - 0.5 * t.span_c, hi = st ? st->span.high_c : t.level_c + 0.5 * t.span_c;
	const float y1 = y0 + 36, y2 = y0 + 72, y3 = y0 + 108;
	out.push_back({ Rect{ x0, y1, 110, 28 }, "markers", t.markers ? "marks on" : "marks off", set({ { "markers", !t.markers } }), t.markers });
	out.push_back({ Rect{ x0 + 118, y1, 130, 28 }, "gain", "gain " + t.gain, set({ { "gain", t.gain == "auto" ? "high" : t.gain == "high" ? "low" : "auto" } }), t.gain != "auto" });
	if (t.frame_room) {
		out.push_back({ Rect{ x0 + 256, y1, 120, 28 }, "home", "frame home", json{ { "do", "frame" }, { "item", v.id }, { "home", true } }, false });
	}
	out.push_back({ Rect{ x0, y2, 34, 28 }, "emissivity:-", "-", set({ { "emissivity", std::max(0.1, round2(t.emissivity - 0.01)) } }), false });
	out.push_back({ Rect{ x0 + 130, y2, 34, 28 }, "emissivity:+", "+", set({ { "emissivity", std::min(1.0, round2(t.emissivity + 0.01)) } }), false });
	out.push_back({ Rect{ x0 + 190, y2, 34, 28 }, "reflected:-", "-", set({ { "reflected_c", std::round(reflected) - 1.0 } }), false });
	out.push_back({ Rect{ x0 + 330, y2, 34, 28 }, "reflected:+", "+", set({ { "reflected_c", std::round(reflected) + 1.0 } }), false });
	// its range: auto, or locked where it shows now; locked, its level and span
	out.push_back({ Rect{ x0, y3, 70, 28 }, "range", t.locked ? "LOCK" : "AUTO",
		t.locked ? set({ { "range", "auto" } }) : set({ { "range", "lock" }, { "level_c", std::round((lo + hi) * 5.0) / 10.0 }, { "span_c", std::max(1.0, std::round((hi - lo) * 10.0) / 10.0) } }), t.locked });
	if (t.locked) {
		out.push_back({ Rect{ x0 + 80, y3, 34, 28 }, "level:-", "-", set({ { "level_c", t.level_c - 5.0 } }), false });
		out.push_back({ Rect{ x0 + 200, y3, 34, 28 }, "level:+", "+", set({ { "level_c", t.level_c + 5.0 } }), false });
		out.push_back({ Rect{ x0 + 244, y3, 34, 28 }, "span:-", "-", set({ { "span_c", std::max(1.0, t.span_c - 5.0) } }), false });
		out.push_back({ Rect{ x0 + 360, y3, 34, 28 }, "span:+", "+", set({ { "span_c", t.span_c + 5.0 } }), false });
	}
	return out;
}

auto Ui::Impl::camera_relay(int index) -> void {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	CameraState &st = cameras[v.id];
	const Rect f = camera_frame(index), screen = camera_screen(drawn(index));
	OpticsRelay &r = st.relay;
	r.frame_x = f.x;
	r.frame_y = f.y;
	r.emissivity = v.thermal.emissivity;
	r.reflected_kelvin = v.thermal.reflected_c ? *v.thermal.reflected_c + 273.15 : 0.0;
	r.low_kelvin = st.span.low_c + 273.15;
	r.high_kelvin = st.span.high_c + 273.15;
	r.palette = thermal_palette(v.thermal.palette);
	r.bit = camera_bit(index);
	thermal_overlay(v.thermal, st.span, st.last, st.hottest_c, st.coldest_c, st.centre_c, static_cast<int>(std::lround(screen.w)), static_cast<int>(std::lround(screen.h)), st.overlay);
	r.lcd_w = st.overlay.w;
	r.lcd_h = st.overlay.h;
	r.overlay = st.overlay.rgb;
	r.overlay_mask = st.overlay.mask;
	r.overlay_hash = st.overlay.hash;
	uint64_t h = std::hash<std::string>{}(v.thermal.palette);
	for (const double x : { v.thermal.emissivity, r.reflected_kelvin, r.low_kelvin, r.high_kelvin }) {
		h = (h ^ std::hash<double>{}(x)) * 1099511628211ull;
	}
	r.hash = h;
}

auto Ui::Impl::camera_read(int index) -> void {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	CameraState &st = cameras[v.id];
	const Rect f = camera_frame(index);
	const ThermalFrame frame{ f.x, f.y, static_cast<int>(std::lround(f.w)), static_cast<int>(std::lround(f.h)), camera_bit(index) };
	if (!st.searching || frame.x != st.searched.x || frame.y != st.searched.y || frame.w != st.searched.w || frame.h != st.searched.h) {
		st.search.start(frame);
		st.searched = frame;
		st.searching = true;
	}
	if (!st.search.step(reading, CAMERA_READS)) {
		return;
	}
	st.last = st.search.reading();
	const double room_k = view.room_celsius + 273.15, reflected = v.thermal.reflected_c ? *v.thermal.reflected_c + 273.15 : room_k;
	st.hottest_c = thermal_celsius(st.last.hottest.signal, room_k, v.thermal.emissivity, reflected);
	st.coldest_c = thermal_celsius(st.last.coldest.signal, room_k, v.thermal.emissivity, reflected);
	st.centre_c = thermal_celsius(st.last.centre.signal, room_k, v.thermal.emissivity, reflected);
	st.span = thermal_span(v.thermal, st.coldest_c, st.hottest_c, st.span);
}

// (Stage 1027) the probe's place is a share of the burner's footprint, so the footprint in squares is rectangle enough
bool probe_in_flame(const ItemView &viewer, const ItemView &burner) {
	if (viewer.probe_on != burner.id || !burner.flame_shows()) {
		return false;
	}
	const Rect r{ 0.0f, 0.0f, static_cast<float>(burner.w), static_cast<float>(burner.h) };
	const Rect f = Ui::Impl::flame_rect(r, burner);
	return f.h > 0.0f && f.has(static_cast<float>(viewer.probe_u) * r.w, static_cast<float>(viewer.probe_v) * r.h);
}

} // namespace lab
