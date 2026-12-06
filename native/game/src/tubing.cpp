// Where a tubing laid on the bench lies (GAME_SPEC §13, Glass tubing; §12.3, Tubing layers; Stage 97).
#include "lab/tubing.hpp"
#include "chem/math.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace lab::tubing {

namespace {

constexpr double STEP_CM = 0.1; // how finely a centre-line is walked
// how far over a vessel's rim its tube is cut, cm: what goes on from there is clear of the vessel's own rectangle on
// the screen, and no member of its complex (a complex traces four bodies at most: Stage 114)
constexpr double OVER_RIM = 1.0;

struct Sample {
	double x = 0.0, z = 0.0, s = 0.0; // cm; s along the path
};

// the centre-line from `from` to `to` along the path, cm, both ends in it
std::vector<Sample> walk(const chem::Path &path, double from, double to, double step = STEP_CM) {
	std::vector<Sample> out;
	if (!path.good() || !(to >= from)) {
		return out;
	}
	const int n = std::max(1, static_cast<int>(std::ceil((to - from) / step)));
	out.reserve(static_cast<size_t>(n) + 1);
	for (int k = 0; k <= n; ++k) {
		const double s = from + (to - from) * static_cast<double>(k) / static_cast<double>(n);
		const chem::Point3 p = path.point(s * 0.01);
		out.push_back(Sample{ p.x * 100.0, p.z * 100.0, s });
	}
	return out;
}

bool near(const std::vector<Sample> &a, const std::vector<Sample> &b, double within) {
	if (a.empty() || b.empty()) {
		return false;
	}
	const auto box = [](const std::vector<Sample> &v) {
		double lo_x = v[0].x, hi_x = v[0].x, lo_z = v[0].z, hi_z = v[0].z;
		for (const Sample &p : v) {
			lo_x = std::min(lo_x, p.x), hi_x = std::max(hi_x, p.x), lo_z = std::min(lo_z, p.z), hi_z = std::max(hi_z, p.z);
		}
		return std::array<double, 4>{ lo_x, hi_x, lo_z, hi_z };
	};
	const auto ba = box(a), bb = box(b);
	if (ba[0] > bb[1] + within || bb[0] > ba[1] + within || ba[2] > bb[3] + within || bb[2] > ba[3] + within) {
		return false;
	}
	for (const Sample &p : a) {
		for (const Sample &q : b) {
			if ((p.x - q.x) * (p.x - q.x) + (p.z - q.z) * (p.z - q.z) < within * within) {
				return true;
			}
		}
	}
	return false;
}

// a tubing's stretches within the vessels it ends in: (item, from, to), cm along its path
struct Inside {
	int item = -1;
	double from = 0.0, to = 0.0;
};
std::vector<Inside> insides(const Laid &t) {
	std::vector<Inside> out;
	const double length = t.path->length() * 100.0;
	if (t.a.item >= 0) {
		out.push_back(Inside{ t.a.item, 0.0, std::min(t.a.rim, length) });
	}
	if (t.b.item >= 0) {
		out.push_back(Inside{ t.b.item, std::max(0.0, length - t.b.rim), length });
	}
	return out;
}

} // namespace

chem::Path plane_path(std::span<const Point> points, double bend_cm) {
	std::vector<chem::Point3> at;
	at.reserve(points.size());
	for (const Point &p : points) {
		at.push_back(chem::Point3{ p.x * 0.01, 0.0, p.z * 0.01 });
	}
	return chem::bent_path(at, bend_cm * 0.01);
}

End end_in(const chem::Path &path, bool end_b, std::span<const Standing> standing) {
	End none;
	if (!path.good()) {
		return none;
	}
	const double length = path.length() * 100.0;
	const auto at = [&](double s) { // s cm from this end
		const chem::Point3 p = path.point((end_b ? length - s : s) * 0.01);
		return Point{ p.x * 100.0, p.z * 100.0 };
	};
	const Point end = at(0.0);
	// (Stage 102) in the deepest vessel whose hollow holds it: one standing in another stands higher, on its floor
	End best = none;
	double best_base = -1e300;
	for (const Standing &v : standing) {
		if (v.glass == nullptr) {
			continue;
		}
		const glass::Vessel &g = *v.glass;
		const auto within = [&](const Point &p) {
			const double y = p.z - v.base;
			return y >= g.floor && y <= g.height && std::abs(p.x - v.x) <= g.radius_inside(y);
		};
		if (!within(end)) {
			continue;
		}
		// up out of its mouth, or not in it
		double s = 0.0;
		bool in = true;
		End found{ v.item, end.z - v.base - g.floor, length };
		while (in && s < length) {
			const double next = std::min(length, s + STEP_CM);
			const Point p = at(next);
			if (p.z - v.base > g.height) { // past the brim: where, between the two
				const double before = at(s).z - v.base;
				const double share = p.z - v.base - before > 0.0 ? (g.height - before) / (p.z - v.base - before) : 0.0;
				found.rim = s + share * (next - s);
				break;
			}
			in = within(p);
			s = next;
		}
		if (in && v.base > best_base) {
			best = found;
			best_base = v.base;
		}
	}
	return best;
}

bool crosses_itself(const chem::Path &path, double outer_cm) {
	const std::vector<Sample> line = walk(path, 0.0, path.length() * 100.0, 0.2);
	const double apart = 4.0 * outer_cm; // (neighbours along it: a bend's two sides)
	for (size_t i = 0; i < line.size(); ++i) {
		for (size_t j = i + 1; j < line.size(); ++j) {
			if (line[j].s - line[i].s > apart && (line[i].x - line[j].x) * (line[i].x - line[j].x) + (line[i].z - line[j].z) * (line[i].z - line[j].z) < outer_cm * outer_cm) {
				return true;
			}
		}
	}
	return false;
}

bool lie_over(const Laid &one, const Laid &other, double outer_cm) {
	return near(walk(*one.path, one.from(), one.to(), 0.2), walk(*other.path, other.from(), other.to(), 0.2), outer_cm);
}

bool lies_over(const Laid &one, const Standing &vessel, double outer_cm) {
	if (vessel.glass == nullptr) {
		return false;
	}
	const glass::Vessel &g = *vessel.glass;
	for (const Sample &p : walk(*one.path, one.from(), one.to(), 0.2)) {
		const double y = p.z - vessel.base;
		// (under its brim: the stretch begins at a brim it comes out of)
		if (y >= -0.5 * outer_cm && y < g.height - 1e-6 && std::abs(p.x - vessel.x) <= g.radius_outside(std::max(0.0, y)) + 0.5 * outer_cm) {
			return true;
		}
	}
	return false;
}

bool share_a_place(const Laid &one, const Laid &other, double outer_cm) {
	for (const Inside &a : insides(one)) {
		for (const Inside &b : insides(other)) {
			if (a.item == b.item && near(walk(*one.path, a.from, a.to, 0.2), walk(*other.path, b.from, b.to, 0.2), outer_cm)) {
				return true;
			}
		}
	}
	return false;
}

std::vector<int> layers(std::span<const Laid> laid, std::span<const Standing> standing, double outer_cm) {
	const size_t n = laid.size();
	std::vector<uint8_t> over(n * n, 0);
	std::vector<uint8_t> own(n, 0); // it needs a layer of its own
	for (size_t i = 0; i < n; ++i) {
		for (const Standing &v : standing) {
			own[i] = own[i] || lies_over(laid[i], v, outer_cm);
		}
		for (size_t j = i + 1; j < n; ++j) {
			if (lie_over(laid[i], laid[j], outer_cm)) {
				over[i * n + j] = over[j * n + i] = 1;
				own[i] = own[j] = 1;
			}
		}
	}
	std::vector<int> out(n, 0);
	for (size_t i = 0; i < n; ++i) {
		if (!own[i]) {
			continue;
		}
		out[i] = -1;
		for (int layer = FIRST_LAYER; layer <= LAST_LAYER && out[i] < 0; ++layer) {
			bool held = false;
			for (size_t j = 0; j < i; ++j) {
				held = held || (over[i * n + j] && out[j] == layer);
			}
			if (!held) {
				out[i] = layer;
			}
		}
	}
	return out;
}

double Pictured::picture(double plane_m) const {
	if (along.empty()) {
		return plane_m;
	}
	if (plane_m <= along.front().first) {
		return along.front().second;
	}
	for (size_t k = 1; k < along.size(); ++k) {
		if (plane_m <= along[k].first) {
			const double span = along[k].first - along[k - 1].first;
			const double share = span > 0.0 ? (plane_m - along[k - 1].first) / span : 0.0;
			return along[k - 1].second + share * (along[k].second - along[k - 1].second);
		}
	}
	return along.back().second;
}

Pictured pictured(std::span<const Point> points, double bend_cm, const End &a, const End &b, double depth_cm, double bridge_cm) {
	Pictured out;
	const chem::Path plane = plane_path(points, bend_cm);
	const double length = plane.length() * 100.0;
	const auto flat = [&](double depth) {
		// the plane's own path at a depth; a vessel's tube to its rim, the rest between
		std::vector<chem::Point3> at;
		for (const Point &p : points) {
			at.push_back(chem::Point3{ p.x * 0.01, -depth * 0.01, p.z * 0.01 });
		}
		out.path = chem::bent_path(at, bend_cm * 0.01);
		out.along = { { 0.0, 0.0 }, { plane.length(), plane.length() } };
		// (Stage 100) each vessel's stretch no more than half the tubing where both ends are in vessels; with one end
		// free, all it needs: a tube standing in a beaker, more than half of it inside, was cut in two inside the beaker,
		// and three such tubes were six bodies about one vessel, more than a complex holds (the lower halves were not
		// drawn)
		const double most_a = b.item >= 0 ? 0.5 * length : length, most_b = a.item >= 0 ? 0.5 * length : length;
		const double first = a.item >= 0 ? std::min(a.rim + OVER_RIM, most_a) : 0.0, last = b.item >= 0 ? std::max(first, length - std::min(b.rim + OVER_RIM, most_b)) : length;
		out.cuts[0] = out.cuts[1] = first * 0.01;
		out.cuts[2] = out.cuts[3] = last * 0.01;
	};
	if (!plane.good()) {
		return out;
	}
	const bool in_a = a.item >= 0, in_b = b.item >= 0;
	if (!(depth_cm > 0.0) || (!in_a && !in_b)) {
		flat(depth_cm > 0.0 ? depth_cm : 0.0);
		return out;
	}
	// The points' places along the polyline through them (a place on the path is brought to it by the run it is
	// nearest), and each bridge's two ends there
	std::vector<double> t(points.size(), 0.0);
	for (size_t k = 1; k < points.size(); ++k) {
		t[k] = t[k - 1] + chem::portable::hypot(points[k].x - points[k - 1].x, points[k].z - points[k - 1].z);
	}
	const double whole = t.back();
	const auto on_line = [&](double s_cm) {
		const chem::Point3 p3 = plane.point(s_cm * 0.01);
		const Point p{ p3.x * 100.0, p3.z * 100.0 };
		double best = 1e300, found = 0.0;
		for (size_t k = 1; k < points.size(); ++k) {
			const double dx = points[k].x - points[k - 1].x, dz = points[k].z - points[k - 1].z, run = t[k] - t[k - 1];
			const double f = std::clamp(((p.x - points[k - 1].x) * dx + (p.z - points[k - 1].z) * dz) / (run * run), 0.0, 1.0);
			const double d = chem::portable::hypot(p.x - (points[k - 1].x + f * dx), p.z - (points[k - 1].z + f * dz));
			if (d < best) {
				best = d;
				found = t[k - 1] + f * run;
			}
		}
		return found;
	};
	// (a bridge's turn begins over the rim: its corner a bend's width higher, where the run is long enough for it)
	double rim_a = in_a ? on_line(std::min(a.rim, length)) : 0.0, rim_b = in_b ? on_line(std::max(0.0, length - b.rim)) : whole;
	for (size_t k = 1; k + 1 < points.size() && in_a; ++k) {
		if (t[k] > rim_a + 1e-9) {
			rim_a = std::max(rim_a, std::min(rim_a + OVER_RIM + bend_cm, t[k] - bend_cm - 0.05));
			break;
		}
	}
	for (size_t k = points.size() - 1; k-- > 1 && in_b;) {
		if (t[k] < rim_b - 1e-9) {
			rim_b = std::min(rim_b, std::max(rim_b - OVER_RIM - bend_cm, t[k] + bend_cm + 0.05));
			break;
		}
	}
	if (!(rim_b - rim_a > 4.0 * bend_cm)) { // (no room between the rims for a bridge)
		flat(0.0);
		return out;
	}
	const double room = rim_b - rim_a;
	const double run = std::min(bridge_cm, in_a && in_b ? 0.5 * room : room);
	double ramp_a = in_a ? rim_a + run : 0.0, ramp_b = in_b ? rim_b - run : whole;
	// a bridge's far end comes to a point of the path that is near it (a bend's own turn there, not one more beside it)
	const double snap = 2.5 * bend_cm;
	for (size_t k = 1; k + 1 < points.size(); ++k) {
		if (in_a && std::abs(t[k] - ramp_a) < snap && t[k] > rim_a + bend_cm) {
			ramp_a = t[k];
		}
		if (in_b && std::abs(t[k] - ramp_b) < snap && t[k] < rim_b - bend_cm) {
			ramp_b = t[k];
		}
	}
	if (ramp_b < ramp_a) {
		ramp_a = ramp_b = 0.5 * (rim_a + rim_b);
	}
	const auto depth_at = [&](double at) {
		if (in_a && at <= rim_a) {
			return 0.0;
		}
		if (in_b && at >= rim_b) {
			return 0.0;
		}
		if (in_a && at < ramp_a) {
			return depth_cm * (at - rim_a) / (ramp_a - rim_a);
		}
		if (in_b && at > ramp_b) {
			return depth_cm * (rim_b - at) / (rim_b - ramp_b);
		}
		return depth_cm;
	};
	// the points, and one more at each bridge's end that is at none of them
	std::vector<double> stops(t.begin(), t.end());
	for (const double extra : { in_a ? rim_a : -1.0, in_a ? ramp_a : -1.0, in_b ? ramp_b : -1.0, in_b ? rim_b : -1.0 }) {
		bool there = extra < 0.0;
		for (const double s : stops) {
			there = there || std::abs(s - extra) < 1e-6;
		}
		if (!there) {
			stops.push_back(extra);
		}
	}
	std::sort(stops.begin(), stops.end());
	const auto place = [&](double at) {
		size_t k = 1;
		while (k + 1 < points.size() && t[k] < at) {
			++k;
		}
		const double span = t[k] - t[k - 1], f = span > 0.0 ? std::clamp((at - t[k - 1]) / span, 0.0, 1.0) : 0.0;
		return chem::Point3{ (points[k - 1].x + f * (points[k].x - points[k - 1].x)) * 0.01, -depth_at(at) * 0.01, (points[k - 1].z + f * (points[k].z - points[k - 1].z)) * 0.01 };
	};
	for (const double fillet : { bend_cm, 0.6 * bend_cm }) {
		std::vector<chem::PathVertex> vertices;
		for (size_t k = 0; k < stops.size(); ++k) {
			vertices.push_back(chem::PathVertex{ place(stops[k]), k > 0 && k + 1 < stops.size() ? fillet * 0.01 : 0.0 });
		}
		// (a stop on a straight run with the same depth each side of it is no corner: left out)
		std::vector<chem::PathVertex> kept;
		for (size_t k = 0; k < vertices.size(); ++k) {
			if (k > 0 && k + 1 < vertices.size()) {
				const chem::Point3 &p = vertices[k - 1].at, &q = vertices[k].at, &r = vertices[k + 1].at;
				const double ux = q.x - p.x, uy = q.y - p.y, uz = q.z - p.z, vx = r.x - q.x, vy = r.y - q.y, vz = r.z - q.z;
				const double cx = uy * vz - uz * vy, cy = uz * vx - ux * vz, cz = ux * vy - uy * vx;
				const double dot = ux * vx + uy * vy + uz * vz;
				if (dot > 0.0 && cx * cx + cy * cy + cz * cz < 1e-18 * (ux * ux + uy * uy + uz * uz) * (vx * vx + vy * vy + vz * vz)) {
					continue;
				}
			}
			kept.push_back(vertices[k]);
		}
		out.path = chem::Path(kept);
		if (out.path.good()) {
			break;
		}
	}
	if (!out.path.good()) {
		flat(0.0);
		return out;
	}
	// The sections: a vessel's tube as far as the path lies in the placed layer's plane, the rest where it lies in the
	// tubing's own, a bridge between
	const double deep = -depth_cm * 0.01, total = out.path.length();
	const auto level = [&](const chem::PathPiece &piece, double y) {
		const chem::Point3 end = out.path.point(piece.start + piece.length);
		return std::abs(piece.from.y - y) < 1e-9 && std::abs(end.y - y) < 1e-9 && std::abs(piece.along.y) < 1e-9;
	};
	const std::vector<chem::PathPiece> &pieces = out.path.pieces();
	out.cuts[0] = out.cuts[1] = 0.0;
	out.cuts[2] = out.cuts[3] = total;
	if (in_a) {
		size_t k = 0;
		while (k < pieces.size() && level(pieces[k], 0.0)) {
			++k;
		}
		out.cuts[0] = k < pieces.size() ? pieces[k].start : total;
		while (k < pieces.size() && !level(pieces[k], deep)) {
			++k;
		}
		out.cuts[1] = k < pieces.size() ? pieces[k].start : total;
	}
	if (in_b) {
		size_t k = pieces.size();
		while (k > 0 && level(pieces[k - 1], 0.0)) {
			--k;
		}
		out.cuts[3] = k > 0 ? pieces[k - 1].start + pieces[k - 1].length : 0.0;
		while (k > 0 && !level(pieces[k - 1], deep)) {
			--k;
		}
		out.cuts[2] = k > 0 ? pieces[k - 1].start + pieces[k - 1].length : 0.0;
	}
	out.cuts[1] = std::max(out.cuts[0], out.cuts[1]);
	out.cuts[2] = std::max(out.cuts[1], out.cuts[2]);
	out.cuts[3] = std::max(out.cuts[2], out.cuts[3]);
	// a place along the plane's path, along the picture's: the picture's path as seen (its depth dropped) is the
	// plane's, but for a bend's width where a bridge turns
	double seen = 0.0;
	chem::Point3 last = out.path.point(0.0);
	out.along.push_back({ 0.0, 0.0 });
	const int n = std::max(2, static_cast<int>(std::ceil(total / 0.0005)));
	for (int k = 1; k <= n; ++k) {
		const double s = total * static_cast<double>(k) / static_cast<double>(n);
		const chem::Point3 p = out.path.point(s);
		seen += chem::portable::hypot(p.x - last.x, p.z - last.z);
		last = p;
		if (k % 8 == 0 || k == n) {
			out.along.push_back({ seen, s });
		}
	}
	for (auto &pair : out.along) { // (to the plane's own length, end to end)
		pair.first *= seen > 0.0 ? plane.length() / seen : 1.0;
	}
	return out;
}

std::vector<Point> hanging(const Point &from, const Point &to, double length_cm, double bend_cm, double floor_cm) {
	const auto length_of = [&](const std::vector<Point> &points) {
		const chem::Path path = plane_path(points, bend_cm);
		return path.good() ? path.length() * 100.0 : -1.0;
	};
	// the root of a rising or falling length between two values of one number of the shape
	const auto solve = [&](double from_value, double to_value, const auto &shape) {
		// (between two values next to each other where the shape can be made and the length is on either side)
		double lo = 0.0, hi = 0.0, at_lo = -1.0;
		bool found = false;
		const int samples = 480;
		double before = from_value, at_before = length_of(shape(from_value));
		for (int k = 1; k <= samples && !found; ++k) {
			const double value = from_value + (to_value - from_value) * static_cast<double>(k) / samples, at_value = length_of(shape(value));
			if (at_before >= 0.0 && at_value >= 0.0 && (at_before - length_cm) * (at_value - length_cm) <= 0.0) {
				lo = before;
				hi = value;
				at_lo = at_before;
				found = true;
			}
			before = value;
			at_before = at_value;
		}
		if (!found) {
			return std::vector<Point>();
		}
		for (int n = 0; n < 200 && hi - lo > 1e-13 * (1.0 + std::fabs(hi)); ++n) {
			const double mid = 0.5 * (lo + hi), at_mid = length_of(shape(mid));
			if (at_mid < 0.0) {
				return std::vector<Point>();
			}
			((at_mid - length_cm) * (at_lo - length_cm) > 0.0 ? lo : hi) = mid;
		}
		return shape(0.5 * (lo + hi));
	};
	const double low = std::min(from.z, to.z), across = std::fabs(to.x - from.x);
	const double left = std::min(from.x, to.x), right = std::max(from.x, to.x);
	const Point &first = from.x <= to.x ? from : to, &second = from.x <= to.x ? to : from;
	// down and out to each side, across at a height, up and in
	const auto loop = [&](double out, double z) {
		std::vector<Point> points{ first, Point{ left - out, z }, Point{ right + out, z }, second };
		if (!(from.x <= to.x)) {
			std::reverse(points.begin(), points.end());
		}
		return points;
	};
	std::vector<Point> hung;
	if (across < 3.0 * bend_cm) {
		// one over the other, or nearly: a loop three bends wide under the lower of the two, as deep as its length
		const double out = 1.5 * bend_cm - 0.5 * across;
		hung = solve(low - length_cm, low - bend_cm, [&](double z) { return loop(out, z); });
	} else {
		// a V: its lowest point midway, as deep as its length
		const double middle = 0.5 * (from.x + to.x);
		hung = solve(low - length_cm, low - bend_cm, [&](double z) { return std::vector<Point>{ from, Point{ middle, z }, to }; });
	}
	if (hung.empty() || hung[1].z >= floor_cm) {
		return hung; // (or it does not reach)
	}
	// along the floor: a stretch of it lying there, as short as its bends let it be (its legs slanting in to it) or
	// as long as its slack asks, to both sides of the two where it has more than lies between them
	return solve(-0.5 * across, length_cm, [&](double out) { return loop(out, floor_cm); });
}

} // namespace lab::tubing
