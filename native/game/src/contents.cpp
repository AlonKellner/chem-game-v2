// What lies in a vessel, at any turn (GAME_SPEC §13, §12.3, Stage 30).
#include "lab/contents.hpp"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <map>
#include <memory>
#include <mutex>
#include <vector>

namespace lab::contents {

namespace {

constexpr double PI = 3.14159265358979323846;

// the inside's radius at each height, sampled finely once for a vessel (a level cut reads it hundreds of times)
struct Section {
	double floor = 0.0, height = 0.0, step = 0.0;
	std::vector<double> radius;
	double at(double y) const {
		if (y < floor || y > height) {
			return 0.0;
		}
		const double f = (y - floor) / step;
		const size_t i = std::min(static_cast<size_t>(f), radius.size() - 2);
		const double t = f - static_cast<double>(i);
		return radius[i] * (1.0 - t) + radius[i + 1] * t;
	}
};

const Section &section_of(const glass::Vessel &vessel) {
	static std::mutex lock;
	static std::map<const glass::Vessel *, std::unique_ptr<Section>> made;
	const std::lock_guard<std::mutex> hold(lock);
	std::unique_ptr<Section> &s = made[&vessel];
	if (!s) {
		s = std::make_unique<Section>();
		constexpr int N = 1024;
		s->floor = vessel.floor;
		s->height = vessel.height;
		s->step = (vessel.height - vessel.floor) / N;
		s->radius.resize(N + 1);
		for (int i = 0; i <= N; ++i) {
			s->radius[static_cast<size_t>(i)] = vessel.radius_inside(std::min(vessel.floor + s->step * i, vessel.height - 1e-9));
		}
	}
	return *s;
}

// (Stage 215, GAME_SPEC §11, One shape from a drop to a level) An upright vessel's inside as the path its liquid's edge
// slides along: from the floor's middle along the inside's outline to the brim, then over the brim's top. Each place:
// how far along the glass it is (a corner adds nothing: its slope turns where it stands), its radius and height, and
// the glass's slope through the liquid (0 a floor, pi / 2 an upright wall, more a wall leaning over the liquid). Made
// once for a vessel: a place every 0.02 cm of glass (a long path fewer), and every half degree of a corner's turn.
struct Rim {
	double s = 0.0, x = 0.0, y = 0.0, slope = 0.0;
};

const std::vector<Rim> &rims_of(const glass::Vessel &vessel) {
	static std::mutex lock;
	static std::map<const glass::Vessel *, std::unique_ptr<std::vector<Rim>>> made;
	const std::lock_guard<std::mutex> hold(lock);
	std::unique_ptr<std::vector<Rim>> &out = made[&vessel];
	if (out) {
		return *out;
	}
	out = std::make_unique<std::vector<Rim>>();
	std::vector<Rim> &rims = *out;
	const auto length_of = [](const glass::Piece &p) { return p.arc ? p.radius * std::fabs(p.t1 - p.t0) : std::hypot(p.b.r - p.a.r, p.b.y - p.a.y); };
	double whole = 0.0;
	for (const glass::Piece &p : vessel.inside) {
		whole += length_of(p);
	}
	const double step = std::max(0.02, whole / 3000.0);
	constexpr double TURN_STEP = PI / 360.0;
	const auto turn_to = [&](double slope) {
		if (rims.empty()) {
			return;
		}
		const Rim at = rims.back();
		const int n = static_cast<int>(std::ceil(std::fabs(slope - at.slope) / TURN_STEP));
		for (int k = 1; k <= n; ++k) {
			Rim turned = at;
			turned.slope = at.slope + (slope - at.slope) * k / n;
			rims.push_back(turned);
		}
	};
	double s = 0.0;
	for (const glass::Piece &p : vessel.inside) {
		const double length = length_of(p);
		if (!(length > 0.0)) {
			continue;
		}
		const auto slope_at = [&](double f) {
			if (!p.arc) {
				return std::atan2(p.b.y - p.a.y, p.b.r - p.a.r);
			}
			const double t = p.t0 + (p.t1 - p.t0) * f, way = p.t1 > p.t0 ? 1.0 : -1.0;
			return std::atan2(std::cos(t) * way, -std::sin(t) * way);
		};
		turn_to(slope_at(0.0));
		const int n = std::max(2, static_cast<int>(std::ceil(length / step)));
		for (int k = rims.empty() ? 0 : 1; k <= n; ++k) {
			const double f = static_cast<double>(k) / n;
			const glass::Point at = p.at(f);
			rims.push_back(Rim{ s + length * f, std::max(at.r, 0.0), at.y, slope_at(f) });
		}
		s += length;
	}
	// over the brim: its top a floor outward, the edge coming down over it as a puddle's does
	turn_to(0.0);
	return rims;
}

// What the liquid holds with its edge's foot at radius x and height y, its middle at `middle` and its edge `edge`:
// the inside under the foot (`below_foot`), the footprint's cylinder from the foot to the middle (less than nothing
// where the foot stands over it), and what the edge adds over the footprint. One sum for an edge that comes down to
// its foot and one that climbs to it, exact for a wall that leans over the liquid.
double slid_holds(double below_foot, double x, double y, double middle, const surface::Arc &edge) {
	return below_foot + PI * x * x * (middle - y) + surface::band(edge, edge, x, x);
}

// The shape at each place of the path for one liquid (its length and its two angles): where the middle stands and the
// edge, with its foot there. Laplace's edge (surface::arc) at the glass's slope, its angle the dry glass's on a floor and
// the wetted glass's on an upright wall, between by the slope's sine squared; in a room narrower than the edge is wide,
// a sphere's cap. Its middle under the foot by the edge's height.
//
// The middle never falls as the foot goes on: where Laplace's would (a pool come to the corner of a wide floor: water
// in a beaker goes from a pool a millilitre big to a quarter of that, its edge wicking up the corner, a real liquid's
// jump), it is held, and rises by half what the foot climbs (`MIDDLE_RISES`: none left what the liquid holds falling
// over the held stretch for water's edge as it turns up a wall, 0.5 none in any vessel and liquid tried); held, the
// edge is as high as that leaves it, and as wide as Laplace's from where it was held to where it is let go, by the
// length of glass between. So what the liquid holds rises with the foot, and every amount has one place.
constexpr double MIDDLE_RISES = 0.5;

struct Slid {
	std::vector<double> middle;
	std::vector<surface::Arc> edge;
};

const Slid &slid_of(const glass::Vessel &vessel, const surface::Liquid &of) {
	struct Kept {
		const glass::Vessel *vessel = nullptr;
		double length = 0.0, wall_cos = 0.0, dry_cos = 0.0;
		Slid slid;
	};
	thread_local std::array<Kept, 8> kept;
	thread_local size_t next = 0;
	for (const Kept &k : kept) {
		if (k.vessel == &vessel && k.length == of.length && k.wall_cos == of.wall_cos && k.dry_cos == of.dry_cos) {
			return k.slid;
		}
	}
	Kept &k = kept[next];
	next = (next + 1) % kept.size();
	k.vessel = &vessel;
	k.length = of.length;
	k.wall_cos = of.wall_cos;
	k.dry_cos = of.dry_cos;
	const std::vector<Rim> &rims = rims_of(vessel);
	const size_t n = rims.size();
	Slid &out = k.slid;
	out.middle.assign(n, 0.0);
	out.edge.assign(n, surface::Arc{});
	std::vector<double> laplace(n, 0.0);
	std::vector<char> held(n, 0);
	for (size_t i = 0; i < n; ++i) {
		const Rim &r = rims[i];
		const double wet = std::pow(std::sin(std::clamp(r.slope, 0.0, 0.5 * PI)), 2.0);
		out.edge[i] = surface::arc(of.length, r.slope, of.dry_cos * (1.0 - wet) + of.wall_cos * wet, r.x);
		laplace[i] = r.y - out.edge[i].height;
		const double kept_up = i > 0 ? out.middle[i - 1] + MIDDLE_RISES * std::max(r.y - rims[i - 1].y, 0.0) : -1e300;
		out.middle[i] = std::max(laplace[i], kept_up);
		held[i] = out.middle[i] > laplace[i] ? 1 : 0;
	}
	for (size_t i = 0; i < n;) {
		if (!held[i]) {
			++i;
			continue;
		}
		size_t j = i;
		while (j < n && held[j]) {
			++j;
		}
		const size_t a = i > 0 ? i - 1 : 0, b = std::min(j, n - 1);
		const double sa = rims[a].s, sb = rims[b].s, wa = out.edge[a].width, wb = out.edge[b].width;
		for (size_t m = i; m < j; ++m) {
			const double t = sb > sa ? (rims[m].s - sa) / (sb - sa) : 0.0;
			const double z = rims[m].y - out.middle[m];
			out.edge[m] = surface::Arc{ z, std::max(std::min(wa + (wb - wa) * t, rims[m].x), std::fabs(z)) };
		}
		i = j;
	}
	return out;
}

// the part of a disc of radius r on the side x >= xc
double disc_from(double r, double xc) {
	if (xc >= r) {
		return 0.0;
	}
	if (xc <= -r) {
		return PI * r * r;
	}
	return r * r * std::acos(xc / r) - xc * std::sqrt(r * r - xc * xc);
}

// Gauss-Legendre, 4 points on [-1, 1]
constexpr double GX[4] = { -0.8611363115940526, -0.3399810435848563, 0.3399810435848563, 0.8611363115940526 };
constexpr double GW[4] = { 0.3478548451374538, 0.6521451548625461, 0.6521451548625461, 0.3478548451374538 };

struct Frame {
	double s, c; // sin and cos of the turn
	double up_x() const { return -s; }
	double up_y() const { return c; }
	double level(double x, double y) const { return -s * x + c * y; }
};

Frame frame(double turn) {
	return Frame{ std::sin(turn), std::cos(turn) };
}

// the inside's lowest and highest levels: over its outline
void reach(const glass::Vessel &vessel, const Frame &f, double &lowest, double &highest) {
	const Section &sec = section_of(vessel);
	lowest = 1e300;
	highest = -1e300;
	for (size_t i = 0; i < sec.radius.size(); ++i) {
		const double y = sec.floor + sec.step * static_cast<double>(i);
		for (const double x : { -sec.radius[i], sec.radius[i] }) {
			lowest = std::min(lowest, f.level(x, y));
			highest = std::max(highest, f.level(x, y));
		}
	}
}

// (Stage 172) What a gathered pool holds (cm^3): the liquid between the glass and a cap, the cap level at `level` over
// an ellipse about `along` on the level's line (half axes `across` along it and `deep` into the depth) and down by its
// edge's arc around its rim (surface::over). Summed over the ellipse (6 rings by 16 spokes), at each place from the
// lowest glass on the upright through it to the cap.
double gathered_holds(const glass::Vessel &vessel, const Frame &f, double lowest, double level, double along, double across, double deep, const surface::Arc &edge) {
	const Section &sec = section_of(vessel);
	if (!(across > 0.0) || !(deep > 0.0)) {
		return 0.0;
	}
	// a place `tau` along the level's line, `into` the depth, at the height `h` of the room: within the glass?
	const auto inside = [&](double tau, double into, double h) {
		const double x = h * f.up_x() + tau * f.c, y = h * f.up_y() + tau * f.s;
		const double r = y >= sec.floor && y <= sec.height ? sec.at(y) : 0.0;
		return x * x + into * into <= r * r;
	};
	constexpr int RINGS = 6, SPOKES = 16, SCAN = 16;
	// Gauss-Legendre, 6 points on [0, 1]
	constexpr double RX[RINGS] = { 0.0337652428984240, 0.1693953067668677, 0.3806904069584015, 0.6193095930415985, 0.8306046932331323, 0.9662347571015760 };
	constexpr double RW[RINGS] = { 0.0856622461895852, 0.1803807865240693, 0.2339569672863455, 0.2339569672863455, 0.1803807865240693, 0.0856622461895852 };
	double volume = 0.0;
	for (int i = 0; i < RINGS; ++i) {
		for (int j = 0; j < SPOKES; ++j) {
			const double phi = 2.0 * PI * (j + 0.5) / SPOKES, q = RX[i];
			const double tau = along + q * across * std::cos(phi), into = q * deep * std::sin(phi);
			const double top = level + surface::over(edge, edge, across, q * std::cos(phi), q * std::sin(phi));
			if (!(top > lowest)) {
				continue;
			}
			// the lowest of the room's heights there that is within the glass, under the cap
			double under = top, step = (top - lowest) / SCAN;
			bool found = false;
			for (int k = 0; k <= SCAN && !found; ++k) {
				const double h = lowest + step * k;
				if (inside(tau, into, h)) {
					double lo = std::max(h - step, lowest - step), hi = h;
					for (int n = 0; n < 24; ++n) {
						const double mid = 0.5 * (lo + hi);
						(inside(tau, into, mid) ? hi : lo) = mid;
					}
					under = hi;
					found = true;
				}
			}
			if (found) {
				volume += RW[i] * q * (2.0 * PI / SPOKES) * across * deep * std::max(top - under, 0.0);
			}
		}
	}
	return volume;
}

} // namespace

double Cut::deep() const {
	return half > 0.0 ? area / (PI * half) : 0.0;
}

double Cone::base_area() const {
	return PI * across * deep;
}

double Cone::volume() const {
	return base_area() * height / 3.0;
}

namespace {
double below_made(const glass::Vessel &vessel, double turn, double level);
} // namespace

// (what was asked last is kept, on each thread, as lying's is: what a vessel holds below its lip is asked at
// every step of a pour by hand)
double below(const glass::Vessel &vessel, double turn, double level) {
	struct Asked {
		const glass::Vessel *vessel = nullptr;
		double turn = 0.0, level = 0.0, answer = 0.0;
	};
	// (the last few: a pour asks for the lip's and the surface's in turn, Stage 36)
	thread_local std::array<Asked, 4> kept;
	thread_local size_t next = 0;
	for (const Asked &a : kept) {
		if (a.vessel == &vessel && a.turn == turn && a.level == level) {
			return a.answer;
		}
	}
	kept[next] = Asked{ &vessel, turn, level, below_made(vessel, turn, level) };
	const double answer = kept[next].answer;
	next = (next + 1) % kept.size();
	return answer;
}

namespace {

double below_made(const glass::Vessel &vessel, double turn, double level) {
	const Frame f = frame(turn);
	if (std::fabs(f.s) < 1e-12) {
		// upright: what is under a height; or upside down: what is over one
		const double y = level / f.c;
		const double under = vessel.volume_below(std::min(std::max(y, vessel.floor), vessel.height));
		return f.c > 0.0 ? under : vessel.capacity() - under;
	}
	// At each height the inside is a disc, and the level cuts it along a line across: the part under the level is
	// a segment, in closed form; up the profile, piece by piece. The segment's area has a corner where the level
	// leaves the disc on either side: a piece is cut at those, and each stretch between them summed (8 stretches
	// of 4 points).
	double volume = 0.0;
	for (const glass::Piece &p : vessel.inside) {
		if (std::fabs(p.b.y - p.a.y) < 1e-15) {
			continue;
		}
		// where the level leaves the disc (xc = +r or -r), along the piece
		const auto leaves = [&](double sigma, double sign) {
			const glass::Point at = p.at(sigma);
			return (f.c * at.y - level) / f.s - sign * at.r;
		};
		double marks[8] = { 0.0 };
		int count = 1;
		constexpr int SCAN = 48;
		for (const double sign : { 1.0, -1.0 }) {
			double before = leaves(0.0, sign);
			for (int i = 1; i <= SCAN && count < 6; ++i) {
				const double now = leaves(static_cast<double>(i) / SCAN, sign);
				if ((before < 0.0) != (now < 0.0)) {
					double lo = static_cast<double>(i - 1) / SCAN, hi = static_cast<double>(i) / SCAN;
					const bool rising = now >= 0.0;
					for (int k = 0; k < 50; ++k) {
						const double mid = 0.5 * (lo + hi);
						((leaves(mid, sign) >= 0.0) == rising ? hi : lo) = mid;
					}
					marks[count++] = 0.5 * (lo + hi);
				}
				before = now;
			}
		}
		marks[count++] = 1.0;
		std::sort(marks, marks + count);
		for (int m = 0; m + 1 < count; ++m) {
			const double from = marks[m], to = marks[m + 1];
			if (!(to > from)) {
				continue;
			}
			constexpr int STRETCHES = 8;
			for (int k = 0; k < STRETCHES; ++k) {
				for (int g = 0; g < 4; ++g) {
					const double sigma = from + (to - from) * (k + 0.5 + 0.5 * GX[g]) / STRETCHES;
					const glass::Point at = p.at(sigma);
					// how fast the height goes with sigma
					const double dy = p.arc ? p.radius * std::cos(p.t0 + (p.t1 - p.t0) * sigma) * (p.t1 - p.t0) : p.b.y - p.a.y;
					const double xc = (f.c * at.y - level) / f.s;
					const double part = f.s > 0.0 ? disc_from(at.r, xc) : PI * at.r * at.r - disc_from(at.r, xc);
					volume += GW[g] * 0.5 * (to - from) / STRETCHES * part * dy;
				}
			}
		}
	}
	return volume;
}

} // namespace

double level_of(const glass::Vessel &vessel, double turn, double cm3) {
	const Frame f = frame(turn);
	double lo, hi;
	reach(vessel, f, lo, hi);
	if (cm3 <= 0.0) {
		return lo;
	}
	// The volume under a level rises with the level, smoothly. So it is known at 33 levels for a vessel at a turn
	// (kept for the last four asked: a pour by hand asks at every step of the lab's clock, 300 a frame at 600
	// times its speed), the level sought lies between two of them, and from there it is found by false position
	// with Illinois's guard, to a ten-million-millionth of the vessel's reach: some seven volumes, where halving
	// from the whole reach took sixty (Stage 33).
	constexpr int LEVELS = 32;
	struct Known {
		const glass::Vessel *vessel = nullptr;
		double turn = 0.0;
		double under[LEVELS + 1] = {};
	};
	thread_local Known known[4];
	thread_local int next = 0;
	const Known *table = nullptr;
	for (const Known &k : known) {
		if (k.vessel == &vessel && k.turn == turn) {
			table = &k;
		}
	}
	if (table == nullptr) {
		Known &k = known[next];
		next = (next + 1) % 4;
		k.vessel = &vessel;
		k.turn = turn;
		for (int i = 0; i <= LEVELS; ++i) {
			k.under[i] = below(vessel, turn, lo + (hi - lo) * i / LEVELS);
		}
		table = &k;
	}
	if (table->under[LEVELS] <= cm3) {
		return hi;
	}
	int at = 0;
	while (at + 1 < LEVELS && table->under[at + 1] < cm3) {
		++at;
	}
	const double span = hi - lo;
	double a = lo + span * at / LEVELS, b = lo + span * (at + 1) / LEVELS, fa = table->under[at] - cm3, fb = table->under[at + 1] - cm3;
	int side = 0;
	for (int i = 0; i < 80 && b - a > 1e-13 * span; ++i) {
		double c = fb != fa ? b - fb * (b - a) / (fb - fa) : 0.5 * (a + b);
		if (!(c > a && c < b)) {
			c = 0.5 * (a + b);
		}
		const double fc = below(vessel, turn, c) - cm3;
		if (fc < 0.0) {
			a = c;
			fa = fc;
			fb = side == -1 ? 0.5 * fb : fb;
			side = -1;
		} else {
			b = c;
			fb = fc;
			fa = side == 1 ? 0.5 * fa : fa;
			side = 1;
		}
		if (fc == 0.0) {
			return c;
		}
	}
	return 0.5 * (a + b);
}

Cut cut(const glass::Vessel &vessel, double turn, double level) {
	const Frame f = frame(turn);
	const Section &sec = section_of(vessel);
	Cut out;
	// along the level's line: from the point of it nearest the frame's origin, tau along (cos, sin)
	const auto place = [&](double tau, double &x, double &y) {
		x = level * f.up_x() + tau * f.c;
		y = level * f.up_y() + tau * f.s;
	};
	const auto inside = [&](double tau) {
		double x, y;
		place(tau, x, y);
		return y >= sec.floor && y <= sec.height && std::fabs(x) <= sec.at(y);
	};
	const double reach_of = std::hypot(vessel.diameter, vessel.height) + 1.0;
	constexpr int N = 384;
	// the longest stretch of the line inside the vessel
	double best0 = 0.0, best1 = -1.0;
	int run = -1;
	for (int i = 0; i <= N + 1; ++i) {
		const double tau = -reach_of + 2.0 * reach_of * i / N;
		const bool in = i <= N && inside(tau);
		if (in && run < 0) {
			run = i;
		} else if (!in && run >= 0) {
			const double t0 = -reach_of + 2.0 * reach_of * run / N, t1 = -reach_of + 2.0 * reach_of * (i - 1) / N;
			if (t1 - t0 > best1 - best0 || best1 < best0) {
				best0 = t0;
				best1 = t1;
			}
			run = -1;
		}
	}
	if (best1 < best0) {
		return out;
	}
	// its ends, to where the inside ends
	const double pace = 2.0 * reach_of / N;
	double a = best0 - pace, b = best0;
	for (int i = 0; i < 40; ++i) {
		const double mid = 0.5 * (a + b);
		(inside(mid) ? b : a) = mid;
	}
	const double tau0 = b;
	a = best1;
	b = best1 + pace;
	for (int i = 0; i < 40; ++i) {
		const double mid = 0.5 * (a + b);
		(inside(mid) ? a : b) = mid;
	}
	const double tau1 = a;
	if (!(tau1 > tau0)) {
		return out;
	}
	out.any = true;
	place(tau0, out.x0, out.y0);
	place(tau1, out.x1, out.y1);
	place(0.5 * (tau0 + tau1), out.mid_x, out.mid_y);
	out.half = 0.5 * (tau1 - tau0);
	// the level surface's area: along the line, as far into the depth as the vessel is round there (Simpson)
	constexpr int M = 96;
	double sum = 0.0;
	for (int i = 0; i <= M; ++i) {
		double x, y;
		place(tau0 + (tau1 - tau0) * i / M, x, y);
		const double r = sec.at(y), chord = 2.0 * std::sqrt(std::max(r * r - x * x, 0.0));
		sum += chord * (i == 0 || i == M ? 1.0 : i % 2 == 1 ? 4.0 : 2.0);
	}
	out.area = sum * (tau1 - tau0) / (3.0 * M);
	return out;
}

namespace {

glass::Point brim_inner(const glass::Vessel &vessel) {
	return vessel.inside.empty() ? glass::Point{} : vessel.inside.back().b;
}

glass::Point brim_outer(const glass::Vessel &vessel) {
	return vessel.outside.empty() ? glass::Point{} : vessel.outside.back().b;
}

// the sediment's bulk under a level: the flat section, and the part of the pile under it
double bulk_under(const glass::Vessel &vessel, const Lying &l, double level) {
	if (!l.solid) {
		return 0.0;
	}
	double bulk = below(vessel, l.turn, std::min(level, l.solid_level));
	if (level > l.solid_level && l.pile.height > 0.0) {
		const double up = std::min((level - l.solid_level) / l.pile.height, 1.0);
		bulk += l.pile.volume() * (1.0 - (1.0 - up) * (1.0 - up) * (1.0 - up));
	}
	return bulk;
}

// how high the sediment stands on the room's upright through a place across (measured along the level's line
// from the pile's middle): its flat top, or the pile over it
double sediment_top(const Lying &l, double across_from_middle) {
	if (!l.solid) {
		return -1e300;
	}
	if (l.pile.height > 0.0 && l.pile.across > 0.0 && std::fabs(across_from_middle) < l.pile.across) {
		return l.solid_level + l.pile.height * (1.0 - std::fabs(across_from_middle) / l.pile.across);
	}
	return l.solid_level;
}

// the depth of liquid under the middle of a cut: down the room's upright to the glass, or to the sediment
double depth_under(const glass::Vessel &vessel, const Lying &l, const Cut &c, double level) {
	if (!c.any) {
		return 0.0;
	}
	const Section &sec = section_of(vessel);
	const Frame f = frame(l.turn);
	const auto inside = [&](double down) {
		const double x = c.mid_x - down * f.up_x(), y = c.mid_y - down * f.up_y();
		return y >= sec.floor && y <= sec.height && std::fabs(x) <= sec.at(y);
	};
	const double most = level - l.lowest;
	double lo = 0.0, hi = most;
	constexpr int N = 96;
	for (int i = 1; i <= N; ++i) {
		if (!inside(most * i / N)) {
			lo = most * (i - 1) / N;
			hi = most * i / N;
			for (int k = 0; k < 30; ++k) {
				const double mid = 0.5 * (lo + hi);
				(inside(mid) ? lo : hi) = mid;
			}
			hi = lo;
			break;
		}
	}
	// (how far across the cut's middle is from the pile's, along the level's line)
	const double across = (c.mid_x - l.pile.x) * f.c + (c.mid_y - l.pile.y) * f.s;
	return std::max(0.0, std::min(hi, level - sediment_top(l, across)));
}

} // namespace

Lip lip_of(const glass::Vessel &vessel, int side) {
	const glass::Point inner = brim_inner(vessel), outer = brim_outer(vessel);
	const double sense = side < 0 ? -1.0 : 1.0;
	return Lip{ sense * inner.r, inner.y, sense * outer.r, outer.y };
}

double held_at(const glass::Vessel &vessel, double turn, int side) {
	const Frame f = frame(turn);
	const glass::Point lip = brim_inner(vessel);
	return below(vessel, turn, f.level((side < 0 ? -1.0 : 1.0) * lip.r, lip.y));
}

double full_tilt(const glass::Vessel &vessel, int side) {
	// the least turn (toward the side poured from) at which nothing is held below the lip; found once for a
	// vessel (a pour asks every step)
	const double sense = side < 0 ? -1.0 : 1.0;
	static std::mutex lock;
	static std::map<const glass::Vessel *, double> found;
	{
		const std::lock_guard<std::mutex> hold(lock);
		if (const auto at = found.find(&vessel); at != found.end()) {
			return sense * at->second;
		}
	}
	double lo = 0.0, hi = PI;
	for (int i = 0; i < 50; ++i) {
		const double mid = 0.5 * (lo + hi);
		(held_at(vessel, mid, 1) > 1e-9 * vessel.capacity() ? lo : hi) = mid;
	}
	const std::lock_guard<std::mutex> hold(lock);
	found[&vessel] = hi;
	return sense * hi;
}

namespace {
std::atomic<unsigned long long> tables_built{ 0 };
} // namespace

unsigned long long pour_tables_built() {
	return tables_built.load(std::memory_order_relaxed);
}

PlainPour plain_pour(const glass::Vessel &vessel, double turn, double liquid_cm3, int side) {
	constexpr int N = 128;
	struct Table {
		const glass::Vessel *vessel = nullptr;
		double turn = 0.0;
		int side = 0;
		double lo = 0.0, hi = 0.0, lip_level = 0.0, lip_holds = 0.0, brim = 0.0;
		double under[N + 1] = {}, slope[N + 1] = {}; // the volume under each level, and how fast it rises there (per level between two)
	};
	// (Stage 207: eight, so that a hand's search for its tilt, a few tilts a frame, leaves the step's own in place)
	constexpr int KEPT = 8;
	thread_local Table tables[KEPT];
	thread_local int next = 0;
	const Table *t = nullptr;
	for (const Table &k : tables) {
		if (k.vessel == &vessel && k.turn == turn && k.side == side) {
			t = &k;
		}
	}
	if (t == nullptr) {
		Table &k = tables[next];
		next = (next + 1) % KEPT;
		tables_built.fetch_add(1, std::memory_order_relaxed);
		k.vessel = &vessel;
		k.turn = turn;
		k.side = side;
		const Frame f = frame(turn);
		reach(vessel, f, k.lo, k.hi);
		const glass::Point inner = brim_inner(vessel);
		const double lip_x = (side < 0 ? -1.0 : 1.0) * inner.r;
		k.lip_level = f.level(lip_x, inner.y);
		k.lip_holds = below(vessel, turn, k.lip_level);
		k.brim = std::fabs(lip_x);
		for (int i = 0; i <= N; ++i) {
			k.under[i] = below(vessel, turn, k.lo + (k.hi - k.lo) * i / N);
		}
		// slopes that keep the cubic rising (Fritsch and Carlson): the harmonic mean of the rises on either side
		for (int i = 0; i <= N; ++i) {
			const double before = i > 0 ? k.under[i] - k.under[i - 1] : k.under[1] - k.under[0], after = i < N ? k.under[i + 1] - k.under[i] : before;
			k.slope[i] = before > 0.0 && after > 0.0 ? 2.0 * before * after / (before + after) : 0.0;
		}
		t = &k;
	}
	double level = t->lo;
	if (liquid_cm3 >= t->under[N]) {
		level = t->hi;
	} else if (liquid_cm3 > 0.0) {
		int a = 0, b = N;
		while (b - a > 1) {
			const int mid = (a + b) / 2;
			(t->under[mid] <= liquid_cm3 ? a : b) = mid;
		}
		// where between the two levels the cubic through them holds the volume (it rises: halved)
		const double v0 = t->under[a], v1 = t->under[a + 1], s0 = t->slope[a], s1 = t->slope[a + 1];
		double lo = 0.0, hi = 1.0;
		for (int i = 0; i < 48; ++i) {
			const double u = 0.5 * (lo + hi), u2 = u * u, u3 = u2 * u;
			const double v = (2.0 * u3 - 3.0 * u2 + 1.0) * v0 + (u3 - 2.0 * u2 + u) * s0 + (-2.0 * u3 + 3.0 * u2) * v1 + (u3 - u2) * s1;
			(v < liquid_cm3 ? lo : hi) = u;
		}
		level = t->lo + (t->hi - t->lo) * (a + 0.5 * (lo + hi)) / N;
	}
	return PlainPour{ level - t->lip_level, t->lip_holds, t->brim };
}

double over_brim(double brim, double turn, double head) {
	if (!(head > 0.0) || !(brim > 0.0)) {
		return 0.0;
	}
	// the mouth's opening, from the lip (s = 0) across to its far edge (s = 2 brim): each place of it stands
	// s |sin turn| over the lip, and is 2 sqrt(s (2 brim - s)) wide; it is wet as far as the head reaches
	const double rise = std::fabs(std::sin(turn));
	const double wet = rise * 2.0 * brim > head ? head / rise : 2.0 * brim;
	// short of lying on its side the liquid leaves level, over the lip: through the opening as seen from the side
	const double seen = std::cos(turn) > 0.0 ? rise : 1.0;
	// in a from 0 to pi / 2 with s = wet sin^2 a: the integrand's square roots (at the lip, at the far edge, where
	// the head runs out) are then smooth
	static constexpr double NODE[4] = { -0.8611363115940526, -0.3399810435848563, 0.3399810435848563, 0.8611363115940526 };
	static constexpr double WEIGHT[4] = { 0.3478548451374538, 0.6521451548625461, 0.6521451548625461, 0.3478548451374538 };
	constexpr int STRETCHES = 8;
	double sum = 0.0;
	for (int k = 0; k < STRETCHES; ++k) {
		for (int n = 0; n < 4; ++n) {
			const double a = 0.5 * PI * (k + 0.5 + 0.5 * NODE[n]) / STRETCHES;
			const double sin_a = std::sin(a), cos_a = std::cos(a), s = wet * sin_a * sin_a;
			const double depth = std::max(head - s * rise, 0.0), across = std::max(2.0 * brim - s, 0.0);
			// (sqrt(s) = sqrt(wet) sin a, and ds = 2 wet sin a cos a da)
			sum += WEIGHT[n] * 0.5 * (0.5 * PI / STRETCHES) * std::sqrt(2.0 * GRAVITY * depth) * 2.0 * std::sqrt(wet) * sin_a * std::sqrt(across) * 2.0 * wet * sin_a * cos_a;
		}
	}
	return WEIR_CD * seen * sum;
}

Swirl swirl(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double mass_g, double energy) {
	Swirl out;
	if (!(liquid_cm3 > 0.0) || !(mass_g > 0.0)) {
		return out;
	}
	// (kg, m/s^2 and m: J)
	const double weight = mass_g * 1e-3 * GRAVITY * 1e-2;
	const Lying full = lying(vessel, turn, liquid_cm3, solid_cm3, 1.0, 1);
	out.depth = full.depth;
	out.most = weight * full.depth * 1e-2 / 3.0;
	if (!(energy > 0.0) || !(out.most > 0.0)) {
		return out;
	}
	// its share: with the depth the liquid has under that vortex (a smaller vortex lifts the surface less): the
	// share s with s = cbrt(3 E / (W depth(s))), found by the secant on their difference from the share the full
	// depth gives (Stage 36: three or four searches of how the contents lie, where the fixed point took a dozen)
	const auto asks = [&](double share, bool &ok) {
		const Lying l = lying(vessel, turn, liquid_cm3, solid_cm3, share, 1);
		ok = l.depth > 0.0;
		return ok ? std::min(1.0, std::cbrt(3.0 * energy / (weight * l.depth * 1e-2))) : share;
	};
	out.share = std::min(1.0, std::cbrt(energy / out.most));
	bool ok = true;
	double a = out.share, fa = asks(a, ok) - a;
	if (!ok || !(out.share < 1.0)) {
		return out;
	}
	double b = std::min(1.0, a + fa), fb = 0.0;
	for (int pass = 0; pass < 12; ++pass) {
		fb = asks(b, ok) - b;
		if (!ok) {
			break;
		}
		out.share = b;
		if (std::fabs(fb) < 1e-7 || fb == fa) {
			break;
		}
		const double next = std::clamp(b - fb * (b - a) / (fb - fa), 0.0, 1.0);
		a = b;
		fa = fb;
		b = next;
	}
	out.share = std::min(1.0, out.share + (ok ? fb : 0.0));
	return out;
}

namespace {
Lying lying_made(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double vortex, int side, const surface::Liquid &of);
} // namespace

// (What was asked last is kept, on each thread: a vessel held turned over another is asked at every step of the
// lab's clock, 300 of them a frame at 600 times its speed, and each answer is a search of sixty volumes. While
// nothing in the vessel changes the question is the same to the bit, and so is the answer. Stage 33: a pour by
// hand at 600x ran at ten frames a second.)
Lying lying(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double vortex, int side, const surface::Liquid &of) {
	struct Asked {
		const glass::Vessel *vessel = nullptr;
		double turn = 0.0, liquid = 0.0, solid = 0.0, vortex = 0.0;
		int side = 0;
		surface::Liquid of;
		Lying answer;
	};
	thread_local Asked last;
	if (last.vessel != &vessel || last.turn != turn || last.liquid != liquid_cm3 || last.solid != solid_cm3 || last.vortex != vortex || last.side != side ||
			last.of.length != of.length || last.of.wall_cos != of.wall_cos || last.of.dry_cos != of.dry_cos) {
		last.answer = lying_made(vessel, turn, liquid_cm3, solid_cm3, vortex, side, of);
		last.of = of;
		last.vessel = &vessel;
		last.turn = turn;
		last.liquid = liquid_cm3;
		last.solid = solid_cm3;
		last.vortex = vortex;
		last.side = side;
	}
	return last.answer;
}

namespace {

// The sediment's lie at a turn (GAME_SPEC §11): its flat section and its pile, from the vessel, its turn and the
// solids' volume alone, whatever liquid or vortex is over it. (Kept apart and the last few kept, Stage 36: a
// vortex's size is found by trying a dozen, each a search of the liquid over the same sediment, and the sediment's
// own search is a thousand sections. The answer is the same to the bit.)
struct Settled {
	bool solid = false;
	double level = 0.0;
	Cone pile;
};
Settled settled_made(const glass::Vessel &vessel, double turn, double solid_cm3, double lowest, double highest) {
	Settled out;
	const double span = highest - lowest;
	const double bulk = solid_cm3 > 0.0 ? solid_cm3 / PACKING : 0.0;
	if (bulk > 0.0) {
		out.solid = true;
		// for a peak at a level: the flat section under it (the lowest whose pile, at repose, reaches the peak),
		// the pile, and what the two hold
		const auto heap = [&](double peak, double &flat, Cone &pile) {
			const auto short_of = [&](double h) { // how far the steepest pile on the section at h falls short of the peak
				const Cut c = cut(vessel, turn, h);
				return (peak - h) - REPOSE * (c.any ? std::min(c.half, c.deep()) : 0.0);
			};
			const double first = lowest + 1e-6 * span;
			flat = first;
			if (short_of(first) > 0.0) {
				double lo = first, hi = peak;
				constexpr int N = 24;
				for (int i = 1; i <= N; ++i) {
					const double h = first + (peak - first) * i / N;
					if (short_of(h) <= 0.0) {
						hi = h;
						break;
					}
					lo = h;
				}
				for (int i = 0; i < 24; ++i) {
					const double mid = 0.5 * (lo + hi);
					(short_of(mid) > 0.0 ? lo : hi) = mid;
				}
				flat = hi;
			}
			const Cut c = cut(vessel, turn, flat);
			pile = Cone{};
			if (c.any && peak > flat) {
				pile.height = peak - flat;
				pile.x = c.mid_x;
				pile.y = c.mid_y;
				pile.across = c.half;
				pile.deep = c.deep();
			}
			return below(vessel, turn, flat) + pile.volume();
		};
		// (the bulk a peak holds, at 32 peaks from the lowest to the highest, kept for the turn: a sediment's peak
		// is then between two of them, and found there by false position with Illinois's guard, to the closeness
		// halving from the whole height came to in forty. Stage 36: while a stirred vessel pours, what lies as
		// sediment changes at every step.)
		constexpr int PEAKS = 32;
		struct Table {
			const glass::Vessel *vessel = nullptr;
			double turn = 0.0;
			std::array<double, PEAKS + 1> bulk{};
		};
		thread_local std::array<Table, 4> tables;
		thread_local size_t next = 0;
		const Table *t = nullptr;
		for (const Table &k : tables) {
			if (k.vessel == &vessel && k.turn == turn) {
				t = &k;
			}
		}
		double flat = lowest;
		Cone pile;
		if (t == nullptr) {
			Table &k = tables[next];
			next = (next + 1) % tables.size();
			k.vessel = &vessel;
			k.turn = turn;
			for (int i = 0; i <= PEAKS; ++i) {
				k.bulk[static_cast<size_t>(i)] = i == 0 ? 0.0 : heap(lowest + span * i / PEAKS, flat, pile);
			}
			t = &k;
		}
		double lo = lowest, hi = highest;
		if (t->bulk[PEAKS] <= bulk) {
			lo = hi; // more than the vessel holds: it is full of it
		} else {
			int i = 0;
			while (i < PEAKS - 1 && t->bulk[static_cast<size_t>(i + 1)] < bulk) {
				++i;
			}
			lo = lowest + span * i / PEAKS;
			hi = lowest + span * (i + 1) / PEAKS;
			double f_lo = t->bulk[static_cast<size_t>(i)] - bulk, f_hi = t->bulk[static_cast<size_t>(i + 1)] - bulk;
			int last = 0;
			for (int k = 0; k < 60 && hi - lo > 1e-9 * span; ++k) {
				double mid = f_hi != f_lo ? hi - f_hi * (hi - lo) / (f_hi - f_lo) : 0.5 * (lo + hi);
				if (!(mid > lo && mid < hi) || k % 8 == 7) {
					mid = 0.5 * (lo + hi);
				}
				const double f_mid = heap(mid, flat, pile) - bulk;
				if (f_mid < 0.0) {
					lo = mid;
					f_lo = f_mid;
					f_hi = last == -1 ? 0.5 * f_hi : f_hi;
					last = -1;
				} else {
					hi = mid;
					f_hi = f_mid;
					f_lo = last == 1 ? 0.5 * f_lo : f_lo;
					last = 1;
				}
			}
		}
		heap(0.5 * (lo + hi), flat, pile);
		out.level = flat;
		out.pile = pile;
	} else {
		out.level = lowest;
	}
	return out;
}
Settled settled(const glass::Vessel &vessel, double turn, double solid_cm3, double lowest, double highest) {
	struct Asked {
		const glass::Vessel *vessel = nullptr;
		double turn = 0.0, solid = 0.0;
		Settled answer;
	};
	thread_local std::array<Asked, 4> kept;
	thread_local size_t next = 0;
	for (const Asked &a : kept) {
		if (a.vessel == &vessel && a.turn == turn && a.solid == solid_cm3) {
			return a.answer;
		}
	}
	Asked &a = kept[next];
	next = (next + 1) % kept.size();
	a.vessel = &vessel;
	a.turn = turn;
	a.solid = solid_cm3;
	a.answer = settled_made(vessel, turn, solid_cm3, lowest, highest);
	return a.answer;
}

Lying lying_made(const glass::Vessel &vessel, double turn, double liquid_cm3, double solid_cm3, double vortex, int side, const surface::Liquid &of) {
	Lying l;
	const Frame f = frame(turn);
	l.turn = turn;
	l.up_x = f.up_x();
	l.up_y = f.up_y();
	reach(vessel, f, l.lowest, l.highest);
	const double span = l.highest - l.lowest;
	const glass::Point inner = brim_inner(vessel), outer = brim_outer(vessel);
	const double sense = side < 0 ? -1.0 : 1.0;
	l.lip_x = sense * inner.r;
	l.lip_y = inner.y;
	l.tip_x = sense * outer.r;
	l.tip_y = outer.y;
	l.lip_level = f.level(l.lip_x, l.lip_y);

	// ---- the sediment: as peaked as the angle of repose allows; its peak's height is what holds its bulk
	const Settled sediment = settled(vessel, turn, solid_cm3, l.lowest, l.highest);
	l.solid = sediment.solid;
	l.solid_level = sediment.level;
	l.pile = sediment.pile;
	l.solid_head = l.solid ? l.solid_level - l.lip_level : -span;

	// ---- the liquid: its level is where the inside under it, less the powder under it and less the vortex,
	// holds it
	if (liquid_cm3 > 0.0) {
		l.liquid = true;
		const double share = std::min(std::max(vortex, 0.0), 1.0);
		Cut asked; // the level's cut last asked
		const auto vortex_at = [&](double level, Cone &cone, double &area, double &depth) {
			const Cut c = cut(vessel, turn, level);
			asked = c;
			area = c.area;
			depth = depth_under(vessel, l, c, level);
			cone = Cone{};
			if (c.any && share > 0.0) {
				cone.height = share * depth;
				cone.x = c.mid_x;
				cone.y = c.mid_y;
				cone.across = share * c.half;
				cone.deep = share * c.deep();
			}
			return cone.volume();
		};
		// (Stage 215, GAME_SPEC §11, One shape from a drop to a level) Upright, a liquid with a length, nothing lying on
		// the floor: one shape at every amount, its edge's foot slid along the glass to where the shape holds the liquid
		// (slid_of: what it holds rises with the foot). A drop, a pool, the level surface with its meniscus and a tube's
		// cap are places of the one path; nothing switches.
		const std::vector<Rim> &rims = rims_of(vessel);
		if (of.length > 0.0 && std::fabs(f.s) < 1e-12 && f.c > 0.0 && !l.solid && rims.size() >= 2) {
			const Slid &slid = slid_of(vessel, of);
			const size_t last = rims.size() - 1;
			struct Here {
				double x = 0.0, y = 0.0, middle = 0.0;
				surface::Arc edge;
			};
			// between the places k and k + 1, t of the way
			const auto here = [&](size_t k, double t) {
				const size_t j = std::min(k + 1, last);
				Here h;
				h.x = rims[k].x + (rims[j].x - rims[k].x) * t;
				h.y = rims[k].y + (rims[j].y - rims[k].y) * t;
				h.middle = slid.middle[k] + (slid.middle[j] - slid.middle[k]) * t;
				h.edge = surface::between(slid.edge[k], slid.edge[j], t);
				return h;
			};
			// a vortex hangs from the middle as from a level surface's, no wider than the footprint
			const auto whirl = [&](const Here &h, Cone &cone, double &area, double &depth) {
				vortex_at(h.middle, cone, area, depth);
				cone.across = std::min(cone.across, share * h.x);
				cone.deep = std::min(cone.deep, share * h.x);
				return cone.volume();
			};
			const auto holds_here = [&](const Here &h) {
				Cone cone;
				double area = 0.0, depth = 0.0;
				const double whirled = share > 0.0 ? whirl(h, cone, area, depth) : 0.0;
				return slid_holds(below(vessel, turn, h.y), h.x, h.y, h.middle, h.edge) - whirled;
			};
			size_t k = last;
			double t = 0.0;
			if (holds_here(here(last, 0.0)) > liquid_cm3) {
				// the last place that holds no more than there is (what it holds rises along the path), then how far on
				size_t lo = 0, hi = last;
				while (hi - lo > 1) {
					const size_t mid = (lo + hi) / 2;
					(holds_here(here(mid, 0.0)) <= liquid_cm3 ? lo : hi) = mid;
				}
				k = lo;
				double a = 0.0, b = 1.0, fa = holds_here(here(k, 0.0)) - liquid_cm3, fb = holds_here(here(k, 1.0)) - liquid_cm3;
				int kept_side = 0;
				for (int i = 0; i < 60 && b - a > 1e-13; ++i) {
					double m = fb != fa ? b - fb * (b - a) / (fb - fa) : 0.5 * (a + b);
					if (!(m > a && m < b) || i % 8 == 7) {
						m = 0.5 * (a + b);
					}
					const double fm = holds_here(here(k, m)) - liquid_cm3;
					if (fm < 0.0) {
						a = m;
						fa = fm;
						fb = kept_side == -1 ? 0.5 * fb : fb;
						kept_side = -1;
					} else {
						b = m;
						fb = fm;
						fa = kept_side == 1 ? 0.5 * fa : fa;
						kept_side = 1;
					}
				}
				t = 0.5 * (a + b);
			}
			const Here h = here(k, t);
			l.sliding = true;
			l.liquid_level = h.middle;
			l.foot_x = 0.0;
			l.foot_y = h.middle;
			l.foot_across = l.foot_deep = h.x;
			l.edge_lo = l.edge_hi = h.edge;
			l.pooled = h.edge.height < 0.0;
			l.pool_radius = h.x;
			whirl(h, l.vortex, l.surface_area, l.depth);
			if (l.pooled) {
				// (what it shows to the room is its footprint; under its middle it is as deep as the middle stands)
				l.surface_area = PI * h.x * h.x;
				l.depth = std::max(h.middle - l.lowest, 0.0);
			}
			l.head = l.liquid_level - l.lip_level;
			return l;
		}
		// (Stage 165) the surface's edge at a level: the wall's arcs at the two ends of its line, no higher than the
		// glass and no lower than half the liquid's depth, holding half the liquid at most. What it adds under the
		// surface.
		bool edged = false;
		surface::Arc wall_lo, wall_hi;
		// (Stage 172) At the end of the level's line that is the pouring lip's, a turned vessel's liquid stands over
		// the lip as over a floor's edge: its edge goes down to the lip from what it stands over it, in the
		// proportions of a puddle's (`lip_wide`: its width for a height of one), by no more than a puddle's
		// thickness or a capillary length (`lip_most`: over a lip it stands deeper than that it runs as deep as it
		// stands, and its surface does not come down to the lip); under the lip, it climbs no higher than the lip.
		bool lipped = false, lip_hi = true;
		double lip_wide = 1.0, lip_most = 0.0;
		const auto edge_at = [&](double level, double depth, const Cut &c, surface::Arc &e_lo, surface::Arc &e_hi) {
			e_lo = wall_lo;
			e_hi = wall_hi;
			if (lipped) {
				surface::Arc &at_lip = lip_hi ? e_hi : e_lo;
				const double over_lip = level - l.lip_level;
				if (over_lip > 0.0) {
					const double down_by = of.runs ? 0.0 : std::min(over_lip, lip_most);
					at_lip = surface::Arc{ -down_by, lip_wide * down_by };
				} else if (at_lip.height > -over_lip) {
					const double by = -over_lip / at_lip.height;
					at_lip.height *= by;
					at_lip.width *= by;
				}
			}
			const double up = std::max(l.highest - level, 0.0), down = 0.5 * depth;
			for (surface::Arc *a : { &e_lo, &e_hi }) {
				const double most = a->height > 0.0 ? up : down;
				if (std::fabs(a->height) > most) {
					const double by = most / std::fabs(a->height);
					a->height *= by;
					a->width *= by;
				}
			}
			if (!c.any) {
				return 0.0;
			}
			double adds = surface::band(e_lo, e_hi, c.half, c.deep());
			if (adds > 0.5 * liquid_cm3) {
				const double by = std::sqrt(0.5 * liquid_cm3 / adds);
				for (surface::Arc *a : { &e_lo, &e_hi }) {
					a->height *= by;
					a->width *= by;
				}
				adds = surface::band(e_lo, e_hi, c.half, c.deep());
			}
			return adds;
		};
		const auto holds = [&](double level) {
			Cone cone;
			double area, depth;
			double held = below(vessel, turn, level) - PACKING * bulk_under(vessel, l, level) - vortex_at(level, cone, area, depth);
			if (edged) {
				surface::Arc e_lo, e_hi;
				held += edge_at(level, depth, asked, e_lo, e_hi);
			}
			return held;
		};
		const auto settle = [&] {
		double lo = l.lowest, hi = l.highest;
		if (holds(hi) <= liquid_cm3) {
			lo = hi;
		}
		// (by false position with Illinois's guard, to the same closeness as halving came to: what it holds rises
		// smoothly with the level, and some ten volumes find it where halving took forty. Stage 33: a pour by
		// hand asks at every step of the lab's clock.)
		if (hi > lo) {
			double f_lo = holds(lo) - liquid_cm3, f_hi = holds(hi) - liquid_cm3;
			int last = 0;
			for (int i = 0; i < 80 && hi - lo > 1e-12 * span; ++i) {
				double mid = f_hi != f_lo ? hi - f_hi * (hi - lo) / (f_hi - f_lo) : 0.5 * (lo + hi);
				if (!(mid > lo && mid < hi) || i % 8 == 7) {
					mid = 0.5 * (lo + hi); // (and a halving now and then, where the curve has a corner)
				}
				const double f_mid = holds(mid) - liquid_cm3;
				if (f_mid < 0.0) {
					lo = mid;
					f_lo = f_mid;
					f_hi = last == -1 ? 0.5 * f_hi : f_hi;
					last = -1;
				} else {
					hi = mid;
					f_hi = f_mid;
					f_lo = last == 1 ? 0.5 * f_lo : f_lo;
					last = 1;
				}
			}
		}
		return 0.5 * (lo + hi);
		};
		l.liquid_level = settle();
		if (of.length > 0.0) {
			// the glass's slope at each end of the level's line, through the liquid: over the edge's reach up the
			// glass (down it, for a liquid that does not wet it)
			double slope_lo = 0.5 * PI, slope_hi = 0.5 * PI;
			const Cut here = cut(vessel, turn, l.liquid_level);
			if (here.any) {
				const double way = of.wall_cos >= 0.0 ? 1.0 : -1.0;
				const auto along = [&](double x, double y) { return x * f.c + y * f.s; };
				for (double reach = 1.5 * of.length; reach > 1e-3 * of.length; reach *= 0.5) {
					const Cut there = cut(vessel, turn, l.liquid_level + way * reach);
					if (!there.any) {
						continue;
					}
					slope_hi = std::atan2(reach, (along(there.x1, there.y1) - along(here.x1, here.y1)) * way);
					slope_lo = std::atan2(reach, -(along(there.x0, there.y0) - along(here.x0, here.y0)) * way);
					break;
				}
				wall_lo = surface::arc(of.length, slope_lo, of.wall_cos, here.half);
				wall_hi = surface::arc(of.length, slope_hi, of.wall_cos, here.half);
				if (std::fabs(f.s) >= 1e-12) { // (Stage 172) turned: which end is the lip's
					lipped = true;
					lip_hi = std::hypot(here.x1 - l.lip_x, here.y1 - l.lip_y) <= std::hypot(here.x0 - l.lip_x, here.y0 - l.lip_y);
					const surface::Arc floor_edge = surface::arc(of.length, 0.0, of.dry_cos, 1e9);
					lip_wide = floor_edge.height < 0.0 ? floor_edge.width / -floor_edge.height : 1.0;
					lip_most = std::max(surface::puddle(of), of.length);
				}
			}
			edged = true;
			l.liquid_level = settle();
		}
		vortex_at(l.liquid_level, l.vortex, l.surface_area, l.depth);
		if (edged) {
			edge_at(l.liquid_level, l.depth, asked, l.wall_lo, l.wall_hi);
			l.edge_lo = l.wall_lo;
			l.edge_hi = l.wall_hi;
			l.foot_x = asked.mid_x;
			l.foot_y = asked.mid_y;
			l.foot_across = asked.any ? asked.half : 0.0;
			l.foot_deep = asked.any ? asked.deep() : 0.0;
		}
		// (Stage 172, GAME_SPEC §11, A liquid's surface at rest: a pool on any glass) Where the glass under it is no level
		// floor: lying level it is thinner than a puddle of it is thick, so it does not lie so; it gathers over where
		// the glass is lowest, as thick as a puddle, its footprint the level's cut there drawn in about the middle of the
		// cut at half that thickness until it holds what there is. It goes over to the level surface as that comes to
		// be a puddle's thickness deep.
		const double thick = edged && !l.pooled && !l.solid && share <= 0.0 ? surface::puddle(of) : 0.0;
		const double lies = l.liquid_level - l.lowest;
		if (thick > 0.0 && lies < thick) {
			const double top = l.lowest + thick;
			const Cut whole = cut(vessel, turn, top), low = cut(vessel, turn, l.lowest + 0.5 * thick);
			if (whole.any && low.any) {
				// (a place of the level's line: how far along it from the place nearest the frame's origin)
				const auto along = [&](double x, double y) { return x * f.c + y * f.s; };
				const double along_whole = along(whole.mid_x, whole.mid_y), along_low = along(low.mid_x, low.mid_y);
				const auto pool_at = [&](double k, double &at, double &across, double &deep, surface::Arc &edge) {
					at = along_low + k * (along_whole - along_low);
					across = k * whole.half;
					deep = k * whole.deep();
					// its edge: a puddle's on dry glass, in the room it has, no deeper than the pool is thick
					edge = surface::arc(of.length, 0.0, of.dry_cos, std::min(across, deep));
					if (edge.height < -thick) {
						edge.width *= thick / -edge.height;
						edge.height = -thick;
					}
					return gathered_holds(vessel, f, l.lowest, top, at, across, deep, edge);
				};
				double at = 0.0, across = 0.0, deep = 0.0;
				surface::Arc edge;
				const double room = pool_at(1.0, at, across, deep, edge);
				if (room > liquid_cm3) {
					double lo = 0.0, hi = 1.0;
					for (int i = 0; i < 28; ++i) {
						const double mid = 0.5 * (lo + hi);
						(pool_at(mid, at, across, deep, edge) >= liquid_cm3 ? hi : lo) = mid;
					}
					pool_at(hi, at, across, deep, edge);
					// going over to the level surface as that comes to be a puddle's thickness deep, and as the cap over the
					// whole of the level's cut comes to hold no more than there is (in a corner of the glass, where its edge
					// leaves it little room: there it lies level)
					const auto smooth = [](double x) {
						const double t = std::min(std::max(x, 0.0), 1.0);
						return t * t * (3.0 - 2.0 * t);
					};
					const double share_level = std::max(smooth((lies / thick - 0.6) / 0.4), 1.0 - smooth((room / liquid_cm3 - 1.0) / 0.5));
					l.gathered = true;
					l.pooled = true;
					l.to_wall = share_level;
					l.gather_level = top;
					l.gather_along = at;
					l.gather_across = across;
					l.gather_deep = deep;
					l.pool_edge = edge;
					// between the pool and the level surface it comes to
					const double pool_x = top * f.up_x() + at * f.c, pool_y = top * f.up_y() + at * f.s;
					l.liquid_level = top + (l.liquid_level - top) * share_level;
					l.foot_x = pool_x + (l.foot_x - pool_x) * share_level;
					l.foot_y = pool_y + (l.foot_y - pool_y) * share_level;
					l.foot_across = across + (l.foot_across - across) * share_level;
					l.foot_deep = deep + (l.foot_deep - deep) * share_level;
					l.edge_lo = surface::between(edge, l.wall_lo, share_level);
					l.edge_hi = surface::between(edge, l.wall_hi, share_level);
					l.surface_area = PI * l.foot_across * l.foot_deep;
					l.depth = l.liquid_level - l.lowest;
				}
			}
		}
	} else {
		l.liquid_level = l.lowest;
	}
	l.head = l.liquid ? l.liquid_level - l.lip_level : -span;
	return l;
}

} // namespace

std::string check_H1(const glass::Vessel &vessel, const Lying &l, double liquid_cm3, double solid_cm3) {
	char buffer[240];
	const double whole = vessel.capacity();
	if (l.solid) {
		const double holds = below(vessel, l.turn, l.solid_level) + l.pile.volume(), bulk = solid_cm3 / PACKING;
		if (std::fabs(holds - std::min(bulk, whole)) > 1e-4 * whole) {
			std::snprintf(buffer, sizeof buffer, "H1: the sediment's flat section and pile hold %.6f cm3, its bulk is %.6f", holds, bulk);
			return buffer;
		}
	}
	if (l.liquid && l.gathered) {
		// (Stage 172) a pool gathered on any glass: what lies between the glass and its cap; going over to the level
		// surface, that share of what the level surface holds
		const Frame f = frame(l.turn);
		const double pool = gathered_holds(vessel, f, l.lowest, l.gather_level, l.gather_along, l.gather_across, l.gather_deep, l.pool_edge);
		if (std::fabs(pool - liquid_cm3) > 1e-4 * whole + 0.02 * liquid_cm3) {
			std::snprintf(buffer, sizeof buffer, "H1: a gathered pool that holds %.6f cm3, and is %.6f", pool, liquid_cm3);
			return buffer;
		}
	} else if (l.liquid && l.sliding) {
		// (Stage 215) its edge's foot on the glass: the inside under the foot, the footprint's cylinder to the middle,
		// what the edge adds over the footprint, less the vortex
		const double foot = l.liquid_level + l.edge_hi.height;
		const double holds = below(vessel, l.turn, foot) + PI * l.foot_across * l.foot_across * (l.liquid_level - foot) +
				surface::band(l.edge_lo, l.edge_hi, l.foot_across, l.foot_deep) - l.vortex.volume();
		// (more than the vessel holds, its edge over the brim at the path's end: what runs over is the spill's)
		if (std::fabs(holds - liquid_cm3) > 1e-4 * whole && !(liquid_cm3 >= whole && holds < liquid_cm3)) {
			std::snprintf(buffer, sizeof buffer, "H1: a surface slid to its foot holds %.6f cm3, and is %.6f", holds, liquid_cm3);
			return buffer;
		}
	} else if (l.liquid) {
		const double under = below(vessel, l.turn, l.liquid_level);
		const double holds = under - PACKING * bulk_under(vessel, l, l.liquid_level) - l.vortex.volume() + surface::band(l.edge_lo, l.edge_hi, l.foot_across, l.foot_deep);
		if (std::fabs(holds - liquid_cm3) > 1e-4 * whole && under < whole * (1.0 - 1e-9)) {
			std::snprintf(buffer, sizeof buffer, "H1: under its surface the liquid has room for %.6f cm3, and is %.6f", holds, liquid_cm3);
			return buffer;
		}
	}
	return "";
}

std::string check_H2(const Lying &l) {
	char buffer[240];
	if (l.solid && l.pile.height > REPOSE * std::min(l.pile.across, l.pile.deep) * (1.0 + 1e-6) + 1e-9) {
		std::snprintf(buffer, sizeof buffer, "H2: a pile %.6f cm high stands on a base %.6f by %.6f cm: steeper than the angle of repose", l.pile.height, l.pile.across, l.pile.deep);
		return buffer;
	}
	if (l.pile.height < 0.0 || l.vortex.height < 0.0) {
		return "H2: a cone of less than no height";
	}
	if (l.liquid && l.vortex.height > l.depth * (1.0 + 1e-9) + 1e-12) {
		std::snprintf(buffer, sizeof buffer, "H2: a vortex %.6f cm deep in %.6f cm of liquid", l.vortex.height, l.depth);
		return buffer;
	}
	if (l.liquid && l.surface_area > 0.0 && l.vortex.base_area() > l.surface_area * (1.0 + 1e-6)) {
		std::snprintf(buffer, sizeof buffer, "H2: a vortex %.6f cm2 wide in a surface of %.6f cm2", l.vortex.base_area(), l.surface_area);
		return buffer;
	}
	return "";
}

} // namespace lab::contents
