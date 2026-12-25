// The tracer (GAME_SPEC §12.3, Stage 20).
#include "lab/optics_trace.hpp"

#include "chem/optics.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <numbers>
#include <random>

namespace lab::trace {

// (Stage 1186) what a core's surfaces turned back whole on this thread, by surface (its `which`: 10 a drop's crater)
thread_local int64_t turned_whole_by[16] = {};
int64_t turned_whole(int which, bool reset) {
	const int64_t out = turned_whole_by[which & 15];
	if (reset) {
		std::fill(std::begin(turned_whole_by), std::end(turned_whole_by), 0);
	}
	return out;
}

namespace {

double dot(const Vec3 &a, const Vec3 &b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 along(const Vec3 &o, const Vec3 &u, double t) {
	return Vec3{ o.x + t * u.x, o.y + t * u.y, o.z + t * u.z };
}

// (Stage 96) a place and a way of a shape's frame in a piece's, and a piece's way back in the shape's
Vec3 into(const Piece &k, const Vec3 &p) {
	const Vec3 d{ p.x - k.o.x, p.y - k.o.y, p.z - k.o.z };
	return Vec3{ k.r[0][0] * d.x + k.r[0][1] * d.y + k.r[0][2] * d.z, k.r[1][0] * d.x + k.r[1][1] * d.y + k.r[1][2] * d.z, k.r[2][0] * d.x + k.r[2][1] * d.y + k.r[2][2] * d.z };
}
Vec3 turned_in(const Piece &k, const Vec3 &v) {
	return Vec3{ k.r[0][0] * v.x + k.r[0][1] * v.y + k.r[0][2] * v.z, k.r[1][0] * v.x + k.r[1][1] * v.y + k.r[1][2] * v.z, k.r[2][0] * v.x + k.r[2][1] * v.y + k.r[2][2] * v.z };
}
Vec3 turned_back(const Piece &k, const Vec3 &v) {
	return Vec3{ k.r[0][0] * v.x + k.r[1][0] * v.y + k.r[2][0] * v.z, k.r[0][1] * v.x + k.r[1][1] * v.y + k.r[2][1] * v.z, k.r[0][2] * v.x + k.r[1][2] * v.y + k.r[2][2] * v.z };
}

bool within(const Patch &p, const Vec3 &at) {
	constexpr double SLACK = 1.0e-9;
	if (p.sweep > 0.0) { // (Stage 96) about its frame's y, from x toward z
		const double around = std::atan2(at.z, at.x);
		if (around < -SLACK || around > p.sweep + SLACK) {
			return false;
		}
	}
	if (!(at.x >= p.lo.x - SLACK && at.x <= p.hi.x + SLACK && at.y >= p.lo.y - SLACK && at.y <= p.hi.y + SLACK && at.z >= p.lo.z - SLACK && at.z <= p.hi.z + SLACK)) {
		return false;
	}
	if (p.rho_lo > 0.0 || p.rho_hi < 1.0e299 || p.torus) {
		const double rho = std::sqrt(at.x * at.x + at.z * at.z);
		if (rho < p.rho_lo - SLACK || rho > p.rho_hi + SLACK) {
			return false;
		}
		if (p.torus) {
			// on its own arc of the circle, not the rest of it
			// how far round from the arc's start, in [0, 2 pi): within the arc's own sweep
			const double turn = 2.0 * std::numbers::pi;
			double d = std::fmod(std::atan2(at.y - p.cy, rho - p.major) - p.t_lo, turn);
			d = d < 0.0 ? d + turn : d;
			d = d > turn - 1.0e-9 ? d - turn : d;
			return d <= p.t_hi - p.t_lo + 1.0e-9;
		}
	}
	return true;
}

// where t along the ray keeps rho^2 = |o + t u|^2 (across) within [r0^2, r1^2]: up to two intervals
int rho_spans(const Vec3 &o, const Vec3 &u, double r0, double r1, double span[2][2]) {
	const double a = u.x * u.x + u.z * u.z, b = 2.0 * (o.x * u.x + o.z * u.z), c = o.x * o.x + o.z * o.z;
	if (a < 1.0e-18) {
		if (c < r0 * r0 || c > r1 * r1) {
			return 0;
		}
		span[0][0] = -1.0e300;
		span[0][1] = 1.0e300;
		return 1;
	}
	// rho^2(t) = a t^2 + b t + c: within the outer circle, and outside the inner one
	const double disc1 = b * b - 4.0 * a * (c - r1 * r1);
	if (disc1 <= 0.0) {
		return 0;
	}
	const double t1a = (-b - std::sqrt(disc1)) / (2.0 * a), t1b = (-b + std::sqrt(disc1)) / (2.0 * a);
	const double disc0 = b * b - 4.0 * a * (c - r0 * r0);
	if (r0 <= 0.0 || disc0 <= 0.0) {
		span[0][0] = t1a;
		span[0][1] = t1b;
		return 1;
	}
	const double t0a = (-b - std::sqrt(disc0)) / (2.0 * a), t0b = (-b + std::sqrt(disc0)) / (2.0 * a);
	span[0][0] = t1a;
	span[0][1] = t0a;
	span[1][0] = t0b;
	span[1][1] = t1b;
	return 2;
}

// a torus patch's nearest crossing after `after`, within its bounds: stepping along each span of the ray
// that is within its rings and its heights, halving where the quartic changes sign
double torus_hit(const Patch &p, const Vec3 &o, const Vec3 &u, double after) {
	double span[2][2];
	const int spans = rho_spans(o, u, std::max(0.0, p.rho_lo - 1.0e-9), p.rho_hi + 1.0e-9, span);
	for (int k = 0; k < spans; ++k) {
		double t0 = std::max(span[k][0], after), t1 = span[k][1];
		// and within its heights
		if (std::fabs(u.y) > 1.0e-18) {
			const double ya = (p.lo.y - 1.0e-9 - o.y) / u.y, yb = (p.hi.y + 1.0e-9 - o.y) / u.y;
			t0 = std::max(t0, std::min(ya, yb));
			t1 = std::min(t1, std::max(ya, yb));
		} else if (o.y < p.lo.y - 1.0e-9 || o.y > p.hi.y + 1.0e-9) {
			continue;
		}
		if (!(t1 > t0)) {
			continue;
		}
		// the quartic's coefficients along the ray from the span's start (no cancellation from a far origin):
		// S = rho^2 + (y - cy)^2 + major^2 - minor^2, P = S^2 - 4 major^2 rho^2
		const Vec3 s0 = along(o, u, t0);
		const double dy = s0.y - p.cy, m2 = p.major * p.major;
		const double a2 = u.x * u.x + u.z * u.z, a1 = 2.0 * (s0.x * u.x + s0.z * u.z), a0 = s0.x * s0.x + s0.z * s0.z;
		const double q2 = a2 + u.y * u.y, q1 = a1 + 2.0 * dy * u.y, q0 = a0 + dy * dy + m2 - p.minor * p.minor;
		const double c4 = q2 * q2, c3 = 2.0 * q2 * q1, c2 = q1 * q1 + 2.0 * q2 * q0 - 4.0 * m2 * a2, c1 = 2.0 * q1 * q0 - 4.0 * m2 * a1, c0 = q0 * q0 - 4.0 * m2 * a0;
		const auto f = [&](double tau) { return (((c4 * tau + c3) * tau + c2) * tau + c1) * tau + c0; };
		constexpr int STEPS = 48;
		const double length = t1 - t0;
		double ta = 0.0, fa = f(ta);
		for (int i = 1; i <= STEPS; ++i) {
			const double tb = length * i / STEPS, fb = f(tb);
			if ((fa < 0.0) != (fb < 0.0)) {
				double lo = ta, hi = tb;
				const bool rising = fb >= 0.0;
				while (hi - lo > 1.0e-13 * std::max(1.0, std::fabs(t0 + hi))) {
					const double mid = 0.5 * (lo + hi);
					((f(mid) >= 0.0) == rising ? hi : lo) = mid;
				}
				const double t = t0 + 0.5 * (lo + hi);
				if (t > after && within(p, along(o, u, t))) {
					return t;
				}
			}
			ta = tb;
			fa = fb;
		}
	}
	return -1.0;
}

// (Stage 172) A stream's surface at a place of its piece's frame: how far along the path its centre-line is nearest
// (`s`), how far the place is from it in the path's plane (`n`) and into the depth (`d`), how far that centre-line has
// fallen under where the stream leaves its vessel, its section there and f.
struct StreamAt {
	double s = 0.0, n = 0.0, d = 0.0, fallen = 0.0, a = 1.0, b = 1.0, f = 0.0;
};
StreamAt stream_at(const Patch &p, const Vec3 &q) {
	StreamAt at;
	const double major = p.t_hi;
	if (major > 0.0) { // an arc: about its frame's y, from its x toward its z
		const double rho = std::sqrt(q.x * q.x + q.z * q.z), c = rho > 0.0 ? q.x / rho : 1.0, sn = rho > 0.0 ? q.z / rho : 0.0;
		at.s = p.t_lo + major * std::atan2(q.z, q.x);
		at.n = rho - major;
		at.d = q.y;
		at.fallen = p.major - major * (p.cy * c + p.minor * sn);
	} else { // a run: along its frame's y
		at.s = p.t_lo + q.y;
		at.n = q.x;
		at.d = q.z;
		at.fallen = p.major - p.cy * q.y;
	}
	const Radii r = stream_radii(p, at.s, at.fallen);
	at.a = r.a;
	at.b = r.b;
	at.f = at.n * at.n / (r.b * r.b) + at.d * at.d / (r.a * r.a) - 1.0;
	return at;
}
// its nearest crossing after `after`, within its bounds: along each stretch of the ray within the piece's reach, a step
// each time no longer than the surface can be near (its f's root less one, by the lesser radius, by STREAM_STEP: the
// section changes along the path) and no shorter than a share of that radius (STREAM_LEAST outside it, STREAM_WITHIN
// in it; the radius taken as STREAM_THIN cm at the least, at a nose), and halving where f changes sign.
// (Stage 174: how near the surface can be is by the section's radius as it is, not that least: past a cut stream's
// end its section is nothing, and a step by the least radius there went over the whole stream)
constexpr double STREAM_STEP = 0.35, STREAM_LEAST = 0.05, STREAM_WITHIN = 0.25, STREAM_THIN = 0.02;
constexpr int STREAM_STEPS = 320; // (Stage 174: a lip's thin tongue, seen along its depth, takes a hundred and more)
double stream_hit(const Patch &p, const Vec3 &o, const Vec3 &u, double after) {
	double span[2][2] = { { -1.0e300, 1.0e300 }, { 0.0, 0.0 } };
	int spans = 1;
	// (a ray more along an arc's axis than across it is held by the piece's box alone: the pass's way, whose ring's
	// quadratic is all rounding there in single precision)
	if (p.t_hi > 0.0 && u.x * u.x + u.z * u.z >= 0.25) {
		spans = rho_spans(o, u, std::max(0.0, p.rho_lo - 1.0e-9), p.rho_hi + 1.0e-9, span);
	}
	const double lo[3] = { p.lo.x, p.lo.y, p.lo.z }, hi[3] = { p.hi.x, p.hi.y, p.hi.z }, from[3] = { o.x, o.y, o.z }, way[3] = { u.x, u.y, u.z };
	for (int k = 0; k < spans; ++k) {
		double t0 = std::max(span[k][0], after), t1 = span[k][1];
		for (int axis = 0; axis < 3 && t1 > t0; ++axis) { // and within its box
			if (std::fabs(way[axis]) > 1.0e-18) {
				const double ta = (lo[axis] - 1.0e-9 - from[axis]) / way[axis], tb = (hi[axis] + 1.0e-9 - from[axis]) / way[axis];
				t0 = std::max(t0, std::min(ta, tb));
				t1 = std::min(t1, std::max(ta, tb));
			} else if (from[axis] < lo[axis] - 1.0e-9 || from[axis] > hi[axis] + 1.0e-9) {
				t1 = t0;
			}
		}
		if (!(t1 > t0)) {
			continue;
		}
		double t = t0;
		StreamAt here = stream_at(p, along(o, u, t));
		for (int i = 0; i < STREAM_STEPS && t < t1; ++i) {
			// (within it a longer least step: its far side is no nearer than its section is across, but for a sliver)
			const double least = std::max(std::min(here.a, here.b), STREAM_THIN);
			const double step = std::max(STREAM_STEP * std::fabs(std::sqrt(here.f + 1.0) - 1.0) * std::min(here.a, here.b), (here.f < 0.0 ? STREAM_WITHIN : STREAM_LEAST) * least);
			const double next = std::min(t + step, t1);
			const StreamAt there = stream_at(p, along(o, u, next));
			if ((here.f < 0.0) != (there.f < 0.0)) {
				double a = t, b = next;
				const bool rising = there.f >= 0.0;
				while (b - a > 1.0e-13 * std::max(1.0, std::fabs(b))) {
					const double mid = 0.5 * (a + b);
					((stream_at(p, along(o, u, mid)).f >= 0.0) == rising ? b : a) = mid;
				}
				const double root = 0.5 * (a + b);
				if (root > after && within(p, along(o, u, root))) {
					return root;
				}
			}
			t = next;
			here = there;
		}
	}
	return -1.0;
}
// its f's gradient at a place of its piece's frame: across the section in closed form, along the path by f a little
// way on and a little way back at the same place of the section
Vec3 stream_normal(const Patch &p, const Vec3 &q) {
	constexpr double H = 1.0e-3;
	const StreamAt at = stream_at(p, q);
	const double major = p.t_hi, fn = 2.0 * at.n / (at.b * at.b), fd = 2.0 * at.d / (at.a * at.a);
	if (major > 0.0) {
		const double rho = std::sqrt(q.x * q.x + q.z * q.z);
		if (!(rho > 0.0)) {
			return Vec3{ 0.0, fd, 0.0 };
		}
		const double c = q.x / rho, sn = q.z / rho, turn = H / major, ct = std::cos(turn), st = std::sin(turn);
		const Vec3 on{ ct * q.x - st * q.z, q.y, st * q.x + ct * q.z }, back{ ct * q.x + st * q.z, q.y, -st * q.x + ct * q.z };
		const double fs = (stream_at(p, on).f - stream_at(p, back).f) / (2.0 * H) * major / rho;
		return Vec3{ fn * c - fs * sn, fd, fn * sn + fs * c };
	}
	const double fs = (stream_at(p, Vec3{ q.x, q.y + H, q.z }).f - stream_at(p, Vec3{ q.x, q.y - H, q.z }).f) / (2.0 * H);
	return Vec3{ fn, fs, fd };
}

// a patch's nearest crossing after `after` along a ray in the patch's own frame, within its bounds (-1: none)
double patch_hit(const Patch &p, const Vec3 &o, const Vec3 &u, double after) {
	if (p.torus) {
		return torus_hit(p, o, u, after);
	}
	if (p.stream) {
		return stream_hit(p, o, u, after);
	}
	// f(o + t u) = A t^2 + B t + C
	const double a = p.a.x * u.x * u.x + p.a.y * u.y * u.y + p.a.z * u.z * u.z;
	const double b = 2.0 * (p.a.x * o.x * u.x + p.a.y * o.y * u.y + p.a.z * o.z * u.z) + dot(p.l, u);
	const double c = p.a.x * o.x * o.x + p.a.y * o.y * o.y + p.a.z * o.z * o.z + dot(p.l, o) + p.c;
	double roots[2];
	int count = 0;
	if (std::fabs(a) < 1.0e-14) {
		if (std::fabs(b) > 1.0e-14) {
			roots[count++] = -c / b;
		}
	} else {
		const double disc = b * b - 4.0 * a * c;
		if (disc >= 0.0) {
			// the stable pair: no cancellation in the smaller root
			const double q = -0.5 * (b + (b < 0.0 ? -1.0 : 1.0) * std::sqrt(disc));
			roots[count++] = q / a;
			if (q != 0.0) {
				roots[count++] = c / q;
			}
		}
	}
	double nearest = 1.0e300;
	for (int k = 0; k < count; ++k) {
		if (roots[k] > after && roots[k] < nearest && within(p, along(o, u, roots[k]))) {
			nearest = roots[k];
		}
	}
	return nearest < 1.0e299 ? nearest : -1.0;
}

// The nearest patch of a shape that a ray of the shape's frame meets after `after`, nearer than `best` (in lengths
// of the ray over `scale`): the patch, and `best` then how far; -1: none. (Stage 96) A patch of a piece is met in
// the piece's frame: a turn and a place, so how far along the ray is the same in every frame.
int shape_hit(const Shape &shape, const Vec3 &o, const Vec3 &u, double after, double scale, double &best) {
	int hit = -1, in = -1;
	Vec3 op = o, up = u;
	for (size_t i = 0; i < shape.patches.size(); ++i) {
		const Patch &p = shape.patches[i];
		if (p.piece != in) {
			in = p.piece;
			const bool own = in < 0 || in >= static_cast<int>(shape.pieces.size());
			op = own ? o : into(shape.pieces[static_cast<size_t>(in)], o);
			up = own ? u : turned_in(shape.pieces[static_cast<size_t>(in)], u);
		}
		const double t = patch_hit(p, op, up, after);
		if (t > after && t / scale < best) {
			best = t / scale;
			hit = static_cast<int>(i);
		}
	}
	return hit;
}

// a patch's normal at a place of its shape's frame, in that frame (not a unit): the gradient of its f
Vec3 patch_normal(const Shape &shape, const Patch &p, const Vec3 &at) {
	const bool own = p.piece < 0 || p.piece >= static_cast<int>(shape.pieces.size());
	const Vec3 q = own ? at : into(shape.pieces[static_cast<size_t>(p.piece)], at);
	Vec3 n{ 2.0 * p.a.x * q.x + p.l.x, 2.0 * p.a.y * q.y + p.l.y, 2.0 * p.a.z * q.z + p.l.z };
	if (p.torus) {
		const double rho = std::sqrt(q.x * q.x + q.z * q.z);
		const double k = rho > 0.0 ? 2.0 * (rho - p.major) / rho : 0.0;
		n = Vec3{ k * q.x, 2.0 * (q.y - p.cy), k * q.z };
	} else if (p.stream) {
		n = stream_normal(p, q);
	}
	return own ? n : turned_back(shape.pieces[static_cast<size_t>(p.piece)], n);
}

} // namespace

namespace {

// what is at a place in a core: its liquid (CORE), the air over it (CORE_AIR), or its sediment (4)
constexpr int SEDIMENT = 4;
// (Stage 96) the places along a ray where what it is in may change: a vessel's six, a tube's interfaces
constexpr int INSIDE_MOST = 20;
// (Stage 1186, GAME_SPEC §11 A splash) a drop's crater: a place's shares of its half axes, across and up
double crater_q(const Inside &in, const Vec3 &p) {
	return (p.x * in.up_y - p.y * in.up_x - in.crater_x) / in.crater_half;
}
double crater_v(const Inside &in, const Vec3 &p) {
	return (in.up_x * p.x + in.up_y * p.y - (in.liquid_level - in.crater_under)) / in.crater_depth;
}
bool in_crater(const Inside &in, const Vec3 &p) {
	if (!(in.crater_half > 0.0) || !(in.crater_depth > 0.0)) {
		return false;
	}
	const double q = crater_q(in, p), w = p.z / in.crater_half, v = crater_v(in, p);
	return q * q + w * w + v * v <= 1.0;
}
bool in_core(int medium) {
	return medium == CORE || medium == CORE_AIR || medium >= SLUG;
}
const Slug *slug_of(const Inside *in, int medium) {
	return in != nullptr && medium >= SLUG && medium - SLUG < in->slug_count ? &in->slugs[static_cast<size_t>(medium - SLUG)] : nullptr;
}
// the piece of a tube that holds a length along its path (the first of two that meet there)
const Piece *piece_at(const Shape &tube, double s) {
	for (const Piece &k : tube.pieces) {
		if (k.length > 0.0 && s >= k.from && s <= k.from + k.length) {
			return &k;
		}
	}
	return nullptr;
}
// a tube's interfaces a ray may cross: each the plane across its piece at its length, where the ray meets it
// within the bore (the same plane cuts other pieces too: not there)
int tube_crossings(const Inside &in, const Vec3 &o, const Vec3 &u, double t[INSIDE_MOST], int which[INSIDE_MOST]) {
	int count = 0;
	const Shape &tube = *in.tube;
	const double reach = (tube.bore + 1.0e-6) * (tube.bore + 1.0e-6);
	for (int j = 0; j + 1 < in.slug_count && count < INSIDE_MOST; ++j) {
		const double s = in.slugs[static_cast<size_t>(j)].to;
		const Piece *k = piece_at(tube, s);
		if (k == nullptr) {
			continue;
		}
		const Vec3 q = into(*k, o), v = turned_in(*k, u);
		double at = 0.0;
		bool met = false;
		if (k->major > 0.0) {
			const double a = (s - k->from) / k->major, cs = std::cos(a), sn = std::sin(a);
			const double falls = -sn * v.x + cs * v.z;
			if (std::fabs(falls) > 1.0e-14) {
				at = -(-sn * q.x + cs * q.z) / falls;
				const Vec3 p = along(q, v, at);
				const double rho = p.x * cs + p.z * sn; // out from the axis, in the half-plane
				met = rho > 0.0 && (rho - k->major) * (rho - k->major) + p.y * p.y <= reach;
			}
		} else if (std::fabs(v.y) > 1.0e-14) {
			at = (s - k->from - q.y) / v.y;
			const Vec3 p = along(q, v, at);
			met = p.x * p.x + p.z * p.z <= reach;
		}
		if (met) {
			t[count] = at;
			which[count++] = INSIDE_MOST + j;
		}
	}
	return count;
}
// (Stage 165) an edge's arc: its height over the level, `from_edge` from the glass (lab/surface.hpp, Arc::over)
double arc_over(double height, double width, double from_edge) {
	if (height == 0.0 || from_edge >= width) {
		return 0.0;
	}
	const double r = (width * width + height * height) / (2.0 * std::fabs(height)), u = width - std::max(from_edge, 0.0);
	const double high = r - std::sqrt(std::max(r * r - u * u, 0.0));
	return height < 0.0 ? -high : high;
}
// the surface's height over the level at a place of its footprint: `along` and `into` from its middle, as shares of
// its half axes (lab/surface.hpp, over)
double edge_over(const Inside &in, double along, double into) {
	const double q = std::sqrt(along * along + into * into);
	const double share = q > 0.0 ? 0.5 * (1.0 + along / q) : 0.5;
	// (within EDGE_LEAST of the glass as at that distance: the pass's own rule, for single precision's sake)
	constexpr double EDGE_LEAST = 5.0e-4;
	return arc_over(in.lo_height + (in.hi_height - in.lo_height) * share, in.lo_width + (in.hi_width - in.lo_width) * share, std::max((1.0 - std::min(q, 1.0)) * in.foot_across, EDGE_LEAST));
}
// how far a place stands over the liquid's surface, by the room's up (under it: less than nothing)
double edge_gap(const Inside &in, const Vec3 &p) {
	const double along = ((p.x - in.foot_x) * in.up_y - (p.y - in.foot_y) * in.up_x) / in.foot_across, into = p.z / in.foot_deep;
	return in.up_x * p.x + in.up_y * p.y - in.liquid_level - edge_over(in, along, into);
}
bool edged(const Inside &in) {
	return in.liquid && in.edge > 0 && in.foot_across > 0.0 && in.foot_deep > 0.0;
}

int medium_at(const Inside &in, const Vec3 &p) {
	if (in.tube != nullptr) { // (Stage 96) the slug that holds the place
		double s = 0.0;
		if (in.slug_count <= 0 || !place_along(*in.tube, p, s)) {
			return CORE_AIR;
		}
		int j = 0;
		while (j + 1 < in.slug_count && s >= in.slugs[static_cast<size_t>(j)].to) {
			++j;
		}
		return SLUG + j;
	}
	const double level = in.up_x * p.x + in.up_y * p.y;
	// (how far across from a cone's middle, along the level's line: the room's up turned a quarter round)
	const auto in_cone = [&](double x, double y, double across, double deep, double narrowing) {
		if (!(narrowing >= 0.0) || !(across > 0.0) || !(deep > 0.0)) {
			return false;
		}
		const double q = ((p.x - x) * in.up_y - (p.y - y) * in.up_x) / across, w = p.z / deep;
		return q * q + w * w <= narrowing * narrowing;
	};
	// (Stage 891) a thin opaque sediment covers the cells of its floor whose number is not under its open share (the pass's
	// `covers`, its hash bit for bit: bubble_mix's lattice, coat_hash and coat_unit)
	const auto covers = [&]() {
		if (!(in.open > 0.0)) {
			return true;
		}
		const auto mix = [](uint32_t x) {
			x = x ^ (x >> 16u);
			x = x * 2146121005u;
			x = x ^ (x >> 15u);
			x = x * 2221713035u;
			x = x ^ (x >> 16u);
			return x;
		};
		constexpr double CELL_CM = 0.002;
		constexpr int SEED = 891;
		const float along = static_cast<float>(p.x) * static_cast<float>(in.up_y) - static_cast<float>(p.y) * static_cast<float>(in.up_x);
		const int i = static_cast<int>(std::floor(along / static_cast<float>(CELL_CM))), j = static_cast<int>(std::floor(static_cast<float>(p.z) / static_cast<float>(CELL_CM)));
		uint32_t h = mix(static_cast<uint32_t>(SEED) + 7919u);
		h = mix(h + static_cast<uint32_t>(0 + 4096));
		h = mix(h + static_cast<uint32_t>(i));
		h = mix(h + static_cast<uint32_t>(j));
		return static_cast<double>(h >> 8u) / 16777216.0 >= in.open;
	};
	if (in.solid && (((in.block ? p.y : level) <= in.solid_level && covers()) || (in.pile > 0.0 && level - in.solid_level <= in.pile && in_cone(in.pile_x, in.pile_y, in.pile_across, in.pile_deep, 1.0 - (level - in.solid_level) / in.pile)))) {
		return SEDIMENT;
	}
	// (Stage 645, GAME_SPEC §11 What floats) what floats stands over its liquid's surface by what of it is lighter than what
	// it displaces: a slab holds its level over the surface too, and the heap it stood as on its floor stands on it
	if (in.liquid && in.raft > 0.0 && level > in.raft_level && level - in.raft_level <= in.raft && in_cone(in.raft_x, in.raft_y, in.raft_across, in.raft_deep, 1.0 - (level - in.raft_level) / in.raft)) {
		return SEDIMENT;
	}
	for (size_t k = 0; in.liquid && in.slabs_over && level > in.liquid_level && k < in.slab_to.size(); ++k) {
		if (level > in.slab_from[k] && level < in.slab_to[k]) {
			return SEDIMENT;
		}
	}
	// (Stage 165) under its surface, where that is not level; a pool, within its footprint
	bool under = level <= in.liquid_level;
	if (edged(in)) {
		const double along = ((p.x - in.foot_x) * in.up_y - (p.y - in.foot_y) * in.up_x) / in.foot_across, into = p.z / in.foot_deep;
		under = level <= in.liquid_level + edge_over(in, along, into) && (in.edge < 2 || along * along + into * into <= 1.0);
	}
	if (in.liquid && under &&
			!(in.vortex > 0.0 && level <= in.liquid_level && in.liquid_level - level <= in.vortex && in_cone(in.vortex_x, in.vortex_y, in.vortex_across, in.vortex_deep, 1.0 - (in.liquid_level - level) / in.vortex)) && !in_crater(in, p)) {
		for (size_t k = 0; k < in.slab_to.size(); ++k) { // (Stage 485)
			if (level > in.slab_from[k] && level < in.slab_to[k]) {
				return SEDIMENT;
			}
		}
		if (in.slug_count >= 2) { // (Stage 127) its strata: the one that holds the place
			const int strata = std::min(in.slug_count, STRATA_MOST);
			int j = 0;
			while (j + 1 < strata && level > in.slugs[static_cast<size_t>(j)].to) {
				++j;
			}
			return SLUG + j;
		}
		return CORE;
	}
	return CORE_AIR;
}

// the surfaces within a core that a ray from o along u may cross (up to six places along it), and at one of
// them the surface's normal: 0 the liquid's level, 1 the sediment's, 2 the vortex's cone, 3 the pile's; (Stage 127)
// 4 and on the boundaries between its strata, from the lowest; (Stage 165) 7 its surface's edge, 8 a pool's end;
// (Stage 645) 9 the heap of what floats
int inside_crossings(const Inside &in, const Vec3 &o, const Vec3 &u, double t[INSIDE_MOST], int which[INSIDE_MOST]) {
	if (in.tube != nullptr) {
		return tube_crossings(in, o, u, t, which);
	}
	int count = 0;
	const double level = in.up_x * o.x + in.up_y * o.y, rising = in.up_x * u.x + in.up_y * u.y;
	if (in.liquid && std::fabs(rising) > 1.0e-14) {
		t[count] = (in.liquid_level - level) / rising;
		which[count++] = 0;
	}
	const double over = in.block ? u.y : rising; // (Stage 554: a block's top, across its vessel's axis)
	if (in.solid && std::fabs(over) > 1.0e-14) {
		t[count] = (in.solid_level - (in.block ? o.y : level)) / over;
		which[count++] = 1;
	}
	for (size_t k = 0; in.liquid && k < in.slab_to.size() && std::fabs(rising) > 1.0e-14; ++k) { // (Stage 485: the face it comes to)
		if (in.slab_to[k] > in.slab_from[k]) {
			t[count] = ((rising > 0.0 ? in.slab_from[k] : in.slab_to[k]) - level) / rising;
			which[count++] = 1;
		}
	}
	for (int j = 0; in.liquid && j + 1 < std::min(in.slug_count, STRATA_MOST) && std::fabs(rising) > 1.0e-14; ++j) {
		t[count] = (in.slugs[static_cast<size_t>(j)].to - level) / rising;
		which[count++] = 4 + j;
	}
	const auto cone = [&](int kind, double x, double y, double across, double deep, double h0, double h1) {
		if (!(across > 0.0) || !(deep > 0.0)) {
			return;
		}
		// q^2 + w^2 = h^2, each straight along the ray
		const double q0 = ((o.x - x) * in.up_y - (o.y - y) * in.up_x) / across, q1 = (u.x * in.up_y - u.y * in.up_x) / across, w0 = o.z / deep, w1 = u.z / deep;
		const double a = q1 * q1 + w1 * w1 - h1 * h1, b = 2.0 * (q0 * q1 + w0 * w1 - h0 * h1), c = q0 * q0 + w0 * w0 - h0 * h0;
		if (std::fabs(a) < 1.0e-14) {
			if (std::fabs(b) > 1.0e-14) {
				t[count] = -c / b;
				which[count++] = kind;
			}
			return;
		}
		const double disc = b * b - 4.0 * a * c;
		if (disc >= 0.0) {
			const double q = -0.5 * (b + (b < 0.0 ? -1.0 : 1.0) * std::sqrt(disc));
			t[count] = q / a;
			which[count++] = kind;
			if (q != 0.0) {
				t[count] = c / q;
				which[count++] = kind;
			}
		}
	};
	if (in.liquid && in.vortex > 0.0) {
		cone(2, in.vortex_x, in.vortex_y, in.vortex_across, in.vortex_deep, 1.0 - (in.liquid_level - level) / in.vortex, rising / in.vortex);
	}
	if (in.solid && in.pile > 0.0) {
		cone(3, in.pile_x, in.pile_y, in.pile_across, in.pile_deep, 1.0 - (level - in.solid_level) / in.pile, -rising / in.pile);
	}
	if (in.liquid && in.raft > 0.0) { // (Stage 645) the heap of what floats
		cone(9, in.raft_x, in.raft_y, in.raft_across, in.raft_deep, 1.0 - (level - in.raft_level) / in.raft, -rising / in.raft);
	}
	if (in.liquid && in.crater_half > 0.0 && in.crater_depth > 0.0) { // (Stage 1186) a drop's crater: q^2 + w^2 + v^2 = 1 along the ray
		const double q0 = crater_q(in, o), q1 = (u.x * in.up_y - u.y * in.up_x) / in.crater_half, w0 = o.z / in.crater_half, w1 = u.z / in.crater_half;
		const double v0 = crater_v(in, o), v1 = rising / in.crater_depth;
		const double a = q1 * q1 + w1 * w1 + v1 * v1, b = 2.0 * (q0 * q1 + w0 * w1 + v0 * v1), c = q0 * q0 + w0 * w0 + v0 * v0 - 1.0;
		const double disc = b * b - 4.0 * a * c;
		if (a > 1.0e-14 && disc >= 0.0) {
			for (const double at : { (-b - std::sqrt(disc)) / (2.0 * a), (-b + std::sqrt(disc)) / (2.0 * a) }) {
				if (count < INSIDE_MOST) {
					t[count] = at;
					which[count++] = 10;
				}
			}
		}
	}
	if (edged(in)) {
		// (Stage 165) Its surface's edge. Over the footprint the surface is a height over the level that changes only
		// in the ring its edge's arc is wide; along the ray, the places where it enters and leaves that ring and the
		// footprint (each a circle in the footprint's own measure: two roots) part stretches in each of which the ray
		// crosses the surface once at most but for a graze. In each, and in its halves, a change of side is found
		// and halved to the place.
		const double a0 = ((o.x - in.foot_x) * in.up_y - (o.y - in.foot_y) * in.up_x) / in.foot_across, a1 = (u.x * in.up_y - u.y * in.up_x) / in.foot_across;
		const double w0 = o.z / in.foot_deep, w1 = u.z / in.foot_deep;
		const auto ring = [&](double r, double &first, double &second) {
			first = second = -1.0;
			const double a = a1 * a1 + w1 * w1, b = 2.0 * (a0 * a1 + w0 * w1), c = a0 * a0 + w0 * w0 - r * r;
			const double disc = b * b - 4.0 * a * c;
			if (a > 1.0e-14 && disc >= 0.0) {
				first = (-b - std::sqrt(disc)) / (2.0 * a);
				second = (-b + std::sqrt(disc)) / (2.0 * a);
			}
		};
		double in0, in1, out0, out1, far0, far1;
		const double flat_within = std::max(1.0 - std::max(in.lo_width, in.hi_width) / in.foot_across, 0.0);
		ring(flat_within, in0, in1);
		ring(1.0, out0, out1);
		ring(3.0, far0, far1);
		if (in.edge >= 2) { // a pool ends at its footprint
			for (const double at : { out0, out1 }) {
				if (count < INSIDE_MOST) {
					t[count] = at;
					which[count++] = 8;
				}
			}
		}
		// where the ray is between the lowest and the highest the surface stands, and no further than well past it
		const double lowest = in.liquid_level + std::min(std::min(in.lo_height, in.hi_height), 0.0), highest = in.liquid_level + std::max(std::max(in.lo_height, in.hi_height), 0.0);
		double from = 1.0e-9, to = far1 > 0.0 ? far1 : 1.0e300;
		if (std::fabs(rising) > 1.0e-14) {
			const double t_low = (lowest - level) / rising, t_high = (highest - level) / rising;
			from = std::max(from, std::min(t_low, t_high) - 1.0e-9);
			to = std::min(to, std::max(t_low, t_high) + 1.0e-9);
		} else if (level < lowest || level > highest) {
			to = from;
		}
		const auto gap = [&](double at) { return edge_gap(in, along(o, u, at)); };
		double here = from, gap_here = to > from && to < 1.0e299 ? gap(here) : 0.0;
		for (int i = 0; i < 8 && here < to && to < 1.0e299; ++i) {
			double next = to;
			for (const double at : { in0, in1, out0, out1 }) {
				if (at > here + 1.0e-12 && at < next) {
					next = at;
				}
			}
			// (a stretch within the ring's inner circle is over the level part of the surface: the level's own to
			// meet, surface 0, and not this one's too)
			const double along_mid = a0 + a1 * 0.5 * (here + next), into_mid = w0 + w1 * 0.5 * (here + next);
			const bool level_part = along_mid * along_mid + into_mid * into_mid < flat_within * flat_within;
			for (int part = 0; part < 2; ++part) {
				const double stop = part == 0 ? 0.5 * (here + next) : next, gap_stop = gap(stop);
				if (!level_part && (gap_here > 0.0) != (gap_stop > 0.0)) {
					double lo = here, hi = stop;
					for (int k = 0; k < 60; ++k) {
						const double mid = 0.5 * (lo + hi);
						((gap(mid) > 0.0) == (gap_here > 0.0) ? lo : hi) = mid;
					}
					if (count < INSIDE_MOST) {
						t[count] = 0.5 * (lo + hi);
						which[count++] = 7;
					}
				}
				here = stop;
				gap_here = gap_stop;
			}
		}
	}
	return count;
}

Vec3 inside_normal(const Inside &in, int which, const Vec3 &p) {
	if (in.tube != nullptr && which >= INSIDE_MOST) { // (Stage 96) across the bore: along a run, about an arc
		const double s = in.slugs[static_cast<size_t>(which - INSIDE_MOST)].to;
		const Piece *k = piece_at(*in.tube, s);
		if (k == nullptr) {
			return Vec3{ 0.0, 1.0, 0.0 };
		}
		const double a = k->major > 0.0 ? (s - k->from) / k->major : 0.0;
		return turned_back(*k, k->major > 0.0 ? Vec3{ -std::sin(a), 0.0, std::cos(a) } : Vec3{ 0.0, 1.0, 0.0 });
	}
	if (which == 7 || which == 8) { // (Stage 165) its surface's edge: up, less how its height goes across; a pool's end: outward
		const double along = ((p.x - in.foot_x) * in.up_y - (p.y - in.foot_y) * in.up_x) / in.foot_across, into = p.z / in.foot_deep;
		if (which == 8) {
			return Vec3{ 2.0 * along * in.up_y / in.foot_across, -2.0 * along * in.up_x / in.foot_across, 2.0 * into / in.foot_deep };
		}
		constexpr double STEP = 1.0e-3; // (the pass's own: EDGE_STEP)
		const double by_along = (edge_over(in, along + STEP, into) - edge_over(in, along - STEP, into)) / (2.0 * STEP);
		const double by_into = (edge_over(in, along, into + STEP) - edge_over(in, along, into - STEP)) / (2.0 * STEP);
		return Vec3{ in.up_x - by_along * in.up_y / in.foot_across, in.up_y + by_along * in.up_x / in.foot_across, -by_into / in.foot_deep };
	}
	if (which == 10) { // (Stage 1186) a drop's crater: the gradient of q^2 + w^2 + v^2
		const double q = crater_q(in, p), v = crater_v(in, p);
		return Vec3{ 2.0 * q * in.up_y / in.crater_half + 2.0 * v * in.up_x / in.crater_depth, -2.0 * q * in.up_x / in.crater_half + 2.0 * v * in.up_y / in.crater_depth, 2.0 * p.z / (in.crater_half * in.crater_half) };
	}
	if (which < 2 || (which >= 4 && which != 9)) { // (a level surface: the top, the sediment's, a boundary between strata)
		return Vec3{ in.up_x, in.up_y, 0.0 };
	}
	const bool vortex = which == 2, raft = which == 9; // (Stage 645: 9 the heap of what floats)
	const double x = vortex ? in.vortex_x : raft ? in.raft_x : in.pile_x, y = vortex ? in.vortex_y : raft ? in.raft_y : in.pile_y;
	const double across = vortex ? in.vortex_across : raft ? in.raft_across : in.pile_across, deep = vortex ? in.vortex_deep : raft ? in.raft_deep : in.pile_deep;
	const double level = in.up_x * p.x + in.up_y * p.y;
	const double q = ((p.x - x) * in.up_y - (p.y - y) * in.up_x) / across, w = p.z / deep;
	const double base = raft ? in.raft_level : in.solid_level, height = raft ? in.raft : in.pile;
	const double h = vortex ? 1.0 - (in.liquid_level - level) / in.vortex : 1.0 - (level - base) / height, slope = vortex ? 1.0 / in.vortex : -1.0 / height;
	// the gradient of q^2 + w^2 - h^2
	return Vec3{ 2.0 * q * in.up_y / across - 2.0 * h * slope * in.up_x, -2.0 * q * in.up_x / across - 2.0 * h * slope * in.up_y, 2.0 * w / deep };
}

// (Stage 460) whether a ray in a member's medium is in a graded liquid: its core's liquid, or a stratum of it that is
// not a metal (a tube's slugs are not graded)
bool graded_in(const Inside *in, int medium, double k) {
	if (in == nullptr || in->band_count <= 0 || in->tube != nullptr || k > 0.0) {
		return false;
	}
	return medium == CORE || (in->slug_count >= 2 && medium >= SLUG && medium - SLUG < std::min(in->slug_count, STRATA_MOST) && in->slugs[static_cast<size_t>(medium - SLUG)].liquid);
}
// the levels its stratum lies between (none: its core's liquid, from far under to far over)
void stratum_range(const Inside &in, int medium, double &floor, double &ceiling) {
	floor = -1.0e300;
	ceiling = 1.0e300;
	if (medium >= SLUG && in.slug_count >= 2) {
		const int j = medium - SLUG, strata = std::min(in.slug_count, STRATA_MOST);
		floor = j > 0 ? in.slugs[static_cast<size_t>(j - 1)].to : floor;
		ceiling = j + 1 < strata ? in.slugs[static_cast<size_t>(j)].to : ceiling;
	}
}

} // namespace

Graded graded_at(const Inside &in, double level, double floor, double ceiling) {
	Graded g;
	if (in.band_count <= 0) {
		return g;
	}
	// the band that holds the level (the first whose top is over it; the highest past them all), and its half
	int k = 0;
	while (k + 1 < in.band_count && !(level < in.band_to[static_cast<size_t>(k)])) {
		++k;
	}
	const size_t i = static_cast<size_t>(k);
	const double middle = in.band_middle[i];
	const bool below = level < middle;
	const double alpha = below ? in.band_down[i] : in.band_up[i];
	const int j = below ? k - 1 : k + 1;
	g.a = in.band_n2[i];
	if (alpha > 0.0 && j >= 0 && j < in.band_count) {
		g.b = alpha * (in.band_n2[static_cast<size_t>(j)] - in.band_n2[i]) / (in.band_middle[static_cast<size_t>(j)] - middle);
		g.a = in.band_n2[i] - g.b * middle;
	}
	g.lo = below ? in.band_from[i] : middle;
	g.hi = below ? middle : in.band_to[i];
	// (a half's end at its stratum's boundary is no end of it: the boundary is the strata's surface)
	g.lo = g.lo <= floor ? -1.0e300 : g.lo;
	g.hi = g.hi >= ceiling ? 1.0e300 : g.hi;
	return g;
}

Bend bend_of(const Inside &in, const Graded &g, const Vec3 &o, const Vec3 &u) {
	Bend b;
	b.up = Vec3{ in.up_x, in.up_y, 0.0 };
	const double level = dot(b.up, o);
	const double n = std::sqrt(std::max(g.a + g.b * level, 1.0e-6));
	b.p = Vec3{ n * u.x, n * u.y, n * u.z };
	b.c = 0.25 * g.b;
	const double v = dot(b.up, b.p);
	// the first tau where its level reaches an end of the half: c tau^2 + v tau + (level - end) = 0 (the stable pair)
	constexpr double NEAR = 1.0e-9;
	double knot = 1.0e300;
	for (const double end : { g.lo, g.hi }) {
		if (!(std::fabs(end) < 1.0e299)) {
			continue;
		}
		const double cc = level - end;
		double r0 = -1.0, r1 = -1.0;
		if (std::fabs(b.c) < 1.0e-14) {
			r0 = std::fabs(v) > 1.0e-14 ? -cc / v : -1.0;
		} else {
			const double disc = v * v - 4.0 * b.c * cc;
			if (disc >= 0.0) {
				const double q = -0.5 * (v + (v < 0.0 ? -1.0 : 1.0) * std::sqrt(disc));
				r0 = q / b.c;
				r1 = q != 0.0 ? cc / q : -1.0;
			}
		}
		knot = r0 > NEAR && r0 < knot ? r0 : knot;
		knot = r1 > NEAR && r1 < knot ? r1 : knot;
	}
	const double sag = std::fabs(g.b) > 0.0 ? 4.0 * std::sqrt(BEND_SAG / std::fabs(g.b)) : 1.0e300;
	b.knot = knot <= sag;
	b.tau = std::min(knot, sag);
	if (!(b.tau < 1.0e299)) {
		return b; // straight, and it reaches no end of its half
	}
	const double t2 = b.c * b.tau * b.tau;
	const Vec3 d{ b.p.x * b.tau + t2 * b.up.x, b.p.y * b.tau + t2 * b.up.y, b.p.z * b.tau };
	b.length = std::sqrt(dot(d, d));
	if (!(b.length > NEAR)) {
		b.length = 1.0e300;
		return b;
	}
	b.chord = Vec3{ d.x / b.length, d.y / b.length, d.z / b.length };
	return b;
}

Vec3 bend_way(const Bend &b, double share) {
	const double s = 2.0 * b.c * b.tau * share;
	const Vec3 q{ b.p.x + s * b.up.x, b.p.y + s * b.up.y, b.p.z };
	const double length = std::sqrt(dot(q, q));
	return Vec3{ q.x / length, q.y / length, q.z / length };
}

Vec3 bend_on(const Inside &in, const Bend &b, const Vec3 &at, double floor, double ceiling, double nudge, bool &turned) {
	const double s = 2.0 * b.c * b.tau;
	const Vec3 q{ b.p.x + s * b.up.x, b.p.y + s * b.up.y, b.p.z };
	const double across = dot(b.up, q), level = dot(b.up, at);
	const Vec3 flat{ q.x - across * b.up.x, q.y - across * b.up.y, q.z };
	const Graded next = graded_at(in, level + (across > 0.0 ? nudge : across < 0.0 ? -nudge : 0.0), floor, ceiling);
	const double v2 = next.a + next.b * level - dot(flat, flat);
	turned = v2 < 0.0;
	const double v = turned ? -across : (across < 0.0 ? -1.0 : 1.0) * std::sqrt(v2) * (across == 0.0 ? 0.0 : 1.0);
	const Vec3 w{ flat.x + v * b.up.x, flat.y + v * b.up.y, flat.z };
	const double length = std::sqrt(dot(w, w));
	return Vec3{ w.x / length, w.y / length, w.z / length };
}

Landing trace(const Shape &shape, Vec3 o, Vec3 u, double wall, const std::array<double, MAX_MEDIA> &index, const Inside *inside, const std::array<double, MAX_MEDIA> *absorb,
		const std::array<double, MAX_MEDIA> *extinction) {
	// a metal's k (Stage 78): nought for a clear medium
	const auto k_of = [&](int medium) {
		const Slug *s = slug_of(inside, medium); // (Stage 96: a tube's slug has its own)
		return s != nullptr ? s->extinction : extinction != nullptr && medium >= 0 && medium < MAX_MEDIA ? (*extinction)[static_cast<size_t>(medium)] : 0.0;
	};
	const auto index_of = [&](int medium) {
		const Slug *s = slug_of(inside, medium);
		return s != nullptr ? s->index : index[static_cast<size_t>(medium)];
	};
	// at a metal (Stage 78): turned back by its complex Fresnel reflectance (Born and Wolf), the rest absorbed in its skin
	const auto mirror = [&](Landing &out, Vec3 &dir, const Vec3 &n, double n1, int there, uint32_t mark) {
		const double cos_i = -dot(n, dir);
		const double r = chem::optics::fresnel_reflectance(n1, 0.0, index_of(there), k_of(there), cos_i);
		out.absorbed += out.pass * (1.0 - r);
		out.pass *= r;
		dir = Vec3{ dir.x + 2.0 * cos_i * n.x, dir.y + 2.0 * cos_i * n.y, dir.z + 2.0 * cos_i * n.z };
		out.route = out.route * 31u + mark;
	};
	// what a medium takes in over a stretch of the way (Stage 46)
	const auto take = [&](Landing &out, int medium, double cm) {
		if (const Slug *s = slug_of(inside, medium)) {
			const double kept = std::exp(-s->absorb * cm);
			out.absorbed += out.pass * (1.0 - kept);
			out.pass *= kept;
		} else if (absorb != nullptr && medium >= 0 && medium < MAX_MEDIA) {
			const double kept = std::exp(-(*absorb)[static_cast<size_t>(medium)] * cm);
			out.absorbed += out.pass * (1.0 - kept);
			out.pass *= kept;
		}
	};
	// its way in a medium (a tube's slug: its own, and the core's or the air's as it is a liquid or not)
	const auto walked = [&](Landing &out, int medium, double cm) {
		if (const Slug *s = slug_of(inside, medium)) {
			out.chord[static_cast<size_t>(s->liquid ? CORE : CORE_AIR)] += cm;
			out.slug[static_cast<size_t>(medium - SLUG)] += cm;
		} else {
			out.chord[static_cast<size_t>(medium)] += cm;
		}
	};
	Landing out;
	int here = 0;
	const int MOST = MEETINGS_MOST;
	int turned = 0; // how often it has been turned back
	constexpr double NEAR = 1.0e-9; // a surface just left is not met again
	constexpr double NUDGE = 1.0e-7; // how far to each side of a surface within the core the medium is asked
	for (; out.meetings < MOST;) {
		double best = 1.0e300;
		const int hit = shape_hit(shape, o, u, NEAR, 1.0, best);
		if (inside != nullptr && in_core(here)) {
			// within the core (Stage 30): the nearest place before the glass where what the ray is in changes
			double places[INSIDE_MOST];
			int kinds[INSIDE_MOST];
			const int count = inside_crossings(*inside, o, u, places, kinds);
			double nearest = best;
			int which = -1;
			for (int k = 0; k < count; ++k) {
				if (places[k] > NEAR && places[k] < nearest && medium_at(*inside, along(o, u, places[k] - NUDGE)) != medium_at(*inside, along(o, u, places[k] + NUDGE))) {
					nearest = places[k];
					which = kinds[k];
				}
			}
			if (which >= 0) {
				walked(out, here, nearest);
				take(out, here, nearest);
				o = along(o, u, nearest);
				++out.meetings;
				const int there = medium_at(*inside, along(o, u, NUDGE));
				if (there == SEDIMENT) {
					out.solid = true;
					out.route = out.route * 31u + static_cast<uint32_t>(200 + which);
					break;
				}
				Vec3 n = inside_normal(*inside, which, o);
				const double length = std::sqrt(dot(n, n));
				if (!(length > 0.0)) {
					continue;
				}
				n = Vec3{ n.x / length, n.y / length, n.z / length };
				if (dot(n, u) > 0.0) {
					n = Vec3{ -n.x, -n.y, -n.z };
				}
				const double n1 = index_of(here), n2 = index_of(there);
				if (k_of(there) > 0.0) {
					mirror(out, u, n, n1, there, static_cast<uint32_t>(2 * (100 + which)) + 600u);
					continue;
				}
				const double cos_i = -dot(n, u), eta = n1 / n2, sin2 = eta * eta * (1.0 - cos_i * cos_i);
				if (sin2 >= 1.0) {
					++turned_whole_by[which & 15];
					if (++turned > TURNS_MOST) {
						break; // turned back once too often: it goes on as it is (below)
					}
					u = Vec3{ u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z };
					out.route = out.route * 31u + static_cast<uint32_t>(2 * (100 + which) + 1);
					continue;
				}
				const double cos_t = std::sqrt(1.0 - sin2);
				const double rs = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t), rp = (n1 * cos_t - n2 * cos_i) / (n1 * cos_t + n2 * cos_i);
				out.turned += out.pass * 0.5 * (rs * rs + rp * rp);
				out.pass *= 1.0 - 0.5 * (rs * rs + rp * rp);
				const double k = eta * cos_i - cos_t;
				u = Vec3{ eta * u.x + k * n.x, eta * u.y + k * n.y, eta * u.z + k * n.z };
				here = there;
				out.route = out.route * 31u + static_cast<uint32_t>(2 * (100 + which));
				continue;
			}
		}
		if (hit < 0) {
			break;
		}
		const Patch &p = shape.patches[static_cast<size_t>(hit)];
		walked(out, here, best);
		take(out, here, best);
		o = along(o, u, best);
		++out.meetings;
		// the surface's normal, and which medium is beyond it
		Vec3 n = patch_normal(shape, p, o);
		const double length = std::sqrt(dot(n, n));
		if (!(length > 0.0)) {
			continue;
		}
		n = Vec3{ n.x / length, n.y / length, n.z / length };
		const bool rising = dot(n, u) > 0.0; // from f < 0 to f > 0
		int there = rising ? p.above : p.below;
		if (there == (in_core(here) ? CORE : here)) {
			out.mismatched += std::fabs(dot(n, u)) > 1.0e-6 ? 1 : 0;
			continue; // grazing, or a surface between two parts of one medium
		}
		// (Stage 96) the side it came from is what it was in, in a shape that is closed
		out.astray += (rising ? p.below : p.above) != (in_core(here) ? CORE : here) && std::fabs(dot(n, u)) > 1.0e-6 ? 1 : 0;
		if (inside != nullptr && there == CORE) {
			// into the core (Stage 30): its liquid, the air over it, or the sediment lying against the glass
			there = medium_at(*inside, along(o, u, NUDGE));
			if (there == SEDIMENT) {
				out.solid = true;
				out.route = out.route * 31u + static_cast<uint32_t>(2 * (hit + 1)) + 300u;
				break;
			}
		}
		if (rising) {
			n = Vec3{ -n.x, -n.y, -n.z }; // against the ray
		}
		const double n1 = index_of(here), n2 = index_of(there);
		if (k_of(there) > 0.0) {
			mirror(out, u, n, n1, there, static_cast<uint32_t>(2 * (hit + 1)) + 600u);
			continue;
		}
		const double cos_i = -dot(n, u), eta = n1 / n2, sin2 = eta * eta * (1.0 - cos_i * cos_i);
		if (sin2 >= 1.0) {
			// turned back, all of it
			if (++turned > TURNS_MOST) {
				break; // once too often: it goes on as it is (below)
			}
			u = Vec3{ u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z };
			out.route = out.route * 31u + static_cast<uint32_t>(2 * (hit + 1) + 1);
			continue;
		}
		const double cos_t = std::sqrt(1.0 - sin2);
		const double rs = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t), rp = (n1 * cos_t - n2 * cos_i) / (n1 * cos_t + n2 * cos_i);
		out.turned += out.pass * 0.5 * (rs * rs + rp * rp);
		out.pass *= 1.0 - 0.5 * (rs * rs + rp * rp);
		const double k = eta * cos_i - cos_t;
		u = Vec3{ eta * u.x + k * n.x, eta * u.y + k * n.y, eta * u.z + k * n.z };
		here = there;
		out.route = out.route * 31u + static_cast<uint32_t>(2 * (hit + 1));
	}
	out.at = o;
	out.toward = u;
	if (out.solid) {
		// it ended in the sediment: it reaches no wall, and what its surfaces passed is what lights the sediment
		out.left = false;
		out.lands = false;
		out.x = u.x < 0.0 ? -1.0e5 : 1.0e5;
		out.y = o.y;
		return out;
	}
	if (here != 0) {
		// Still inside, turned back more often than is allowed or after every meeting allowed: it goes straight on
		// from where it is, as if the rest of the body were not there, with what its surfaces have passed so far
		// (Stage 33, the user's call: light held in the glass is not followed to its end, and is not darkness)
		out.route = out.route * 31u + 7u;
	}
	out.lands = u.z > 0.05;
	if (out.lands) {
		const double t = (wall - o.z) / u.z;
		out.x = o.x + t * u.x;
		out.y = o.y + t * u.y;
	} else {
		// it leaves sideways or back toward the eye: far off the wall, on the side it goes
		out.x = 1.0e5; // (one place for all of them: what they show is the room in front, whichever way they go; Stage 33)
		out.y = o.y;
		out.route = out.route * 31u + 5u;
	}
	return out;
}

GroupLanding trace_group(const std::vector<Member> &members, Vec3 o, Vec3 u, const std::array<int, GROUP_MOST> *from) {
	GroupLanding out;
	const int count = std::min(static_cast<int>(members.size()), GROUP_MOST);
	// a place and a way of the group's frame in a member's, and a member's way back in the group's
	const auto place_in = [&](int m, const Vec3 &p) {
		const Member &b = members[static_cast<size_t>(m)];
		const double x = p.x - b.offset.x, y = p.y - b.offset.y;
		return Vec3{ b.scale * (b.c * x + b.s * y), b.scale * (-b.s * x + b.c * y), b.scale * (p.z - b.offset.z) };
	};
	const auto way_in = [&](int m, const Vec3 &v) {
		const Member &b = members[static_cast<size_t>(m)];
		return Vec3{ b.c * v.x + b.s * v.y, -b.s * v.x + b.c * v.y, v.z };
	};
	const auto way_out = [&](int m, const Vec3 &v) {
		const Member &b = members[static_cast<size_t>(m)];
		return Vec3{ b.c * v.x - b.s * v.y, b.s * v.x + b.c * v.y, v.z };
	};
	std::array<int, GROUP_MOST> here{}; // each member's medium where the ray is (0: outside it)
	if (from != nullptr) {
		here = *from; // (Stage 133: a branch, from where it was turned away)
	}
	// (Stage 133) a clear surface's branch: what passed to it times its reflectance, turned back along its normal
	const auto fork = [&](size_t m, double reflectance, const Vec3 &n, double cos_i) {
		if (from != nullptr) {
			return;
		}
		GroupLanding::Fork f;
		f.share = out.pass[m] * reflectance;
		f.at = o;
		f.toward = Vec3{ u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z };
		f.here = here;
		f.member = static_cast<int>(m);
		out.forks.push_back(f);
	};
	// the innermost member the ray is in (-1: none): the deepest standing, the later of two as deep
	const auto owner = [&]() {
		int e = -1;
		for (int m = 0; m < count; ++m) {
			if (here[static_cast<size_t>(m)] != 0 && (e < 0 || members[static_cast<size_t>(m)].level >= members[static_cast<size_t>(e)].level)) {
				e = m;
			}
		}
		return e;
	};
	// (Stage 96: a tube member's slug has its own index, k and absorption)
	const auto slug_in = [&](int m, int medium) { return m < 0 ? nullptr : slug_of(members[static_cast<size_t>(m)].inside, medium); };
	const auto index_of = [&](int m, int medium) {
		const Slug *s = slug_in(m, medium);
		return s != nullptr ? s->index : m < 0 || medium == 0 ? 1.0 : members[static_cast<size_t>(m)].index[static_cast<size_t>(medium)];
	};
	const auto k_of = [&](int m, int medium) {
		const Slug *s = slug_in(m, medium);
		return s != nullptr ? s->extinction : m < 0 || medium <= 0 || medium >= MAX_MEDIA ? 0.0 : members[static_cast<size_t>(m)].extinction[static_cast<size_t>(medium)];
	};
	// what a member's medium takes in over a stretch of the ray's way in it, and its liquid's chord
	const auto goes = [&](int m, int medium, double cm) {
		const size_t me = static_cast<size_t>(m);
		const Slug *s = slug_in(m, medium);
		if (s != nullptr) {
			out.slug[me][static_cast<size_t>(medium - SLUG)] += cm;
		}
		if (s != nullptr ? s->liquid : medium == CORE) {
			out.chord[me] += cm;
		} else if (s == nullptr && medium == CORE_AIR) {
			out.gas[me] += cm; // (Stage 382)
		}
		const double kept = std::exp(-(s != nullptr ? s->absorb : members[me].absorb[static_cast<size_t>(medium)]) * cm);
		out.absorbed[me] += out.pass[me] * (1.0 - kept);
		out.pass[me] *= kept;
	};
	const auto note = [&](int m) {
		if (out.meetings[static_cast<size_t>(m)]++ == 0) {
			out.order[static_cast<size_t>(out.met++)] = m;
		}
	};
	constexpr double NEAR = 1.0e-9, NUDGE = 1.0e-7;
	// (Stage 460) a member's medium's index at a place (the group's frame): a graded liquid's there, else its own
	const auto index_at = [&](int m, int medium, const Vec3 &p) {
		if (m < 0 || !graded_in(members[static_cast<size_t>(m)].inside, medium, k_of(m, medium))) {
			return index_of(m, medium);
		}
		const Inside &in = *members[static_cast<size_t>(m)].inside;
		double floor = 0.0, ceiling = 0.0;
		stratum_range(in, medium, floor, ceiling);
		const Vec3 q = place_in(m, p);
		const double level = in.up_x * q.x + in.up_y * q.y;
		const Graded g = graded_at(in, level, floor, ceiling);
		return std::sqrt(std::max(g.a + g.b * level, 1.0e-6));
	};
	const int MOST = MEETINGS_MOST * count, TURNS = TURNS_MOST * count;
	int meetings = 0, turned = 0, bends = 0;
	bool ended = false; // in a sediment, or turned back too often
	bool any = false;
	for (; meetings < MOST && !ended;) {
		// (Stage 114) a member whose core it is in, but over whose rim it now is, it has left by its open mouth (no surface
		// says so): it is in that one no more (in a complex of more than one body: one alone is traced as it always was)
		for (int m = 0; count > 1 && m < count; ++m) {
			if ((here[static_cast<size_t>(m)] == CORE || here[static_cast<size_t>(m)] == CORE_AIR) && place_in(m, o).y > members[static_cast<size_t>(m)].top) {
				here[static_cast<size_t>(m)] = 0;
			}
		}
		const int e = owner();
		const int ee = e >= 0 ? e : 0;
		const Member &own = members[static_cast<size_t>(ee)];
		// (Stage 460) in a graded liquid: its way bent by the index, a chord at a time, each tried as a straight ray is
		Bend bend;
		bool bending = false;
		double floor = 0.0, ceiling = 0.0;
		if (e >= 0 && bends < BENDS_MOST * count && graded_in(own.inside, here[static_cast<size_t>(e)], k_of(e, here[static_cast<size_t>(e)]))) {
			stratum_range(*own.inside, here[static_cast<size_t>(e)], floor, ceiling);
			const Vec3 oe = place_in(e, o), ue = way_in(e, u);
			const double level = own.inside->up_x * oe.x + own.inside->up_y * oe.y, rising = own.inside->up_x * ue.x + own.inside->up_y * ue.y;
			bend = bend_of(*own.inside, graded_at(*own.inside, level + (rising > 0.0 ? NUDGE : rising < 0.0 ? -NUDGE : 0.0), floor, ceiling), oe, ue);
			if (bend.length < 1.0e299) {
				bending = true;
				u = way_out(e, bend.chord);
			}
		}
		// the nearest surface of any member (the group's cm), and which
		double best = bending ? bend.length / own.scale : 1.0e300;
		int hit_m = -1, hit = -1;
		for (int m = 0; m < count; ++m) {
			const Member &b = members[static_cast<size_t>(m)];
			if (b.gone) {
				continue; // (Stage 96: a bridge the ray has met in another layer)
			}
			const Vec3 om = place_in(m, o), um = way_in(m, u);
			const int met = shape_hit(*b.shape, om, um, NEAR, b.scale, best);
			if (met >= 0) {
				hit_m = m;
				hit = met;
			}
		}
		// within the innermost member's core: the nearest place before that where what the ray is in changes
		if (e >= 0 && own.inside != nullptr && in_core(here[static_cast<size_t>(e)])) {
			const Vec3 oe = place_in(e, o), ue = way_in(e, u);
			double places[INSIDE_MOST];
			int kinds[INSIDE_MOST];
			const int crossings = inside_crossings(*own.inside, oe, ue, places, kinds);
			double nearest = best * own.scale;
			int which = -1;
			for (int k = 0; k < crossings; ++k) {
				if (places[k] > NEAR && places[k] < nearest && medium_at(*own.inside, along(oe, ue, places[k] - NUDGE)) != medium_at(*own.inside, along(oe, ue, places[k] + NUDGE))) {
					nearest = places[k];
					which = kinds[k];
				}
			}
			if (which >= 0) {
				const size_t me = static_cast<size_t>(e);
				const int medium = here[me];
				goes(e, medium, nearest);
				o = along(o, u, nearest / own.scale);
				if (bending) {
					u = way_out(e, bend_way(bend, nearest / bend.length)); // (Stage 460: its way there, not its chord's)
				}
				++meetings;
				note(e);
				const Vec3 at = place_in(e, o);
				const int there = medium_at(*own.inside, along(at, ue, NUDGE));
				if (there == SEDIMENT) {
					out.solid = e;
					out.route[me] = out.route[me] * 31u + static_cast<uint32_t>(200 + which);
					ended = true;
					break;
				}
				Vec3 n = inside_normal(*own.inside, which, at);
				const double length = std::sqrt(dot(n, n));
				if (!(length > 0.0)) {
					continue;
				}
				n = way_out(e, Vec3{ n.x / length, n.y / length, n.z / length });
				if (dot(n, u) > 0.0) {
					n = Vec3{ -n.x, -n.y, -n.z };
				}
				const double n1 = index_at(e, medium, along(o, u, -NUDGE)), n2 = index_at(e, there, along(o, u, NUDGE));
				const double cos_i = -dot(n, u);
				if (k_of(e, there) > 0.0) {
					const double r = chem::optics::fresnel_reflectance(n1, 0.0, n2, k_of(e, there), cos_i);
					out.absorbed[me] += out.pass[me] * (1.0 - r);
					out.pass[me] *= r;
					u = Vec3{ u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z };
					out.route[me] = out.route[me] * 31u + static_cast<uint32_t>(2 * (100 + which)) + 600u;
					continue;
				}
				const double eta = n1 / n2, sin2 = eta * eta * (1.0 - cos_i * cos_i);
				if (sin2 >= 1.0) {
					++turned_whole_by[which & 15];
					if (++turned > TURNS) {
						ended = true;
						break;
					}
					u = Vec3{ u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z };
					out.route[me] = out.route[me] * 31u + static_cast<uint32_t>(2 * (100 + which) + 1);
					continue;
				}
				const double cos_t = std::sqrt(1.0 - sin2);
				const double rs = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t), rp = (n1 * cos_t - n2 * cos_i) / (n1 * cos_t + n2 * cos_i);
				if (out.m_member < 0 && from == nullptr) { // (Stage 109) the first clear surface: the mirror
					out.m_share = out.pass[me] * 0.5 * (rs * rs + rp * rp);
					out.m_at = o;
					out.m_toward = Vec3{ u.x + 2.0 * cos_i * n.x, u.y + 2.0 * cos_i * n.y, u.z + 2.0 * cos_i * n.z };
					out.m_member = static_cast<int>(me);
				}
				fork(me, 0.5 * (rs * rs + rp * rp), n, cos_i);
				out.turned[me] += out.pass[me] * 0.5 * (rs * rs + rp * rp);
				out.pass[me] *= 1.0 - 0.5 * (rs * rs + rp * rp);
				const double k = eta * cos_i - cos_t;
				u = Vec3{ eta * u.x + k * n.x, eta * u.y + k * n.y, eta * u.z + k * n.z };
				here[me] = there;
				out.route[me] = out.route[me] * 31u + static_cast<uint32_t>(2 * (100 + which));
				continue;
			}
		}
		if (bending && hit_m < 0) {
			// (Stage 460) nothing met along the chord: on to its end, and its way there (past a knot, on into the next half)
			goes(e, here[static_cast<size_t>(e)], bend.length);
			o = along(o, u, bend.length / own.scale);
			++bends;
			if (bend.knot) {
				bool back = false;
				u = way_out(e, bend_on(*own.inside, bend, place_in(e, o), floor, ceiling, NUDGE, back));
				if (back) {
					out.route[static_cast<size_t>(e)] = out.route[static_cast<size_t>(e)] * 31u + 219u; // (turned back whole at a step)
				}
			} else {
				u = way_out(e, bend_way(bend, 1.0));
			}
			continue;
		}
		if (hit_m < 0) {
			break;
		}
		// on to the surface: what the medium it is in takes in on the way (the innermost member's)
		if (e >= 0) {
			goes(e, here[static_cast<size_t>(e)], best * own.scale);
		} else if (!any) {
			out.first += best;
		}
		o = along(o, u, best);
		if (bending) {
			u = way_out(e, bend_way(bend, best * own.scale / bend.length)); // (Stage 460: its way there)
		}
		++meetings;
		any = true;
		const Member &b = members[static_cast<size_t>(hit_m)];
		const Patch &p = b.shape->patches[static_cast<size_t>(hit)];
		const Vec3 om = place_in(hit_m, o), um = way_in(hit_m, u);
		Vec3 n = patch_normal(*b.shape, p, om);
		const double length = std::sqrt(dot(n, n));
		if (!(length > 0.0)) {
			continue;
		}
		n = Vec3{ n.x / length, n.y / length, n.z / length };
		const bool rising = dot(n, um) > 0.0; // from f < 0 to f > 0
		const size_t mj = static_cast<size_t>(hit_m);
		int there = rising ? p.above : p.below;
		if (there == (in_core(here[mj]) ? CORE : here[mj])) {
			out.mismatched += std::fabs(dot(n, um)) > 1.0e-6 ? 1 : 0;
			continue; // grazing, or a surface between two parts of one medium
		}
		// a member's surface inside one that stands deeper is not met there: its medium alone changes
		bool hidden = false;
		for (int m = 0; m < count; ++m) {
			hidden = hidden || (m != hit_m && here[static_cast<size_t>(m)] != 0 && members[static_cast<size_t>(m)].level > b.level);
		}
		if (hidden) {
			here[mj] = there;
			continue;
		}
		note(hit_m);
		if (b.inside != nullptr && there == CORE) {
			// into its core (Stage 30): its liquid, the air over it, or its sediment lying against the glass
			there = medium_at(*b.inside, along(om, um, NUDGE));
			if (there == SEDIMENT) {
				out.solid = hit_m;
				out.route[mj] = out.route[mj] * 31u + static_cast<uint32_t>(2 * (hit + 1)) + 300u;
				ended = true;
				break;
			}
		}
		// what is beyond: its own medium, or (leaving it) what of the next one out is there
		int after = there != 0 ? hit_m : -1, after_medium = there;
		if (there == 0) {
			int next = -1;
			for (int m = 0; m < count; ++m) {
				if (m != hit_m && here[static_cast<size_t>(m)] != 0 && (next < 0 || members[static_cast<size_t>(m)].level >= members[static_cast<size_t>(next)].level)) {
					next = m;
				}
			}
			if (next >= 0) {
				const Member &out_one = members[static_cast<size_t>(next)];
				int medium = here[static_cast<size_t>(next)];
				if (out_one.inside != nullptr && in_core(medium)) {
					medium = medium_at(*out_one.inside, along(place_in(next, o), way_in(next, u), NUDGE));
					if (medium == SEDIMENT) {
						here[mj] = 0;
						out.solid = next;
						note(next);
						out.route[static_cast<size_t>(next)] = out.route[static_cast<size_t>(next)] * 31u + static_cast<uint32_t>(2 * (hit + 1)) + 300u;
						ended = true;
						break;
					}
					here[static_cast<size_t>(next)] = medium;
				}
				after = next;
				after_medium = medium;
			}
		}
		const int before = e, before_medium = e >= 0 ? here[static_cast<size_t>(e)] : 0;
		Vec3 nu = way_out(hit_m, rising ? Vec3{ -n.x, -n.y, -n.z } : n); // against the ray
		const double n1 = index_at(before, before_medium, along(o, u, -NUDGE)), n2 = index_at(after, after_medium, along(o, u, NUDGE));
		const double cos_i = -dot(nu, u);
		if (k_of(after, after_medium) > 0.0) {
			// onto a metal (Stage 78): turned back by its complex Fresnel reflectance, the rest taken in
			const double r = chem::optics::fresnel_reflectance(n1, 0.0, n2, k_of(after, after_medium), cos_i);
			out.absorbed[mj] += out.pass[mj] * (1.0 - r);
			out.pass[mj] *= r;
			u = Vec3{ u.x + 2.0 * cos_i * nu.x, u.y + 2.0 * cos_i * nu.y, u.z + 2.0 * cos_i * nu.z };
			out.route[mj] = out.route[mj] * 31u + static_cast<uint32_t>(2 * (hit + 1)) + 600u;
			continue;
		}
		const double eta = n1 / n2, sin2 = eta * eta * (1.0 - cos_i * cos_i);
		if (sin2 >= 1.0) {
			if (++turned > TURNS) {
				ended = true;
				break;
			}
			u = Vec3{ u.x + 2.0 * cos_i * nu.x, u.y + 2.0 * cos_i * nu.y, u.z + 2.0 * cos_i * nu.z };
			out.route[mj] = out.route[mj] * 31u + static_cast<uint32_t>(2 * (hit + 1) + 1);
			continue;
		}
		const double cos_t = std::sqrt(1.0 - sin2);
		const double rs = (n1 * cos_i - n2 * cos_t) / (n1 * cos_i + n2 * cos_t), rp = (n1 * cos_t - n2 * cos_i) / (n1 * cos_t + n2 * cos_i);
		if (out.m_member < 0 && from == nullptr) { // (Stage 109) the first clear surface: the mirror
			out.m_share = out.pass[mj] * 0.5 * (rs * rs + rp * rp);
			out.m_at = o;
			out.m_toward = Vec3{ u.x + 2.0 * cos_i * nu.x, u.y + 2.0 * cos_i * nu.y, u.z + 2.0 * cos_i * nu.z };
			out.m_member = static_cast<int>(mj);
		}
		fork(mj, 0.5 * (rs * rs + rp * rp), nu, cos_i);
		out.turned[mj] += out.pass[mj] * 0.5 * (rs * rs + rp * rp);
		out.pass[mj] *= 1.0 - 0.5 * (rs * rs + rp * rp);
		const double k = eta * cos_i - cos_t;
		u = Vec3{ eta * u.x + k * nu.x, eta * u.y + k * nu.y, eta * u.z + k * nu.z };
		here[mj] = there;
		out.route[mj] = out.route[mj] * 31u + static_cast<uint32_t>(2 * (hit + 1));
	}
	out.at = o;
	out.toward = u;
	if (out.solid >= 0) {
		out.left = false; // it ended in a sediment: it reaches no wall
		return out;
	}
	bool inside = false;
	for (int m = 0; m < count; ++m) {
		inside = inside || here[static_cast<size_t>(m)] != 0;
	}
	if (out.met > 0) {
		uint32_t &route = out.route[static_cast<size_t>(out.order[0])];
		if (inside) {
			// still inside, turned back once too often or after every meeting allowed: on straight from where it is
			route = route * 31u + 7u;
		}
		if (!(u.z > 0.05)) {
			route = route * 31u + 5u; // it leaves sideways or back toward the eye
		}
	}
	return out;
}

Shape cylinder(double outer, double glass) {
	Shape s;
	Patch shell;
	shell.a = Vec3{ 1.0, 0.0, 1.0 };
	shell.c = -outer * outer;
	shell.below = glass > 0.0 ? GLASS : CORE;
	shell.above = 0;
	s.patches.push_back(shell);
	if (glass > 0.0 && glass < outer) {
		Patch inner;
		inner.a = Vec3{ 1.0, 0.0, 1.0 };
		inner.c = -(outer - glass) * (outer - glass);
		inner.below = CORE;
		inner.above = GLASS;
		s.patches.push_back(inner);
	}
	return s;
}

Shape prism(const double corners[3][2]) {
	Shape s;
	const double cx = (corners[0][0] + corners[1][0] + corners[2][0]) / 3.0, cz = (corners[0][1] + corners[1][1] + corners[2][1]) / 3.0;
	for (int e = 0; e < 3; ++e) {
		const int f = (e + 1) % 3;
		const double ax = corners[e][0], az = corners[e][1], bx = corners[f][0], bz = corners[f][1];
		// the face's plane: n . (p - a) = 0, n across the edge
		Patch face;
		face.l = Vec3{ bz - az, 0.0, -(bx - ax) };
		face.c = -(face.l.x * ax + face.l.z * az);
		const bool centre_below = face.l.x * cx + face.l.z * cz + face.c < 0.0;
		face.below = centre_below ? GLASS : 0;
		face.above = centre_below ? 0 : GLASS;
		face.lo = Vec3{ std::min(ax, bx), -1.0e300, std::min(az, bz) };
		face.hi = Vec3{ std::max(ax, bx), 1.0e300, std::max(az, bz) };
		s.patches.push_back(face);
	}
	return s;
}

Shape ball(double radius) {
	Shape s;
	Patch skin;
	skin.a = Vec3{ 1.0, 1.0, 1.0 };
	skin.c = -radius * radius;
	skin.below = GLASS;
	skin.above = 0;
	s.patches.push_back(skin);
	return s;
}

bool place_along(const Shape &tube, const Vec3 &p, double &s) {
	constexpr double SLACK = 1.0e-6;
	const double reach = (tube.bore + SLACK) * (tube.bore + SLACK);
	for (const Piece &k : tube.pieces) {
		if (!(k.length > 0.0)) {
			continue;
		}
		const Vec3 q = into(k, p);
		if (k.major > 0.0) {
			const double rho = std::sqrt(q.x * q.x + q.z * q.z), a = std::atan2(q.z, q.x);
			if (a >= -SLACK / k.major && a <= k.sweep + SLACK / k.major && (rho - k.major) * (rho - k.major) + q.y * q.y <= reach) {
				s = k.from + k.major * std::clamp(a, 0.0, k.sweep);
				return true;
			}
		} else if (q.y >= -SLACK && q.y <= k.length + SLACK && q.x * q.x + q.z * q.z <= reach) {
			s = k.from + std::clamp(q.y, 0.0, k.length);
			return true;
		}
	}
	return false;
}

namespace {

// a piece's centre-line as seen from the front: its points in the shape's frame, in order (a run's two ends; an
// arc's every `stride` radians and its end), and how far a chord of it stands off the arc
void centre_line(const Piece &k, double stride, std::vector<Vec3> &points, double &sag) {
	points.clear();
	sag = 0.0;
	if (!(k.length > 0.0)) {
		points.push_back(k.o);
		return;
	}
	if (k.major > 0.0) {
		const int chords = std::max(1, static_cast<int>(std::ceil(k.sweep / stride)));
		const double each = k.sweep / chords;
		sag = k.major * (1.0 - std::cos(0.5 * each));
		for (int i = 0; i <= chords; ++i) {
			const Vec3 own = turned_back(k, Vec3{ k.major * std::cos(each * i), 0.0, k.major * std::sin(each * i) });
			points.push_back(Vec3{ k.o.x + own.x, k.o.y + own.y, k.o.z + own.z });
		}
		return;
	}
	const Vec3 own = turned_back(k, Vec3{ 0.0, k.length, 0.0 });
	points.push_back(k.o);
	points.push_back(Vec3{ k.o.x + own.x, k.o.y + own.y, k.o.z + own.z });
}

} // namespace

bool tube_over(const Shape &tube, double x, double y, double slack) {
	std::vector<Vec3> line;
	for (const Piece &k : tube.pieces) {
		if (!(k.length > 0.0)) {
			continue;
		}
		// (its ball first: most pieces are nowhere near)
		const double reach = k.radius + slack, bx = x - k.centre.x, by = y - k.centre.y;
		if (bx * bx + by * by > reach * reach) {
			continue;
		}
		double sag = 0.0;
		centre_line(k, 0.2, line, sag);
		const double within = tube.outer + slack + sag;
		for (size_t i = 0; i + 1 < line.size(); ++i) {
			const double ax = line[i].x, ay = line[i].y, dx = line[i + 1].x - ax, dy = line[i + 1].y - ay;
			const double l2 = dx * dx + dy * dy;
			const double t = l2 > 0.0 ? std::clamp(((x - ax) * dx + (y - ay) * dy) / l2, 0.0, 1.0) : 0.0;
			const double px = x - (ax + t * dx), py = y - (ay + t * dy);
			if (px * px + py * py <= within * within) {
				return true;
			}
		}
	}
	return false;
}

std::vector<Footprint> tube_footprints(const Shape &tube, double step, double slack) {
	std::vector<Footprint> out;
	std::vector<Vec3> line;
	const auto add = [&](const Vec3 &a, const Vec3 &b, double more) {
		const double r = tube.outer + slack + more;
		out.push_back(Footprint{ std::min(a.x, b.x) - r, std::min(a.y, b.y) - r, std::max(a.x, b.x) + r, std::max(a.y, b.y) + r });
	};
	for (const Piece &k : tube.pieces) {
		if (!(k.length > 0.0)) {
			continue;
		}
		double sag = 0.0;
		// an arc by chords of about `step` (never fewer than its eighth of a turn each); a run by its ends
		centre_line(k, k.major > 0.0 ? std::min(step / k.major, 0.25 * std::numbers::pi) : 1.0, line, sag);
		if (k.major > 0.0) {
			for (size_t i = 0; i + 1 < line.size(); ++i) {
				add(line[i], line[i + 1], sag);
			}
			continue;
		}
		const Vec3 a = line[0], b = line[1];
		const double dx = std::fabs(b.x - a.x), dy = std::fabs(b.y - a.y);
		// along x or y as seen (or end on): one rectangle; aslant: a rectangle a stretch of about `step`
		const int parts = std::min(dx, dy) <= tube.outer ? 1 : std::max(1, static_cast<int>(std::ceil(std::hypot(dx, dy) / step)));
		for (int i = 0; i < parts; ++i) {
			const double t0 = static_cast<double>(i) / parts, t1 = static_cast<double>(i + 1) / parts;
			add(Vec3{ a.x + t0 * (b.x - a.x), a.y + t0 * (b.y - a.y), 0.0 }, Vec3{ a.x + t1 * (b.x - a.x), a.y + t1 * (b.y - a.y), 0.0 }, 0.0);
		}
	}
	return out;
}

namespace {
bool path_shape(const chem::Path &path, double bore, double wall, const Stream *form, Shape &out, std::string *why, double begins, double ends);
}

bool tube(const chem::Path &path, double bore, double wall, Shape &out, std::string *why, double begins, double ends) {
	return path_shape(path, bore, wall, nullptr, out, why, begins, ends);
}

bool stream(const chem::Path &path, const Stream &form, Shape &out, std::string *why, double ends, double begins) {
	return path_shape(path, 0.0, 0.0, &form, out, why, begins, ends);
}

namespace {

bool path_shape(const chem::Path &path, double bore, double wall, const Stream *form, Shape &out, std::string *why, double begins, double ends) {
	const auto fail = [&](const char *what) {
		if (why != nullptr) {
			*why = what;
		}
		out = Shape{};
		return false;
	};
	out = Shape{};
	if (form != nullptr ? !path.good() || !(form->a0 > 0.0) || !(form->b0 > 0.0) || !(form->head > 0.0) || !(form->draws > 0.0) : !path.good() || !(bore > 0.0) || !(wall > 0.0)) {
		return fail(form != nullptr ? "a stream is a path and a section" : "a tube is a path, a bore and a wall");
	}
	ends = ends < 0.0 ? path.length() : std::min(ends, path.length());
	begins = std::max(begins, 0.0);
	if (!(ends - begins > 1.0e-9)) {
		return fail("a section of a tube has a length");
	}
	// (Stage 172) a stream: its numbers as each of its patches holds them, how high its centre-line is where it leaves
	// its vessel (what it has fallen is counted from there), and the furthest its surface stands from that line
	// (Stage 174) and the patch after each surface's, which no ray meets: where the stream begins and its profile, in
	// the numbers a patch has to spare (its box across and into the depth, a ring's four, an arc's radius)
	Patch pair[2];
	Patch &streams = pair[0];
	double leaves_y = 0.0, most_a = 0.0, most_b = 0.0;
	if (form != nullptr) {
		streams.stream = true;
		streams.a = Vec3{ form->a0, form->b0, form->head };
		streams.c = form->draws;
		streams.l = Vec3{ form->leaves, 100.0 * ends, form->least }; // (its last nose where it ends: Stage 174)
		pair[1].l = Vec3{ 0.0, 1.0, 0.0 };
		pair[1].rho_lo = 1.0;
		pair[1].rho_hi = 0.0;
		pair[1].lo.x = form->profile[0];
		pair[1].hi.x = form->profile[1];
		pair[1].lo.z = form->profile[2];
		pair[1].hi.z = form->profile[3];
		pair[1].major = form->profile[4];
		pair[1].cy = form->profile[5];
		pair[1].minor = form->profile[6];
		pair[1].t_lo = form->profile[7];
		pair[1].t_hi = 100.0 * begins;
		leaves_y = 100.0 * path.point(std::min(std::max(form->leaves / 100.0, 0.0), path.length())).z;
		for (int i = 0; i <= 256; ++i) {
			const double s = begins + (ends - begins) * i / 256.0;
			const Radii r = stream_radii(streams, 100.0 * s, leaves_y - 100.0 * path.point(s).z);
			most_a = std::max(most_a, r.a);
			most_b = std::max(most_b, r.b);
		}
	}
	const double r_i = form != nullptr ? std::max(most_a, most_b) * 1.02 + 1.0e-4 : 50.0 * bore, r_o = form != nullptr ? r_i : r_i + 100.0 * wall; // cm
	// (Stage 172) how far a stream stands from its centre-line as seen, in the path's plane: its thickness's half, not
	// its depth's (its box as seen, its footprints and what the pass takes for its pixels are by this; a tube's is its
	// glass's radius)
	const double r_seen = form != nullptr ? most_b * 1.02 + 1.0e-4 : r_o;
	// a patch no ray meets (a stream's piece has one surface, a tube's two; a stream has no ends but its own taper)
	const auto none = [&] {
		Patch p;
		p.l = Vec3{ 0.0, 1.0, 0.0 };
		p.rho_lo = 1.0;
		p.rho_hi = 0.0;
		p.piece = static_cast<int>(out.pieces.size());
		out.patches.push_back(p);
	};
	// the path's metres (x across, y away, z up) in the shape's centimetres (x across, y up, z away)
	const auto place = [](const chem::Point3 &p) { return Vec3{ 100.0 * p.x, 100.0 * p.z, 100.0 * p.y }; };
	const auto way = [](const chem::Point3 &v) { return Vec3{ v.x, v.z, v.y }; };
	const auto cross = [](const Vec3 &a, const Vec3 &b) { return Vec3{ a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; };
	const auto unit = [](const Vec3 &v) {
		const double l = std::sqrt(dot(v, v));
		return Vec3{ v.x / l, v.y / l, v.z / l };
	};
	const auto frame = [](Piece &k, const Vec3 &x, const Vec3 &y, const Vec3 &z) {
		const Vec3 rows[3] = { x, y, z };
		for (int i = 0; i < 3; ++i) {
			k.r[i][0] = rows[i].x;
			k.r[i][1] = rows[i].y;
			k.r[i][2] = rows[i].z;
		}
	};
	// a frame whose y is along a way: any two units across it
	const auto along_y = [&](Piece &k, const Vec3 &y) {
		const Vec3 e = std::fabs(y.x) < 0.9 ? Vec3{ 1.0, 0.0, 0.0 } : Vec3{ 0.0, 1.0, 0.0 };
		const double d = dot(e, y);
		const Vec3 x = unit(Vec3{ e.x - d * y.x, e.y - d * y.y, e.z - d * y.z });
		frame(k, x, y, cross(x, y));
	};
	Vec3 lo{ 1.0e300, 1.0e300, 1.0e300 }, hi{ -1.0e300, -1.0e300, -1.0e300 };
	const auto holds = [&](const Vec3 &p) {
		lo = Vec3{ std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z) };
		hi = Vec3{ std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z) };
	};
	// a stream's surface over the piece `k`, a run or an arc: its reach the piece's own box or ring
	const auto surface = [&](const Piece &k) {
		Patch p = streams;
		p.t_lo = k.from;
		p.t_hi = k.major;
		p.major = leaves_y - k.o.y;
		p.below = CORE;
		p.above = 0;
		p.piece = static_cast<int>(out.pieces.size());
		if (k.major > 0.0) {
			p.cy = k.r[0][1];
			p.minor = k.r[2][1];
			p.sweep = k.sweep;
			p.rho_lo = std::max(k.major - r_seen, 0.0);
			p.rho_hi = k.major + r_seen;
			// (its box whole: a side left open is 1e30 in the pass, which a ray all but along the box overflows by)
			p.lo = Vec3{ -(k.major + r_seen), -r_o, -(k.major + r_seen) };
			p.hi = Vec3{ k.major + r_seen, r_o, k.major + r_seen };
		} else {
			// (a run of a path in the picture's plane: its frame's x across it in the plane, its z the depth)
			p.cy = k.r[1][1];
			p.minor = 0.0;
			p.lo = Vec3{ -r_seen, 0.0, -r_o };
			p.hi = Vec3{ r_seen, k.length, r_o };
		}
		out.patches.push_back(p);
		Patch with = pair[1];
		with.piece = static_cast<int>(out.pieces.size());
		out.patches.push_back(with);
	};
	const auto shell = [&](double radius, double length, int below, int above) {
		Patch p;
		p.a = Vec3{ 1.0, 0.0, 1.0 };
		p.c = -radius * radius;
		p.lo.y = 0.0;
		p.hi.y = length;
		p.below = below;
		p.above = above;
		p.piece = static_cast<int>(out.pieces.size());
		out.patches.push_back(p);
	};
	const auto ring = [&](double major, double minor, double sweep, int below, int above) {
		Patch p;
		p.torus = true;
		p.major = major;
		p.minor = minor;
		p.t_lo = -std::numbers::pi;
		p.t_hi = std::numbers::pi;
		p.rho_lo = major - minor;
		p.rho_hi = major + minor;
		p.lo.y = -minor;
		p.hi.y = minor;
		p.sweep = sweep;
		p.below = below;
		p.above = above;
		p.piece = static_cast<int>(out.pieces.size());
		out.patches.push_back(p);
	};
	// an end: a flat ring of glass and a disc across the bore, in a frame at the end whose y is the path's way there;
	// `before` is what lies where its y is under nought (outside at the start, the tube at the end)
	const auto cap = [&](const Vec3 &at, const Vec3 &toward, double s, bool start) {
		Piece k;
		k.o = at;
		along_y(k, toward);
		k.from = s;
		k.centre = at;
		k.radius = r_o;
		for (int part = 0; part < 2; ++part) {
			if (form != nullptr) {
				none();
				continue;
			}
			Patch p;
			p.l = Vec3{ 0.0, 1.0, 0.0 };
			p.rho_lo = part == 0 ? r_i : 0.0;
			p.rho_hi = part == 0 ? r_o : r_i;
			const int inside = part == 0 ? GLASS : CORE;
			p.below = start ? 0 : inside;
			p.above = start ? inside : 0;
			p.piece = static_cast<int>(out.pieces.size());
			out.patches.push_back(p);
		}
		out.pieces.push_back(k);
	};
	cap(place(path.point(begins)), way(path.tangent(begins)), 100.0 * begins, true);
	for (const chem::PathPiece &whole : path.pieces()) {
		if (!(whole.length > 0.0)) {
			if (whole.angle != 0.0 && whole.start > begins && whole.start < ends) {
				return fail("a corner with no fillet: glass does not fold");
			}
			continue;
		}
		// the part of the piece within the stretch: a run from further along it, an arc from further round it
		const double first = std::max(whole.start, begins), last = std::min(whole.start + whole.length, ends);
		if (!(last - first > 1.0e-12)) {
			continue;
		}
		chem::PathPiece piece = whole;
		piece.start = first;
		piece.length = last - first;
		if (whole.radius > 0.0) {
			const double a = (first - whole.start) / whole.radius, c = std::cos(a), s = std::sin(a);
			// (from its centre: the start is at -inward; round by a, toward the way it goes)
			const chem::Point3 centre{ whole.from.x + whole.radius * whole.inward.x, whole.from.y + whole.radius * whole.inward.y, whole.from.z + whole.radius * whole.inward.z };
			piece.inward = chem::Point3{ c * whole.inward.x - s * whole.along.x, c * whole.inward.y - s * whole.along.y, c * whole.inward.z - s * whole.along.z };
			piece.along = chem::Point3{ s * whole.inward.x + c * whole.along.x, s * whole.inward.y + c * whole.along.y, s * whole.inward.z + c * whole.along.z };
			piece.from = chem::Point3{ centre.x - whole.radius * piece.inward.x, centre.y - whole.radius * piece.inward.y, centre.z - whole.radius * piece.inward.z };
			piece.angle = (last - first) / whole.radius;
		} else {
			const double d = first - whole.start;
			piece.from = chem::Point3{ whole.from.x + d * whole.along.x, whole.from.y + d * whole.along.y, whole.from.z + d * whole.along.z };
		}
		if (out.pieces.size() + 2 > static_cast<size_t>(PIECES_MOST)) {
			return fail("more pieces than a shape holds: two tubes joined");
		}
		Piece k;
		k.from = 100.0 * piece.start;
		k.length = 100.0 * piece.length;
		const Vec3 from = place(piece.from), toward = way(piece.along);
		if (piece.radius > 0.0) {
			k.major = 100.0 * piece.radius;
			k.sweep = piece.angle;
			if (!(k.major > (form != nullptr ? most_b : r_o) * (1.0 + 1.0e-9))) {
				return fail("a fillet tighter than the glass's outer radius: glass does not fold");
			}
			const Vec3 in = way(piece.inward);
			k.o = Vec3{ from.x + k.major * in.x, from.y + k.major * in.y, from.z + k.major * in.z };
			const Vec3 x{ -in.x, -in.y, -in.z };
			frame(k, x, cross(toward, x), toward);
			k.centre = k.o;
			k.radius = k.major + r_o;
			if (form != nullptr) {
				surface(k);
			} else {
				ring(k.major, r_o, k.sweep, GLASS, 0);
				ring(k.major, r_i, k.sweep, CORE, GLASS);
			}
			// its box: its ends, and where it stands furthest along each axis within its sweep
			const Vec3 axes[3] = { Vec3{ 1.0, 0.0, 0.0 }, Vec3{ 0.0, 1.0, 0.0 }, Vec3{ 0.0, 0.0, 1.0 } };
			const auto on = [&](double a) { return Vec3{ k.o.x + k.major * (std::cos(a) * x.x + std::sin(a) * toward.x), k.o.y + k.major * (std::cos(a) * x.y + std::sin(a) * toward.y), k.o.z + k.major * (std::cos(a) * x.z + std::sin(a) * toward.z) }; };
			holds(on(0.0));
			holds(on(k.sweep));
			for (const Vec3 &axis : axes) {
				for (int turn = 0; turn < 2; ++turn) {
					double a = std::atan2(dot(toward, axis), dot(x, axis)) + turn * std::numbers::pi;
					a = a < 0.0 ? a + 2.0 * std::numbers::pi : a;
					if (a <= k.sweep) {
						holds(on(a));
					}
				}
			}
		} else {
			k.o = from;
			along_y(k, toward);
			const Vec3 end{ from.x + k.length * toward.x, from.y + k.length * toward.y, from.z + k.length * toward.z };
			k.centre = Vec3{ 0.5 * (from.x + end.x), 0.5 * (from.y + end.y), 0.5 * (from.z + end.z) };
			k.radius = std::hypot(0.5 * k.length, r_o);
			if (form != nullptr) {
				surface(k);
			} else {
				shell(r_o, k.length, GLASS, 0);
				shell(r_i, k.length, CORE, GLASS);
			}
			holds(from);
			holds(end);
		}
		out.pieces.push_back(k);
	}
	cap(place(path.point(ends)), way(path.tangent(ends)), 100.0 * ends, false);
	// the frame's origin under the middle of the box as seen; the depth is the path's own
	const Vec3 origin{ 0.5 * (lo.x + hi.x), lo.y - r_seen, 0.0 };
	for (Piece &k : out.pieces) {
		k.o = Vec3{ k.o.x - origin.x, k.o.y - origin.y, k.o.z - origin.z };
		k.centre = Vec3{ k.centre.x - origin.x, k.centre.y - origin.y, k.centre.z - origin.z };
	}
	out.bore = r_i;
	out.outer = r_seen;
	out.from = 100.0 * begins;
	out.length = 100.0 * (ends - begins);
	out.box_lo = Vec3{ lo.x - r_seen - origin.x, lo.y - r_seen - origin.y, lo.z - r_o };
	out.box_hi = Vec3{ hi.x + r_seen - origin.x, hi.y + r_seen - origin.y, hi.z + r_o };
	out.datum = Vec3{ -origin.x, -origin.y, 0.0 };
	return true;
}

} // namespace

Radii stream_radii(const Patch &of, double s, double fallen) {
	const double a0 = of.a.x, b0 = of.a.y, head = of.a.z, draws = of.c, leaves = of.l.x, end = of.l.y, least = of.l.z;
	if (leaves < 0.0) {
		// (Stage 174) a drop: a ball, its middle half way along its path
		const double x = end > 0.0 ? (2.0 * s - end) / end : 2.0, round = std::sqrt(std::max(1.0 - x * x, 0.0));
		return Radii{ std::max(a0 * round, 1.0e-6), std::max(b0 * round, 1.0e-6) };
	}
	const double past = std::max(s - leaves, 0.0);
	// (Stage 174) where it begins and its profile: the patch after it (lab/optics_trace.hpp, `stream`)
	const Patch &with = (&of)[1];
	const double begin = with.t_hi, nodes[STREAM_NODES] = { with.lo.x, with.hi.x, with.lo.z, with.hi.z, with.major, with.cy, with.minor, with.t_lo };
	const double place = end > begin ? std::min(std::max((s - begin) / (end - begin), 0.0), 1.0) * (STREAM_NODES - 1) : 0.0;
	const double cell = std::min(std::floor(place), static_cast<double>(STREAM_NODES - 2));
	const double share = nodes[static_cast<int>(cell)] + (nodes[static_cast<int>(cell) + 1] - nodes[static_cast<int>(cell)]) * (place - cell);
	// what passes a second is the same at every height: the section's area by the speed, which grows with the fall
	const double area = std::max(share, 0.0) * a0 * b0 / std::sqrt(1.0 + (past > 0.0 ? std::max(fallen, 0.0) : 0.0) / head);
	// as deep as the lip is wet where it leaves, and a round thread in the end
	double a = std::sqrt(area) + (a0 - std::sqrt(a0 * b0)) * std::exp(-past / draws);
	double b = std::max(area / a, least);
	// closed at each end: a nose, the section there by the root of how far from the end
	const double in = std::min(std::max((s - begin) / b0, 0.0), 1.0), last = std::min(std::max((end - s) / STREAM_TAPER, 0.0), 1.0);
	const double nose = std::sqrt(in * last);
	a = std::max(a * nose, 1.0e-6);
	b = std::max(b * nose, 1.0e-6);
	return Radii{ a, b };
}

Shape revolved(const glass::Vessel &vessel) {
	Shape s;
	// a piece of a chain whose left side (as it runs) is `left` and right side `right`
	const auto add = [&](const glass::Piece &piece, int left, int right) {
		Patch p;
		if (piece.arc) {
			const double t_lo = std::min(piece.t0, piece.t1), t_hi = std::max(piece.t0, piece.t1);
			double rlo = std::min(piece.a.r, piece.b.r), rhi = std::max(piece.a.r, piece.b.r);
			double ylo = std::min(piece.a.y, piece.b.y), yhi = std::max(piece.a.y, piece.b.y);
			for (int k = -4; k <= 4; ++k) { // the circle's extremes within the arc
				const double t = k * 0.5 * std::numbers::pi;
				if (t > t_lo && t < t_hi) {
					rlo = std::min(rlo, piece.centre.r + piece.radius * std::cos(t));
					rhi = std::max(rhi, piece.centre.r + piece.radius * std::cos(t));
					ylo = std::min(ylo, piece.centre.y + piece.radius * std::sin(t));
					yhi = std::max(yhi, piece.centre.y + piece.radius * std::sin(t));
				}
			}
			p.lo.y = ylo;
			p.hi.y = yhi;
			p.rho_lo = std::max(0.0, rlo);
			p.rho_hi = rhi;
			// the centre is on the left of an arc that turns anticlockwise
			const bool centre_left = piece.t1 > piece.t0;
			const int inner = centre_left ? left : right, outer = centre_left ? right : left;
			if (std::fabs(piece.centre.r) < 1.0e-12) {
				// centred on the axis: a sphere
				p.a = Vec3{ 1.0, 1.0, 1.0 };
				p.l = Vec3{ 0.0, -2.0 * piece.centre.y, 0.0 };
				p.c = piece.centre.y * piece.centre.y - piece.radius * piece.radius;
			} else {
				p.torus = true;
				p.major = piece.centre.r;
				p.cy = piece.centre.y;
				p.minor = piece.radius;
				p.t_lo = t_lo;
				p.t_hi = t_hi;
			}
			p.below = inner;
			p.above = outer;
		} else if (std::fabs(piece.b.y - piece.a.y) < 1.0e-15) {
			// a flat ring: f = y - y0; running outward its left is above
			p.l = Vec3{ 0.0, 1.0, 0.0 };
			p.c = -piece.a.y;
			p.rho_lo = std::min(piece.a.r, piece.b.r);
			p.rho_hi = std::max(piece.a.r, piece.b.r);
			const bool outward = piece.b.r > piece.a.r;
			p.below = outward ? right : left;
			p.above = outward ? left : right;
		} else {
			// a cone: rho = m + k y, f = rho^2 - (m + k y)^2, negative toward the axis; running up its left is the axis's side
			const double k = (piece.b.r - piece.a.r) / (piece.b.y - piece.a.y), m = piece.a.r - k * piece.a.y;
			p.a = Vec3{ 1.0, -k * k, 1.0 };
			p.l = Vec3{ 0.0, -2.0 * m * k, 0.0 };
			p.c = -m * m;
			p.lo.y = std::min(piece.a.y, piece.b.y);
			p.hi.y = std::max(piece.a.y, piece.b.y);
			const bool up = piece.b.y > piece.a.y;
			p.below = up ? left : right;
			p.above = up ? right : left;
		}
		s.patches.push_back(p);
	};
	for (const glass::Piece &piece : vessel.outside) {
		add(piece, GLASS, 0);
	}
	for (const glass::Piece &piece : vessel.inside) {
		add(piece, CORE, GLASS);
	}
	// the top of the wall: a flat ring from the outside's end to the inside's, running inward (glass on its left, below)
	if (!vessel.outside.empty() && !vessel.inside.empty()) {
		glass::Piece ring;
		ring.a = vessel.outside.back().b;
		ring.b = vessel.inside.back().b;
		if (std::fabs(ring.a.r - ring.b.r) > 1.0e-12) {
			add(ring, GLASS, 0);
		}
	}
	return s;
}

const Shape &revolved_of(const glass::Vessel &vessel) {
	static std::mutex lock;
	static std::map<const glass::Vessel *, std::unique_ptr<Shape>> made;
	const std::lock_guard<std::mutex> hold(lock);
	std::unique_ptr<Shape> &s = made[&vessel];
	if (!s) {
		s = std::make_unique<Shape>(revolved(vessel));
	}
	return *s;
}

} // namespace lab::trace

namespace lab {

std::string check_O31(const trace::Shape &tube, int rays, uint64_t seed) {
	using trace::Vec3;
	if (tube.pieces.empty() || !(tube.bore > 0.0) || !(tube.outer > tube.bore)) {
		return "O31: no tube's shape";
	}
	std::mt19937_64 rng(seed);
	std::uniform_real_distribution<double> uniform(0.0, 1.0);
	const Vec3 lo = tube.box_lo, hi = tube.box_hi;
	const double pi = std::numbers::pi;
	// what straight rays across the box go through (every index 1: nothing bends), along each of the three axes in
	// turn: the mean chord times the face's area is the volume
	const std::array<double, trace::MAX_MEDIA> clear{ 1.0, 1.0, 1.0, 1.0 };
	double core = 0.0, core2 = 0.0, glass = 0.0, glass2 = 0.0;
	int counted = 0;
	const double size[3] = { hi.x - lo.x, hi.y - lo.y, hi.z - lo.z };
	const double whole = size[0] * size[1] * size[2];
	for (int k = 0; k < rays; ++k) {
		const int axis = k % 3, a = (axis + 1) % 3, b = (axis + 2) % 3;
		double at[3] = { 0.0, 0.0, 0.0 }, to[3] = { 0.0, 0.0, 0.0 };
		const double low[3] = { lo.x, lo.y, lo.z };
		at[axis] = low[axis] - 1.0;
		at[a] = low[a] + size[a] * uniform(rng);
		at[b] = low[b] + size[b] * uniform(rng);
		to[axis] = 1.0;
		const Vec3 o{ at[0], at[1], at[2] }, u{ to[0], to[1], to[2] };
		// (a straight ray crosses a tube of a few pieces at most four times: sixteen meetings, all a trace follows)
		const trace::Landing l = trace::trace(tube, o, u, 1.0e9, clear);
		if (l.mismatched != 0 || l.astray != 0) {
			char text[200];
			std::snprintf(text, sizeof text, "O31: a straight ray from (%.6g, %.6g, %.6g) along axis %d meets %d surfaces from the wrong side and %d with one medium on both", o.x, o.y, o.z, axis, l.astray, l.mismatched);
			return text;
		}
		const double in_core = l.chord[trace::CORE] + l.chord[trace::CORE_AIR], in_glass = l.chord[trace::GLASS];
		// each ray stands for the box's volume over the count: a chord over the box's length along its axis
		const double share_core = in_core / size[axis], share_glass = in_glass / size[axis];
		core += share_core;
		core2 += share_core * share_core;
		glass += share_glass;
		glass2 += share_glass * share_glass;
		++counted;
	}
	const double n = static_cast<double>(counted);
	const auto held = [&](double sum, double squares, double truth, const char *what) -> std::string {
		const double mean = sum / n, sigma = std::sqrt(std::max(squares / n - mean * mean, 0.0) / n);
		const double volume = whole * mean, error = whole * sigma;
		if (!(std::fabs(volume - truth) <= 3.0 * error + 1.0e-9 * truth)) {
			char text[200];
			std::snprintf(text, sizeof text, "O31: the tube's %s is %.6g cm^3 by its rays, %.6g by its section and length (three standard errors: %.3g)", what, volume, truth, 3.0 * error);
			return text;
		}
		return "";
	};
	if (const std::string bad = held(core, core2, pi * tube.bore * tube.bore * tube.length, "inside"); !bad.empty()) {
		return bad;
	}
	if (const std::string bad = held(glass, glass2, pi * (tube.outer * tube.outer - tube.bore * tube.bore) * tube.length, "glass"); !bad.empty()) {
		return bad;
	}
	// and bent by real indices, from every side, each ray aimed at the tube itself (a place of its centre-line taken
	// evenly along it, and a point within its glass's radius of that): no surface from the wrong side
	const std::array<double, trace::MAX_MEDIA> index{ 1.0, 1.47, 1.33, 1.0 };
	const Vec3 middle{ 0.5 * (lo.x + hi.x), 0.5 * (lo.y + hi.y), 0.5 * (lo.z + hi.z) };
	const double far = 0.5 * std::sqrt(size[0] * size[0] + size[1] * size[1] + size[2] * size[2]) + 1.0;
	for (int k = 0; k < rays; ++k) {
		const double s = tube.from + tube.length * uniform(rng);
		Vec3 aim = middle;
		for (const trace::Piece &piece : tube.pieces) {
			if (piece.length > 0.0 && s >= piece.from && s <= piece.from + piece.length) {
				const double a = piece.major > 0.0 ? (s - piece.from) / piece.major : 0.0;
				const Vec3 own = piece.major > 0.0 ? Vec3{ piece.major * std::cos(a), 0.0, piece.major * std::sin(a) } : Vec3{ 0.0, s - piece.from, 0.0 };
				const Vec3 turned = trace::turned_back(piece, own);
				aim = Vec3{ piece.o.x + turned.x, piece.o.y + turned.y, piece.o.z + turned.z };
				break;
			}
		}
		aim = Vec3{ aim.x + tube.outer * (2.0 * uniform(rng) - 1.0), aim.y + tube.outer * (2.0 * uniform(rng) - 1.0), aim.z + tube.outer * (2.0 * uniform(rng) - 1.0) };
		// from a point of a ball round the box
		const double z = 2.0 * uniform(rng) - 1.0, turn = 2.0 * pi * uniform(rng), r = std::sqrt(1.0 - z * z);
		const Vec3 o{ middle.x + far * r * std::cos(turn), middle.y + far * r * std::sin(turn), middle.z + far * z };
		Vec3 u{ aim.x - o.x, aim.y - o.y, aim.z - o.z };
		const double l = std::sqrt(u.x * u.x + u.y * u.y + u.z * u.z);
		u = Vec3{ u.x / l, u.y / l, u.z / l };
		const trace::Landing landed = trace::trace(tube, o, u, 1.0e9, index);
		if (landed.mismatched != 0 || landed.astray != 0) {
			char text[240];
			std::snprintf(text, sizeof text, "O31: a ray from (%.6g, %.6g, %.6g) toward (%.6g, %.6g, %.6g) meets %d surfaces from the wrong side and %d with one medium on both", o.x, o.y, o.z, aim.x, aim.y, aim.z,
					landed.astray, landed.mismatched);
			return text;
		}
	}
	return "";
}

} // namespace lab
