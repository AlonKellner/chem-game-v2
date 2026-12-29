#pragma once
// The stops a pour bar's pointer height is read against (GAME_SPEC §13, Stage 1709; the user, 2026-12-28: "Heights are rounded to the nearest
// cursor height neighbor under some distance threshold, otherwise they match the cursor height exactly. Full monotonicity guaranteed"):
// one pure function. A bar's two ends are pushed first and are never dropped, whatever the vessel holds (a film, a nearly empty vessel);
// a boundary replaces a mark within a pixel of it; each stop has one window, shared where they meet, so the windows never overlap.
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace lab {

// `ml` is what the line reads where the pointer is in no window (the pointer's own height); `all` every stop's volume (ends included), `layers`
// the boundaries' volumes, `most` the bar's top end (its foot 0), `y_on` a volume's height, `y` the pointer's, the windows `snap` (a mark, an end)
// and `layer_snap` (a boundary)
inline double read_bar_stops(double ml, const std::vector<double> &all, const std::vector<double> &layers, double most, const std::function<float(double)> &y_on, float y, float snap, float layer_snap) {
	const float SNAP_PX = snap, LAYER_SNAP_PX = layer_snap;
	struct Stop {
		double ml;
		float y;
		float own, reach; // (its own window, and what the gaps to its neighbours leave of it)
		bool layer; // a boundary between layers: the others, a mark or an end of the bar, have a mark's window
	};
	std::vector<Stop> column;
	const auto is_end = [&](double at) { return at <= 1e-9 || at >= most - 1e-9; };
	const auto is_layer = [&](double at) { return !is_end(at) && std::any_of(layers.begin(), layers.end(), [&](double b) { return std::fabs(b - at) <= 1e-9; }); };
	std::vector<double> order{ 0.0, most }; // (the ends first: nothing drops one)
	for (const double at : all) {
		if (at > 1e-9 && at < most - 1e-9) {
			order.push_back(at);
		}
	}
	for (const double at : order) {
		const float at_y = y_on(at);
		bool drop = false;
		for (const Stop &o : column) {
			drop = drop || (std::fabs(o.y - at_y) < 1.0f && !(is_end(at) && is_end(o.ml))); // (within a pixel of another: one with it)
		}
		if (!is_layer(at) && !is_end(at)) {
			for (const double b : layers) {
				drop = drop || (b > 0.0 && b < most && std::fabs(y_on(b) - at_y) <= SNAP_PX);
			}
		}
		if (drop && (is_layer(at) || is_end(at))) { // (a boundary replaces a mark it fell within a pixel of, an end a mark or a boundary: an end is never dropped)
			column.erase(std::remove_if(column.begin(), column.end(), [&](const Stop &o) { return std::fabs(o.y - at_y) < 1.0f && !is_end(o.ml) && (is_end(at) || !is_layer(o.ml)); }), column.end());
			drop = std::any_of(column.begin(), column.end(), [&](const Stop &o) { return std::fabs(o.y - at_y) < 1.0f && !(is_end(at) && is_end(o.ml)); }); // (the two ends of a bar under a pixel tall are both kept: each is read on its own side)
		}
		if (!drop) {
			const float own = is_layer(at) ? LAYER_SNAP_PX : SNAP_PX;
			column.push_back(Stop{ at, at_y, own, own, is_layer(at) });
		}
	}
	// a window is its stop's own but for the gap to each neighbour: against a boundary it takes its share of the gap in proportion to their own
	// windows (a boundary's 15 px to a mark's 6), against another mark or an end a third of the way, as ever, so no window overlaps another and
	// rounding to the stop inside its window cannot go back
	for (Stop &k : column) {
		for (const Stop &o : column) {
			if (&o == &k) {
				continue;
			}
			const float gap = std::fabs(o.y - k.y);
			k.reach = std::min(k.reach, k.layer || o.layer ? gap * k.own / (k.own + o.own) : gap / 3.0f);
		}
	}
	// the pointer's height is held to the bar's ends first (past the foot or the top it is the foot's or the top's), then read against the stops
	const float yh = std::clamp(y, std::min(y_on(0.0), y_on(most)), std::max(y_on(0.0), y_on(most)));
	float nearest = 1.0e9f;
	for (const Stop &k : column) {
		const float off = std::fabs(yh - k.y);
		if (off <= k.reach && off < nearest) {
			nearest = off;
			ml = k.ml;
		}
	}
	return ml;
}

// (Stage 1724 and 1709) the pour's line on a bed's top, `edge` the bed's volume: at or above it the line is no less than the bed and one pourable drop
// (`near`), so the hand that stops there tips none of the bed out after the liquid; above that it is the pointer's own, so the line never turns back
inline double bed_top_target(double at, double edge, double near, double most) {
	return at > edge - 1e-9 ? std::min(std::max(at, edge + near), most) : at;
}

} // namespace lab
