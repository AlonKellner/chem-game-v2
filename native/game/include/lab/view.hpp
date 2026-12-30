#pragma once

#include <algorithm>
#include <cmath>

// The view of the room (GAME_SPEC §13.1, Stage 42), pure: a camera on the lit room, the screen's rectangle `room`
// (x, y, w, h). The room's own layout (where everything in it is, at 1x) is shown at `scale` from its point (x, y)
// at the room's top-left corner; the screen's other parts (its top bar, the readout's column, the panels over the
// room) are not in it. At 1x it is the layout itself.
namespace lab {

inline constexpr float VIEW_LEAST = 1.0f, VIEW_MOST = 16.0f;
// (Stage 290, the user's word) an experiment's first view: what is placed with a margin of its size more on every side,
// no closer than 4x; nothing placed, the room's middle at 2x. (Stage 1669, the user, play note 4, 2026-12-27: "fit should
// be closer") the top bar's "fit" command: a twentieth of its size
inline constexpr float FIT_CLOSE = 0.05f;
inline constexpr float FIT_MARGIN = 0.25f, FIT_MOST = 4.0f, EMPTY_SCALE = 2.0f;

struct ViewRoom {
	float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};

struct View {
	float scale = 1.0f;
	float x = 0.0f, y = 0.0f; // the layout's point at the room's top-left corner
	bool operator==(const View &o) const { return scale == o.scale && x == o.x && y == o.y; }
	bool operator!=(const View &o) const { return !(*this == o); }
};

// the view as the passes take it (Stage 42): a point l of the layout at l * scale + (x, y) on the screen
inline void view_affine(const View &v, const ViewRoom &room, float out[4]) {
	out[0] = v.scale;
	out[1] = room.x - v.x * v.scale;
	out[2] = room.y - v.y * v.scale;
	out[3] = 0.0f;
}
// the view that shows the room as it is laid out
inline View view_whole(const ViewRoom &room) {
	return View{ 1.0f, room.x, room.y };
}
// a layout point on the screen, and a screen point in the layout
inline float screen_x(const View &v, const ViewRoom &room, float x) {
	return room.x + (x - v.x) * v.scale;
}
inline float screen_y(const View &v, const ViewRoom &room, float y) {
	return room.y + (y - v.y) * v.scale;
}
inline float layout_x(const View &v, const ViewRoom &room, float x) {
	return v.x + (x - room.x) / v.scale;
}
inline float layout_y(const View &v, const ViewRoom &room, float y) {
	return v.y + (y - room.y) / v.scale;
}
// (Stage 1669, the user's word) the level's bounds, the farthest a person may see: a `limit` of w <= 0 is none (the room's)
inline bool view_limited(const ViewRoom &limit) {
	return limit.w > 0.0f && limit.h > 0.0f;
}
// the scale at which `limit` just fits the room whole, no smaller than 1x: the farthest zoom out (1x with no limit)
inline float view_least(const ViewRoom &room, const ViewRoom &limit = ViewRoom{}) {
	if (!view_limited(limit)) {
		return VIEW_LEAST;
	}
	return std::clamp(std::min(room.w / limit.w, room.h / limit.h), VIEW_LEAST, VIEW_MOST);
}
// the farthest zoom out's own: a scale at it (to a ten-thousandth)
inline bool view_at_least(const View &v, const ViewRoom &room, const ViewRoom &limit) {
	return view_limited(limit) && std::fabs(v.scale - view_least(room, limit)) <= 0.0001f * v.scale;
}
// kept within the room: no part of the screen's room shows what is beyond it. (Stage 1669) With a `limit` (the level's
// bounds) a view at the farthest zoom out lies on it: it shows the grid and no more, centred where it is the larger, there
// being nothing to pan to; at any other scale it is kept within the room as before
inline View view_within(View v, const ViewRoom &room, const ViewRoom &limit = ViewRoom{}) {
	v.scale = std::clamp(v.scale, VIEW_LEAST, VIEW_MOST);
	if (view_at_least(v, room, limit)) {
		const float lo_x = limit.x, hi_x = limit.x + limit.w - room.w / v.scale;
		const float lo_y = limit.y, hi_y = limit.y + limit.h - room.h / v.scale;
		v.x = hi_x < lo_x ? (lo_x + hi_x) / 2.0f : std::clamp(v.x, lo_x, hi_x);
		v.y = hi_y < lo_y ? (lo_y + hi_y) / 2.0f : std::clamp(v.y, lo_y, hi_y);
		return v;
	}
	v.x = std::clamp(v.x, room.x, room.x + room.w * (1.0f - 1.0f / v.scale));
	v.y = std::clamp(v.y, room.y, room.y + room.h * (1.0f - 1.0f / v.scale));
	return v;
}
// (Stage 1669, GAME_SPEC §13.1) how far the view's scale, as it comes in to the farthest zoom out, has it lie on the level's
// bounds: 0 from twice the farthest, 1 at it, eased between (a smoothstep of the scale)
inline constexpr float VIEW_EASE_BAND = 1.0f;
inline float view_on_grid_weight(float scale, float least) {
	const float t = std::clamp((scale / least - 1.0f) / VIEW_EASE_BAND, 0.0f, 1.0f);
	return 1.0f - t * t * (3.0f - 2.0f * t);
}
// zoomed by `factor` about the screen's point (sx, sy): what is under it stays under it, in as in out (where the room
// allows). (Stage 1669) The farthest zoom out is a limit on the SCALE: a zoom out takes no view farther out than it (nor
// one that is farther out already, the room whole, in), and a zoom in from the room whole lands at it at least. A zoom IN is
// exactly about the pointer, always; the view may stand off the level's bounds after it, as after a pan ("fit" brings it
// home). A zoom OUT is pulled onto the bounds, the one place the pointer's anchor gives way, by the weight its scale gains
// (view_on_grid_weight: eased, many small events and one large agree); a view at the farthest already is not moved by one
inline View view_zoomed(const View &v, const ViewRoom &room, float sx, float sy, float factor, const ViewRoom &limit = ViewRoom{}, View *pull = nullptr) {
	const float lx = layout_x(v, room, sx), ly = layout_y(v, room, sy);
	const float least = view_least(room, limit);
	View z = v;
	z.scale = v.scale * factor;
	z.scale = factor < 1.0f ? std::max(z.scale, std::min(v.scale, least)) : std::max(z.scale, least);
	z.scale = std::clamp(z.scale, VIEW_LEAST, VIEW_MOST);
	z.x = lx - (sx - room.x) / z.scale;
	z.y = ly - (sy - room.y) / z.scale;
	z = view_within(z, room); // (the pull is from where the room leaves it)
	if (view_limited(limit) && factor < 1.0f && v.scale >= least * 0.9999f && z.scale >= least * 0.9999f) {
		const float w_old = view_on_grid_weight(v.scale, least), w_new = view_on_grid_weight(z.scale, least);
		const float gained = w_old >= 1.0f ? 0.0f : std::clamp(1.0f - (1.0f - w_new) / (1.0f - w_old), 0.0f, 1.0f);
		if (gained > 0.0f) {
			const float lo_x = limit.x, hi_x = limit.x + limit.w - room.w / z.scale;
			const float lo_y = limit.y, hi_y = limit.y + limit.h - room.h / z.scale;
			// (what is owed already is on its way: the pull is of what is left after it)
			const float ox = pull != nullptr ? pull->x : 0.0f, oy = pull != nullptr ? pull->y : 0.0f;
			const float ex = z.x + ox, ey = z.y + oy;
			const float gx = hi_x < lo_x ? (lo_x + hi_x) / 2.0f : std::clamp(ex, lo_x, hi_x);
			const float gy = hi_y < lo_y ? (lo_y + hi_y) / 2.0f : std::clamp(ey, lo_y, hi_y);
			if (pull != nullptr) { // owed, to be paid over time (ViewOwed): the view as the wheel asks it, the pull apart
				*pull = View{ 0.0f, (gx - ex) * gained, (gy - ey) * gained };
			} else {
				z.x += (gx - z.x) * gained;
				z.y += (gy - z.y) * gained;
			}
		} else if (pull != nullptr) {
			*pull = View{};
		}
	} else if (pull != nullptr) {
		*pull = View{};
	}
	return view_within(z, room);
}
// (Stage 1669) what a view still owes: a change of scale and place (its total, a zoom out's pull onto the grid or the way to
// "fit"), paid by a smoothstep of the screen's time over VIEW_GLIDE_MS from `since_ms`; what is added restarts it from what is
// left. Pure: the screen's clock is given
inline constexpr double VIEW_GLIDE_MS = 250.0;
struct ViewOwed {
	float ds = 0.0f, dx = 0.0f, dy = 0.0f;
	double since_ms = 0.0;
	float paid = 0.0f; // the share of the total paid so far
	bool any() const { return ds != 0.0f || dx != 0.0f || dy != 0.0f; }
};
// what is still to be paid
inline View view_owed_left(const ViewOwed &o) {
	const float left = 1.0f - o.paid;
	return View{ o.ds * left, o.dx * left, o.dy * left };
}
inline void view_owe(ViewOwed &o, const View &d, double now_ms) {
	const float left = 1.0f - o.paid;
	o.ds = o.ds * left + d.scale;
	o.dx = o.dx * left + d.x;
	o.dy = o.dy * left + d.y;
	o.paid = 0.0f;
	o.since_ms = now_ms;
}
inline View view_pay(View v, ViewOwed &o, double now_ms, const ViewRoom &room) {
	const float t = static_cast<float>(std::clamp((now_ms - o.since_ms) / VIEW_GLIDE_MS, 0.0, 1.0));
	const float share = t * t * (3.0f - 2.0f * t), step = share - o.paid;
	v.scale += o.ds * step;
	v.x += o.dx * step;
	v.y += o.dy * step;
	o.paid = share;
	if (t >= 1.0f) {
		o = ViewOwed{};
	}
	return view_within(v, room);
}
// moved by (dx, dy) of the screen's pixels, as a hand drags the room
inline View view_panned(const View &v, const ViewRoom &room, float dx, float dy, const ViewRoom &limit = ViewRoom{}) {
	View p = v;
	p.x -= dx / v.scale;
	p.y -= dy / v.scale;
	return view_within(p, room, limit);
}
// (Stage 1669) a pan at the farthest zoom out: the grid's range, widened just enough to take in where the view stands, so a view on the
// grid stays on it, one off it can only come nearer and none jumps (no comparison of floats: the range is the hull of the two)
inline View view_panned_limited(const View &v, const ViewRoom &room, float dx, float dy, const ViewRoom &limit) {
	if (!view_at_least(v, room, limit)) {
		return view_panned(v, room, dx, dy, limit);
	}
	View p = v;
	p.x -= dx / v.scale;
	p.y -= dy / v.scale;
	const float lo_x = limit.x, hi_x = limit.x + limit.w - room.w / v.scale;
	const float lo_y = limit.y, hi_y = limit.y + limit.h - room.h / v.scale;
	const float mx = hi_x < lo_x ? (lo_x + hi_x) / 2.0f : lo_x, nx = hi_x < lo_x ? mx : hi_x;
	const float my = hi_y < lo_y ? (lo_y + hi_y) / 2.0f : lo_y, ny = hi_y < lo_y ? my : hi_y;
	p.x = std::clamp(p.x, std::min(mx, v.x), std::max(nx, v.x));
	p.y = std::clamp(p.y, std::min(my, v.y), std::max(ny, v.y));
	return view_within(p, room); // (the room's own clamp, as for any view)
}
// (Stage 290) the view centred on the layout's point (cx, cy) at `scale` (within the room: by its edge, as near as it allows)
inline View view_centred_on(const ViewRoom &room, float cx, float cy, float scale, const ViewRoom &limit = ViewRoom{}) {
	View v;
	v.scale = std::clamp(scale, view_least(room, limit), VIEW_MOST);
	v.x = cx - room.w / (2.0f * v.scale);
	v.y = cy - room.h / (2.0f * v.scale);
	return view_within(v, room, limit);
}
// the room's middle at `scale` (nothing placed: EMPTY_SCALE)
inline View view_centred(const ViewRoom &room, float scale = EMPTY_SCALE) {
	return view_centred_on(room, room.x + room.w / 2.0f, room.y + room.h / 2.0f, scale);
}
// what lies in `box` (the layout's) with `margin` of its size more on every side, as large as the room shows it whole, no
// closer than `most`; centred on it (by the room's edge, as near as it allows)
inline View view_fit(const ViewRoom &room, const ViewRoom &box, float margin = FIT_MARGIN, float most = FIT_MOST, const ViewRoom &limit = ViewRoom{}) {
	const float w = box.w * (1.0f + 2.0f * margin), h = box.h * (1.0f + 2.0f * margin);
	float scale = most;
	if (w > 0.0f) {
		scale = std::min(scale, room.w / w);
	}
	if (h > 0.0f) {
		scale = std::min(scale, room.h / h);
	}
	return view_centred_on(room, box.x + box.w / 2.0f, box.y + box.h / 2.0f, scale, limit);
}

} // namespace lab
