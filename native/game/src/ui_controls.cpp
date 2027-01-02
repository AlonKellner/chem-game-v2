// the cabinet, rectangles, buttons, choosing, circuits' panel, pouring's stop (Stage 121: ui.cpp split by area, docs/TDD_121_UI_SPLIT.md; GAME_SPEC §13)
#include "lab/bar_stops.hpp"
#include "ui_kinds.hpp"
#include "lab/actions.hpp"
#include "lab/play.hpp"
#include "chem/math.hpp"
#include "chem/quantity.hpp"
#include "lab/scan.hpp"
#include "lab/reasons.hpp"

namespace lab {

auto Ui::Impl::cabinet_rows() const -> int {
	// (Stage 241) its supplies' boxes, then its parts' (refresh counts them)
	return (cabinet_count + static_cast<int>(cabinet_parts.size()) + CAB_COLS - 1) / CAB_COLS;
}

auto Ui::Impl::tab_press(float x, float y) -> bool {
	for (int k = 0; k < themes::COUNT; ++k) {
		if (tab_shown(k) && tab_rect(k).has(x, y)) {
			choose_tab(k); // the player's under a tutorial too, as the search and the scroll bar are
			return true;
		}
	}
	return false;
}

auto Ui::Impl::cabinet_box(int k) const -> std::optional<Rect> {
	const int row = k / CAB_COLS - std::clamp(cabinet_from, 0, cabinet_most_from());
	if (row < 0 || row >= cabinet_shown_rows()) {
		return std::nullopt;
	}
	return Rect{ CABINET.x + 16 + static_cast<float>(k % CAB_COLS) * (CAB_BOX + CAB_GAP), CAB_TOP + static_cast<float>(row) * CAB_ROW, CAB_BOX, CAB_BOX };
}

auto Ui::Impl::cabinet_thumb() const -> Rect {
	const Rect t = cabinet_track();
	const float share = static_cast<float>(cabinet_shown_rows()) / static_cast<float>(std::max(cabinet_rows(), 1));
	const float h = std::fmax(t.h * std::fmin(share, 1.0f), 24.0f);
	const float at = cabinet_most_from() > 0 ? static_cast<float>(std::clamp(cabinet_from, 0, cabinet_most_from())) / static_cast<float>(cabinet_most_from()) : 0.0f;
	return Rect{ t.x, t.y + (t.h - h) * at, t.w, h };
}

auto Ui::Impl::slot(int index, const char *place) const -> int {
	int n = 0;
	for (int i = 0; i < index; ++i) {
		if (view.items[static_cast<size_t>(i)].place == place && view.items[static_cast<size_t>(i)].kind != "tray") {
			++n;
		}
	}
	return n;
}

namespace {

// (Stage 382) how far off the outer's axis what stands on its floor may lie, cm: its own outside (`own`; none: `half`
// across at every height) against the outer's inside, at every height it stands to. (Stage 502) Kept for the last few
// asked: the two glasses' alone (a glass once made stands for good, glass::find), and asked wherever a place is
double clear_inside(const glass::Vessel &outer, const glass::Vessel *own, double tall, double half) {
	struct Kept {
		const glass::Vessel *outer = nullptr, *own = nullptr;
		double tall = 0.0, half = 0.0, clear = 0.0;
	};
	thread_local std::array<Kept, 32> kept{};
	thread_local size_t next = 0;
	for (const Kept &k : kept) {
		if (k.outer == &outer && k.own == own && k.tall == tall && k.half == half) {
			return k.clear;
		}
	}
	const double top = std::fmin(tall, outer.height - outer.floor);
	double clear = 1e30;
	for (int s = 0; s <= 32; ++s) {
		const double y = std::clamp(top * s / 32.0, 1e-3, top - 1e-3); // (over its own base, on the outer's floor)
		clear = std::fmin(clear, outer.radius_inside(outer.floor + y) - (own != nullptr ? own->radius_outside(y) : half));
	}
	kept[next] = { &outer, own, tall, half, clear };
	next = (next + 1) % kept.size();
	return clear;
}

} // namespace

auto Ui::Impl::rect(int index) const -> Rect {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	float w = 0, h = 0;
	size_of(v, w, h);
	if (v.place == "held") {
		return Rect{ -10000, -10000, 0, 0 }; // (Stage 468) inside a centrifuge, out of view
	}
	if (v.place == "trash") {
		// in the trash's box, the last put there (the others are not on the screen), as small as fits it
		if (index != trash_top()) {
			return Rect{ -10000, -10000, 0, 0 };
		}
		if (is_part_kind(v.kind)) {
			return Rect{ TRASH.cx() - 20, TRASH.y + TRASH.h - 56, 40, 40 };
		}
		const float scale = std::fmin(1.0f, std::fmin(200.0f / w, (TRASH.h - 44.0f) / h));
		return Rect{ TRASH.cx() - w * scale / 2, TRASH.y + TRASH.h - 12 - h * scale, w * scale, h * scale };
	}
	if (v.place == "cabinet") {
		// in its box, as large as fits it, standing on the box's floor (Stage 48)
		const std::optional<Rect> box = cabinet_box(slot(index, "cabinet"));
		if (!box) {
			return Rect{ -10000, -10000, 0, 0 };
		}
		const Rect t = tile_picture(*box); // (Stage 779: where its picture is painted)
		const float scale = std::fmin(1.0f, std::fmin((t.w - 4.0f) / w, (t.h - 4.0f) / h));
		return Rect{ t.cx() - w * scale / 2, t.y + t.h - 2 - h * scale, w * scale, h * scale };
	}
	if (v.place == "outbox") { // in its slot, below the goal (§13.5)
		const Rect box = slot_rect(std::max(1, v.slot));
		const Rect room{ box.x + 6, box.y + box.h - 128, box.w - 12, 106 }; // its name under it, in the slot
		const float scale = outbox_scale(w, h);
		return Rect{ room.cx() - w * scale / 2, room.y + room.h - h * scale, w * scale, h * scale };
	}
	if (v.place == "on" && v.on >= 0 && v.kind == "stopper") {
		// in the neck (Stage 28): as wide as the mouth and a little more, half in it; (Stage 111) a lid on the rim, over it
		const Rect holder = rect(v.on);
		const float mouth = mouth_px(v.on) + (v.lid_mm > 0.0 ? 10.0f : 4.0f);
		return Rect{ holder.cx() - mouth / 2, holder.y - (v.lid_mm > 0.0 ? h - 2.0f : h * 0.5f), mouth, h };
	}
	if (v.place == "on" && v.on >= 0 && v.kind == "balloon" && !v.burst) {
		// (Stage 1429) its neck held round the mouth: its rectangle's foot at the rim
		const Rect holder = rect(v.on);
		return Rect{ holder.cx() - w / 2, holder.y - h, w, h };
	}
	if (v.place == "on" && v.on >= 0) {
		const Rect holder = rect(v.on);
		// (Stage 437) a piece of glassware resting on the mouth: sunk in it till its outside meets the mouth
		const glass::Vessel *own = glass_of(v), *under = glass_of(view.items[static_cast<size_t>(v.on)]);
		if (rests(v) && own != nullptr && under != nullptr && own->height > 0.0) {
			const double depth = std::max(glass::rests_at(*own, under->mouth()), 0.0);
			return Rect{ holder.cx() - w / 2, holder.y - h + static_cast<float>(depth / own->height) * h, w, h };
		}
		return Rect{ holder.cx() - w / 2, holder.y - h - 4, w, h };
	}
	if (v.place == "in" && !v.stands_in.empty()) {
		// (Stage 71) standing in another vessel, upright on its inside floor: the first a little left of its middle,
		// the second right of it, a third at it (its middle free to drop another on while two stand there)
		int before = 0;
		for (int k = 0; k < index; ++k) {
			before += view.items[static_cast<size_t>(k)].stands_in == v.stands_in ? 1 : 0;
		}
		for (size_t k = 0; k < view.items.size(); ++k) {
			if (view.items[k].id == v.stands_in) {
				const Rect outer = rect(static_cast<int>(k));
				const ItemView &o = view.items[k];
				const glass::Vessel *g = o.glassware.empty() ? nullptr : glass::find(o.glassware, o.nominal_ml);
				const float floor_px = g != nullptr ? static_cast<float>(g->floor / g->height) * outer.h : 0.0f;
				const float share = before == 0 ? 0.28f : before == 1 ? 0.72f : 0.5f;
				float cx = outer.x + outer.w * share;
				if (g != nullptr && g->widest() > 0.0 && g->height > g->floor) {
					// (Stage 382) inside the outer one's walls: its centre held where its sides clear the inside at every
					// height it stands to, its own outside there against the outer's inside there (a test tube's round foot
					// clears a beaker's rounded corner: the inside at the floor alone squeezed Le Chatelier's three tubes
					// into one another); centred where none fits
					const double px_cm = outer.w / (2.0 * g->widest());
					const glass::Vessel *own = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
					const double tall = own != nullptr ? own->height : h / px_cm, half = own != nullptr ? 0.0 : w / (2.0 * px_cm);
					const double room_cm = clear_inside(*g, own, tall, half);
					const float room = static_cast<float>(std::fmax(0.0, room_cm) * px_cm);
					cx = std::clamp(cx, outer.cx() - room, outer.cx() + room);
				}
				// (Stage 1752) held over the floor, as high as the lab holds it
				const float held_px = g != nullptr ? static_cast<float>(v.held_cm / g->height) * outer.h : 0.0f;
				return Rect{ cx - w / 2, outer.y + outer.h - floor_px - held_px - h, w, h };
			}
		}
	}
	if (v.inverted && v.pours_into >= 0) {
		// upside down over what it pours into, its mouth a little above that one's (Stage 27), held by a stand
		const Rect below = rect(v.pours_into);
		return Rect{ below.cx() - w / 2, below.y - INVERTED_GAP * px_scale() - h, w, h };
	}
	if (v.place == "under" && v.under >= 0) {
		const Rect vessel = rect(v.under);
		if (stand_kind(v.kind) != nullptr) { // the vessel stands on its pan (Stage 50), in its well (Stage 55; Stage 185: its lab entry's `under`)
			const float middle = on_own_squares(v, view.items[static_cast<size_t>(v.under)]) ? foot(v).cx() : vessel.cx(); // (Stage 557, the user: on its own squares; the vessel at its middle)
			return Rect{ middle - w / 2, vessel.y + vessel.h, w, h };
		}
		return Rect{ vessel.cx() - w / 2, vessel.y + vessel.h + 64 * px_scale(), w, h };
	}
	if (v.place == "circuit") { // in the open circuit's panel, or not on the screen
		if (v.part.in != opened || opened.empty()) {
			return Rect{ -10000, -10000, 0, 0 };
		}
		const Rect g = circuit_grid();
		return Rect{ g.x + static_cast<float>(v.col) * 40 + 3, g.y + static_cast<float>(v.row) * 40 + 3, 34, 34 };
	}
	if (is_part_kind(v.kind)) {
		const Rect f = foot(v);
		return Rect{ f.x + 3, f.y + 3, f.w - 6, f.h - 6 }; // a part fills its square
	}
	// on the bench: standing on its footprint's floor, raised when a burner is under it; (Stage 557, the user) on a balance
	// or in a spectrophotometer, at its middle: the larger is not moved to the smaller (the lab sets it by whole squares)
	const Rect c = foot(v);
	float middle = c.cx();
	for (const ItemView &other : view.items) {
		if (stand_kind(other.kind) != nullptr && other.place == "under" && other.under == index && on_own_squares(other, v)) {
			middle = foot(other).cx();
		}
	}
	return Rect{ middle - w / 2, c.y + c.h - stand_px(lift_of(index)) - h, w, h };
}

auto Ui::Impl::lift_of(int index) const -> float {
	float lift = STAND; // (Stage 102: at the bench's scale, stand_px's)
	for (const ItemView &other : view.items) {
		if (other.kind == "burner" && other.under == index) {
			lift = STAND + OVER_BURNER; // the burner, and its flame, under it
		}
		if (const UiKind *on = stand_kind(other.kind); on != nullptr && other.under == index) {
			lift = STAND + on->h; // on a balance's pan (Stage 50), in a spectrophotometer's well (Stage 55; Stage 185: its entry's height)
		}
	}
	return lift;
}

auto Ui::Impl::rising(int index) const -> float {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const int holder = v.place == "on" ? v.on : v.place == "in" ? item_index(v.stands_in) : v.inverted ? v.pours_into : -1;
	if (holder >= 0 && holder != index) {
		return rising(holder); // what stands on it, in it or over it goes with it
	}
	if (v.place != "bench") {
		return 0.0f;
	}
	const float shaken = index != drag ? shake_offset(index) : 0.0f; // (Stage 560: S, with it chosen where it stands)
	const float whole = stand_px(STAND + OVER_BURNER) - stand_px();
	for (const auto &[key, s] : supports) {
		if (!s.stand && s.holds == v.id && s.foot.x == foot(v).x && s.foot.y == foot(v).y) {
			const float share = static_cast<float>(s.share(clock));
			return shaken + (s.wanted ? (1.0f - share) * whole : -share * whole);
		}
	}
	return shaken;
}

auto Ui::Impl::mouth_px(int index) const -> float {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	float w = 0, h = 0;
	size_of(v, w, h);
	const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
	return g != nullptr ? static_cast<float>(w * g->mouth() / g->widest()) : w / 3.0f;
}

auto Ui::Impl::item_at(float x, float y, int except, bool on_bench) const -> int {
	// (Stage 79) what stands in another vessel first: it is drawn in front of it, whatever their order
	int as_drawn = -1;
	for (const bool in_front : { true, false }) {
		if (as_drawn < 0) {
			as_drawn = item_at(x, y, except, on_bench, in_front);
		}
	}
	// (Stage 278, GAME_SPEC §13.18) what is held by its area grown to 24 px takes the press where its centre is nearer
	// than what is drawn there (a stopper in a flask's mouth), or where nothing is
	int near = -1;
	for (const bool in_front : { true, false }) {
		if (near < 0) {
			near = item_at(x, y, except, on_bench, in_front, true);
		}
	}
	// (Stage 900, GAME_SPEC §13.18) what stands in a vessel and covers its middle (a thistle funnel's bell) leaves it the
	// 24 px about its centre, where its centre is the nearer
	if (as_drawn >= 0 && view.items[static_cast<size_t>(as_drawn)].place == "in" && as_drawn != except) {
		const std::string &outer = view.items[static_cast<size_t>(as_drawn)].stands_in;
		for (int o = 0; o < static_cast<int>(view.items.size()); ++o) {
			if (o != except && view.items[static_cast<size_t>(o)].id == outer && visible(o)) {
				const Rect a = rect(as_drawn), b = rect(o);
				const float da = (a.cx() - x) * (a.cx() - x) + (a.cy() - y) * (a.cy() - y), db = (b.cx() - x) * (b.cx() - x) + (b.cy() - y) * (b.cy() - y);
				if (at_least(Rect{ b.cx(), b.cy(), 0.0f, 0.0f }).has(x, y) && db < da) {
					return o;
				}
				break;
			}
		}
	}
	if (as_drawn < 0 || near < 0 || near == as_drawn) {
		return as_drawn >= 0 ? as_drawn : near;
	}
	const Rect a = rect(as_drawn), b = rect(near);
	const float da = (a.cx() - x) * (a.cx() - x) + (a.cy() - y) * (a.cy() - y), db = (b.cx() - x) * (b.cx() - x) + (b.cy() - y) * (b.cy() - y);
	const bool small = b.w < at_least(b).w || b.h < at_least(b).h; // (only what is smaller than 24 px is grown)
	return small && db < da ? near : as_drawn;
}

auto Ui::Impl::item_at(float x, float y, int except, bool on_bench, bool in_front, bool grown) const -> int {
	++item_asks;
	int nearest = -1;
	float nearest_d = 0.0f;
	for (int i = static_cast<int>(view.items.size()) - 1; i >= 0; --i) {
		const std::string &place = view.items[static_cast<size_t>(i)].place;
		if (i == except || view.items[static_cast<size_t>(i)].kind == "tray" || view.items[static_cast<size_t>(i)].kind == "mark" || (on_bench && !in_reach(view.items[static_cast<size_t>(i)])) ||
				!visible(i) || (place == "in") != in_front || (on_bench && except >= 0 && carried_by(i, except))) { // (Stage 1782: what is on or in the thing held goes with it)
			continue;
		}
		if (!opened.empty() && view.items[static_cast<size_t>(i)].place != "circuit" && circuit_panel().has(x, y)) {
			continue; // behind the open circuit's panel
		}
		Rect r = rect(i);
		// (Stage 100) a thermometer is taken by its stem as by its bulb
		if (const ItemView &it = view.items[static_cast<size_t>(i)]; it.thermometer && (place == "bench" || place == "in")) {
			if (const glass::Vessel *g = glass::find(it.glassware, it.nominal_ml); g != nullptr) {
				const float stem = static_cast<float>(g->stem_tall) * glass_px_per_cm();
				r.y -= stem;
				r.h += stem;
			}
		}
		// a margin about it, at the bench's scale as it is drawn (Stage 134: 6 px at 15 rows; what stands in a vessel is
		// tested first, and a fixed margin about a test tube in a bath took the bath's middle); a part's a fixed 6 px
		// (one square, big clicks)
		const float m = is_part_kind(view.items[static_cast<size_t>(i)].kind) ? 6.0f : 6.0f * px_scale();
		r.x -= m;
		r.y -= m;
		r.w += 2 * m;
		r.h += 2 * m;
		if (grown) {
			const Rect body = rect(i), least = at_least(body); // (the 24 px about its body's centre, whatever its margin holds: a thermometer's stem)
			if (at_least(r).has(x, y) || least.has(x, y)) {
				const float d = (body.cx() - x) * (body.cx() - x) + (body.cy() - y) * (body.cy() - y);
				if (nearest < 0 || d < nearest_d) {
					nearest = i;
					nearest_d = d;
				}
			}
			continue;
		}
		// (Stage 1386) a water tap's pillar, behind what stands in its sink: the tap's where nothing in front of it is there,
		// and with nothing carried (what is carried over it is over the sink's squares, in front of it)
		if (const ItemView &t = view.items[static_cast<size_t>(i)]; t.kind == "water_tap" && place == "bench" && !r.has(x, y)) {
			if (except >= 0) {
				continue;
			}
			Rect pillar = tap_pillar(rect(i)); // (its margin on every side, as the rects in front of it have theirs: those win)
			pillar.x -= m;
			pillar.y -= m;
			pillar.w += 2 * m;
			pillar.h += 2 * m;
			bool covered = false;
			for (int o = 0; o < static_cast<int>(view.items.size()) && !covered && pillar.has(x, y); ++o) {
				const std::string &op = view.items[static_cast<size_t>(o)].place;
				if (o != i && o != except && view.items[static_cast<size_t>(o)].kind != "tray" && view.items[static_cast<size_t>(o)].kind != "mark" && visible(o) && (op == "in") == in_front) { // (Stage 1559: a tape covers nothing)
					Rect c = rect(o);
					c.x -= m;
					c.y -= m;
					c.w += 2 * m;
					c.h += 2 * m;
					covered = c.has(x, y);
				}
			}
			if (pillar.has(x, y) && !covered) {
				return i;
			}
			continue;
		}
		if (r.has(x, y)) {
			// (Stage 124) what stands on an instrument is in front of it: a spirit burner on a balance's pan, within the
			// balance's rectangle, is the burner
			const ItemView &v = view.items[static_cast<size_t>(i)];
			if (stand_kind(v.kind) != nullptr && v.under >= 0 && v.under != except && visible(v.under)) {
				Rect o = rect(v.under);
				o.x -= m;
				o.y -= m;
				o.w += 2 * m;
				o.h += 2 * m;
				if (o.has(x, y)) {
					return v.under;
				}
			}
			return i;
		}
	}
	return grown ? nearest : -1;
}

auto Ui::Impl::valve_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const bool cap = (v.kind == "vessel" && ((v.inverted && v.pours_into >= 0) || (has_outlet(v) && glass_of(v)->stopcock())))
			|| (v.kind == "water_tap" && v.place == "bench"); // (Stage 1164)
	if (index != selected || (v.kind != "burner" && !slider_kind(v.kind) && !cap) || (v.place != "bench" && v.place != "under" && !(v.spirit && v.place == "in") && !cap) || draft.edit != Draft::None) {
		return false;
	}
	r = Rect{ READOUT.x + 90, readout_top() + 96, 300, 18 };
	return true;
}

auto Ui::Impl::collar_rect(int index, Rect &r) const -> bool {
	if (!view.items[static_cast<size_t>(index)].gas || !valve_rect(index, r)) {
		return false;
	}
	r.y += 30;
	return true;
}

auto Ui::Impl::collar_follow_rect(int index, Rect &r) const -> bool {
	if (!collar_rect(index, r)) {
		return false;
	}
	r = Rect{ r.x + r.w + 52, r.y - 4, 72, 26 };
	return true;
}

auto Ui::Impl::spectro_buttons(int index) const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	Rect slider;
	if (!kind_takes(view.items[static_cast<size_t>(index)].kind, "blank") || !valve_rect(index, slider)) { // (Stage 185: by its lab entry's commands)
		return out;
	}
	const float y0 = slider.y + 32;
	out.emplace_back("blank", Rect{ READOUT.x + 16, y0, 90, 30 });
	out.emplace_back("-", Rect{ READOUT.x + 116, y0, 44, 30 });
	out.emplace_back("+", Rect{ READOUT.x + 166, y0, 44, 30 });
	// (Stage 56) its cell holder: on or off, 5 C down or up
	out.emplace_back("holder", Rect{ READOUT.x + 230, y0, 110, 30 });
	out.emplace_back("h-", Rect{ READOUT.x + 350, y0, 44, 30 });
	out.emplace_back("h+", Rect{ READOUT.x + 400, y0, 44, 30 });
	return out;
}

auto Ui::Impl::stir_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (Rect track; valve_rect(index, track)) {
		return false; // (Stage 686) a burette's, a pipette's: the readout draws its tap there, and no stirring
	}
	if (index != selected || v.kind != "vessel" || (v.place != "bench" && v.place != "in") || !(v.liquid_ml > 0.0) || draft.edit != Draft::None || v.glassware == "thermometer") { // (Stage 100: sealed glass; Stage 1783: one that stands in a bath too)
		return false;
	}
	r = Rect{ READOUT.x + 16, readout_top() + 90, 90, 30 };
	return true;
}

auto Ui::Impl::divider_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	Rect stir;
	if (!stir_rect(index, stir) || v.place != "bench" || v.glassware.empty() || v.syringe || v.sealed) {
		return false;
	}
	r = Rect{ READOUT.x + 262, readout_top() + 90, 130, 30 };
	return true;
}

auto Ui::Impl::tare_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !kind_takes(v.kind, "tare") || (v.place != "bench" && v.place != "under") || draft.edit != Draft::None) {
		return false;
	}
	r = Rect{ READOUT.x + 16, readout_top() + 90, 90, 30 };
	return true;
}

auto Ui::Impl::wipe_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !kind_takes(v.kind, "empty") || v.place != "bench" || !(v.sample.ml > 0.0) || draft.edit != Draft::None) {
		return false;
	}
	r = Rect{ READOUT.x + 16, readout_top() + 90, 110, 30 };
	return true;
}

auto Ui::Impl::spin_rects(int index, SpinControls &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !kind_takes(v.kind, "spin") || v.place != "bench" || draft.edit != Draft::None) {
		return false;
	}
	const float top = readout_top() + 90;
	r.lid = Rect{ READOUT.x + 16, top, 110, 30 };
	r.start = Rect{ READOUT.x + 136, top, 90, 30 };
	r.unload = Rect{ READOUT.x + 236, top, 130, 30 };
	r.slower = Rect{ READOUT.x + 16, top + 40, 30, 30 };
	r.faster = Rect{ READOUT.x + 176, top + 40, 30, 30 };
	r.shorter = Rect{ READOUT.x + 236, top + 40, 30, 30 };
	r.longer = Rect{ READOUT.x + 396, top + 40, 30, 30 };
	return true;
}

auto Ui::Impl::scanning() const -> int {
	if (selected < 0 || selected >= static_cast<int>(view.items.size()) || notebook_open || notices_open || draft.edit != Draft::None) {
		return -1;
	}
	const ItemView &v = view.items[static_cast<size_t>(selected)];
	return kind_takes(v.kind, "scan") && v.place == "bench" ? selected : -1;
}

auto Ui::Impl::scan_rects(int index, ScanControls &r) const -> bool {
	if (index < 0 || index != scanning()) {
		return false;
	}
	const float top = SCAN.y + 10;
	r.shorter = Rect{ SCAN.x + 60, top, 30, 30 };
	r.longer = Rect{ SCAN.x + 180, top, 30, 30 };
	r.inner = Rect{ SCAN.x + 260, top, 30, 30 };
	r.outer = Rect{ SCAN.x + 390, top, 30, 30 };
	r.plot = Rect{ SCAN.x + 60, top + 60, 440, 170 }; // (the cell as seen through its windows over it)
	return true;
}

// (Stage 546) a press on an analytical ultracentrifuge's scan: true where it was one of its controls
auto Ui::Impl::press_scan(int i, float x, float y) -> bool {
	ScanControls r;
	if (!scan_rects(i, r)) {
		return false;
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	const scan::Model &s = scan::model();
	if (r.shorter.has(x, y) || r.longer.has(x, y)) {
		const bool less = r.shorter.has(x, y);
		if (allowed_click("beam:" + v.id + (less ? ":-" : ":+"))) {
			act({ { "do", "scan" }, { v.kind, v.id }, { "nm", std::clamp(v.nm + (less ? -1.0 : 1.0), s.first_nm, s.last_nm) } });
		}
	} else if (r.inner.has(x, y) || r.outer.has(x, y)) {
		const bool less = r.inner.has(x, y);
		if ((guided() && asks_click("scan:" + v.id + "@")) || allowed_click("scan:" + v.id + (less ? ":-" : ":+"))) {
			act({ { "do", "scan" }, { v.kind, v.id }, { "mm", std::clamp(std::round(10.0 * v.scan.mm + (less ? -1.0 : 1.0)) / 10.0, s.inner_mm, s.outer_mm) } });
		}
	} else if (r.plot.has(x, y)) {
		const double mm = std::round(10.0 * (s.inner_mm + (s.outer_mm - s.inner_mm) * static_cast<double>((x - r.plot.x) / r.plot.w))) / 10.0;
		if (allowed_click("scan:" + v.id + "@")) { // (a step that asks for a radius takes any: its answer reads the one it was)
			act({ { "do", "scan" }, { v.kind, v.id }, { "mm", mm } });
		}
	} else {
		return SCAN.has(x, y); // (the panel, not the bench under it)
	}
	return true;
}

auto Ui::Impl::spin_chosen(const std::string &id) const -> std::pair<double, double> {
	if (const auto at = spin_set.find(id); at != spin_set.end()) {
		return at->second;
	}
	for (const ItemView &v : view.items) {
		if (v.id == id) {
			return { centrifuge::rotor_of(v.kind).most_rpm, 0.0 };
		}
	}
	return { centrifuge::rotor().most_rpm, 0.0 };
}

// (Stage 468) a press on a centrifuge's controls: true where it was one of them
auto Ui::Impl::press_spin(int i, float x, float y) -> bool {
	SpinControls r;
	if (!spin_rects(i, r)) {
		return false;
	}
	const ItemView &v = view.items[static_cast<size_t>(i)];
	const centrifuge::Rotor &rotor = centrifuge::rotor_of(v.kind);
	auto [rpm, seconds] = spin_chosen(v.id);
	// its timer's steps (s; 0: continuous), as its dial's
	std::vector<double> times{ 0.0 };
	times.insert(times.end(), rotor.dial_s.begin(), rotor.dial_s.end());
	size_t t = 0;
	for (size_t k = 0; k < times.size(); ++k) {
		t = times[k] == seconds ? k : t;
	}
	if (r.lid.has(x, y)) {
		if (allowed_click("lid:" + v.id)) {
			act({ { "do", "lid" }, { v.kind, v.id }, { "open", !v.spin.lid_open } });
		}
	} else if (r.start.has(x, y)) {
		if (allowed_click("spin:" + v.id)) {
			if (v.spin.turning) {
				act({ { "do", "stop" }, { v.kind, v.id } });
			} else {
				act({ { "do", "spin" }, { v.kind, v.id }, { "rpm", rpm }, { "seconds", seconds > 0.0 ? json(seconds) : json(nullptr) } });
			}
		}
	} else if (r.unload.has(x, y)) {
		if (allowed_click("unload:" + v.id)) {
			for (size_t p = 0; p < v.places.size(); ++p) {
				if (v.places[p] >= 0) {
					act({ { "do", "unload" }, { v.kind, v.id }, { "place", static_cast<int>(p) + 1 } });
					break;
				}
			}
		}
	} else if (r.slower.has(x, y) || r.faster.has(x, y)) {
		if (allowed_click((r.slower.has(x, y) ? "rpm:" + v.id + ":-" : "rpm:" + v.id + ":+"))) {
			rpm = std::clamp(rpm + (r.slower.has(x, y) ? -rotor.dial_rpm : rotor.dial_rpm), rotor.least_rpm, rotor.most_rpm);
			spin_set[v.id] = { rpm, seconds };
		}
	} else if (r.shorter.has(x, y) || r.longer.has(x, y)) {
		if (allowed_click((r.shorter.has(x, y) ? "timer:" + v.id + ":-" : "timer:" + v.id + ":+"))) {
			t = r.shorter.has(x, y) ? (t > 0 ? t - 1 : 0) : std::min(t + 1, times.size() - 1);
			spin_set[v.id] = { rpm, times[t] };
		}
	} else {
		return false;
	}
	return true;
}

auto Ui::Impl::supply_rects(int index, Rect &volts, Rect &amps) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !settable_kind(v.kind) || v.place != "bench" || draft.edit != Draft::None) { // (Stage 183: its lab entry's settings)
		return false;
	}
	volts = Rect{ READOUT.x + 16, readout_top() + 90, 110, 30 };
	amps = Rect{ READOUT.x + 136, readout_top() + 90, 110, 30 };
	return true;
}

// (Stage 1170, GAME_SPEC §13.1, R-LESSON-2) a chosen vessel's "label" button, and the field its own label is typed in
auto Ui::Impl::relabel_rect(int index, Rect &r) const -> bool {
	if (index < 0 || index >= static_cast<int>(view.items.size()) || index != selected || view.items[static_cast<size_t>(index)].kind != "vessel" || drag >= 0 || panel ||
			draft.edit != Draft::None || report_active() || predict_shown() || rec.ending || author.on) {
		return false;
	}
	if (relabel_of == id(index) && !relabel_at.empty()) { // (Stage 1246) typed where its label stands
		for (const HudLabel &l : hud_labels) {
			if (l.name == relabel_at) {
				const float w = std::max(l.w, 230.0f);
				r = Rect{ l.ax + l.dx - w / 2, l.ay + l.dy - 30.0f, w, 30.0f };
				return true;
			}
		}
	}
	r = relabel_of == id(index) ? Rect{ READOUT.x + 12, readout_top() + 38, READOUT.w - 24, 28 } : Rect{ READOUT.x + READOUT.w - 86, readout_top() + 40, 70, 24 };
	return true;
}

// typed: at most 24 characters, Backspace deletes, Enter keeps it (empty clears), Escape leaves it as it was
auto Ui::Impl::type_relabel(Ui::Key key, uint32_t codepoint) -> bool {
	Rect r;
	if (relabel_of.empty() || !relabel_rect(selected, r) || relabel_of != id(selected)) {
		relabel_of.clear();
		return false;
	}
	if (key == Ui::KeyText && codepoint >= 32 && codepoint < 127) {
		if (relabel_text.size() < 24) {
			relabel_text += static_cast<char>(codepoint);
		}
	} else if (key == Ui::KeyBackspace) {
		if (!relabel_text.empty()) {
			relabel_text.pop_back();
		}
	} else if (key == Ui::KeyEnter) {
		act({ { "do", "relabel" }, { "item", relabel_of }, { "text", relabel_text } });
		relabel_of.clear();
	} else if (key == Ui::KeyEscape) {
		relabel_of.clear();
	}
	refresh();
	return true;
}

auto Ui::Impl::type_supply(Ui::Key key, uint32_t codepoint) -> bool {
	// (Stage 151) a number typed while a supply is selected: its voltage or its current, set by a button
	Rect v, a;
	if (selected < 0 || selected >= static_cast<int>(view.items.size()) || !(supply_rects(selected, v, a) || hold_rects(selected, v, a)) || panel) {
		return false; // (Stage 278: a syringe's volume to hold its plunger at, too)
	}
	if (key == Ui::KeyText && ((codepoint >= '0' && codepoint <= '9') || (codepoint == '.' && supply_text.find('.') == std::string::npos)) && supply_text.size() < 7 &&
			allowed_text(supply_text + static_cast<char>(codepoint))) {
		supply_text += static_cast<char>(codepoint);
		return true;
	}
	if (key == Ui::KeyBackspace && !supply_text.empty()) {
		supply_text.pop_back();
		return true;
	}
	return key == Ui::KeyText;
}

auto Ui::Impl::safety_button_rect(int index, Rect &r) const -> bool {
	Rect air, light, snuff;
	if (!view.items[static_cast<size_t>(index)].safety || !collar_rect(index, air)) {
		return false;
	}
	r = Rect{ READOUT.x + 90, air.y + (spirit_rects(index, light, snuff) ? 70.0f : 30.0f), 190, 30 };
	return true;
}

auto Ui::Impl::spirit_rects(int index, Rect &light, Rect &snuff) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (Rect air; collar_rect(index, air)) { // (Stage 531) a Bunsen's, its gas on: lit at its mouth, or blown out
		light = Rect{ READOUT.x + 90, air.y + 30, 90, 30 };
		snuff = Rect{ READOUT.x + 190, air.y + 30, 90, 30 };
		return v.valve > 0.0;
	}
	if (index != selected || !v.spirit || (v.place != "bench" && v.place != "under" && v.place != "in") || draft.edit != Draft::None) { // (Stage 783: stood in a vessel, lit and capped there too)
		return false;
	}
	// (Stage 587) under its wick's slider
	Rect wick;
	const float top = valve_rect(index, wick) ? wick.y + 30 : readout_top() + 90;
	light = Rect{ READOUT.x + 16, top, 90, 30 };
	snuff = Rect{ READOUT.x + 116, top, 90, 30 };
	return true;
}

auto Ui::Impl::screw_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const glass::Vessel *g = v.kind == "vessel" && !v.glassware.empty() ? glass::find(v.glassware, v.nominal_ml) : nullptr;
	const bool nozzle = g != nullptr && g->syringe && v.on < 0 && v.tube < 0 && (v.place == "bench" || v.place == "in"); // (Stage 79) a syringe's nozzle cap
	if (index != selected || g == nullptr || !(g->screw_cap || nozzle || g->chamber) || v.burst || v.pours_into >= 0 || v.holds >= 0 || (v.place != "bench" && !nozzle) || draft.edit != Draft::None) {
		return false;
	}
	r = Rect{ READOUT.x + 116, readout_top() + 90, 140, 30 };
	return true;
}

auto Ui::Impl::pump_rect(int index, Rect &r) const -> bool { // (Stage 101) a bell jar's pump, beside its stopcock
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !v.chamber || v.burst || v.place != "bench" || draft.edit != Draft::None) {
		return false;
	}
	r = Rect{ READOUT.x + 262, readout_top() + 90, 130, 30 };
	return true;
}

auto Ui::Impl::lock_rect(int index, Rect &r) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (index != selected || !v.syringe || (v.place != "bench" && v.place != "on" && v.place != "in") || draft.edit != Draft::None) {
		return false;
	}
	r = Rect{ READOUT.x + 262, readout_top() + 90, 130, 30 };
	return true;
}

// (Stage 278, GAME_SPEC §13.18) a chosen syringe's plunger held at a typed volume, and let go: the row under its lock
auto Ui::Impl::hold_rects(int index, Rect &hold, Rect &free) const -> bool {
	Rect lock;
	if (!lock_rect(index, lock)) {
		return false;
	}
	hold = Rect{ READOUT.x + 16, readout_top() + 132, 200, 30 };
	free = Rect{ READOUT.x + 226, readout_top() + 132, 110, 30 };
	return true;
}

auto Ui::Impl::could_join() const -> bool {
	return panel && (has_chip("tube") || has_chip("attach"));
}

auto Ui::Impl::could_rest(const ItemView &a, const ItemView &b) const -> bool {
	// (Stage 437) a piece of glassware wider than the other's mouth, on the bench, on that free mouth
	const glass::Vessel *own = glass_of(a), *under = glass_of(b);
	return own != nullptr && under != nullptr && a.kind == "vessel" && !a.syringe && !own->outlet && a.place == "bench" && a.on < 0 && a.holds < 0 && b.kind == "vessel" &&
		   b.place == "bench" && b.holds < 0 && !b.syringe && !under->outlet && glass::rests_at(*own, under->mouth()) >= 0.0;
}

auto Ui::Impl::rests(const ItemView &v) -> bool {
	const glass::Vessel *own = glass_of(v);
	return v.place == "on" && v.on >= 0 && v.kind == "vessel" && own != nullptr && !own->outlet && !v.syringe;
}

auto Ui::Impl::could_stand() const -> bool {
	return chips_shown() && has_chip("stand");
}

auto Ui::Impl::offers_chips(int carried, int target) const -> bool {
	if (carried < 0 || target < 0 || carried == target) {
		return false;
	}
	const std::vector<PairAction> all = lab::actions(view.items[static_cast<size_t>(carried)], view.items[static_cast<size_t>(target)], view.instruments || lab_view.secret); // (Stage 1170: a secret bench's too)
	return std::any_of(all.begin(), all.end(), [](const PairAction &a) { return a.chip; });
}

auto Ui::Impl::could_bridge() const -> bool {
	return chips_shown() && has_chip("bridge");
}

auto Ui::Impl::tip_buttons() const -> std::vector<std::pair<std::string, Rect>> {
	std::vector<std::pair<std::string, Rect>> out;
	for (const auto &[name, r] : chips()) {
		if (name.rfind("tip:", 0) == 0) {
			out.emplace_back(name.substr(4), r);
		}
	}
	return out;
}

// (Stage 738, the user's look, inbox request 354) the chips held in space in a ring about the placed element: each as wide
// as its words, at its own angle about the element's middle, clear of it and of each other; the header (what goes into
// what, the amount typed, the slider) over it, or under it where the screen's top is near; a ring wider where they meet
constexpr float CHIP_H = 34, CHIP_GAP = 10, CHIP_CLEAR = 16, HEAD_W = 280, HEAD_H = 84, ZONE_MARGIN = 40;

auto Ui::Impl::chip_names() const -> std::vector<std::string> {
	std::vector<std::string> names;
	const int a_at = pair_from(), b_at = pair_to();
	if (a_at < 0 || b_at < 0) {
		return names;
	}
	const ItemView &a = view.items[static_cast<size_t>(a_at)], &b = view.items[static_cast<size_t>(b_at)];
	if (b.kind == "water_tap") { // (Stage 1930; the user, 2027-01-02: "the same pouring bars as always for the vessel, not a new type of menu") its sink: the bars alone
		return names;
	}
	// (Stage 256) nothing liquid in it, and the step asks for a pour: the hand tips it over the other, nothing comes
	if (!(a.liquid_ml > 0.0) && lab::pours_into(a, b) && tutorial) {
		for (const char *n : { "pour", "gentle" }) {
			if (asks_click(std::string("panel:") + n)) {
				names.emplace_back(n);
			}
		}
	}
	for (const PairAction &x : lab::actions(a, b, view.instruments || lab_view.secret)) {
		if (x.chip && !(x.name == "invert" && guided() && !asks_click("panel:invert"))) {
			names.push_back(x.name);
		}
	}
	names.emplace_back("cancel");
	return names;
}

auto Ui::Impl::chip_words(const std::string &name) const -> std::string {
	const int a_at = pair_from(), b_at = pair_to();
	if (a_at < 0 || b_at < 0) {
		return name;
	}
	const ItemView &source = view.items[static_cast<size_t>(a_at)];
	const std::optional<double> asked = typed();
	if (name == "pour") {
		return !panel || (pour_fraction >= 1.0 && !asked) ? "pour it all (hold: by hand)" : "pour";
	}
	if (name == "gentle") {
		return "pour gently";
	}
	if (name.rfind("tip:", 0) == 0) {
		const std::string species = name.substr(4);
		const std::optional<double> g = amount_in_ml() ? std::nullopt : asked;
		const std::string what = species == "solid" && view.instruments ? "the solid" : "the " + species;
		return g ? text_of("tip %g g of ", *g) + what : "tip in " + what;
	}
	if (name == "cancel") {
		return "cancel";
	}
	for (const PairAction &a : lab::actions(source, view.items[static_cast<size_t>(b_at)], view.instruments || lab_view.secret)) {
		if (a.name == name) {
			return a.label;
		}
	}
	return name;
}

auto Ui::Impl::chip_ring() const -> ChipRing {
	ChipRing ring;
	const int b_at = pair_to();
	const std::vector<std::string> names = chip_names();
	if (b_at < 0 || names.empty()) {
		return ring;
	}
	// the element as a press takes it (item_at: its rectangle and what is drawn of it, with its margin and its 24 px), on
	// the screen (the chips are drawn over the view, zoomed or not), so a press on it never meets them
	const ItemView &b = view.items[static_cast<size_t>(b_at)];
	const Rect body = rect(b_at), seen = drawn(b_at);
	const Rect least = at_least(body);
	const float m = is_part_kind(b.kind) ? 6.0f : 6.0f * px_scale();
	const float l = std::min({ body.x - m, seen.x - m, least.x }), t = std::min({ body.y - m, seen.y - m, least.y });
	const float rr = std::max({ body.x + body.w + m, seen.x + seen.w + m, least.x + least.w }), bb = std::max({ body.y + body.h + m, seen.y + seen.h + m, least.y + least.h });
	const Rect r = on_screen(Rect{ l, t, rr - l, bb - t });
	std::vector<std::pair<std::string, float>> chips;
	for (const std::string &name : names) {
		chips.emplace_back(name, std::clamp(8.4f * static_cast<float>(chip_words(name).size()) + 28.0f, 96.0f, 300.0f));
	}
	return ring_about(r, chips, HEAD_W, HEAD_H);
}

// (Stage 1246) the ring about anything on the screen: its chips by name and width, its header where head_h is over 0
auto Ui::Impl::ring_about(const Rect &r, const std::vector<std::pair<std::string, float>> &chips, float head_w, float head_h) const -> ChipRing {
	ChipRing ring;
	ring.target = r;
	const bool headed = head_h > 0.0f;
	const float cx = r.cx(), cy = r.cy();
	// the header over it (under it where the screen's top is near), the ring's open side; the chips about the rest of
	// it. Where the screen's foot is near (an element on the bench, the view whole) none goes under it: the header at
	// the top of an arc over it, the chips down its two sides
	const bool low = VIEWED.y + VIEWED.h - (r.y + r.h) < CHIP_CLEAR + CHIP_H + 16.0f;
	const bool above = low || r.y - CHIP_CLEAR - head_h >= VIEWED.y + 8;
	constexpr double HALF_TURN = 3.14159265358979323846;
	const size_t n = chips.size(), head_k = low && headed ? (n + 1) / 2 : n; // (the header's place among them, low; else apart)
	struct Item { float w, h; double a; };
	std::vector<Item> items;
	for (size_t k = 0; k < n; ++k) {
		const float w = chips[k].second;
		double a = 0.0;
		if (low) { // (from its left round over it to its right, the header's turn the middle one)
			const size_t j = k < head_k ? k : k + 1;
			a = HALF_TURN + HALF_TURN * (static_cast<double>(j) + 0.5) / static_cast<double>(n + (headed ? 1 : 0));
		} else { // (from the arc's one end to its other, clockwise on the screen, over 300 degrees about its foot, or its top)
			constexpr double ARC = 300.0 * HALF_TURN / 180.0;
			const double middle = above ? HALF_TURN / 2 : -HALF_TURN / 2;
			a = middle + ARC / 2 - ARC * (static_cast<double>(k) + 0.5) / static_cast<double>(n);
		}
		items.push_back({ w, CHIP_H, a });
	}
	const auto place = [&](const Item &it, float rx, float ry) {
		const float ca = static_cast<float>(chem::portable::cos(it.a)), sa = static_cast<float>(chem::portable::sin(it.a));
		const float x = cx + (rx + it.w / 2) * ca - it.w / 2, y = cy + (ry + it.h / 2) * sa - it.h / 2;
		return Rect{ std::clamp(x, VIEWED.x + 8, VIEWED.x + VIEWED.w - 8 - it.w), std::clamp(y, VIEWED.y + 8, VIEWED.y + VIEWED.h - 8 - it.h), it.w, it.h };
	};
	const Item head_item{ head_w, head_h, HALF_TURN + HALF_TURN * (static_cast<double>(head_k) + 0.5) / static_cast<double>(n + 1) };
	for (float grow = 0.0f; grow <= 400.0f; grow += 12.0f) {
		ring.chips.clear();
		const float rx = r.w / 2 + CHIP_CLEAR + grow, ry = r.h / 2 + CHIP_CLEAR + grow;
		for (size_t k = 0; k < n; ++k) {
			ring.chips.emplace_back(chips[k].first, place(items[k], rx, ry));
		}
		ring.head = !headed ? Rect{ cx, cy, 0.0f, 0.0f }
				: low ? place(head_item, rx, ry)
				: Rect{ std::clamp(cx - head_w / 2, VIEWED.x + 8, VIEWED.x + VIEWED.w - 8 - head_w), above ? r.y - CHIP_CLEAR - head_h : std::min(r.y + r.h + CHIP_CLEAR, VIEWED.y + VIEWED.h - 8 - head_h), head_w, head_h };
		const auto meet = [](const Rect &p, const Rect &q) {
			return p.x < q.x + q.w + CHIP_GAP && q.x < p.x + p.w + CHIP_GAP && p.y < q.y + q.h + CHIP_GAP && q.y < p.y + p.h + CHIP_GAP;
		};
		bool clear = !headed || !meet(ring.head, r);
		for (size_t p = 0; p < n && clear; ++p) {
			clear = (!headed || !meet(ring.chips[p].second, ring.head)) && !(r.x < ring.chips[p].second.x + ring.chips[p].second.w && ring.chips[p].second.x < r.x + r.w && r.y < ring.chips[p].second.y + ring.chips[p].second.h && ring.chips[p].second.y < r.y + r.h);
			for (size_t q = p + 1; q < n && clear; ++q) {
				clear = !meet(ring.chips[p].second, ring.chips[q].second);
			}
		}
		if (clear) {
			break;
		}
	}
	// the zone they are held in while the pointer is anywhere in it: the element, its ring, its header and the ways
	// between them, with a margin
	float zl = std::min(r.x, ring.head.x), zt = std::min(r.y, ring.head.y), zr = std::max(r.x + r.w, ring.head.x + ring.head.w), zb = std::max(r.y + r.h, ring.head.y + ring.head.h);
	for (const auto &[name, c] : ring.chips) {
		zl = std::min(zl, c.x), zt = std::min(zt, c.y), zr = std::max(zr, c.x + c.w), zb = std::max(zb, c.y + c.h);
	}
	ring.zone = Rect{ zl - ZONE_MARGIN, zt - ZONE_MARGIN, zr - zl + 2 * ZONE_MARGIN, zb - zt + 2 * ZONE_MARGIN };
	return ring;
}

auto Ui::Impl::chips() const -> std::vector<std::pair<std::string, Rect>> {
	return chip_ring().chips;
}

auto Ui::Impl::chip_rect(std::string_view name) const -> Rect {
	for (const auto &[n, r] : chips()) {
		if (n == name) {
			return r;
		}
	}
	return Rect{ 0, 0, 0, 0 };
}

// what the chips cover: their header, and each of them (not the element they ring, nor the ways between)
auto Ui::Impl::chip_at(float x, float y) const -> bool {
	const ChipRing ring = chip_ring();
	if (ring.head.has(x, y) && (!faint_bars() || press_by_keys())) { // (Stage 1745: the card is not drawn while the pair stands: a pointer's press there is the pair's; a key's press on the slider pins the choices, as on main)
		return true;
	}
	for (const auto &[n, r] : ring.chips) {
		if (r.has(x, y)) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::faint_rect() const -> Rect {
	const std::optional<Bar> bar = faint_bar();
	if (!bar) {
		return Rect{ 0, 0, 0, 0 };
	}
	constexpr float PAD = 8.0f;
	return Rect{ bar->left - BAR_WRITE - PAD, bar->top() - PAD, BAR_WRITE + BAR_FULL + RAIL_PAD + 2 * PAD, bar->px + 2 * PAD };
}

// (Stage 1745, Judge 2026-12-29) the pair's rectangle reaching down to main's zone where there is a gap between them (not a box round both)
auto Ui::Impl::pair_zone() const -> Rect {
	const Rect pair = faint_rect();
	if (!(pair.w > 0.0f)) {
		return pair;
	}
	const Rect zone = chip_ring().zone;
	const float foot = std::max(pair.y + pair.h, std::min(zone.y + 1.0f, pair.y + pair.h + 4000.0f));
	return Rect{ pair.x, pair.y, pair.w, foot > pair.y + pair.h && zone.y > pair.y ? foot - pair.y : pair.h };
}

// the hover is held anywhere in main's zone, and (Stage 1745) in the pair's rectangle: the union of the two
auto Ui::Impl::panel_rect() const -> Rect {
	return chip_ring().zone;
}

auto Ui::Impl::zone_has(float x, float y) const -> bool {
	return panel_rect().has(x, y) || pair_zone().has(x, y);
}

auto Ui::Impl::pour_slider() const -> Rect {
	const Rect p = chip_ring().head;
	return Rect{ p.x + 12, p.y + 60, p.w - 24, 16 };
}

auto Ui::Impl::chips_hover(float sx, float sy, float x, float y) -> void {
	if (!pouring) {
		chip_from_ml = -1.0; // (its count gone with its pour)
	}
	if (panel) {
		chips_shut = to; // (closed: not shown again over the same element until the pointer has left it)
	}
	if (panel || !carrying || drag < 0 || pouring || !chip_held.empty() || guided()) {
		// (a guided step's gestures are its card's: the right button pins the chips, Stage 691)
		hover_to = panel || !chip_held.empty() ? hover_to : -1;
		hover_at = hover_to < 0 ? -1 : hover_at;
		chips_shut = carrying ? chips_shut : -1;
		return;
	}
	if (hover_to >= 0 && zone_has(sx, sy)) {
		return; // (Stage 738, the user's look) anywhere in their zone, on the way to a chip too: held where they are
	}
	const int on = on_tables(sx, sy) ? -1 : item_at(x, y, drag, true); // (Stage 1712: resting on the tables' panel is on nothing under it)
	const int tap = on < 0 && !on_tables(sx, sy) ? sink_under(x, y) : -1; // (Stage 1930) over a tap's sink: the pair of bars, as over a vessel it pours into
	const int t = tap >= 0 ? tap : on;
	chips_shut = t == chips_shut ? chips_shut : -1;
	bool any = false;
	if (t >= 0 && t != drag && t != chips_shut) {
		any = tap >= 0 || offers_chips(drag, t);
	}
	// shown once the hand has rested on it (CHIPS_REST_S): passed over on the way to another, none (they stood over the
	// next element, and its press was theirs)
	if (!any) {
		hover_to = hover_at = -1;
	} else if (t != hover_at) {
		hover_to = -1;
		hover_at = t;
		hover_since = clock;
	}
}

auto Ui::Impl::chips_rest_frame() -> void {
	if (hover_at >= 0 && hover_to < 0 && !panel && carrying && clock - hover_since >= CHIPS_REST_S) {
		hover_to = hover_at;
		if (!pouring) { // (a pour under way keeps the pair where the press put it)
			bar_x = sx(px); // (Stage 1745: where the faint pair stands, and the press keeps it: the pointer's place at the rest)
			bar_y = sy(py);
			rest_x = ptr_x;
			rest_y = ptr_y;
			pour_layers = false; // (Stage 1757: a new pair begins on the mL side, then the pointer's own: no side kept from an earlier pour, so a replay seeked past a checkpoint reads what a straight one did)
			faint_follow();
		}
	}
	// (Stage 1745) the cup stays over its target while the pointer is on the pair's rectangle, eased (SM1) there and back to the hand
	const double dt = std::clamp(a11y_clock - hold_at, 0.0, 0.1);
	hold_at = a11y_clock;
	const bool on = faint_bars() && faint_rect().has(pointer_screen_x, pointer_screen_y);
	// (a pour that began from the pair lets the cup ease back to the hand: the aim reads the pointer itself)
	const float want_x = on ? rest_x - ptr_x : 0.0f, want_y = on ? rest_y - ptr_y : 0.0f;
	const float k = static_cast<float>(std::min(1.0, dt / 0.15));
	const float was_x = hold_ox, was_y = hold_oy;
	hold_ox += (want_x - hold_ox) * k;
	hold_oy += (want_y - hold_oy) * k;
	if (std::fabs(want_x - hold_ox) < 0.05f && std::fabs(want_y - hold_oy) < 0.05f) {
		hold_ox = want_x;
		hold_oy = want_y;
	}
	px += hold_ox - was_x;
	py += hold_oy - was_y;
}

auto Ui::Impl::pin_chips() -> void {
	// as the right button pins them (Stage 691), the amount all of it: a click does all of it at once (q210 2A)
	panel = true;
	hand_held = true; // (Stage 647: held there while the chips ask)
	held_x = px;
	held_y = py;
	held_since = clock;
	from = drag;
	to = hover_to;
	pour_fraction = 1.0;
	amount.clear();
	hover_to = -1;
}

// (Stage 1745) a bar's press begins: everything bar_follow reads of it is set here together, for a pour's press and a tap's fill alike:
// the press's own height (the pointer's, never the cup's, which eases off its hold, nor where a faint pair stood), no aim armed, still for no time
auto Ui::Impl::begin_bar_press() -> void {
	bar_press_y = pointer_screen_y;
	bar_still_s = 0.0;
	bar_armed = false;
	bar_aim_held = false; // (Stage 1693)
}

auto Ui::Impl::chips_press(float, float) -> bool {
	// the screen's point: a press in the room comes in the room's layout, which may fall on the chips' screen rectangle
	const float x = pointer_screen_x, y = pointer_screen_y;
	if (!hovering_chips() || !chip_at(x, y)) {
		return false; // (a press on the element itself, in the ring: its drop, as before)
	}
	std::string on;
	bool held = false;
	const std::vector<PairAction> acts = lab::actions(view.items[static_cast<size_t>(drag)], view.items[static_cast<size_t>(hover_to)], view.instruments || lab_view.secret);
	for (const auto &[name, r] : chips()) {
		if (r.has(x, y)) {
			on = name;
			for (const PairAction &a : acts) {
				held = held || (a.name == name && a.held && name.rfind("tip:", 0) != 0); // (a held tip at a rate: a later stage's)
			}
		}
	}
	if (guided() && !guided_drop(drag, hover_to, x, y)) {
		return true;
	}
	pin_chips();
	if (held && !guided()) {
		chip_held = on; // its let-go a click; held, a hand's pour
		chip_since = clock;
		return true;
	}
	press(x, y); // the pinned chips' own press
	return true;
}

auto Ui::Impl::chip_let_go() -> void {
	if (chip_held.empty()) {
		return;
	}
	const Rect r = chip_rect(chip_held);
	chip_held.clear();
	if (panel && r.w > 0.0f) {
		press_at_chip(r); // let go in time: a click, all of it at once
	}
}

// (Stage 1712) press() reads the pointer's last place (screen_px, pointer_screen_x ...) in its checks (the tables' panel, names, labels, knobs, the chips):
// a synthetic press on a chip puts the pointer's place on the chip's centre, the screen's and the bench's, and puts it back, so a pointer resting on
// the open panel (a density being read) neither takes the press nor is moved by it
auto Ui::Impl::press_at_chip(const Rect &chip) -> void {
	const float sx = screen_px, sy = screen_py, ox = pointer_screen_x, oy = pointer_screen_y, bx = px, by = py;
	screen_px = pointer_screen_x = px = chip.cx();
	screen_py = pointer_screen_y = py = chip.cy();
	press(chip.cx(), chip.cy());
	screen_px = sx;
	screen_py = sy;
	pointer_screen_x = ox;
	pointer_screen_y = oy;
	px = bx;
	py = by;
}

auto Ui::Impl::chip_hold_frame() -> void {
	if (chip_held.empty() || !panel || !down || clock - chip_since < CHIP_HOLD_S) {
		return;
	}
	// held: a hand's pour into the placed element, as the left button pours over it (Stage 27), counted as it goes
	const int target = to;
	chip_held.clear();
	panel = false;
	const float mine = drawn(drag).cx(), its = rect(target).cx();
	if (act({ { "do", "hold" }, { "item", id(drag) }, { "over", id(target) } })) {
		frozen_scale.clear(); // (Stage 1678)
		pouring = true;
		pour_over = target;
		pour_side = its < mine ? -1 : 1;
		tilt = eased = 0.0;
		chip_from_ml = view.items[static_cast<size_t>(drag)].liquid_ml;
	}
}

auto Ui::Impl::sink_under(float x, float y) const -> int {
	if (drag < 0 || drag >= static_cast<int>(view.items.size()) || carrying_group() || guided()) {
		return -1; // (a tutorial's step stands it there)
	}
	const ItemView &v = view.items[static_cast<size_t>(drag)];
	const glass::Vessel *g = glass_of(v);
	if (v.kind != "vessel" || drag >= supply_base || (v.place != "bench" && v.place != "outbox") || g == nullptr || g->outlet || !(v.held_ml() > 0.0)) {
		return -1;
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &t = view.items[static_cast<size_t>(i)];
		if (t.kind != "water_tap" || t.place != "bench" || !visible(i)) {
			continue;
		}
		const Rect hangs = rect(i), rim = tap_sink(hangs);
		if (x >= rim.x && x <= rim.x + rim.w && y >= hangs.y + hangs.h && y <= rim.y + rim.h + square()) {
			return i;
		}
	}
	return -1;
}

// (Stage 1930) what a pour's target is called: a water tap's is its sink
auto Ui::Impl::poured_name(int target, const std::string &otherwise) const -> std::string {
	return view.items[static_cast<size_t>(target)].kind == "water_tap" ? "the sink" : otherwise;
}

auto Ui::Impl::sink_hold_frame() -> void {
	if (sink_press < 0 || !down || !putting_down || !carrying || pouring) {
		sink_press = -1;
		return;
	}
	if (clock - sink_since < SINK_HOLD_S) {
		return;
	}
	const int tap = std::exchange(sink_press, -1);
	if (sink_under(px, py) == tap && begin_sink_pour(tap)) {
		putting_down = false;
	}
}

// (Stage 1930) the one pour's hand and bars, its target a tap's sink; the faint pair, where it stands, kept in its place, as over a vessel
auto Ui::Impl::begin_sink_pour(int tap) -> bool {
	faint_aim_y = -1.0f;
	faint_kept = faint_bars() && !press_by_keys();
	const std::optional<Bar> on_bars = faint_bar();
	const bool at_height = on_bars && pair_takes(screen_px, screen_py) && screen_py < on_bars->foot;
	if (!begin_pour(tap)) {
		faint_kept = false;
		return false;
	}
	if (at_height) {
		faint_aim_y = screen_py;
	}
	return true;
}

auto Ui::Impl::poured_at(int carried, int target) const -> Rect {
	const Rect r = rect(target);
	if (view.items[static_cast<size_t>(target)].kind != "water_tap") {
		return r;
	}
	float w = 0, h = 0;
	size_of(view.items[static_cast<size_t>(carried)], w, h);
	Rect rim = tap_sink(r);
	rim.y -= h; // (its lip its own height over the sink: turned, no part of it is under the bench)
	return rim;
}

auto Ui::Impl::type_amount(Ui::Key key, uint32_t codepoint) -> void {
	if (from >= 0 && (view.items[static_cast<size_t>(from)].kind == "burner" || has_chip("drop"))) { // (Stage 783: no amount to type; Stage 1664: nor for a dropper's drops)
		panel = key != Ui::KeyEscape;
		return;
	}
	if (key == Ui::KeyText && ((codepoint >= '0' && codepoint <= '9') || (codepoint == '.' && amount.find('.') == std::string::npos)) && amount.size() < 9 &&
			allowed_text(amount + static_cast<char>(codepoint))) {
		amount += static_cast<char>(codepoint);
		if (const std::optional<double> v = typed(); v && amount_in_ml()) {
			pour_fraction = std::clamp(*v / view.items[static_cast<size_t>(from)].liquid_ml, 0.02, 1.0);
		}
	} else if (key == Ui::KeyBackspace && !amount.empty()) {
		amount.pop_back();
	} else if (key == Ui::KeyEscape) {
		panel = false; // still in hand
	} else if (key == Ui::KeyEnter && typed()) {
		if (amount_in_ml()) {
			press_at_chip(pour_button());
		} else if (const auto tips = tip_buttons(); !tips.empty()) {
			press_at_chip(tips.front().second);
		}
	}
}

auto Ui::Impl::act(const json &command) -> bool {
	std::string why;
	const std::string text = command.dump();
	const bool tried = clearing;
	if (clearing && !clears(text)) { // (Stage 689) not asked for, and it clears nothing: refused, nothing changed
		return not_now();
	}
	const bool ok = lab->command(text, why);
	if (ok) {
		cleared = cleared || tried;
		clearing = false;
		if (commands_seen) {
			commands_seen->insert(command.value("do", "")); // (Stage 1438)
		}
		if (command.value("do", "") == "take") {
			last_take = text;
		}
	} else {
		keep_refusal(command);
	}
	return acted(ok, why);
}

// (Stage 1559, GAME_SPEC §13.24 "A marked place on the bench") the lab keeps what is in the person's hand: what the
// screen carries is lifted, what it no longer carries set down, however the carry ended (put down, put back, stowed,
// a fresh start). Said to the lab, not through act: a hand is no gesture of its own, and says nothing.
auto Ui::Impl::tell_hand() -> void {
	// (not while a bench is authored, whose time stands and whose moves are its file's; nor while a command runs beside the
	// frames, which the lab is busy with: told when it is done, as the hand is then)
	if (!lab || shown_scene || author.on || beside_running()) {
		return;
	}
	// what is carried, picked up by a click or dragged with the button held: the item in hand, and with it every item of a
	// selection carried by it (§13.1)
	// (Stage 1803) and while the PANEL is asking about what the hand just let go of over a vessel, the hand still holds
	// it (Stage 647): told it was set down, the lab puts it back on its own square -- the one it was lifted from, since
	// the screen moves it only when it is let go on the bench -- and the picture flashes it there for a frame before the
	// chips' answer stands it in or pours it. That flash is an SM1 row of its own (charles 6, the syringe let down into
	// its bath). The chips answered or shut, the hand lets go as before.
	const bool carried = (carrying || moved || (hand_held && panel)) && !marquee && drag >= 0 && drag < static_cast<int>(view.items.size());
	if (carried && !hand_carry_on) {
		hand_refused.clear(); // (a new carry: what was refused in the last may be asked once again)
	}
	bool told = false;
	for (size_t k = 0; k < view.items.size(); ++k) {
		const ItemView &v = view.items[k];
		const int i = static_cast<int>(k);
		const bool in = carried && (i == drag || (carrying_group_of(drag) && chosen(i)));
		// (a part, a mark or a clamped thing is no thing a hand lifts: never asked; and a hand command the lab refused is not
		// asked again until a new carry begins, so a refusal is one journal line, not one a frame)
		// (Stage 1803) a vessel STANDING IN another is a thing the hand lifts too: the lab takes it out of the bath, the
		// rack or the clamp's vessel and holds it as any other (the user, 2026-12-31). Anything else the lab refuses, and
		// the refusal is remembered for this carry.
		// It is told when the hand is CLEAR OF THE MOUTH of what it stood in -- `lifted`, the screen's own "clear of
		// where it stood, it is the hand's" (Stage 557), which for a thing standing in a vessel is the rise over its
		// mouth (Stage 646). Told at the press instead, the lab had it out of the bath while the picture still showed it
		// in: the flask never rose out, and the bath's level fell 2.94 cm in one frame of the 2.94 it falls in all
		// (smooth_screen, Stage 646). Stage 646's own rise does the gliding, as it was built to; the hand takes it at
		// the end of that rise, and from then on it pours and rigs like any other thing in a hand.
		const bool a_hand_lifts = v.place == "bench" || (v.place == "in" && v.kind == "vessel" && lifted);
		if (v.in_hand != in && (!in || (a_hand_lifts && !v.clamped && !is_part_kind(v.kind))) && v.kind != "mark" && !hand_refused.contains(v.id)) {
			std::string why;
			json hand_says = { { "do", in ? "lift" : "set_down" }, { "item", v.id } };
			if (in && running() && !puzzle_shown()) { // (strict or free; a puzzle's own steps are no lesson)
				hand_says["led"] = true; // (Stage 1883) the lesson's own lift is not told off
			}
			if (lab->command(hand_says.dump(), why)) {
				told = true;
			} else {
				hand_refused.insert(v.id);
			}
		}
	}
	hand_carry_on = carried;
	if (told) {
		refresh();
		follow(); // (Stage 1803) a place is given up at the let-go, so a step that waits for it is read here, as after any command
	}
}

auto Ui::Impl::acted(bool ok, const std::string &why) -> bool {
	// (Stage 300, §13.20) a pair's: the gesture goes on as the lab drawn took it; each lab's refusal said on its own screen
	const std::optional<Reason> ideal = lab->ideal() != nullptr ? lab->ideal_refusal() : std::nullopt;
	const std::string real_says = ok ? std::string() : why, ideal_says = ideal ? say_of(*ideal) : std::string();
	const bool shown_ideal = showing_ideal();
	refresh(); // (Stage 301: a pair made, or ended, by it: its faces)
	message = ideal_shown ? ideal_says : real_says;
	// (Stage 1028, Playtest: a vessel set on the square a burner stands on: "\"burner\" stands there", and no more) a
	// burner in the way says how a vessel is heated
	if (!ok && message.size() > 13 && message.compare(message.size() - 13, 13, " stands there") == 0) {
		const std::string named = message.substr(1, message.size() - 15); // ("\"<name>\" stands there")
		for (const ItemView &b : view.items) {
			if (b.kind == "burner" && b.id == named) {
				message += ". " + HEAT_HOW;
				break;
			}
		}
	}
	if (!ok) {
		said_back(); // (Stage 1409)
	} else if (dropping == 0) {
		put_down.reset(); // (a put-down the lab took: nothing to say of it; within the drop, a step of it, as the lab taking it off what it stood on)
	}
	if (faced) {
		other_face.message = ideal_shown ? real_says : ideal_says;
	}
	if (cleared && ok && running()) { // (Stage 689) taken, and the step said again
		message = "Out of the way, as the lab asked. " + asks_still();
	}
	return shown_ideal ? !ideal : ok;
}

auto Ui::Impl::settle_fresh() -> void {
	if (fresh_copy.empty()) {
		return;
	}
	const int at = item_index(fresh_copy);
	if (at >= 0 && at == drag) {
		return; // still in hand
	}
	const std::string &place = at >= 0 ? view.items[static_cast<size_t>(at)].place : std::string();
	const bool stays = place == "bench" || place == "on" || place == "under" || place == "in" || (place == "outbox" && fresh_dropped_in_storage);
	if (!stays) {
		const std::string refused = message;
		if (fresh_undo) { // (Stage 188: the lab as it was, copied)
			lab.place(std::move(fresh_undo), "rollback"); // (Stage 186: why, for a journal)
			drag = -1;
			carrying = false;
			refresh();
			choose_only(-1);
		}
		message = refused;
	}
	fresh_copy.clear();
	fresh_undo.reset();
	fresh_dropped_in_storage = false;
}

auto Ui::Impl::supply_name(const std::string &id) -> const char * {
	std::string &name = supply_names[id];
	if (name.empty()) {
		name = "supply:" + id;
	}
	return name.c_str();
}

auto Ui::Impl::ids_now() const -> std::vector<std::string> {
	std::vector<std::string> out;
	for (int i = 0; i < supply_base; ++i) {
		out.push_back(view.items[static_cast<size_t>(i)].id);
	}
	return out;
}

auto Ui::Impl::newest(const std::vector<std::string> &before) const -> int {
	for (int i = 0; i < supply_base; ++i) {
		if (std::find(before.begin(), before.end(), view.items[static_cast<size_t>(i)].id) == before.end()) {
			return i;
		}
	}
	return supply_base - 1;
}

auto Ui::Impl::choose_only(int index) -> void {
	group.clear();
	if (index >= 0) {
		group.push_back(index);
	}
	selected = index;
}

auto Ui::Impl::toggle(int index) -> void {
	const auto at = std::find(group.begin(), group.end(), index);
	if (at != group.end()) {
		group.erase(at);
	} else {
		group.push_back(index);
	}
	selected = group.empty() ? -1 : group.back();
}

auto Ui::Impl::own_place(int index, float x, float y) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (v.place != "bench") {
		return rect(index).has(x, y);
	}
	// (Stage 1803) what is raised over its squares, on a tripod or a pan, is on its own place where it is seen there again:
	// by the square under the pointer a beaker clicked up and down went two squares up, and off its burner
	if (lift_of(index) > STAND) {
		// (and let go over what bears it, a balance's body, it is back on it; not over its burner: a cup held to a flame is a gesture
		// of its own, a flame test or "it is not lit", Stage 1374)
		for (const ItemView &stand : view.items) {
			if (stand.under == index && stand.kind != "burner" && rect(static_cast<int>(&stand - view.items.data())).has(x, y)) {
				return true;
			}
		}
		const Rect own = rect(index);
		return BENCH.has(x, y) && std::fabs(x - grab_x - own.x) < 0.5f * square() && std::fabs(y - grab_y - own.y) < 0.5f * square();
	}
	// (Stage 557) back where it was taken, it is seen as it was there: at an instrument's middle, by the same shift
	const int col = std::clamp(static_cast<int>((x - anchor_shift - BENCH.x) / square()) - anchor_c, 0, std::max(0, view.cols - v.w));
	const int row = std::clamp(static_cast<int>((y - BENCH.y) / square()) - anchor_r, 0, std::max(0, view.rows - v.h));
	if (!BENCH.has(x, y) || col != v.col || row != v.row) {
		return false;
	}
	// (Stage 1612) over a mark's tape it does not stand on, its own place is not where it goes: let go there, it is
	// snapped onto the mark (snap_to_mark), as anything let go on a tape is
	int at_col = col, at_row = row;
	snap_to_mark(x, y, v, at_col, at_row);
	return at_col == v.col && at_row == v.row;
}

auto Ui::Impl::take_marquee() -> void {
	const Rect m = marquee_rect();
	if (!(mods & Ui::ModAny)) {
		choose_only(-1);
	}
	for (int i = 0; i < static_cast<int>(view.items.size()); ++i) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (v.place != "bench" || v.kind == "tray" || v.kind == "mark" || v.col < 0 || chosen(i)) { // (Stage 1559: a mark is the bench's, never taken)
			continue;
		}
		const Rect f = foot(v);
		if (f.x < m.x + m.w && m.x < f.x + f.w && f.y < m.y + m.h && m.y < f.y + f.h) {
			group.push_back(i);
			selected = i;
		}
	}
}

auto Ui::Impl::circuit_panel() const -> Rect {
	const int k = opened_index();
	const Part &c = view.items[static_cast<size_t>(k < 0 ? 0 : k)].part;
	const float w = static_cast<float>(std::max(c.inner_w, 8)) * 40 + 40, h = static_cast<float>(std::max(c.inner_h, 4)) * 40 + 100;
	if (w <= OUTBOX.w && h <= OUTBOX.h) {
		// over the outbox: the bench stays in sight, to wire out to; (Stage 679) in its own space, shown beside the cabinet
		return Rect{ 4 * PANEL_SPACE + LEFT_OPEN + CABINET.w + BOOKNOTE_GAP, OUTBOX.y, w, h };
	}
	return Rect{ std::clamp(BENCH.cx() - w / 2, BENCH.x, BENCH.x + BENCH.w - w), BENCH.y + BENCH.h - h, w, h };
}

auto Ui::Impl::circuit_grid() const -> Rect {
	const Rect p = circuit_panel();
	const int k = opened_index();
	const Part &c = view.items[static_cast<size_t>(k < 0 ? 0 : k)].part;
	return Rect{ p.x + 20, p.y + 70, static_cast<float>(c.inner_w) * 40, static_cast<float>(c.inner_h) * 40 };
}

auto Ui::Impl::visible(int index) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (v.place == "trash") {
		return index == trash_top();
	}
	return v.place != "circuit" || (!opened.empty() && v.part.in == opened);
}

auto Ui::Impl::shown_as(int index) const -> int {
	while (index >= 0 && !visible(index)) {
		index = item_index(view.items[static_cast<size_t>(index)].part.in);
	}
	return index;
}

auto Ui::Impl::holds(const std::string &circuit, const std::string &part_id) const -> bool {
	for (int i = item_index(part_id); i >= 0;) {
		const std::string &in = view.items[static_cast<size_t>(i)].part.in;
		if (in == circuit) {
			return true;
		}
		i = in.empty() ? -1 : item_index(in);
	}
	return false;
}

auto Ui::Impl::circuit_out(const std::string &circuit) const -> bool {
	const auto lit = [&](const std::string &source) {
		const int i = item_index(source);
		return i >= 0 && holds(circuit, source) && view.items[static_cast<size_t>(i)].part.out;
	};
	for (const Wire &w : view.wires) {
		if (lit(w.from) && !holds(circuit, w.to)) {
			return true;
		}
	}
	for (const Rig &r : view.rigs) {
		if (lit(r.from) && !holds(circuit, r.item)) {
			return true;
		}
	}
	return false;
}

auto Ui::Impl::circuit_parts() const -> std::vector<std::string> {
	std::vector<std::string> out;
	for (const int i : group) {
		const ItemView &v = view.items[static_cast<size_t>(i)];
		if (is_part_kind(v.kind) && v.place == "bench") {
			out.push_back(v.id);
		}
	}
	return out;
}

auto Ui::Impl::inner_square(float x, float y, int &col, int &row) const -> bool {
	const Rect g = circuit_grid();
	if (opened.empty() || !g.has(x, y)) {
		return false;
	}
	col = static_cast<int>((x - g.x) / 40);
	row = static_cast<int>((y - g.y) / 40);
	return true;
}

auto Ui::Impl::lip_in(int index, int side, float &lip_x, float &lip_y, float &tip_x, float &tip_y) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
	if (g == nullptr) {
		return false;
	}
	float w = 0, h = 0;
	size_of(v, w, h);
	const double px_per_cm = w / (2.0 * g->widest());
	const contents::Lip lip = contents::lip_of(*g, side);
	lip_x = static_cast<float>(w / 2.0 + lip.lip_x * px_per_cm);
	lip_y = static_cast<float>(h - lip.lip_y * px_per_cm);
	tip_x = static_cast<float>(w / 2.0 + lip.tip_x * px_per_cm);
	tip_y = static_cast<float>(h - lip.tip_y * px_per_cm);
	return true;
}

auto Ui::Impl::side_of(int index) const -> int {
	if (index == drag && pouring) {
		return pour_side;
	}
	const ItemView &v = view.items[static_cast<size_t>(index)];
	return v.pours_into >= 0 && rect(v.pours_into).cx() < rect(index).cx() ? -1 : 1;
}

auto Ui::Impl::turned(int index, const Rect &r, float &angle, float &pivot_x, float &pivot_y) const -> bool {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	float lx = 0, ly = 0, tx = 0, ty = 0;
	if (v.pours_into < 0 || v.inverted || !(v.turn > 0.0) || !lip_in(index, side_of(index), lx, ly, tx, ty)) {
		return false;
	}
	angle = static_cast<float>(side_of(index) * v.turn);
	pivot_x = r.x + tx;
	pivot_y = r.y + ty;
	return true;
}

auto Ui::Impl::turn_drawn(int index, const Rect &r, float &angle, float &pivot_x, float &pivot_y, int &side) const -> bool {
	const bool is = turned(index, r, angle, pivot_x, pivot_y);
	side = side_of(index);
	const auto at = index < supply_base && index != drag ? landings.find(id(index)) : landings.end();
	if (at == landings.end() || (at->second.turn == 0.0 && !is)) {
		return is;
	}
	const double u = std::clamp((clock - at->second.since) / at->second.hand_s, 0.0, 1.0), e = u * u * (3.0 - 2.0 * u);
	const double now = at->second.turn + ((is ? static_cast<double>(angle) : 0.0) - at->second.turn) * e;
	float lx = 0, ly = 0, tx = 0, ty = 0;
	side = now < 0.0 ? -1 : 1;
	if (std::fabs(now) < 1.0e-4 || !lip_in(index, side, lx, ly, tx, ty)) {
		return false;
	}
	angle = static_cast<float>(now);
	pivot_x = r.x + tx;
	pivot_y = r.y + ty;
	return true;
}

auto Ui::Impl::breaks_of(const ItemView &v, double across_cm, double cm_s) -> double {
	if (!(v.capillary_cm > 0.0)) {
		return 0.0;
	}
	const double tension = 1000.0 * chem::STANDARD_GRAVITY * v.capillary_cm * v.capillary_cm * 1.0e-4;
	return drops::breaks_cm(drops::Liquid{ tension, 1000.0, std::sqrt(v.viscous_cm * 1.0e-2 * 1000.0 * tension) }, across_cm, cm_s);
}

auto Ui::Impl::lead_cm(int index) const -> double {
	if (index < 0 || index >= static_cast<int>(view.items.size())) {
		return 0.0;
	}
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
	// (Stage 265: at the frame's time, as its stream is drawn; Stage 475: a bed's as a liquid's)
	return g != nullptr && v.held_ml() > 0.0 && !v.inverted ? stream::lip(*g, side_of(index), v.turn, head_now(v), pours_now(v) + v.drips_ml_s).reach : 0.0;
}

auto Ui::Impl::stream_reach(int index) const -> float {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const glass::Vessel *g = v.glassware.empty() ? nullptr : glass::find(v.glassware, v.nominal_ml);
	float w = 0, h = 0, lx = 0, ly = 0, tx = 0, ty = 0;
	if (g == nullptr || v.inverted || v.pours_into < 0 || !lip_in(index, side_of(index), lx, ly, tx, ty)) {
		return 0.0f;
	}
	size_of(v, w, h);
	// from its tip (the pivot it turns about) to its lip as it is turned, and on past the lip by its stream's reach
	const double angle = side_of(index) * v.turn, across = (lx - tx) * chem::portable::cos(angle) - (ly - ty) * chem::portable::sin(angle);
	// (Stage 174: the reach of its stream as the lab's model of it has it, lab/stream.hpp; in hand, as the hand follows it)
	const double reach = index == drag && pouring ? reach_cm : lead_cm(index);
	return static_cast<float>(across + side_of(index) * reach * w / (2.0 * g->widest()));
}

namespace {

// (Stage 174) A move's share of its way at u, a share of its time: to the pouring place fast at first and slowing as
// it arrives, the regularised incomplete beta function I_u(2, 3) (its speed 12 u (1 - u)^2, the most at a third of the
// way's time, and none and no slowing as it arrives); back the other way about, I_u(3, 2). Each starts and ends at rest.
double approach_share(double u) {
	const double w = 1.0 - u;
	return 1.0 - w * w * w * (1.0 + 3.0 * u);
}
double approach_speed(double u) {
	const double w = 1.0 - u;
	return 12.0 * u * w * w;
}
// (Stage 1739, the review: the plain returns keep main's curve, I_u(3, 2); the let-go's way back is its own held-acceleration ease, which uses neither)
double return_share(double u) {
	return u * u * u * (4.0 - 3.0 * u);
}
double return_speed(double u) {
	return 12.0 * u * u * (1.0 - u);
}
// and what the speed a move began with adds to it, dying away: u (1 - u)^2, its slope 1 at the start and 0 at the end
double carried(double u) {
	const double w = 1.0 - u;
	return u * w * w;
}
double carried_speed(double u) {
	const double w = 1.0 - u;
	return w * w - 2.0 * u * w;
}
// (Stage 1739; Judge) the most the approach's acceleration reaches over a way `d` in `len` seconds, with a speed `v0` carried in: d times the share's
// second derivative over len squared, and v0 times the carried speed's second derivative over len
double approach_peak(double d, double v0, double len) {
	double peak = 0.0;
	for (int k = 0; k <= 200; ++k) {
		const double u = k / 200.0, w = 1.0 - u;
		peak = std::max(peak, std::fabs(d * 12.0 * w * (1.0 - 3.0 * u) / (len * len) + v0 * (6.0 * u - 4.0) / len));
	}
	return peak;
}

// (Stage 1739, Judge: the one law, for the turn and for the way to the hand) one step h of the held acceleration `acc` toward `to`, the slowing, once
// begun, the one that reaches rest there exactly, v^2 / 2x: acc where it begins, and no speed left to cut as it arrives
void ease_law(double &at, double &vel, double to, double acc, double h) {
	const double x = to - at, d = x >= 0.0 ? 1.0 : -1.0, vd = vel * d, stop = vd * std::fabs(vd) / (2.0 * acc);
	const double a = stop >= std::fabs(x) && vd > 0.0 ? -std::min(vd * vd / (2.0 * std::max(std::fabs(x), 1.0e-9)), 1.3 * acc) * d : acc * d;
	at += vel * h + 0.5 * a * h * h;
	vel += a * h;
}

// the seconds the ease needs to bring `at`, going `vel`, to rest at `to` (a limit past `cap` is told as `cap`)
double ease_seconds(double at, double vel, double to, double acc, double cap) {
	const double h = 1.0 / 240.0;
	double t = 0.0;
	while (t < cap && (std::fabs(to - at) >= 5.0e-4 || std::fabs(vel) >= 0.3 * acc * h * 4.0)) {
		ease_law(at, vel, to, acc, h);
		t += h;
	}
	return t;
}

} // namespace

auto Ui::Impl::begin_move(Hand goal, double rate, bool soft) -> void {
	// from where it is and as fast as it turns and moves now (a share a screen second)
	const bool by_lab = hand == Hand::Pours;
	const bool from_ease = hand == Hand::Return && soft_move;
	const bool was_approach = hand == Hand::Approach; // (Stage 1739; review: a release in the way back after a press goes on at the speed it has, no frame of stopping)
	move_tilt_v = by_lab ? tilt_v * rate : move_v;
	move_eased_v = by_lab ? 0.0 : move_ev;
	hand = goal;
	move_tilt = tilt;
	move_eased = eased;
	move_to = goal == Hand::Approach ? go_tilt : 0.0;
	const double eased_to = goal == Hand::Approach ? 1.0 : 0.0;
	const double way = std::min(1.0, std::max(std::fabs(move_to - tilt) / std::max(go_tilt, 0.2), std::fabs(eased_to - eased)));
	soft_move = soft;
	move_long = MOVE_SECONDS * std::sqrt(way);
	if (from_ease && !soft && goal == Hand::Approach) {
		// (Stage 1739; Judge: one rule, from the speed at the press) an ordinary press in the let-go's way back: the shortest length for which the turn's and the hand's
		// worst acceleration is at most 0.92 of a plain press's from rest (the whole way in MOVE_SECONDS): the turn's and the hand's peaks stand at the press together, so the frames' joint read is a tenth over the curve's own (Stage 1835; the bar is a tenth over a plain press), no longer than POUR_AGAIN_SECONDS less the stream's start
		const double plain_turn = approach_peak(go_tilt, 0.0, MOVE_SECONDS), plain_hand = approach_peak(1.0, 0.0, MOVE_SECONDS);
		double len = move_long;
		while (len < POUR_AGAIN_SECONDS - 0.05 && (approach_peak(move_to - move_tilt, move_tilt_v, len) > 0.92 * plain_turn || approach_peak(eased_to - move_eased, move_eased_v, len) > 0.92 * plain_hand)) {
			len += 0.01;
		}
		move_long = len;
	}
	go_hand = false;
	soft_skip = soft && goal == Hand::Return && !was_approach && move_tilt_v >= 0.0; // (Stage 1739, the review: a bottle already turning upright goes on at its speed: no stop for a frame and then the old speed back)
	if (soft) {
		move_v = move_tilt_v; // (Stage 1739: its turning speed goes on as it is: only the acceleration is held)
	}
	move_s = 0.0;
}

// (Stage 345, GAME_SPEC §13, To a mark) the pour bar

auto Ui::Impl::bar_capacity() const -> double {
	const glass::Vessel *g = drag >= 0 && drag < static_cast<int>(view.items.size()) ? glass_of(view.items[static_cast<size_t>(drag)]) : nullptr;
	return g != nullptr ? g->capacity() : 0.0;
}

auto Ui::Impl::bar_scale() const -> double {
	const double f = drag >= 0 && drag < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(drag)].print_scale : 1.0;
	return f > 0.0 ? f : 1.0;
}

// (Stage 1685) where the two stacked pairs stand: the left of both pairs' mL columns, and the height of the press the pairs keep a margin
// from; the stack kept in the view (shifted as one, nearer neither pair to the press than the other) where the press is near its edge
auto Ui::Impl::bar_stack(float &left, float &y) const -> void {
	const float lo = VIEWED.x + BAR_WRITE + RAIL_PAD + 2.0f, hi = VIEWED.x + VIEWED.w - (BAR_FULL + 8.0f + RAIL_PAD + 132.0f) - 2.0f; // (room on the right for "100% of the layer", the review; Stage 1736: the rails' and drops' 40 px more each side)
	left = std::clamp(bar_x - 0.5f * BAR_FULL, lo, std::max(lo, hi));
	const float top = VIEWED.y + BAR_STACK_GAP + BAR_PX + 2.0f, bottom = VIEWED.y + VIEWED.h - BAR_STACK_GAP - BAR_PX - 2.0f;
	y = std::clamp(bar_y, top, std::max(top, bottom));
}

// (Stage 1685, the review) the side of the centre line the pointer reads: a side is kept until the pointer is SIDE_PLAY_PX past the line the other way, in both directions (the press starts on the side the pointer stands on against its pair's centre line, the layers' side where it stands more than the play right of the line, else the mL side), so a hand's pixel of shake at the line is not a crossing each frame
auto Ui::Impl::side_follow() -> bool {
	if (tap_fill >= 0 || !pouring || drag < 0) {
		return false;
	}
	const std::optional<Bar> bar = pour_bar();
	if (!bar) {
		return false;
	}
	const float centre = bar->left + 0.5f * BAR_FULL, was = pour_layers;
	if (pointer_screen_x > centre + SIDE_PLAY_PX) {
		pour_layers = true;
	} else if (pointer_screen_x < centre - SIDE_PLAY_PX) {
		pour_layers = false;
	}
	float stack_left = 0.0f, stack_y = 0.0f; // (Stage 1757: the pair nearer the pointer, by the press line, with the same play)
	bar_stack(stack_left, stack_y);
	if (pointer_screen_y > stack_y + SIDE_PLAY_PX) {
		pour_target = true;
	} else if (pointer_screen_y < stack_y - SIDE_PLAY_PX) {
		pour_target = false;
	}
	return was != pour_layers;
}

// (Stage 1757) before the press the faint pair's nearest column, by the same centre line and play (the pair is the pouring vessel's alone)
auto Ui::Impl::faint_follow() -> void {
	const std::optional<Bar> bar = faint_bar();
	if (!bar) {
		return;
	}
	const float centre = bar->left + 0.5f * BAR_FULL;
	if (pointer_screen_x > centre + SIDE_PLAY_PX) {
		pour_layers = true;
	} else if (pointer_screen_x < centre - SIDE_PLAY_PX) {
		pour_layers = false;
	}
	pour_target = false;
}

auto Ui::Impl::pair_takes(float x, float y) const -> bool {
	return faint_bars() && !press_by_keys() && faint_rect().has(x, y);
}

auto Ui::Impl::faint_bars() const -> bool {
	if (tap_fill >= 0 || pouring || !hovering_chips() || drag < 0 || drag >= static_cast<int>(view.items.size())) {
		return false;
	}
	const ItemView &source = view.items[static_cast<size_t>(drag)];
	return source.held_ml() > 0.0 && source.kind != "burner" && !has_chip("drop") && bar_capacity() > 0.0; // (a burner's and a dropper's chips have no pour bars: their card stays)
}

auto Ui::Impl::faint_bar() const -> std::optional<Bar> {
	if (!faint_bars()) {
		return std::nullopt;
	}
	Bar bar;
	bar.item = drag;
	bar.g = glass_of(view.items[static_cast<size_t>(drag)]);
	bar.capacity = bar_capacity();
	bar.scale = bar_scale();
	if (bar.g == nullptr) {
		return std::nullopt;
	}
	float stack_left = 0.0f, stack_y = 0.0f;
	bar_stack(stack_left, stack_y); // (the same place the press will put it)
	bar.out = 1;
	bar.foot = stack_y - BAR_STACK_GAP;
	bar.left = stack_left;
	return bar;
}

auto Ui::Impl::pour_bar() const -> std::optional<Bar> {
	if (tap_fill >= 0) {
		return tap_bar(); // (Stage 1398)
	}
	if (!pouring || !bar_on || drag < 0 || drag >= static_cast<int>(view.items.size())) {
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
	// (Stage 1685; the user, 2026-12-27 23:53Z and 2026-12-28 07:44Z "Pouring bars: 2, Stacked") the pouring vessel's pair above the
	// press, the target's below it, one equal margin each side of it, the same height and the same columns
	float stack_left = 0.0f, stack_y = 0.0f;
	bar_stack(stack_left, stack_y);
	bar.out = 1;
	bar.foot = stack_y - BAR_STACK_GAP;
	bar.left = stack_left;
	return bar;
}

auto Ui::Impl::into_bar() const -> std::optional<Bar> {
	if (!pour_bar() || pour_over < 0 || pour_over >= static_cast<int>(view.items.size())) {
		return std::nullopt;
	}
	const ItemView &v = view.items[static_cast<size_t>(pour_over)];
	Bar bar;
	bar.item = pour_over;
	bar.g = glass_of(v);
	bar.capacity = bar.g != nullptr ? bar.g->capacity() : 0.0;
	bar.scale = v.print_scale > 0.0 ? v.print_scale : 1.0;
	if (bar.g == nullptr || !(bar.capacity > 0.0)) {
		return std::nullopt;
	}
	// (Stage 1685) the pair under the press: its top a margin under it, in the same columns as the pouring vessel's
	float stack_left = 0.0f, stack_y = 0.0f;
	bar_stack(stack_left, stack_y);
	bar.out = 1;
	bar.foot = stack_y + BAR_STACK_GAP + BAR_PX;
	bar.left = stack_left;
	return bar;
}

auto Ui::Impl::into_spills(double &over_ml) const -> bool {
	const std::optional<Bar> into = into_bar();
	if (!into) {
		return false;
	}
	over_ml = into_expected() - into->capacity; // (Stage 475: what it held at the press, its bed as it stands)
	return over_ml > 0.0;
}

auto Ui::Impl::bar_y_of(double ml) const -> float {
	const std::optional<Bar> bar = pour_bar();
	return bar ? bar->y_of(ml) : bar_y;
}

auto Ui::Impl::bar_target_y() const -> float {
	if (tap_fill >= 0) {
		return bar_y_of(bar_ml); // (Stage 1398: what it is to hold)
	}
	// the target where it is drawn: on what the vessel holds (a pour's last drops may leave a little under the target)
	const double held = drag >= 0 && drag < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(drag)].held_ml() : bar_ml;
	return bar_y_of(std::min(bar_ml, held));
}

auto Ui::Impl::into_target_y() const -> float {
	const std::optional<Bar> into = into_bar();
	return into ? into->y_of(std::min(into_expected(), into->capacity)) : bar_y;
}

auto Ui::Impl::bar_stops() const -> std::vector<double> {
	// what is to be left in the vessel in hand: its foot (all of it out), what it holds now, each of its marks, and each
	// mark of what it pours into at what would leave it there; each within those two
	if (tap_fill >= 0 || stand_keyed()) {
		return tap_bar_stops(); // (Stage 1398; Stage 1400 a standing vessel's)
	}
	std::vector<double> stops;
	const std::optional<Bar> pour = pour_bar();
	if (!pour) {
		return stops;
	}
	const double most = std::min(pour->capacity, view.items[static_cast<size_t>(drag)].held_ml());
	stops.push_back(0.0);
	for (size_t k = 0; pour->marked() && k < pour->g->marks.size(); ++k) {
		const double at = pour->g->marks[k].ml / pour->scale;
		if (at > 0.0 && at < most) {
			stops.push_back(at);
		}
	}
	const std::optional<Bar> into = into_bar();
	for (size_t k = 0; into && into->marked() && k < into->g->marks.size(); ++k) {
		const double at = into0 + from0 - into->g->marks[k].ml / into->scale;
		if (at > 0.0 && at < most) {
			stops.push_back(at);
		}
	}
	for (const double at : bar_layers()) {
		if (at > 0.0 && at < most) {
			stops.push_back(at); // (Stage 1232) each boundary between its layers
		}
	}
	stops.push_back(most);
	std::sort(stops.begin(), stops.end());
	return stops;
}

auto Ui::Impl::bar_layers() const -> std::vector<double> {
	std::vector<double> at;
	if (drag < 0 || drag >= static_cast<int>(view.items.size())) {
		return at;
	}
	const ItemView &v = view.items[static_cast<size_t>(drag)];
	double left = v.held_ml();
	for (size_t k = 0; k + 1 < v.layers.size(); ++k) { // (from the top down: the lowest has no boundary under it)
		left -= v.layers[k].solution_ml() + v.layers[k].solid_ml;
		if (left > 0.0) {
			at.push_back(left);
		}
	}
	return at;
}

auto Ui::Impl::bar_target(float y) const -> double {
	if (tap_fill >= 0) {
		return tap_bar_target(y); // (Stage 1398)
	}
	const std::optional<Bar> pour = pour_bar();
	if (!pour) {
		return 0.0;
	}
	// (the user, 2026-12-09: "limited to ... 0ml and current ml in vessel")
	const double most = std::min(pour->capacity, view.items[static_cast<size_t>(drag)].held_ml());
	// (Stage 381; the user, 2026-12-09: "if the cursor is at the height of the pouring bar, it should move the pouring
	// bar target line, if it's at the height of the target bar, it should move the target bar target line ... both
	// should snap to markers regardless of which is the driver") over the pivot the pour bar is read; under the top of
	// what it pours into, the target bar (what it is to hold after, so what is to be left); between them, in the gap about the press, all of it, as the pour bar's foot is (Stage 1709)
	const std::optional<Bar> into = into_bar();
	// (Stage 1709; the user, 2026-12-28 18:02Z) the gap about the press answers "all of it", as the pair's foot just over it does; the target pair's
	// top just under it reads the line as the pointer's height says, but where the pour would overflow the target: there its top reads what is left
	// over its brim and the line leaps by that amount where the gap meets it, the pointer's own way (a leap, not a turn; the range stage ends
	// that by bounding the pour by the room)
	const bool by_into = into && y >= into->top();
	// (Stage 1678, S2c; the user: "the target line follows the cursor's side ... a pour aimed at a right-side boundary stops exactly at it")
	// the pointer on a bar's layers' column reads its slots by their own scale (a boundary within a third of a slot is the boundary, else
	// a whole share of the layer); never a pour of less than one pourable drop, nor a target of less than one
	if (const Bar &on = by_into ? *into : *pour; pointer_on_layers(on) && y >= on.top() - 1.0f && y <= on.foot + 1.0f) {
		const double e = std::min(layers_ml_at(on, y), on.capacity);
		const double held = view.items[static_cast<size_t>(drag)].held_ml();
		double at = std::clamp(by_into ? into0 + from0 - e : e, 0.0, most);
		// (Stage 1724, the user's play note 10: "pouring just one layer, leaving the other") the line on the bed's top is the liquid poured and the
		// bed left: the liquid's gone with the bed's own gaps held within BAR_NEAR_ML of it, and a hand that asked for the last hundredths of a mL
		// tilted on and tipped the bed's top out after the liquid (0.04 mL of the chalk's 0.74)
		bool bed = false;
		const std::vector<double> edges = scale_edges(on, &bed);
		if (!by_into && bed && edges.size() > 1) {
			at = lab::bed_top_target(at, edges[1], BAR_NEAR_ML, most); // (Stage 1709: never below the line's own above it: the line stays monotone in the pointer's height)
		}
		if (held - at > 0.0 && held - at < BAR_NEAR_ML) {
			at = held;
		}
		return at > 0.0 && at < BAR_NEAR_ML ? 0.0 : at;
	}
	const auto y_on = [&](double left_ml) { return by_into ? into->y_of(into0 + from0 - left_ml) : pour->y_of(left_ml); };
	double ml = 0.0;
	if (by_into) {
		ml = into0 + from0 - std::min(into->ml_at(y), into->capacity);
	} else if (y < pour->foot) {
		ml = pour->ml_at(y);
	}
	ml = std::clamp(ml, 0.0, most);
	// (Stage 1709; the user, 2026-12-28 18:02Z: "Heights are rounded to the nearest cursor height neighbor under some distance threshold,
	// otherwise they match the cursor height exactly. Full monotonicity guaranteed") one sorted list of this column's stops, its marks and its
	// boundaries (and its ends); a mark within a mark's lock of a boundary is one with the boundary and dropped; each stop has one window about
	// it, SNAP_PX a mark or an end of the bar, LAYER_SNAP_PX a boundary, shared where they meet (below), so the windows never overlap and
	// rounding to the stop inside its window cannot go back; outside every window the line is the pointer's height exactly
	const std::vector<double> layers = bar_layers();
	const std::vector<double> all = bar_stops();
	return read_bar_stops(ml, all, layers, most, y_on, y, SNAP_PX, LAYER_SNAP_PX);
}

auto Ui::Impl::lock_px(const std::vector<float> &ys, size_t k) -> float {
	float reach = SNAP_PX;
	for (size_t j = 0; j < ys.size(); ++j) {
		const float apart = std::fabs(ys[j] - ys[k]);
		if (j != k && apart >= 1.0f) { // (stops within a pixel of it are one with it)
			reach = std::min(reach, apart / 3.0f);
		}
	}
	return reach;
}

auto Ui::Impl::bar_follow(float y, bool crossed) -> void {
	if (!bar_armed && std::fabs(y - bar_press_y) <= SNAP_PX) {
		return; // (Stage 381: a hand's shake at the press is no choice; held still, it pours all of it)
	}
	bar_armed = true;
	// (Stage 1693) while a hand's pour to a mark runs (Pours, and every Waits, to its end): the pointer within
	// BAR_BAND_PX of where the aim stands is no new aim; past it, the aim comes up to half a pixel behind the pointer, without a step (at the band's
	// edge it is where it was), and the next frame's move follows it); a held aim reads the pointer where it was taken, not where it is; a change of side (the crossing to
	// the other column, Stage 1678) is always a new aim
	if ((hand == Hand::Pours || hand == Hand::Waits) && pouring && tap_fill < 0 && bar_aim_held && !crossed) {
		const float d = y - bar_aim_y;
		if (std::fabs(d) <= BAR_BAND_PX) {
			return;
		}
		// the aim leaves the band without a step: at its edge the aim is where it was, and as the pointer goes on it comes up to BAR_LAG_PX behind it
		const float off = std::max(BAR_LAG_PX, 2.0f * BAR_BAND_PX - std::fabs(d));
		y = y - (d > 0.0f ? off : -off);
	}
	const double ml = bar_target(y);
	bar_aim_y = y;
	bar_aim_held = true;
	if (ml != bar_ml) {
		bar_ml = ml;
		bar_still_s = 0.0; // (moved: its second again)
	}
}

auto Ui::Impl::bar_step(int way) -> void {
	// its foot (nothing left), either bar's marks at their true volumes, and what it holds now, from the bottom up
	const std::vector<double> stops = bar_stops();
	double next = bar_ml;
	if (way > 0) {
		for (const double s : stops) {
			if (s > bar_ml + 1e-9) {
				next = s;
				break;
			}
		}
	} else {
		for (const double s : stops) {
			next = s < bar_ml - 1e-9 ? s : next;
		}
	}
	if (next != bar_ml) {
		bar_ml = next;
		bar_still_s = 0.0;
	}
	bar_armed = true;
	bar_aim_held = false; // (Stage 1693: the keys take the aim, not the pointer)
	if (tap_fill >= 0 || stand_keyed()) { // (Stage 1398; 1400)
		const std::optional<Bar> bar = tap_bar();
		spoken = text_of("%.0f mL to be held", bar_ml * (bar ? bar->scale : 1.0));
		return;
	}
	spoken = bar_ml <= 0.0 ? std::string("pour all of it") : text_of("%.0f mL to be left", bar_ml * bar_scale());
	if (const std::optional<Bar> into = into_bar()) {
		double over = 0.0;
		std::string name = view.items[static_cast<size_t>(into->item)].glassware;
		std::replace(name.begin(), name.end(), '_', ' ');
		spoken += into_spills(over) ? text_of(", %.0f mL spills from the ", over) + name : text_of(", %.0f mL in the ", into_expected() * into->scale) + name + " after";
	}
}

auto Ui::Impl::plain_name(int index) const -> std::string {
	std::string name = index >= 0 && index < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(index)].id : std::string();
	std::replace(name.begin(), name.end(), '_', ' ');
	return name;
}

// (Stage 1231, GAME_SPEC §13.18) a pour by hand stops: at its target, all of it out but what its lip keeps, or let go and
// what ran died away. Who sees the bar sees it stand still; said once, to who does not
auto Ui::Impl::say_poured(double held, double runs_ml_s) -> void {
	constexpr double STILL_ML_S = 0.05; // (its lip's last drops: not a pour)
	if (segment_ml < 0.0) {
		segment_ml = hand == Hand::Pours && runs_ml_s > STILL_ML_S ? pour_ml : -1.0;
		return;
	}
	// (Stage 1739; Judge: the state's meaning changed) the let-go's ease is Hand::Return from its first frame: stopped only once what runs is at most STILL_ML_S
	const bool stopped = (hand == Hand::Return && (!soft_move || runs_ml_s <= STILL_ML_S)) || ((hand == Hand::Pours || hand == Hand::Waits) && runs_ml_s <= STILL_ML_S);
	if (!stopped) {
		return;
	}
	const double gone = segment_ml - held, reads = bar_scale() > 0.0 ? bar_scale() : 1.0;
	segment_ml = -1.0;
	if (gone > BAR_NEAR_ML && drag >= 0 && pour_over >= 0) {
		spoken += (spoken.empty() ? "" : ". ") + text_of("The pour has stopped: %.0f mL poured into ", gone * reads) + poured_name(pour_over, plain_name(pour_over)) + text_of(", %.0f mL left in ", std::max(held, 0.0) * reads) + plain_name(drag);
	}
}

auto Ui::Impl::hand_frame(double seconds) -> void {
	const double rate = paused ? 0.0 : clock_speed(), lab_seconds = seconds * rate;
	const ItemView *v = drag < static_cast<int>(view.items.size()) ? &view.items[static_cast<size_t>(drag)] : nullptr;
	// (Stage 475) anything it holds pours as a liquid does: its liquids, then its bed, as they stand
	// (Stage 1673) a pour's frame is its rounds' turns before its steps: a later turn goes by the state carried forward from the
	// turn before (what that turn meant to pour, in the plan's own time), not by a lab that has not stepped yet
	const double held = v != nullptr ? std::max(v->held_ml() - carry_ml, 0.0) : 0.0;
	const bool liquid = held > 0.0;
	const double runs_ml_s = carry_flow >= 0.0 ? carry_flow : v != nullptr ? v->pours_ml_s + v->drips_ml_s + v->pours_solid_ml_s / contents::PACKING : 0.0;
	const bool held_here = down && pour_next < 0; // (Stage 1338: held over another vessel, the last pour is let go)
	// (Stage 1693) a pointer that stays inside the band, off the aim, for BAR_DWELL_S is meant (a nudge lasts a frame or two): it is the aim
	if ((hand == Hand::Pours || hand == Hand::Waits) && pouring && tap_fill < 0 && bar_on && bar_aim_held && down) {
		const float off = std::fabs(pointer_screen_y - bar_aim_y);
		if (off > 0.01f && off <= BAR_BAND_PX) {
			if (pointer_screen_y != bar_dwell_y) {
				bar_dwell_s = 0.0; // (a pointer that moves is not standing: the count starts again)
				bar_dwell_y = pointer_screen_y;
			}
			bar_dwell_s += seconds;
			if (bar_dwell_s >= BAR_DWELL_S) {
				bar_dwell_s = 0.0;
				bar_follow(pointer_screen_y, true);
			}
		} else {
			bar_dwell_s = 0.0;
		}
	}
	if (held_here && pour_since < 0.0) {
		// pressed: it goes to where what it holds first leaves its lip, from wherever it is; (Stage 345) a liquid's bar
		// stands with its foot at the press, nothing left in it its target, its second counted from now
		pour_since = 0.0;
		plan_t0 = -1.0; plan_told = -1.0; hold_tilt = -1.0;
		pour_flow_now = 0.0;
		legacy_pour = v != nullptr && v->solid_ml > 0.0; // (Stage 1849 A: kept for a pour of all of it, a dry heap, a line under the bed: a held aim above the bed moves to the plan, below) (Judge, 2026-12-31: solid in it at the press: Stage 1673's pour, whole, to the let-go)
		frozen_scale.clear(); // (Stage 1678) this press's bars read the layers as they are now, not as a pour before them
		pour_ml = held;
		pour_to = 0.0;
		bar_on = liquid && bar_capacity() > 0.0;
		if (!faint_kept) {
			bar_x = sx(px); // (on the screen: the bars are drawn there, unzoomed, and follow the pointer's height there)
			bar_y = sy(py);
		} // (Stage 1745: after the faint pair, where it stood)
		const bool from_faint = faint_kept, faint_layers = pour_layers; // (Stage 1757: the side the faint pair had, kept through the press)
		press_ease = faint_kept ? 0.0f : 1.0f; // (Stage 1745: from the faint pair: its ease to whole)
		press_ease_at = a11y_clock;
		faint_kept = false;
		bar_ml = 0.0;
		begin_bar_press();
		pour_layers = false; // (Stage 1685: the press stands on the centre line, the mL side)
		pour_target = false; // (Stage 1757: and on the press line, the pouring vessel's pair)
		bar_colours.clear(); // (Stage 381: taken again from the scene for this pour)
		into_colours.clear();
		bar_bed = into_bed = BED_COLOUR;
		from0 = pour_ml;
		into0 = pour_over >= 0 && pour_over < static_cast<int>(view.items.size()) ? view.items[static_cast<size_t>(pour_over)].held_ml() : 0.0;
		aim_tilt = -1.0;
		if (const std::optional<Bar> shifted = pour_bar()) { // (Stage 1685: the side the pointer stands on at the press: a pair shifted in from the screen's side leaves the press off its centre line)
			pour_layers = from_faint ? faint_layers : pointer_screen_x > shifted->left + 0.5f * BAR_FULL + SIDE_PLAY_PX; // (Stage 1757: from the faint pair its side stands, the play kept)
			float stack_left = 0.0f, stack_y = 0.0f; // (and the pair by the press line: a press lower on the bench is on the target's side)
			bar_stack(stack_left, stack_y);
			pour_target = !from_faint && pointer_screen_y > stack_y + SIDE_PLAY_PX; // (the faint pair is the source pair: its press stays on it)
		}
		if (faint_aim_y >= 0.0f && bar_on && pour_bar()) { // (Stage 1745) a press on the faint pair: the aim at the pointer's own height, on the side it stands on (set first), the line and snap as after the press
			bar_armed = true; // (a press at a height is a choice, however near the press)
			bar_follow(faint_aim_y, false);
		}
		faint_aim_y = -1.0f;
		const double go = v != nullptr ? seen().pour_starts(v->id) : -1.0;
		go_tilt = go >= 0.0 ? go : 1.0;
		if (eased >= 1.0 && tilt >= go_tilt && (hand == Hand::Pours || hand == Hand::Waits)) {
			// (pressed again as what it poured died away: it pours on from there; with a bar, once it has held)
			if (bar_on) {
				back_ml_s = runs_ml_s;
				back_tilt = tilt;
				wait_since = BACK_SECONDS;
				hand = Hand::Waits;
			} else {
				hand = Hand::Pours;
			}
		} else {
			if (hand == Hand::Approach || eased <= 0.0) {
				reach_cm = reach_goal = lead_cm(drag); // (from the hand: what it will begin with)
				reach_v = 0.0;
			}
			// (Stage 1739; Judge: by time) pressed again in the let-go's way back: if the same ease brings the turn to the pouring tilt and the hand to the pouring
			// place within POUR_AGAIN_SECONDS it does (slows, stops, goes forward again at the same acceleration); else it is an ordinary press
			const bool in_ease = hand == Hand::Return && soft_move;
			begin_move(Hand::Approach, rate, in_ease && std::max(ease_seconds(tilt, move_v, go_tilt, LETGO_TURN_ACCEL, 2.0), ease_seconds(eased, move_ev, 1.0, LETGO_HAND_ACCEL, 2.0)) <= POUR_AGAIN_SECONDS);
		}
	} else if (!held_here && (hand == Hand::Approach || hand == Hand::Pours || hand == Hand::Waits)) {
		// let go: what runs dies away, and then (or at once, if nothing runs) upright and back to the hand; (Stage 345)
		// its bar gone with the hand's hold
		pour_since = -1.0;
		plan_t0 = -1.0; plan_told = -1.0; hold_tilt = -1.0;
		legacy_pour = false;
		bar_on = false;
		back_since = 0.0;
		back_tilt = tilt;
		back_ml_s = runs_ml_s; // (Stage 1739: from an approach too: a press in the let-go's way back and a release in its first frames lets the rest of what runs die away on the ease again)
		if (liquid && back_ml_s > 0.05) { // (STILL_ML_S: the lip's last drops are not a pour)
			// (Stage 1739, the user: "A, then C") one ease of the tilt to upright, from rest or from a speed already toward upright (a tipping
			// speed is not carried), what runs weakening with the tilt by the pour law
			tilt_v = std::min(tilt_v, 0.0);
			begin_move(Hand::Return, rate, true);
		} else {
			begin_move(Hand::Return, rate);
		}
	}
	// the lab's moves: toward `target` as a hand follows what it means, critically damped (exact for a target held
	// over the frame, so as steady at a long frame as at a short one)
	const auto follow = [&](double target) {
		const double w = FOLLOW_RATE, c1 = tilt - target, c2 = tilt_v + w * c1, e = chem::portable::exp(-w * lab_seconds);
		tilt = target + (c1 + c2 * lab_seconds) * e;
		tilt_v = (c2 - w * (c1 + c2 * lab_seconds)) * e;
	};
	if (bar_on) {
		bar_still_s += seconds; // (Stage 345: the screen's clock, a person's stillness)
	}
	if (hand == Hand::Pours && bar_on && bar_ml != pour_to) {
		// (Stage 345) the bar's target moved: the pour stops (what runs dies away, as let go), until it holds again
		hand = Hand::Waits;
		wait_since = 0.0;
		back_ml_s = runs_ml_s;
		back_tilt = tilt;
		wait_flow = runs_ml_s; // (Stage 1754: what runs is told on, dying away)
		wait_v0 = tilt_v; // (the turn it was making goes on, easing out: no stop in a frame)
	}
	if (hand == Hand::Waits) {
		wait_since += lab_seconds;
		if (lab_seconds > 0.0 && liquid && back_ml_s > 0.0) {
			// what runs dies away as let go, the vessel staying at its pouring place; then held where nothing runs
			const double at = std::min(wait_since / BACK_SECONDS, 1.0), means = back_ml_s * (1.0 - at * at * (3.0 - 2.0 * at));
			aim_tilt = seen().pour_tilt(v->id, means, aim_tilt >= 0.0 ? aim_tilt : tilt, test_pace == 1.0 && !legacy_pour && (plan_t0 >= 0.0 || wait_flow >= 0.0));
			follow(std::min(back_tilt + 1.2 * std::max(wait_v0, 0.0) / FOLLOW_RATE * (1.0 - at * at * (3.0 - 2.0 * at)), aim_tilt)); // (Stage 1754: the follower's own acceleration at the move is the pour's, and eases away)
			if (plan_t0 >= 0.0 || wait_flow >= 0.0) {
				wait_flow = means; // (Stage 1754: told to the lab, which would else give the law's flow at this tilt, 94 where the plan's was 214: a step in the stream the frame the mark moved)
			}
		} else if (lab_seconds > 0.0) {
			follow(tilt); // (held as it is: it comes to rest there)
			wait_flow = -1.0;
		}
		if (bar_still_s >= STILL_S && (wait_since >= BACK_SECONDS || !(back_ml_s > 0.0)) && liquid && held > bar_ml + BAR_NEAR_ML) {
			// held its second: a segment to it, from what is in it now, its five seconds as a press's were (Stage 174: from the
			// press, the hand's half second to the lip within them), so that a pour held still runs as it did before the bar
			hand = Hand::Pours;
			pour_since = MOVE_SECONDS;
			legacy_pour = v != nullptr && v->solid_ml > 0.0 && (v->liquid_ml <= 0.0 || bar_ml < v->bed_ml()); // (Stage 1849 A: a line over the bed, and liquid over it: the plan's, 1x; a line in the bed, or a dry heap: the old pour until the solids' stage B)
			plan_t0 = -1.0; plan_told = -1.0; hold_tilt = -1.0; // (Stage 1754: the plan begins anew with each aim that is held, for what is then left to the line)
			pour_flow_now = 0.0; // (the last plan's flow is not this one's: the aim's first turn told the old 218 mL/s for a frame)
			pour_ml = held;
			pour_to = bar_ml;
			ramp_due = true; // (Stage 1673: the plan begins a tenth of the way in: the follower is eased to it as at the first approach)
		}
	} else if (hand == Hand::Pours) {
		const double plan_dt = legacy_pour ? lab_seconds : lab_seconds * lab_kept; // (Stage 1754) the plan counts the lab's time that ran, not the screen's
		pour_since += plan_dt;
		if (lab_seconds > 0.0 && liquid) {
			// to the tilt its law gives the rate the hand means now, never back while it is held to empty it; (Stage 345)
			// back as well where it is to leave some in it (a rate falling with liquid still in it is a tilt back)
			const double was = tilt;
			pour_flow_now = plan_flow(legacy_pour ? held : held - seen().pour_plan_ran(v->id).owed_ml, plan_dt); // (what a drop in the making is owed is still in the vessel but is going: the plan's line is met without it)
			double want = seen().pour_tilt(v->id, pour_flow_now, aim_tilt >= 0.0 ? aim_tilt : tilt, test_pace == 1.0 && !legacy_pour);
			if (pour_to > 0.0 && pour_flow_now <= 0.0 && pour_since > MOVE_SECONDS && held <= pour_to && want >= 0.0) {
				// (Stage 1754, Judge 2026-12-31) the pour has stopped at its line: the hand holds the tilt at which nothing leaves, neither liquid nor
				// solid, a hair under where the lip first lets any go (the least tilt that gave no flow lies a hair over it): what creeps over afterwards breaks the line like a pour that runs on
				if (hold_tilt < 0.0) {
					const double starts = seen().pour_starts(v->id);
					hold_tilt = starts > 0.0 ? std::max(starts - HOLD_BELOW, 0.0) : want;
				}
				want = std::min(want, hold_tilt);
			}
			aim_tilt = want >= 0.0 ? want : 1.0; // (a flow past what 150 degrees gives: the full tilt, the rest the lab's to move over)
			if (ramp_s <= 0.0) {
				ramp_tilt = tilt;
			}
			ramp_s += lab_seconds;
			const double lin = ramp_due ? std::min(ramp_s / RAMP_S, 1.0) : 1.0;
			const double e = lin * lin * (3.0 - 2.0 * lin); // (Stage 1754: eased at both ends: the aim's slope is 0 where the ramp ends, no kink in the turn there)
			if (lin >= 1.0) {
				ramp_due = false;
			}
			const double aim = ramp_tilt + (aim_tilt - ramp_tilt) * e;
			if (pour_to > 0.0) {
				follow(aim);
			} else {
				follow(std::max(aim, tilt)); // (its full tilt, 1, eased into as any target)
				if (tilt < was) {
					tilt = was;
					tilt_v = 0.0;
				}
			}
		} else if (lab_seconds > 0.0) {
			const double was = tilt; // (nothing left in it: it comes to rest where it is)
			follow(tilt);
			tilt = std::max(tilt, was);
		}
	}
	if (hand == Hand::Approach || hand == Hand::Return) {
		const bool toward = hand == Hand::Approach;
		if (toward && pour_since >= 0.0) {
			pour_since += lab_seconds; // (the five seconds are the lab's from the press)
		}
		move_s += seconds;
		if (soft_move && soft_skip) {
			soft_skip = false; // (the let-go's own frame: the bottle only stops; the ease begins, from rest, in the next)
			move_ev = 0.0;
		} else if (soft_move) {
			// (Stage 1739, the user: "A, then C"; Judge: one law with one number) the turn at a held acceleration, the quickest way to rest at the
			// target (the same acceleration to it and the same slowing after, a press inside it taking the same: slows, stops, goes forward again)
			const double target = toward ? go_tilt : 0.0;
			const int steps = 32;
			const double h = seconds / steps;
			// (the one law, for the turn and for the way to the hand: the held acceleration `acc`, the slowing, once begun, the one that reaches rest at the target exactly,
			// v^2 / 2x: acc where it begins, and no speed left to cut as it arrives)
			const auto ease_step = [h](double &at, double &vel, double to, double acc) { ease_law(at, vel, to, acc, h); };
			const double eased_goal = toward ? 1.0 : 0.0; // (a press in the way back: the way to the hand turns round, to the pouring place)
			const bool moves_hand = go_hand || toward;
			// (Stage 1739, Judge: the whole way is one) the way to the hand begins in the first frame in which nothing leaves the lip, beside the turn
			if (!toward && !go_hand && runs_ml_s <= 0.05) { // (STILL_ML_S: the lip's last drops are not a pour)
				go_hand = true;
				move_ev = 0.0;
			}
			const auto rested = [seconds](double at, double vel, double to, double acc) { return std::fabs(to - at) < 5.0e-4 && std::fabs(vel) < 0.3 * acc * seconds; };
			const bool turn_rests = rested(tilt, move_v, target, LETGO_TURN_ACCEL), hand_rests = !moves_hand || rested(eased, move_ev, eased_goal, LETGO_HAND_ACCEL);
			for (int k = 0; k < steps; ++k) { // (one that has come to rest stays at rest while the other goes on)
				if (!turn_rests) {
					ease_step(tilt, move_v, target, LETGO_TURN_ACCEL);
				}
				if (moves_hand && !hand_rests) {
					ease_step(eased, move_ev, eased_goal, LETGO_HAND_ACCEL);
				}
			}
			if (turn_rests) {
				tilt = target;
				move_v = 0.0;
			}
			if (moves_hand && hand_rests) {
				eased = eased_goal;
				move_ev = 0.0;
			}
			if (!moves_hand) {
				move_ev = 0.0;
			}
			const bool turned = rested(tilt, move_v, target, LETGO_TURN_ACCEL);
			const bool at_hand = go_hand && rested(eased, move_ev, 0.0, LETGO_HAND_ACCEL);
			if (turned && toward && rested(eased, move_ev, eased_goal, LETGO_HAND_ACCEL)) {
				tilt = target;
				move_v = 0.0;
				tilt_v = 0.0;
				hand = bar_on ? Hand::Waits : Hand::Pours; // (it pours on from where its turn came to rest)
				ramp_due = true;
				wait_since = BACK_SECONDS;
				back_ml_s = 0.0;
			} else if (turned && at_hand) {
				tilt = 0.0;
				eased = 0.0;
				move_v = move_ev = tilt_v = 0.0; // (in the hand, at rest: both came to rest at once or one after the other)
			}
		} else {
		const double u = move_long > 0.0 ? std::min(move_s / move_long, 1.0) : 1.0;
		const double share = toward ? approach_share(u) : return_share(u), pace = toward ? approach_speed(u) : return_speed(u);
		const double eased_to = toward ? 1.0 : 0.0, along = move_long > 0.0 ? move_long : 1.0;
		tilt = move_tilt + (move_to - move_tilt) * share + move_tilt_v * along * carried(u);
		eased = move_eased + (eased_to - move_eased) * share + move_eased_v * along * carried(u);
		move_v = (move_to - move_tilt) * pace / along + move_tilt_v * carried_speed(u);
		move_ev = (eased_to - move_eased) * pace / along + move_eased_v * carried_speed(u);
		if (u >= 1.0) {
			tilt = move_to;
			eased = eased_to;
			move_v = move_ev = tilt_v = 0.0;
			if (toward) {
				// (Stage 345) a liquid's, with its bar: it waits there for the bar's second
				hand = bar_on ? Hand::Waits : Hand::Pours;
				ramp_due = true; // (Stage 1673: its pour begins eased in)
				wait_since = BACK_SECONDS;
				back_ml_s = 0.0;
			}
		}
		}
	}
	if (hand != Hand::Pours) {
		ramp_s = 0.0;
	}
	if (carry_flow < 0.0) {
		say_poured(held, runs_ml_s); // (the lab's own flow: a later turn's is the flow it means, which a lip's last drops never run)
	}
	if (hand != Hand::Waits) {
		wait_flow = -1.0;
	}
	turn_flow = hand == Hand::Pours && liquid ? pour_flow_now : hand == Hand::Waits && wait_flow >= 0.0 ? wait_flow : runs_ml_s; // (Stage 1673: what this turn means to pour, carried to the next)
	turn_lab_s = lab_seconds;
	tilt = std::min(1.0, std::max(0.0, tilt));
	eased = std::min(1.0, std::max(0.0, eased));
	if (lab_seconds > 0.0) {
		// its stream's reach, followed as its tilt is
		// (Stage 1754) the goal itself lags by a first-order step (the follow's rate), so the stream's first drop, which jumps the reach's goal, is no step
		// in the hand's acceleration: the jerk of its pose (ui.22 at 45 frames a second) is a ramp, not a hump
		reach_goal = lead_cm(drag) + (reach_goal - lead_cm(drag)) * chem::portable::exp(-FOLLOW_RATE * lab_seconds);
		const double w = FOLLOW_RATE, c1 = reach_cm - reach_goal, c2 = reach_v + w * c1, e = chem::portable::exp(-w * lab_seconds);
		reach_cm = reach_goal + (c1 + c2 * lab_seconds) * e;
		reach_v = (c2 - w * (c1 + c2 * lab_seconds)) * e;
	}
}

auto Ui::Impl::holder_of(int index) const -> int {
	const ItemView &v = view.items[static_cast<size_t>(index)];
	const int on = v.place == "on" ? v.on : v.place == "in" && !v.stands_in.empty() ? item_index(v.stands_in) : v.inverted ? v.pours_into : v.place == "bench" && v.held_by >= 0 && v.held_by < static_cast<int>(view.items.size()) ? v.held_by : -1; // (Stage 1787: a tube in a rack goes with the rack in a hand)
	return on == index ? -1 : on;
}

auto Ui::Impl::carried_by(int index, int held) const -> bool {
	const auto with = [this](int i) { // (what it stands on or in; or the rack, card or centrifuge one of whose places it has: `move` carries that too)
		const int by = view.items[static_cast<size_t>(i)].held_by;
		return by >= 0 && by != i ? by : holder_of(i);
	};
	int at = index >= 0 && index < static_cast<int>(view.items.size()) ? with(index) : -1;
	for (size_t k = 0; at >= 0 && at != held && k < view.items.size(); ++k) { // (no deeper than there are things)
		at = with(at);
	}
	return at >= 0 && at == held;
}

auto Ui::Impl::hand_has(int index) const -> bool {
	if (index == drag) {
		return (moved || carrying) && lifted; // (Stage 557: once it has risen clear of where it stood)
	}
	if (carrying_group() && chosen(index) && view.items[static_cast<size_t>(index)].place == "bench") {
		return true;
	}
	const int on = holder_of(index);
	return on >= 0 && hand_has(on);
}

auto Ui::Impl::goes_with(const Rect &r, const Rect &from, const Rect &to) -> Rect {
	const float w = from.w > 0.0f ? to.w / from.w : 1.0f, h = from.h > 0.0f ? to.h / from.h : 1.0f;
	return Rect{ to.x + (r.x - from.x) * w, to.y + (r.y - from.y) * h, r.w * w, r.h * h };
}

auto Ui::Impl::drawn(int index) const -> Rect {
	Rect r = rect(index);
	if (const int on = index >= 0 && index != drag ? holder_of(index) : -1; on >= 0) {
		return goes_with(r, rect(on), drawn(on)); // (Stage 557: with what it stands on, wherever a hand has that)
	}
	if (index != drag && index >= 0 && view.items[static_cast<size_t>(index)].pours_into >= 0 && !view.items[static_cast<size_t>(index)].inverted &&
			view.items[static_cast<size_t>(index)].place == "bench") {
		// (Stage 172) held over a vessel by a command and not by this hand: where a hand would hold it, its stream
		// coming down on the middle of what it pours into
		float lx = 0, ly = 0, tx = 0, ty = 0;
		if (lip_in(index, side_of(index), lx, ly, tx, ty)) {
			const Rect over = poured_at(index, view.items[static_cast<size_t>(index)].pours_into);
			r.x = over.cx() - stream_reach(index) - tx;
			r.y = over.y - LIP_GAP - ty;
		}
		return r;
	}
	if (index == drag) {
		const ItemView &v = view.items[static_cast<size_t>(index)];
		if (v.place == "cabinet" || v.place == "outbox" || v.place == "trash") {
			// (Stage 61) taken up from off the bench: in hand at its full size, held at the same share of it
			float w = 0, h = 0;
			size_of(v, w, h);
			const float sx = r.w > 0.0f ? w / r.w : 1.0f, sy = r.h > 0.0f ? h / r.h : 1.0f;
			r = Rect{ hand_x() - grab_x * sx, hand_y() - grab_y * sy, w, h }; // (Stage 647: the hand's point)
			// (Stage 547) from its box to that size over HAND_S, held at the same share of it all the way
			const double u = std::clamp((clock - taken_at) / HAND_S, 0.0, 1.0);
			const float e = static_cast<float>(u * u * (3.0 - 2.0 * u)), of_box = taken_from.w > 0.0f && w > 0.0f ? std::min(1.0f, taken_from.w / w) : 1.0f;
			// (Stage 1907, SM1) a supply's copy, a vessel's: its box is a picture and not glass in the scene (Stage 61), so it came
			// into the scene at once at the picture's size: it grows from next to nothing, over its picture
			const float k = v.kind == "vessel" && !fresh_copy.empty() && v.id == fresh_copy ? std::min(of_box, 0.02f) : of_box;
			const float size = k + (1.0f - k) * e;
			return Rect{ hand_x() - (hand_x() - r.x) * size, hand_y() - (hand_y() - r.y) * size, w * size, h * size };
		}
		r.x = hand_x() - grab_x; // (Stage 647: where the hand holds it)
		r.y = hand_y() - grab_y + shake_offset(index); // (Stage 560)
		tap_drawn(index, r); // (Stage 1398) held under a tap's nozzle
		if (hand_held && to >= 0 && to < supply_base && to != index && !carried_by(to, index)) { // (Stage 1782: what goes with the hand is drawn from it, never it from that)
			// (Stage 647) the panel asking, its foot over the other's mouth: what it is put in goes down into it from there
			const float over = seen(to).y - 4.0f - r.h;
			const double u = std::clamp((clock - held_since) / HAND_S, 0.0, 1.0);
			r.y += r.y > over ? (over - r.y) * static_cast<float>(u * u * (3.0 - 2.0 * u)) : 0.0f;
		}
		float lx = 0, ly = 0, tx = 0, ty = 0;
		if (pouring && pour_over >= 0 && eased > 0.0 && lip_in(index, pour_side, lx, ly, tx, ty)) {
			// to where its tip is over the middle of the other's mouth, a little above it (Stage 172: its stream, which
			// comes down a little past its tip, on the middle)
			const Rect over = poured_at(index, pour_over);
			const float e = static_cast<float>(eased); // (Stage 174: its move's own share of the way, eased already)
			r.x += (over.cx() - stream_reach(index) - tx - r.x) * e;
			r.y += (over.y - LIP_GAP - ty - r.y) * e;
		}
	} else if (carrying_group() && chosen(index) && view.items[static_cast<size_t>(index)].place == "bench") {
		r.x += hand_x() - press_x; // (Stage 647: the hand's point)
		r.y += hand_y() - press_y;
	}
	return r;
}

auto Ui::Impl::drop_group(int index, float x, float y) -> void {
	if (guided()) {
		not_now(); // a tutorial asks for one item at a time
		return;
	}
	std::vector<int> standing;
	for (const int i : group) {
		if (view.items[static_cast<size_t>(i)].place == "bench") {
			standing.push_back(i);
		}
	}
	if (TRASH.has(x, y)) {
		for (const int i : std::vector<int>(standing)) {
			act({ { "do", "trash" }, { "item", id(i) } });
		}
		choose_only(-1);
		return;
	}
	if (CABINET.has(x, y)) {
		for (const int i : standing) {
			act({ { "do", "stow" }, { "item", id(i) } });
		}
		return;
	}
	const ItemView &v = view.items[static_cast<size_t>(index)];
	if (!BENCH.has(x, y) || v.place != "bench") {
		message = "A selection moves along the bench together, or back to the cabinet; one item at a time goes anywhere else";
		return;
	}
	int col = std::clamp(static_cast<int>((x - BENCH.x) / square()) - anchor_c, 0, std::max(0, view.cols - v.w));
	int row = std::clamp(static_cast<int>((y - BENCH.y) / square()) - anchor_r, 0, std::max(0, view.rows - v.h));
	snap_to_mark(x, y, v, col, row); // (Stage 1612) let go on a tape: the one carrying the rest stands on it, the rest move with it
	json names = json::array();
	for (const int i : standing) {
		names.push_back(id(i));
	}
	if (col != v.col || row != v.row) {
		act({ { "do", "move" }, { "items", names }, { "by", { col - v.col, row - v.row } } });
	}
}

auto Ui::Impl::pours_into(int carried, int target) const -> bool {
	if (carried < 0 || target < 0 || carried == target) {
		return false;
	}
	return lab::pours_into(view.items[static_cast<size_t>(carried)], view.items[static_cast<size_t>(target)]); // (Stage 691: the plays' rule too)
}

auto Ui::Impl::put_back() -> void {
	lands(); // (Stage 547: from where it is held, over another vessel's mouth while it pours)
	hand_held = home_after = false; // (Stage 647; Stage 1803)
	stop_pouring();
	carrying = false;
	putting_down = false;
	drag = -1;
}

auto Ui::Impl::begin_pour(int target) -> bool {
	frozen_scale.clear(); // (Stage 1678) a pour reads the layers' scale as it is when it begins
	const float mine = drawn(drag).cx(), its = rect(target).cx();
	if (!act({ { "do", "hold" }, { "item", id(drag) }, { "over", id(target) } })) {
		return false;
	}
	pouring = true;
	pour_over = target;
	pour_next = -1;
	pour_side = its < mine ? -1 : 1;
	tilt = eased = 0.0;
	return true;
}

auto Ui::Impl::stop_pouring(bool tell) -> void {
	faint_aim_y = -1.0f; // (Stage 1745: a press let go between two frames leaves neither a height nor a kept pair for the next)
	faint_kept = false;
	frozen_scale.clear(); // (Stage 1678)
	end_tap_fill(tell); // (Stage 1398, Screen's review: every way a hand's pour ends, a tap's fill ends too: Esc, put back, another lab)
	pour_next = -1;
	if (!pouring) {
		return;
	}
	pouring = false;
	pour_over = -1;
	tilt = eased = 0.0;
	pour_since = back_since = wait_since = segment_ml = -1.0;
	pour_to = 0.0;
	bar_on = false; // (Stage 345)
	hand = Hand::Approach;
	tilt_v = move_v = move_ev = 0.0;
	reach_cm = reach_v = reach_goal = 0.0;
	if (tell) {
		act({ { "do", "unpour" }, { "item", id(drag) } });
	}
}

} // namespace lab
